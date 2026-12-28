import { html, useEffect, useMemo, useRef, useState, Icone, Btn, Lien, Choix, Champ, Chercher, Acces, Plier, Tag, Vide, annoncer, copier, duree, entier, nb } from '../ui.js';
import { D } from '../donnees.js';
import { garderCarte, lireCarteGardee, maj, serveurActif, useEtat } from '../etat.js';
import { CASE, grille, lettre, longueur } from '../calculs.js';
import { ajouter, carteRustMaps, prendre } from '../serveur.js';
import { deballer } from '../carte-relief.js';
import { itineraire, ouConstruire, terrain } from '../terrain.js';
import Ile from './ile.js';
import { FichePoint, FicheSpot, imageChaleur, imageVision, PanneauOu, PanneauTrajet, PlanPose, Vision } from './carte-outils.js';
import { depuisLien, emprise, versLien } from '../construire.js';
import { COULEURS, ecouter, enEscouade, joueur, liste, mettre, pointer, S, signaler, surCarte, useEscouade } from '../escouade.js';
import ICONES from '../icones.js';

export const TYPES = { base: ['Ma base', 'base', '#b9f34a'], ennemi: ['Base ennemie', 'ennemi', '#f0684f'], farm: ['Zone de farm', 'minerai', '#f0a53a'], danger: ['Zone à éviter', 'danger', '#e08bd0'], rdv: ['Point de rendez-vous', 'rdv', '#6db1f0'], cachette: ['Cachette ou dépôt', 'cachette', '#d9d2b8'] };
export const FAMILLES = { grand: ['Grands monuments', 'monuments'], moyen: ['Monuments moyens', 'panier'], sur: ['Zones sûres', 'bouclier'], route: ['Bord de route', 'essence'], carriere: ['Carrières', 'minerai'], mer: ['En mer et sur la côte', 'bateau'], tunnel: ['Entrées de tunnel', 'train'], grotte: ['Grottes', 'grotte'], nature: ['Lacs, ruines et puits', 'eau'] };
const TERRAIN = { route: ['Routes', '#e6e2d4'], rail: ['Voies ferrées', '#c9a96a'], riviere: ['Rivières', '#5d93a8'], ligne: ['Lignes électriques', '#b9f34a'], grille: ['Grille du jeu', '#fff'] };
const souris = () => matchMedia('(pointer: fine)').matches, METRO = '#6db1f0';
const ZONES = [['', 'Aucune'], ['biomes', 'Biomes'], ['butin', 'Paliers de butin'], ['foret', 'Forêts']];
const LEGENDE = { biomes: [['Aride', '#deb86c'], ['Tempéré', '#8eb054'], ['Toundra', '#b09676'], ['Arctique', '#d6e8f0'], ['Jungle', '#2c965c']], butin: [['Palier 0', '#69c271'], ['Palier 1', '#f0a53a'], ['Palier 2', '#f0684f']], foret: [['Forêt', '#69c271']] };
const ACCENTS = [['', 'Tout'], ['recycleur', 'Recycleur'], ['radiation', 'Radiation'], ['verte', 'Carte verte'], ['bleue', 'Carte bleue'], ['rouge', 'Carte rouge']];
const aAccent = (m, a) => !a || (a === 'recycleur' ? m?.recycleur : a === 'radiation' ? m?.radiation : m?.cartes?.includes(a));

let leaflet;
const chargerLeaflet = () => leaflet ??= new Promise((ok, ko) => {
  document.head.append(Object.assign(document.createElement('link'), { rel: 'stylesheet', href: new URL('../lib/leaflet.css', import.meta.url).href }));
  document.head.append(Object.assign(document.createElement('script'), { src: new URL('../lib/leaflet.js', import.meta.url).href, onload: () => ok(window.L), onerror: () => { leaflet = null; ko(new Error("La carte n'a pas pu se charger")); } }));
});

const coder = o => btoa(String.fromCharCode(...new TextEncoder().encode(JSON.stringify(o)))).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, '');
const decoder = t => JSON.parse(new TextDecoder().decode(Uint8Array.from(atob(t.replace(/-/g, '+').replace(/_/g, '/')), c => c.charCodeAt(0))));
// Un lien partagé vient de quelqu'un d'autre : on ne garde que ce qui a la bonne forme.
export const verifierMarqueurs = l => (Array.isArray(l) ? l : []).slice(0, 200).filter(m => m && Object.hasOwn(TYPES, m.t) && [m.x, m.z].every(v => Number.isFinite(v) && Math.abs(v) < 6000)).map(m => ({ id: crypto.randomUUID(), t: m.t, x: Math.round(m.x), z: Math.round(m.z), n: String(m.n || '').slice(0, 60), c: String(m.c || '').slice(0, 400) }));

const pin = (t, on) => `<i class="pin ${on ? 'on' : ''}" style="--c:${TYPES[t][2]}"><svg viewBox="0 0 24 24" width="18" height="18" class="ic"><path d="${ICONES[TYPES[t][1]]}"/></svg></i>`;

/* ---------- Chargement d'une carte ---------- */
function useCarte(cle) {
  const [c, setC] = useState(undefined), [etape, setEtape] = useState(null), w = useRef();
  useEffect(() => { let v = true; setC(undefined); setEtape(null); lireCarteGardee(cle).then(x => v && setC(x || null)); return () => { v = false; w.current?.terminate(); }; }, [cle]);
  const lancer = (entree, infos) => {
    w.current?.terminate();
    w.current = new Worker(new URL('../carte-worker.js', import.meta.url), { type: 'module' });
    setEtape({ nom: 'Préparation', part: 0 });
    w.current.onmessage = ({ data }) => {
      if (data.etape) return setEtape({ nom: data.etape, part: data.part });
      w.current.terminate(); setEtape(null);
      if (data.erreur) return annoncer(data.erreur, 'ko');
      const x = { ...data.carte, ...infos, date: Date.now() };
      garderCarte(cle, x); setC(x); annoncer('Carte prête');
    };
    w.current.onerror = () => { setEtape(null); annoncer('Cette carte est trop lourde pour cet appareil', 'ko'); };
    w.current.postMessage({ ...entree, leger: !souris() }, entree.buffer ? [entree.buffer] : []);
  };
  return { c, etape, lancer, poser: x => { garderCarte(cle, x); setC(x); } };
}
const lienCarte = u => { try { const x = new URL(u.trim()); return /^https?:$/.test(x.protocol) && /\.map$/i.test(x.pathname) ? x.href.replace(/^http:/, 'https:') : null; } catch { return null; } };

async function exemple() {
  const b = new URL('../exemple/', import.meta.url), [j, nuit, jeu, sol, biomes, butin, foret, relief] = await Promise.all([prendre(new URL('carte.json', b)).then(r => r.json()), ...['nuit.webp', 'jeu.webp', 'sol.webp', 'biomes.png', 'butin.png', 'foret.png', 'relief.bin'].map(f => prendre(new URL(f, b)).then(r => r.blob()))]);
  return { ...j, images: { nuit, jeu, sol }, zones: { biomes, butin, foret }, relief, exemple: true, date: Date.now() };
}

function Importer({ s, lancer, poser, fermer }) {
  const rustmaps = s?.carte?.rustmaps || (s?.taille && s.graine != null && `https://rustmaps.com/map/${s.taille}_${s.graine}`);
  const [lien, setLien] = useState(''), [taille, setTaille] = useState(s?.taille || 4500), [image, setImage] = useState(null), fichier = useRef();
  const lire = f => f && (/\.map$/i.test(f.name) ? f.arrayBuffer().then(buffer => lancer({ buffer }, { nom: f.name })) : annoncer('Choisis un fichier qui finit par .map', 'ko'));
  return html`<div class="importer seule" onDragOver=${e => e.preventDefault()} onDrop=${e => { e.preventDefault(); lire(e.dataTransfer.files[0]); }}>
    <h1>${s ? `La carte de ${s.nom}` : 'Ta carte'}</h1>
    ${s?.carte?.fichier ? html`<p class="doux">Elle est en ligne. Elle pèse environ 50 Mo, puis reste gardée sur ton appareil.</p><${Btn} k="p" i="importer" onClick=${() => lancer({ url: s.carte.fichier }, { nom: s.nom })}>Charger la carte<//>`
      : html`<p class="doux">Rust garde sur ton PC la carte de chaque serveur où tu as joué.</p><ol class="etapes"><li>Dans Steam : clic droit sur Rust, Gérer, Parcourir les fichiers locaux.</li><li>Ouvre le dossier <b>maps</b> et repère le fichier le plus récent.</li><li>Choisis-le ici, ou glisse-le sur cette page.</li></ol><${Btn} k="p" i="importer" onClick=${() => fichier.current.click()}>Choisir le fichier .map<//>`}
    <input ref=${fichier} type="file" accept=".map" hidden onChange=${e => lire(e.target.files[0])} />
    <${Plier} titre="J'ai plutôt un lien"><p class="petit doux">Le lien direct du fichier de carte. Les admins l'ont dans le réglage server.levelurl.</p><form class="rangee" onSubmit=${e => { e.preventDefault(); const u = lienCarte(lien); u ? lancer({ url: u }, { nom: u.split('/').pop() }) : annoncer('Ce lien doit finir par .map', 'ko'); }}><input type="url" aria-label="Lien du fichier .map" placeholder="https://…/carte.map" value=${lien} onInput=${e => setLien(e.target.value)} style="flex:1 1 200px" /><${Btn} type="submit">Charger<//></form><//>
    <${Plier} titre="J'ai plutôt une image"><p class="petit doux">Une capture de la carte entière suffit pour poser tes marqueurs. Pas de 3D, et les monuments ne sont pas reconnus.${rustmaps && html` <a class="souligne" href=${rustmaps} target="_blank" rel="noopener">Ouvrir ce serveur sur RustMaps</a>.`}</p><div class="rangee"><${Champ} label="Taille de la carte"><input inputmode="numeric" value=${taille} onChange=${e => setTaille(entier(e.target.value, 1000, 6000))} style="width:110px" /><//><input type="file" id="img" accept="image/*" hidden onChange=${e => setImage(e.target.files[0])} /><${Btn} onClick=${() => document.getElementById('img').click()}>${image ? image.name.slice(0, 22) : "Choisir l'image"}<//>${image && html`<${Btn} k="p" onClick=${() => poser({ taille, images: { nuit: image, jeu: image }, zones: {}, lieux: [], traces: {}, nom: image.name, date: Date.now() })}>Utiliser<//>`}</div><//>
    <div class="actions"><${Btn} k="n" i="carte" onClick=${() => exemple().then(poser)}>Voir une île d'exemple<//>${fermer && html`<${Btn} k="n" onClick=${fermer}>Annuler<//>`}</div></div>`;
}

/* ---------- Analyse du relief, calculée une seule fois par carte ---------- */
const analyses = new WeakMap();
const analyser = c => { let p = analyses.get(c); if (!p) analyses.set(c, p = deballer(c.relief).then(relief => ({ relief, T: terrain(relief, c.traces) }))); return p; };

// Les plans de base reçus de l'escouade arrivent en code court : on les déplie une seule fois.
const plans = {};
function usePlans(codes) {
  const [, f] = useState(0);
  useEffect(() => { for (const c of codes) if (!(c in plans)) { plans[c] = null; depuisLien(c).then(b => { plans[c] = b; f(n => n + 1); }, () => {}); } }, [codes.join()]);
}
const codeDe = async b => { const c = await versLien(b); if (c.length <= 4800) return c; annoncer('Ce plan est trop gros pour être partagé : seul le marqueur part', 'ko'); };

/* ---------- La vue ---------- */
let exempleVu = false;   // le rappel « île d'exemple » ne revient pas à chaque visite de la page
export default function Carte() {
  const e = useEtat(), s = serveurActif(), cle = s?.id || 'libre';
  const { c, etape, lancer, poser } = useCarte(cle);
  const [changer, setChanger] = useState(false);
  // Wipe plus récent que la carte gardée : elle ne montre plus ce serveur. Une carte gardée avant la 3D n'a pas de relief.
  const auto = useRef(), perimee = !!(c && !c.exemple && s?.wipe && c.date < Date.parse(s.wipe)), plate = !!(c && !c.relief && c.traces?.route);
  // Sur ordinateur, la carte du serveur se charge toute seule. Sur mobile on demande avant de prendre 50 Mo.
  useEffect(() => {
    if (c?.exemple && plate) { exemple().then(poser).catch(() => {}); return; }
    if (c === undefined || (c && !perimee && !plate) || etape || !s || auto.current === cle) return;
    auto.current = cle;
    if (s.carte?.fichier) { if (souris()) lancer({ url: s.carte.fichier }, { nom: s.nom }); }
    else if (!c && s.taille && s.graine != null) carteRustMaps(s.taille, s.graine).then(r => fetch(r.image).then(x => { if (!x.ok) throw new Error('Image illisible'); return x.blob(); }).then(b => poser({ taille: r.taille, images: { nuit: b, jeu: b }, zones: {}, lieux: r.lieux, traces: {}, nom: s.nom, date: Date.now() }))).catch(x => { if (x.statut === 409) annoncer(x.message); });
  }, [c, cle, perimee, plate]);
  // Sans serveur, on montre tout de suite une île d'exemple plutôt qu'un formulaire.
  const [sansExemple, setSansExemple] = useState(false), ouvrirExemple = c === null && !s && !sansExemple;
  useEffect(() => { if (ouvrirExemple) exemple().then(poser).catch(() => setSansExemple(true)); }, [ouvrirExemple]);
  if (c === undefined || ouvrirExemple) return html`<div class="demarrage">Chargement…</div>`;
  if (etape) return html`<div class="demarrage"><div class="pile" style="width:min(340px,80vw)"><b>${etape.nom}${etape.part && etape.part < 1 ? ` ${Math.round(etape.part * 100)} %` : '…'}</b><div class="jauge"><i style=${`width:${etape.part * 100}%`}></i></div></div></div>`;
  if (!c || changer) return html`<div class="page"><${Importer} s=${s} lancer=${(a, b) => { setChanger(false); lancer(a, b); }} poser=${x => { setChanger(false); poser(x); }} fermer=${changer && (() => setChanger(false))} /></div>`;
  return html`<${Plan} key=${cle + c.date} c=${c} cle=${cle} s=${s} e=${e} perimee=${perimee} plate=${plate} changer=${() => setChanger(true)} />`;
}

function Plan({ c, cle, s, e, perimee, plate, changer }) {
  const [vuWipe, setVuWipe] = useState(false), [vuExemple, setVuExemple] = useState(exempleVu);
  const boite = useRef(), m = useRef(), reperes = useRef(new Map()), ile = useRef();
  const [pret, setPret] = useState(false), [sel, setSel] = useState(null), [mode, setMode] = useState(/\?base=./.test(location.hash) ? 'poser' : null), [pts, setPts] = useState([]), [pos, setPos] = useState(''), [zone, setZone] = useState(''), [accent, setAccent] = useState('');
  const [panneau, setPanneau] = useState(null), [A, setA] = useState(null), [panne, setPanne] = useState(false), [marche, setMarche] = useState(false), [depart, setDepart] = useState(null);
  const [ou, setOu] = useState({ style: 'discret', cote: 12, biome: null }), [spots, setSpots] = useState(null), [tr, setTr] = useState({ a: null, b: null, routes: 'libre', monuments: true, vehicule: false }), [curseur, setCurseur] = useState(null), [suit, setSuit] = useState(false), [vis, setVis] = useState(null), [calque, setCalque] = useState(null), [pings, setPings] = useState([]);
  const equipe = useEscouade(), direct = enEscouade(), salon = s ? cle : `libre-${c.taille}-${c.lieux.length}`, miens = e.marqueurs[cle] || [], partages = direct ? liste('m').filter(x => x.k === salon).map(x => ({ ...x, id: x.cle, equipe: true })) : [];
  const style = e.carte.style, caches = e.carte.caches, mes = [...miens, ...partages], D2 = c.taille / 2, T = A?.T;
  const trois = !!c.relief && !panne && (e.carte.vue || (souris() ? '3d' : 'plan')) === '3d', metro = !!e.carte.metro && !!c.metro?.voies.length;
  const lieux = useMemo(() => c.lieux.map(([id, x, z], i) => { const slug = typeof id === 'string' ? id : D.prefabs[id]?.[0], fam = D.monuments.get(slug)?.famille || D.prefabs[id]?.[1] || 'nature'; return { i, x, z, slug, fam, m: D.monuments.get(slug), nom: D.monuments.get(slug)?.nom || D.prefabs[id]?.[2] || 'Lieu naturel' }; }), [c]);
  const compte = useMemo(() => lieux.reduce((r, l) => (r[l.fam] = (r[l.fam] || 0) + 1, r), {}), [lieux]);
  const basculer = k => maj(x => { x.carte.caches = caches.includes(k) ? caches.filter(y => y !== k) : [...caches, k]; });
  const changerMarqueur = async (id, v) => {
    if (!S.doc[id]) return maj(x => { const l = x.marqueurs[cle], i = l.findIndex(y => y.id === id); l[i] = { ...l[i], ...v }; });
    const b = e.bases.find(y => y.id === v.b); mettre(id, { ...S.doc[id], ...v, ...(b && { b: await codeDe(b) }) });
  };
  const retirerMarqueur = id => S.doc[id] ? mettre(id, null) : maj(x => { x.marqueurs[cle] = (x.marqueurs[cle] || []).filter(y => y.id !== id); });
  // Un marqueur donné à l'escouade quitte mes marqueurs à moi : il n'existe qu'une fois.
  const donner = async x => { const { id, b, ...v } = x, p = e.bases.find(y => y.id === b); mettre('m:' + id, { ...v, k: salon, n: v.n || (v.t === 'base' ? `Base de ${e.escouade.nom || 'Joueur'}` : ''), b: p && await codeDe(p) }); retirerMarqueur(id); setSel({ type: 'moi', id: 'm:' + id }); };
  const etroit = () => innerWidth <= 820;
  // Le panneau ouvert ne doit pas cacher l'ouest de la carte.
  const tout = [[-D2, -D2], [D2, D2]], marge = animer => ({ animate: animer, duration: .5, paddingTopLeft: [panneau && innerWidth > 1000 ? 300 : 0, innerWidth > 1000 ? 0 : 50] });
  // Deux noms ne se chevauchent jamais : le premier posé gagne, l'autre revient en zoomant.
  const degager = () => { const pris = []; for (const b of new Set(['.moi b', '.lieu.choisi b', '.lieu.grand b'].flatMap(q => [...boite.current?.querySelectorAll(q) || []]))) { b.classList.remove('masque'); const r = b.getBoundingClientRect(); if (pris.some(p => r.left < p.right && p.left < r.right && r.top < p.bottom && p.top < r.bottom)) b.classList.add('masque'); else pris.push(r); } };
  // Une base de l'atelier attend d'être posée : #/carte?base=…
  const [aPoser, setAPoser] = useState(() => { const id = location.hash.split('?base=')[1]; return e.bases.find(b => b.id === id && emprise(b)) || null; });
  const poserMarqueur = async (x, z, t) => { const n = { id: crypto.randomUUID(), t: t || (miens.some(y => y.t === 'base') || partages.some(y => y.t === 'base' && y.q === e.escouade.nom) ? 'ennemi' : 'base'), x: Math.round(x), z: Math.round(z), n: '', c: '', ...(aPoser && { t: 'base', n: aPoser.nom, b: aPoser.id, r: 0 }) }; if (aPoser) { setAPoser(null); voirBase(x, z); } setMode(null); if (direct) return donner(n); maj(y => { (y.marqueurs[cle] ??= []).push(n); }); setSel({ type: 'moi', id: n.id }); };
  const signalerIci = (x, z) => { setMode(null); if (!direct || !signaler(salon, x, z, grille(x, z, c.taille) || '')) annoncer(direct ? 'Reconnexion à ton escouade, réessaie dans un instant' : 'Rejoins une escouade pour signaler un endroit', 'ko'); };
  const voirBase = (x, z) => ile.current?.survoler({ x, z, d: 46, inc: .42 });
  usePlans(partages.flatMap(x => x.b || []));
  const planDe = x => x.b && (x.equipe ? plans[x.b] : e.bases.find(b => b.id === x.b));
  const poseesCle = JSON.stringify(mes.filter(x => x.b).map(x => [x.id, x.b, x.x, x.z, x.r, planDe(x)?.date, !!planDe(x)])), posees = useMemo(() => mes.flatMap(x => { const b = planDe(x); return b && emprise(b) ? [{ b, x: x.x, z: x.z, r: (x.r || 0) * Math.PI / 180 }] : []; }), [poseesCle]);
  const ailleurs = direct && liste('s').find(x => x.id !== s?.id);
  const mesBases = mes.filter(x => x.t === 'base'), pres = o => mesBases.map(b => ({ b, d: Math.hypot(b.x - o.x, b.z - o.z) })).sort((a, b) => a.d - b.d)[0];

  // Un clic veut dire la même chose sur le plan et en 3D. nom : quand il tombe sur un lieu ou un marqueur.
  const clicRef = useRef(); clicRef.current = (x, z, cible, nom) => {
    if (mode === 'mesure') setPts(p => [...p, [x, z]]);
    else if (mode === 'poser') poserMarqueur(x, z);
    else if (mode === 'ping') signalerIci(x, z);
    else if (panneau === 'trajet') setTr(t => ({ ...t, [t.a ? 'b' : 'a']: { x, z, nom } }));
    else if (cible) setSel(cible);
    else setSel(T && !(sel && etroit()) ? { type: 'point', x, z } : null);
  };
  const poserRef = useRef(), signalRef = useRef(); poserRef.current = poserMarqueur; signalRef.current = signalerIci;

  useEffect(() => { let v = true; if (c.relief) analyser(c).then(a => v && setA(a), () => v && setPanne(true)); return () => { v = false; }; }, []);
  useEffect(() => {
    let vivant = true;
    chargerLeaflet().then(L => {
      if (!vivant) return;
      const k = L.map(boite.current, { crs: L.CRS.Simple, minZoom: -4, maxZoom: 2, zoomSnap: .25, zoomDelta: .5, wheelPxPerZoomLevel: 110, attributionControl: false, zoomControl: false, preferCanvas: true, maxBounds: [[-D2 * 2.6, -D2 * 2.6], [D2 * 2.6, D2 * 2.6]], maxBoundsViscosity: .6 });
      m.current = k;
      k.fitBounds(tout, marge(false));
      k.createPane('zones').style.zIndex = 250;
      const niveau = () => { const z = k.getZoom(), d = boite.current; if (!d) return; d.dataset.z = z >= -.75 ? 'pres' : z >= -1.75 ? 'moyen' : 'loin'; d.classList.toggle('mini', z < -2.8); };
      k.on('zoomend', () => { niveau(); degager(); }); niveau();
      k.on('mousemove', ev => { setPos(`${grille(ev.latlng.lng, ev.latlng.lat, c.taille) || 'Hors carte'}`); pointer(salon, ev.latlng.lng, ev.latlng.lat); });
      k.on('click', ev => (ev.originalEvent.altKey ? signalRef : clicRef).current(ev.latlng.lng, ev.latlng.lat));
      boite.current.addEventListener('mousedown', ev => ev.button === 1 && ev.preventDefault());
      boite.current.addEventListener('auxclick', ev => { if (ev.button === 1) { const p = k.mouseEventToLatLng(ev); signalRef.current(p.lng, p.lat); } });
      k.on('contextmenu', ev => poserRef.current(ev.latlng.lng, ev.latlng.lat));
      setPret(true);
    }, x => annoncer(x.message, 'ko'));
    return () => { vivant = false; m.current?.remove(); m.current = null; };
  }, []);
  // Leaflet ne suit pas les changements de taille pendant qu'il est caché derrière la 3D.
  useEffect(() => { if (pret && !trois) { m.current.invalidateSize(); degager(); } }, [pret, trois]);

  // Fond de carte
  useEffect(() => { if (!pret) return; const u = URL.createObjectURL(c.images[style] || c.images.nuit), o = window.L.imageOverlay(u, [[-D2, -D2], [D2, D2]], { pane: 'tilePane' }).addTo(m.current); boite.current.dataset.style = style;   // sous les zones et les tracés
    return () => { o.remove(); URL.revokeObjectURL(u); }; }, [pret, style]);
  // Un seul calque à la fois : ce qu'on voit d'un point, les bons endroits, ou une zone.
  useEffect(() => { let v = true; const poser = b => v && setCalque(b || null); vis ? imageVision(vis.vu).then(poser) : spots ? imageChaleur(spots.note).then(poser) : poser(c.zones[zone]); return () => { v = false; }; }, [vis, spots, zone]);
  useEffect(() => { if (!pret || !calque || trois) return; const u = URL.createObjectURL(calque), o = window.L.imageOverlay(u, [[-D2, -D2], [D2, D2]], { pane: 'zones' }).addTo(m.current); return () => { o.remove(); URL.revokeObjectURL(u); }; }, [pret, calque, trois]);
  // Tracés
  useEffect(() => {
    if (!pret) return;
    const L = window.L, g = L.layerGroup().addTo(m.current);
    for (const [k, l] of Object.entries(c.traces)) if (!caches.includes(k)) for (const [larg, p] of l) L.polyline(p.map(([x, z]) => [z, x]), { color: TERRAIN[k][1], weight: k === 'route' ? (larg >= 10 ? 2.2 : 1.1) : k === 'riviere' ? 2.5 : 1.3, opacity: (k === 'ligne' ? .55 : k === 'riviere' ? .5 : larg < 10 && k === 'route' ? .5 : .8) * (style === 'jeu' && k !== 'rail' && k !== 'ligne' ? .35 : 1), dashArray: k === 'rail' ? '6 5' : k === 'ligne' ? '1 6' : null, interactive: false }).addTo(g);
    if (metro) { L.polyline(c.metro.voies.map(([a, b, d, f]) => [[b, a], [f, d]]), { color: METRO, weight: 3.2, opacity: .9, interactive: false }).addTo(g); for (const [x, z] of c.metro.gares) L.circleMarker([z, x], { radius: 5, color: '#0c0e0c', weight: 2, fillColor: METRO, fillOpacity: 1, interactive: false }).addTo(g); }
    return () => g.remove();
  }, [pret, caches.join(), style, metro]);
  // Grille du jeu
  useEffect(() => {
    if (!pret || caches.includes('grille')) return;
    const L = window.L, Q = L.GridLayer.extend({ createTile(co) {
      const t = L.DomUtil.create('canvas', ''), T = this.getTileSize(), g = t.getContext('2d'), r = devicePixelRatio || 1; t.width = T.x * r; t.height = T.y * r; g.scale(r, r);
      const a = m.current.unproject(co.scaleBy(T), co.z), k = 2 ** co.z, n = Math.ceil(c.taille / CASE), px = CASE * k;
      g.strokeStyle = 'rgba(255,255,255,.13)'; g.fillStyle = px > 50 ? 'rgba(255,255,255,.55)' : 'rgba(255,255,255,.34)'; g.font = '500 11px Archivo'; g.beginPath();
      for (let i = 0; i <= n; i++) { const X = (Math.min(D2, -D2 + i * CASE) - a.lng) * k, Y = (a.lat - Math.max(-D2, D2 - i * CASE)) * k, X0 = (-D2 - a.lng) * k, X1 = (D2 - a.lng) * k, Y0 = (a.lat - D2) * k, Y1 = (a.lat + D2) * k; g.moveTo(X, Y0); g.lineTo(X, Y1); g.moveTo(X0, Y); g.lineTo(X1, Y); }
      g.stroke();
      if (px > 34) for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) { const X = (-D2 + i * CASE - a.lng) * k + 4, Y = (a.lat - (D2 - j * CASE)) * k + 13; if (X > -40 && X < T.x && Y > -4 && Y < T.y + 14) g.fillText(lettre(i) + j, X, Y); }
      return t;
    } }), o = new Q({ pane: 'overlayPane', minZoom: -4, maxZoom: 2, keepBuffer: 1 }).addTo(m.current);
    return () => o.remove();
  }, [pret, caches.includes('grille')]);
  // Monuments
  useEffect(() => {
    if (!pret) return;
    const L = window.L, g = L.layerGroup().addTo(m.current);
    for (const l of lieux) {
      if (caches.includes(l.fam)) continue;
      const k = L.marker([l.z, l.x], { icon: L.divIcon({ className: `lieu ${l.fam} ${aAccent(l.m, accent) ? '' : 'pale'}`, iconSize: [28, 28], html: `<i><svg viewBox="0 0 24 24" width="17" height="17" class="ic"><path d="${ICONES[l.m?.ic || FAMILLES[l.fam][1]]}"/></svg></i><b></b>` }), title: l.nom, alt: l.nom, keyboard: l.fam === 'grand', zIndexOffset: { grand: 600, sur: 300 }[l.fam] || 0 }).addTo(g);
      k.getElement().querySelector('b').textContent = l.nom;
      k.on('click', () => clicRef.current(l.x, l.z, { type: 'lieu', i: l.i }, l.nom));
      reperes.current.set(l.i, k);
    }
    degager();
    return () => { g.remove(); reperes.current.clear(); };
  }, [pret, caches.join(), accent]);
  useEffect(() => { const k = sel?.type === 'lieu' && reperes.current.get(sel.i)?.getElement(); k && k.classList.add('choisi'); return () => k && k.classList.remove('choisi'); }, [sel, pret, accent]);
  // Mes marqueurs
  useEffect(() => {
    if (!pret || caches.includes('moi')) return;
    const L = window.L, g = L.layerGroup().addTo(m.current);
    for (const x of mes) L.marker([x.z, x.x], { draggable: true, zIndexOffset: 1000, icon: L.divIcon({ className: 'moi', iconSize: [30, 36], iconAnchor: [15, 36], html: pin(x.t, sel?.id === x.id) + '<b></b>' }), alt: x.n || TYPES[x.t][0] }).addTo(g)
      .on('click', () => clicRef.current(x.x, x.z, { type: 'moi', id: x.id }, x.n || TYPES[x.t][0]))
      .on('dragend', ev => { const l = ev.target.getLatLng(); changerMarqueur(x.id, { x: Math.round(l.lng), z: Math.round(l.lat) }); }).getElement().querySelector('b').textContent = x.n || TYPES[x.t][0];
    degager();
    return () => g.remove();
  }, [pret, JSON.stringify(mes), caches.includes('moi'), sel?.id]);
  // Mesure, trajet, endroits conseillés et point choisi
  useEffect(() => {
    if (!pret || !pts.length) return;
    const L = window.L, g = L.layerGroup([L.polyline(pts.map(([x, z]) => [z, x]), { color: '#fff', weight: 2.5, dashArray: '2 7', lineCap: 'round', interactive: false }), ...pts.map(([x, z]) => L.circleMarker([z, x], { radius: 4.5, color: '#10150a', weight: 1.5, fillColor: '#fff', fillOpacity: 1, interactive: false }))]).addTo(m.current);
    return () => g.remove();
  }, [pret, pts]);
  const itin = useMemo(() => T && tr.a && tr.b ? itineraire(T, [tr.a.x, tr.a.z], [tr.b.x, tr.b.z], tr) : undefined, [T, tr]);
  useEffect(() => {
    if (!pret) return;
    const L = window.L, g = L.layerGroup().addTo(m.current);
    if (itin) L.polyline(itin.trajet.map(p => [p[2], p[0]]), { color: '#10150a', weight: 7, opacity: .7, interactive: false }).addTo(g), L.polyline(itin.trajet.map(p => [p[2], p[0]]), { color: '#b9f34a', weight: 3.5, interactive: false }).addTo(g);
    for (const p of [tr.a, tr.b, sel?.type === 'point' && sel]) if (p) L.circleMarker([p.z, p.x], { radius: 6, color: '#10150a', weight: 2, fillColor: '#fff', fillOpacity: 1, interactive: false }).addTo(g);
    spots?.lieux.forEach((o, i) => L.marker([o.z, o.x], { zIndexOffset: 1200, icon: L.divIcon({ className: `spot ${sel?.type === 'spot' && sel.i === i ? 'choisi' : ''}`, iconSize: [26, 26], html: `${i + 1}` }), alt: `Endroit ${i + 1}` }).addTo(g).on('click', () => clicRef.current(o.x, o.z, { type: 'spot', i }, `Endroit ${i + 1}`)));
    return () => g.remove();
  }, [pret, itin, tr.a, tr.b, spots, sel]);
  // Cadre le trajet dès qu'il change.
  useEffect(() => {
    if (!itin) return;
    const X = itin.trajet.map(p => p[0]), Z = itin.trajet.map(p => p[2]), a = [Math.min(...X), Math.min(...Z)], b = [Math.max(...X), Math.max(...Z)];
    if (ile.current) ile.current.survoler({ x: (a[0] + b[0]) / 2, z: (a[1] + b[1]) / 2, d: Math.max(420, Math.hypot(b[0] - a[0], b[1] - a[1]) * 1.3), inc: .8 });
    else m.current?.flyToBounds([[a[1], a[0]], [b[1], b[0]]], { duration: .6, maxZoom: 0, paddingTopLeft: [etroit() ? 30 : 330, 90], paddingBottomRight: [40, etroit() ? innerHeight * .55 : 60] });
  }, [itin]);
  useEffect(() => { if (!pret || !curseur) return; const o = window.L.circleMarker([curseur[2], curseur[0]], { radius: 7, color: '#10150a', weight: 2, fillColor: '#fff', fillOpacity: 1, interactive: false }).addTo(m.current); return () => o.remove(); }, [pret, curseur]);
  useEffect(() => { const f = ev => { if (ev.key === 'Escape') { setMode(null); setPts([]); setSel(null); setVis(null); } }; addEventListener('keydown', f); return () => removeEventListener('keydown', f); }, []);
  // Une petite attente laisse le panneau s'ouvrir avant le calcul.
  useEffect(() => { if (panneau !== 'lieux' || !T) return; setVis(null); setSpots(null); setSel(x => x?.type === 'spot' ? null : x); const t = setTimeout(() => setSpots(ouConstruire(T, lieux, ou)), 30); return () => clearTimeout(t); }, [panneau === 'lieux', ou, T]);
  useEffect(() => { if (!vis) return; const p = sel?.type === 'spot' ? spots?.lieux[sel.i] : sel?.type === 'moi' ? mes.find(x => x.id === sel.id) : sel; if (!p || p.x !== vis.x || p.z !== vis.z) setVis(null); }, [sel]);
  // Marqueurs reçus par lien
  const [recus, setRecus] = useState(() => { const t = location.hash.split('?m=')[1]; if (!t) return null; try { return verifierMarqueurs(decoder(t)); } catch { return null; } });
  const finRecus = garder => { if (garder) maj(x => { (x.marqueurs[cle] ??= []).push(...recus); }); setRecus(null); history.replaceState(null, '', '#/carte'); };

  const aller = (x, z) => ile.current ? ile.current.survoler({ x, z, d: Math.min(ile.current.cam.d, 620), inc: .48 }) : m.current.flyTo([z, x], Math.max(m.current.getZoom(), -.5), { duration: .6 });
  const cherche = useMemo(() => [...lieux.filter(l => l.slug || l.fam !== 'nature').map(l => ({ id: 'l' + l.i, x: l.x, z: l.z, nom: l.nom, sous: grille(l.x, l.z, c.taille) })), ...mes.map(x => ({ id: 'm' + x.id, x: x.x, z: x.z, nom: x.n || TYPES[x.t][0], sous: grille(x.x, x.z, c.taille) }))], [lieux, JSON.stringify(mes)]);
  const choisir = id => { const o = cherche.find(x => x.id === id); aller(o.x, o.z); setSel(id[0] === 'l' ? { type: 'lieu', i: +id.slice(1) } : { type: 'moi', id: id.slice(1) }); };
  const choisirSpot = i => { const o = spots.lieux[i]; aller(o.x, o.z); setSel({ type: 'spot', i }); if (etroit()) setPanneau(null); };
  const ouvrir = k => { setMode(null); setPts([]); if (etroit()) setSel(null); if (panneau === k) { setPanneau(null); return; } if (k !== 'lieux') setSpots(null); if (k === 'trajet' && !tr.a && !tr.b && mesBases[0]) setTr({ ...tr, a: { x: mesBases[0].x, z: mesBases[0].z, nom: mesBases[0].n || 'Ma base' } }); setPanneau(k); };
  const fermer = () => { if (panneau === 'lieux') { setSpots(null); setSel(x => x?.type === 'spot' ? null : x); } if (panneau === 'trajet') setTr({ ...tr, a: null, b: null }); ile.current?.arreter(); setPanneau(null); };
  const vue = v => maj(x => { x.carte.vue = v; });
  const marcher = (x, z) => { if (etroit()) setPanneau(null); setSel(null); if (ile.current) ile.current.marcher(x, z); else { setDepart({ x, z }); setPanne(false); vue('3d'); } };
  const partir = o => { const base = pres(o)?.b; setTr({ ...tr, a: tr.a || (base ? { x: base.x, z: base.z, nom: base.n || 'Ma base' } : null), b: { x: o.x, z: o.z, nom: o.nom } }); setSpots(null); setSel(null); setPanneau('trajet'); };
  const suivre = () => { if (suit) return ile.current.arreter(); setSuit(true); if (etroit()) setPanneau(null); ile.current.suivre(itin.trajet, null, () => setSuit(false)); };
  const actions = (o, plus) => T && html`<div class="actions-fiche">${plus}<${Btn} k="s" i="trajet" onClick=${() => partir(o)}>Itinéraire<//><${Btn} k="s" i="marcher" onClick=${() => marcher(o.x, o.z)}>Y marcher<//></div>`;

  const etiquettes = useMemo(() => {
    if (!trois) return [];
    const point = sel?.type === 'point' && { cle: 'point', x: sel.x, z: sel.z, nom: grille(sel.x, sel.z, c.taille) || 'Ici', ic: 'cible', k: 'choix', c: '#ffffff', clic: () => {} };
    return [
      ...lieux.filter(l => !caches.includes(l.fam)).map(l => ({ cle: 'l' + l.i, x: l.x, z: l.z, nom: l.nom, ic: l.m?.ic || FAMILLES[l.fam][1], k: l.fam, pale: !aAccent(l.m, accent), clic: () => clicRef.current(l.x, l.z, { type: 'lieu', i: l.i }, l.nom) })),
      ...(caches.includes('moi') ? [] : mes.map(x => ({ cle: 'm' + x.id, x: x.x, z: x.z, nom: x.n || TYPES[x.t][0], ic: TYPES[x.t][1], k: 'moi', c: TYPES[x.t][2], pose: !!x.b, clic: () => clicRef.current(x.x, x.z, { type: 'moi', id: x.id }, x.n || TYPES[x.t][0]) }))),
      ...(spots?.lieux || []).map((o, i) => ({ cle: 's' + i, x: o.x, z: o.z, num: i + 1, nom: grille(o.x, o.z, c.taille), n: `${o.note} sur 100`, k: 'choix', c: '#b9f34a', clic: () => clicRef.current(o.x, o.z, { type: 'spot', i }, `Endroit ${i + 1}`) })),
      ...[[tr.a, 'Départ'], [tr.b, 'Arrivée']].filter(([p]) => p).map(([p, t]) => ({ cle: t, x: p.x, z: p.z, nom: p.nom || t, n: p.nom ? t : '', ic: 'rdv', k: 'choix', c: '#ffffff', clic: () => {} })),
      ...pings.map(p => ({ cle: 'p' + p.id, x: p.x, z: p.z, nom: p.nom, n: p.n, ic: 'signal', k: 'ping', c: p.c, clic: () => {} })),
      ...(point ? [point] : [])];
  }, [pings, trois, lieux, JSON.stringify(mes), caches.join(), accent, spots, tr.a, tr.b, sel?.type === 'point' && sel]);
  const cleChoisie = sel && { lieu: 'l' + sel.i, moi: 'm' + sel.id, spot: 's' + sel.i, point: 'point' }[sel.type];

  // En direct : où pointent les autres, et ce qu'ils signalent.
  useEffect(() => { surCarte(salon); return () => surCarte(''); }, []);
  useEffect(() => ecouter(p => {
    if (p.t !== 'ping' || p.k !== salon) return;
    const g = joueur(p.q), id = crypto.randomUUID(); setPings(l => [...l.slice(-9), { id, x: p.x, z: p.z, n: p.n, nom: g.nom, c: COULEURS[g.c] }]); setTimeout(() => setPings(l => l.filter(y => y.id !== id)), 9000);
  }), []);
  useEffect(() => {
    if (!pret || trois || !pings.length) return;
    const L = window.L, g = L.layerGroup().addTo(m.current);
    for (const p of pings) { const el = L.marker([p.z, p.x], { interactive: false, zIndexOffset: 3000, icon: L.divIcon({ className: 'onde', iconSize: [0, 0], html: '<b></b>' }) }).addTo(g).getElement(); el.style.setProperty('--c', p.c); el.querySelector('b').textContent = p.nom; }
    return () => g.remove();
  }, [pret, trois, pings]);
  useEffect(() => {
    if (!pret || !direct) return;
    const L = window.L, la = new Map();
    const placer = v => {
      if (v.k !== salon) return;
      // Son signal porte déjà son nom, au même endroit : le curseur se tait le temps qu'il s'affiche.
      if (v.t === 'ping') { const el = document.querySelector(`.ami[data-q="${v.q}"]`); el?.classList.add('muet'); return el && setTimeout(() => el.classList.remove('muet'), 9000); }
      const g = joueur(v.q), c = COULEURS[g.c]; if (trois) return ile.current?.ami?.(v.q, { x: v.x, z: v.z, nom: g.nom, c });
      if (la.has(v.q)) return la.get(v.q).setLatLng([v.z, v.x]);
      const k = L.marker([v.z, v.x], { interactive: false, zIndexOffset: 2000, icon: L.divIcon({ className: 'ami', iconSize: [0, 0], html: '<b></b>' }) }).addTo(m.current), el = k.getElement(); el.dataset.q = v.q; el.style.setProperty('--c', c); el.querySelector('b').textContent = g.nom; la.set(v.q, k);
    };
    S.vus.forEach(placer);
    const fin = ecouter(placer); return () => { fin(); la.forEach(k => k.remove()); ile.current?.ami?.(); };
  }, [pret, direct, trois, equipe.gens.map(g => g.id + g.k + g.nom + g.c).join()]);

  const dist = longueur(pts), l = sel?.type === 'lieu' ? lieux[sel.i] : null, moi = sel?.type === 'moi' ? mes.find(x => x.id === sel.id) : null, spot = sel?.type === 'spot' ? spots?.lieux[sel.i] : null;
  const voir = (k, nom, coul, n) => html`<label class="case" key=${k}><input type="checkbox" checked=${!caches.includes(k)} onChange=${() => basculer(k)} /><span>${nom}</span>${n != null ? html`<small>${n}</small>` : html`<i class="trait" style=${`background:${coul}`}></i>`}</label>`;
  const outil = (k, i, t) => html`<${Btn} i=${i} k=${panneau === k ? 'on' : ''} aria-expanded=${panneau === k} onClick=${() => T ? ouvrir(k) : annoncer(c.relief ? 'Le relief se prépare, réessaie dans une seconde' : 'Il faut le fichier .map de cette carte pour cet outil')}>${t}<//>`;

  return html`<div class=${`plan ${mode || ''} ${marche ? 'a-pied' : ''}`}><h1 class="cache">Carte</h1>
    <div class="fond" ref=${boite} aria-label="Carte interactive" style=${trois ? 'visibility:hidden' : ''}></div>
    ${trois && A && html`<${Ile} c=${c} relief=${A.relief} depart=${depart} bases=${posees} etiquettes=${etiquettes} choisi=${cleChoisie} trajet=${itin?.trajet || (pts.length > 1 && T ? pts.map(([x, z]) => [x, Math.max(0, T.alt(x, z)) + 2, z]) : null)} curseur=${curseur} marges=${etroit() ? [0, 0, panneau || sel ? innerHeight * .4 : 0] : [panneau ? 296 : 0, sel ? 332 : 0, 0]} calque=${calque} metro=${metro} quadrillage=${!caches.includes('grille')} surClic=${(p, bouton) => (bouton === 2 ? poserRef : bouton ? signalRef : clicRef).current(p.x, p.z)} surPos=${(t, p) => { setPos(t); p && pointer(salon, p.x, p.z); }} surMode=${x => { setMarche(x === 'marche'); if (x !== 'marche') setDepart(null); }} surPanne=${t => { setPanne(true); annoncer(t, 'ko'); }} surPhoto=${b => { if (!c.exemple) garderCarte(cle + ':photo', { date: c.date, image: b }); }} api=${ile} />`}
    ${trois && !A && html`<div class="ile"><div class="demarrage"><b>Lecture du relief…</b></div></div>`}
    <div class="barre-carte"><div class="trouver"><${Chercher} label="Aller à un lieu" placeholder="Aller à un lieu" liste=${cherche} onChoix=${choisir} image=${() => html`<${Icone} n="cible" t="18" />`} /></div>
      ${outil('lieux', 'base', 'Où construire')}${outil('trajet', 'trajet', 'Itinéraire')}<${Btn} i="plus" k=${mode === 'poser' ? 'on' : ''} aria-pressed=${mode === 'poser'} onClick=${() => { setMode(mode === 'poser' ? null : 'poser'); setPts([]); }}>Marqueur<//>${direct && html`<${Btn} i="signal" k=${mode === 'ping' ? 'on' : ''} aria-pressed=${mode === 'ping'} title="Clic molette, ou Alt et clic" onClick=${() => { setMode(mode === 'ping' ? null : 'ping'); setPts([]); }}>Signaler<//>`}
      <${Btn} i="calques" k=${`i ${panneau === 'calques' ? 'on' : ''}`} aria-label="Réglages de la carte" title="Réglages de la carte" aria-expanded=${panneau === 'calques'} onClick=${() => ouvrir('calques')} /></div>
    ${panneau === 'calques' && html`<aside class="volet gauche"><header><div><h2>${c.exemple ? "Île d'exemple" : s?.nom || c.nom}</h2><small>${nb(c.taille)} m${c.exemple ? '' : s?.graine ? `, graine ${s.graine}` : ''}</small></div><button type="button" class="fav" aria-label="Fermer les réglages" onClick=${() => setPanneau(null)}><${Icone} n="croix" /></button></header>
      <div class="actions-fiche"><${Btn} k="s" i="importer" onClick=${changer}>Changer de carte<//><${Btn} k="s" i="regle" onClick=${() => { setPanneau(null); setMode('mesure'); setPts([]); setSel(null); }}>Mesurer<//></div>
      <h3>Mes marqueurs</h3>${mes.length ? html`${voir('moi', 'Afficher', null, mes.length)}<ul class="mes">${mes.map(x => html`<li><button type="button" onClick=${() => choisir('m' + x.id)}><i style=${`background:${TYPES[x.t][2]}`}></i>${x.n || TYPES[x.t][0]}<small>${grille(x.x, x.z, c.taille)}</small></button></li>`)}</ul><${Btn} k="s" i="partager" onClick=${() => copier(`${location.origin}${location.pathname}#/carte?m=${coder(miens.map(({ t, x, z, n, c }) => ({ t, x, z, n, c })))}`, 'Lien copié : envoie-le à ton équipe')}>Partager en copie<//>${direct ? miens.length > 0 && html`<${Btn} k="s" i="escouade" onClick=${async () => { for (const x of miens) await donner(x); setSel(null); annoncer("Tes marqueurs sont chez toute l'escouade"); }}>Tout donner à l'escouade<//>` : html`<${Lien} k="n s" i="escouade" href="#/escouade">Partager en direct<//>`}` : html`<p class="petit doux">Clic droit sur la carte, ou le bouton Marqueur, pour noter ta base, un ennemi ou une cachette.</p>`}
      ${lieux.length > 0 && html`<h3>Mettre en avant</h3><div class="puces">${ACCENTS.map(([k, t]) => html`<button type="button" aria-pressed=${accent === k} onClick=${() => setAccent(k)}>${t}</button>`)}</div>`}
      ${Object.keys(c.zones).length > 0 && html`<h3>Zones</h3><div class="puces">${ZONES.map(([k, t]) => html`<button type="button" aria-pressed=${zone === k} onClick=${() => setZone(k)}>${t}</button>`)}</div>${zone && html`<ul class="legende">${LEGENDE[zone].map(([t, k]) => html`<li><i style=${`background:${k}`}></i>${t}</li>`)}</ul>${zone === 'butin' && html`<p class="petit doux">Le jeu place les monuments et le butin selon ces paliers : plus le chiffre monte, plus la zone est riche et risquée.</p>`}`}`}
      <${Plier} titre="Choisir ce qui s'affiche">${!trois && html`<${Choix} label="Style" v=${style} set=${v => maj(x => { x.carte.style = v; })} options=${[['nuit', 'Relief'], ['jeu', 'Comme en jeu']]} />`}${lieux.length > 0 && Object.entries(FAMILLES).filter(([k]) => compte[k]).map(([k, [nom]]) => voir(k, nom, null, compte[k]))}${Object.entries(TERRAIN).filter(([k]) => k === 'grille' || !trois && c.traces[k]?.length).map(([k, [nom, coul]]) => voir(k, nom, coul))}${c.metro?.voies.length > 0 && html`<label class="case"><input type="checkbox" checked=${metro} onChange=${() => maj(x => { x.carte.metro = !metro; })} /><span>Métro sous l'île</span><small>${c.metro.gares.length} stations</small></label>`}<//>
      ${trois && html`<p class="petit doux">Les arbres sont placés au hasard dans les vraies forêts, et les bâtiments des monuments ne sont pas dans le fichier de carte.</p>`}</aside>`}
    ${panneau === 'lieux' && html`<${PanneauOu} ou=${ou} setOu=${setOu} spots=${spots} choisi=${sel?.type === 'spot' ? sel.i : null} choisir=${choisirSpot} taille=${c.taille} fermer=${fermer} />`}
    ${panneau === 'trajet' && html`<${PanneauTrajet} tr=${tr} setTr=${setTr} itin=${itin} liste=${cherche} taille=${c.taille} suivre=${trois && suivre} suit=${suit} survol=${setCurseur} fermer=${fermer} />`}
    ${l && html`<aside class="volet droite" key=${l.i}><header><div><h2>${l.nom}</h2><small>${grille(l.x, l.z, c.taille)}${l.m?.en && l.m.en !== l.nom ? `, ${l.m.en}` : ''}</small></div><button type="button" class="fav" aria-label="Fermer la fiche" onClick=${() => setSel(null)}><${Icone} n="croix" /></button></header>
      ${pres(l) && html`<p class="rangee petit"><${Icone} n="base" t="18" /><span>À ${nb(pres(l).d)} m de ${pres(l).b.n || 'ta base'}, ${duree(pres(l).d / D.jeu.vitesses[0].ms)} en courant</span></p>`}
      ${l.m ? html`<${ResumeMonument} m=${l.m} /><${Lien} k="p" href=${`#/monuments/${l.slug}`}>Énigme et butin<//>` : html`<p class="doux">Décor naturel, sans butin de monument.</p>`}${actions(l)}</aside>`}
    ${moi && html`<aside class="volet droite" key=${moi.id}><header><div><h2>${moi.n || TYPES[moi.t][0]}</h2><small>Case ${grille(moi.x, moi.z, c.taille)}</small></div><button type="button" class="fav" aria-label="Fermer" onClick=${() => setSel(null)}><${Icone} n="croix" /></button></header>
      <${Champ} label="Nom"><input type="text" maxlength="60" value=${moi.n} placeholder=${TYPES[moi.t][0]} onInput=${x => changerMarqueur(moi.id, { n: x.target.value })} /><//><${Champ} label="Type"><select value=${moi.t} onChange=${x => changerMarqueur(moi.id, { t: x.target.value })}>${Object.entries(TYPES).map(([k, [t]]) => html`<option value=${k} selected=${moi.t === k}>${t}</option>`)}</select><//>
      <${Champ} label="Note"><textarea rows="3" maxlength="400" value=${moi.c} placeholder="Code, heure, contenu…" onInput=${x => changerMarqueur(moi.id, { c: x.target.value })}></textarea><//>
      ${moi.t === 'base' && (e.bases.length > 0 || moi.b) && html`<${PlanPose} o=${moi} plan=${planDe(moi)} alt=${ile.current?.alt || T?.alt} trois=${trois} set=${v => changerMarqueur(moi.id, v)} voir=${() => voirBase(moi.x, moi.z)} />`}
      ${moi.t !== 'base' && pres(moi) && html`<p class="petit doux">À ${nb(pres(moi).d)} m de ${pres(moi).b.n || 'ta base'}</p>`}
      ${moi.equipe ? html`<p class="petit doux">Posé par ${moi.q || 'un coéquipier'}, visible par toute l'escouade.</p>` : direct && html`<${Btn} k="s" i="escouade" onClick=${() => donner(moi)}>Donner à l'escouade<//>`}
      ${actions({ ...moi, nom: moi.n || TYPES[moi.t][0] })}${T && html`<${Vision} T=${T} x=${moi.x} z=${moi.z} vis=${vis} setVis=${setVis} />`}
      <${Btn} k="danger" i="corbeille" onClick=${() => { retirerMarqueur(moi.id); setSel(null); }}>Supprimer<//></aside>`}
    ${sel?.type === 'point' && T && html`<${FichePoint} T=${T} p=${sel} taille=${c.taille} base=${pres(sel)} vis=${vis} setVis=${setVis} actions=${actions(sel, html`<${Btn} k="s" i="plus" onClick=${() => poserMarqueur(sel.x, sel.z)}>Marqueur<//>`)} fermer=${() => setSel(null)} />`}
    ${spot && html`<${FicheSpot} T=${T} o=${spot} rang=${sel.i + 1} taille=${c.taille} vis=${vis} setVis=${setVis} actions=${actions({ ...spot, nom: `Endroit ${sel.i + 1}` }, html`<${Btn} k="p s" i="base" onClick=${() => { poserMarqueur(spot.x, spot.z, 'base'); annoncer('Base ajoutée à tes marqueurs'); }}>Ma base ici<//>`)} fermer=${() => setSel(null)} />`}
    ${mode === 'poser' && html`<div class="bandeau">${aPoser ? `Clique là où tu veux poser « ${aPoser.nom} ».` : 'Clique sur la carte pour poser ton marqueur.'}<${Btn} k="n s" onClick=${() => { setMode(null); setAPoser(null); }}>Annuler<//></div>`}
    ${mode === 'ping' && html`<div class="bandeau">Clique sur l'endroit à montrer à ton escouade.<${Btn} k="n s" onClick=${() => setMode(null)}>Annuler<//></div>`}
    ${ailleurs && !mode && !recus && !perimee && html`<div class="bandeau"><span>Ton escouade est sur ${ailleurs.nom}, tu regardes une autre carte.</span><${Btn} k="p s" onClick=${() => { const { q, cle: _, ...v } = ailleurs; ajouter(v); }}>La rejoindre<//></div>`}
    ${mode === 'mesure' && html`<div class="bandeau mesure">${pts.length < 2 ? 'Clique sur la carte pour tracer ton trajet.' : html`<b class="gros">${nb(dist)}<small>m</small></b><ul>${D.jeu.vitesses.map(v => html`<li key=${v.id}><span>${v.nom}</span><b>${duree(dist / v.ms)}</b></li>`)}</ul>`}<div class="rangee">${pts.length > 0 && html`<${Btn} k="s" onClick=${() => setPts(pts.slice(0, -1))}>Annuler le dernier<//>`}<${Btn} k="n s" onClick=${() => { setMode(null); setPts([]); }}>Terminer<//></div></div>`}
    ${(perimee || plate) && !vuWipe && !mode && !recus && html`<div class="bandeau"><span>${perimee ? "Ce serveur a wipé : cette carte n'est plus la bonne." : 'Cette carte a été gardée avant la 3D. Recharge-la pour voir ton île en relief.'}</span><${Btn} k="p s" onClick=${changer}>${perimee ? 'Charger la nouvelle' : 'Recharger'}<//>${perimee && mes.length > 0 && html`<${Btn} k="s" onClick=${() => { for (const x of mes) retirerMarqueur(x.id); setSel(null); }}>Effacer les marqueurs<//>`}<${Btn} k="n s" onClick=${() => setVuWipe(true)}>Plus tard<//></div>`}
    ${c.exemple && !vuExemple && !mode && !recus && !panneau && !sel && !marche && html`<div class="bandeau"><span>C'est une île d'exemple.</span><${Lien} k="p s" href="#/serveurs">Mettre mon serveur<//><${Btn} k="n s" onClick=${() => { exempleVu = true; setVuExemple(true); }}>Plus tard<//></div>`}
    ${recus && html`<div class="bandeau"><span>${recus.length ? `${recus.length} marqueur${recus.length > 1 ? 's' : ''} partagé${recus.length > 1 ? 's' : ''} par ton équipe` : 'Ce lien ne contient aucun marqueur valable'}</span>${recus.length > 0 && html`<${Btn} k="p s" onClick=${() => finRecus(true)}>Ajouter<//>`}<${Btn} k="n s" onClick=${() => finRecus(false)}>${recus.length ? 'Ignorer' : 'Fermer'}<//></div>`}
    ${!marche && html`<div class="coord">${pos || `${nb(c.taille)} m`}</div>`}
    ${c.relief && !marche && html`<div class="vues"><${Choix} label="Vue" v=${trois ? '3d' : 'plan'} set=${v => { setPanne(false); setDepart(null); vue(v); }} options=${[['plan', 'Plan'], ['3d', '3D']]} /></div>`}
    ${!marche && html`<div class="zoom">${trois && html`<button type="button" aria-label="Marcher ici" title="Marcher ici" onClick=${() => ile.current && marcher(ile.current.cam.x, ile.current.cam.z)}><${Icone} n="marcher" /></button>`}<button type="button" aria-label="Zoomer" onClick=${() => ile.current ? ile.current.zoomer(.62) : m.current.zoomIn()}><${Icone} n="plus" /></button><button type="button" aria-label="Dézoomer" onClick=${() => ile.current ? ile.current.zoomer(1.6) : m.current.zoomOut()}><${Icone} n="moins" /></button><button type="button" aria-label="Voir toute la carte" onClick=${() => ile.current ? ile.current.survoler({ x: 0, z: 0, d: c.taille * .92, inc: .62 }) : m.current.flyToBounds(tout, marge(true))}><${Icone} n="cible" /></button></div>`}
  </div>`;
}

export const ResumeMonument = ({ m }) => html`<ul class="resume">
  ${m.cartes?.length > 0 && html`<li><span>Cartes d'accès</span><div class="rangee">${m.cartes.map(k => html`<${Acces} c=${k} />`)}</div></li>`}
  ${m.fusibles > 0 && html`<li><span>Fusibles</span><b>${m.fusibles}</b></li>`}
  <li><span>Recycleur</span><b>${(m.recycleur ?? 'À vérifier') || 'Non'}</b></li>
  <li><span>Radiation</span><b>${(m.radiation ?? 'À vérifier') || 'Non'}</b></li>
  ${m.metro && html`<li><span>Métro</span><b>Une entrée sur place</b></li>`}
  ${m.reseau && html`<li class="large"><span>Salle du réseau</span><b>${m.reseau}</b></li>`}
  ${m.difficulte && html`<li><span>Difficulté</span><b>${m.difficulte}</b></li>`}
  ${m.butin?.length > 0 && html`<li class="large"><span>Butin</span><div class="rangee">${m.butin.map(b => html`<${Tag}>${b}<//>`)}</div></li>`}</ul>`;
