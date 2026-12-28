// Copie le wiki officiel en JSON (format prévu par le site), 5 pages à la fois. Relancer reprend où ça s'est arrêté.
// node outils/wiki.mjs <dossier>   puis   node outils/import.mjs <dossier>
import { existsSync, mkdirSync, writeFileSync } from 'fs';
import { join } from 'path';

const dossier = process.argv[2], site = 'https://wiki.facepunch.com/rust/';
if (!dossier) throw new Error('Usage : node outils/wiki.mjs <dossier>');
mkdirSync(dossier, { recursive: true });
async function lire(adresse) {
  for (let essai = 1; ; essai++) try {
    const r = await fetch(`${site}${adresse.split('/').map(encodeURIComponent).join('/')}?format=json`, { signal: AbortSignal.timeout(25000) });
    if (r.status === 404) return null;   // le site liste encore quelques pages supprimées
    if (!r.ok) throw new Error(`HTTP ${r.status}`);
    return await r.json();
  } catch (e) { if (essai === 4) throw new Error(`${adresse} : ${e.message}`); await new Promise(f => setTimeout(f, 1500 * essai)); }
}
const fichier = a => join(dossier, a.replaceAll('/', '__') + '.json');
const reste = (await lire('~pagelist')).map(p => p.address).filter(a => a && !existsSync(fichier(a))), rates = [];
console.log(`${reste.length} pages à copier`);
await Promise.all(Array.from({ length: 5 }, async () => { for (let a; (a = reste.pop());) try { const p = await lire(a); if (p) writeFileSync(fichier(a), JSON.stringify(p)); } catch (e) { rates.push(e.message); } }));
if (rates.length) { console.error('Pages manquantes, relance la commande :\n' + rates.join('\n')); process.exit(1); }
console.log('Copie complète');
