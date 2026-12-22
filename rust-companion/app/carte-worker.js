// Télécharge, lit et dessine une carte hors du fil principal, pour que l'interface reste fluide.
import { lireCarte } from './carte-fichier.js';
import { calque, lieux, rendre, traces } from './carte-rendu.js';
import { emballer, metro, pylones, relief, sol } from './carte-relief.js';

const MAX = 200e6;
async function telecharger(url) {
  const r = await fetch(url).catch(() => { throw new Error('Ce lien ne répond pas. Vérifie ta connexion, ou ouvre le fichier .map depuis ton PC.'); });
  if (!r.ok) throw new Error(r.status === 404 ? "Cette carte n'est plus en ligne" : `Téléchargement refusé (${r.status})`);
  const total = +r.headers.get('content-length') || 0, blocs = [], lecteur = r.body.getReader();
  if (total > MAX) throw new Error('Carte trop grosse');
  let recu = 0;
  for (;;) {
    const { done, value } = await lecteur.read();
    if (done) break;
    blocs.push(value); recu += value.length;
    if (recu > MAX) throw new Error('Carte trop grosse');
    postMessage({ etape: 'Téléchargement de la carte', part: total ? recu / total : 0 });
  }
  return new Blob(blocs).arrayBuffer();
}
const image = (px, n, type) => { const c = new OffscreenCanvas(n, n); c.getContext('2d').putImageData(new ImageData(px, n, n), 0, 0); return c.convertToBlob({ type, quality: .88 }); };

onmessage = async ({ data }) => {
  try {
    const buffer = data.url ? await telecharger(data.url) : data.buffer;
    postMessage({ etape: 'Lecture du terrain', part: 1 });
    const c = lireCarte(buffer);
    postMessage({ etape: 'Dessin de la carte', part: 1 });
    const zones = {};
    if (c.couches.topology && c.couches.biome) for (const t of ['biomes', 'butin', 'foret']) zones[t] = await image(calque(c, t), 768, 'image/png');
    const images = { nuit: await image(rendre(c, 'nuit'), 2048, 'image/webp'), jeu: await image(rendre(c, 'jeu'), 2048, 'image/webp') };
    postMessage({ etape: 'Mise en relief', part: 1 });
    images.sol = await image(sol(c), 2048, 'image/webp');
    postMessage({ carte: { taille: c.taille, images, zones, lieux: lieux(c), traces: traces(c), relief: await emballer(relief(c, data.leger ? 1024 : 2048)), pylones: pylones(c), metro: metro(c) } });
  } catch (e) { postMessage({ erreur: e.message || 'Carte illisible' }); }
};
