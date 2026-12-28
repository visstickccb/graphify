// Raid simulé : vrais points de vie, vrais dégâts, chemin recalculé après chaque pièce tombée. Pur calcul, testé dans tests/construire.mjs.
// shortcut: les dégâts de zone sur les pièces voisines ne sont pas comptés, faute de valeurs fiables ; le coût réel peut donc être plus bas.
import { melange } from './calculs.js';
import { chemin, OBJET } from './plan.js';
import { lisible, tenues } from './construire.js';

const ORDRE = ['explosive.timed', 'explosive.satchel', 'ammo.rocket.basic', 'ammo.rocket.hv', 'grenade.beancan', 'ammo.rocket.fire', 'ammo.rifle.explosive'];
// Ce qu'on casse vraiment quand on vise cette pièce.
export const resistance = (p, structures) => structures.find(s => p.mat ? s.id === `${['sol', 'fondation', 'trappe'].includes(p.t) ? 'sol' : p.t === 'fenetre' ? 'fenetre' : 'mur'}.${p.mat}` : s.objet === OBJET[p.t]);

export function creerAssaut(plan, { structures, soufre }) {
  const S = plan.p.map(p => resistance(p, structures)), pv = S.map(s => s?.pv ?? 0), tombees = new Set(), depense = {};
  // Le plan qui reste, et le numéro d'origine de chaque pièce.
  const reste = () => { const n = plan.p.map((_, i) => i).filter(i => !tombees.has(i)); return { n, b: { ...plan, p: n.map(i => plan.p[i]) } }; };
  return {
    pv, tombees, depense, S,
    soufre: () => Object.entries(depense).reduce((t, [x, n]) => t + n * soufre[x], 0),
    // Un coup sur la pièce i. Rend null si l'explosif ne lui fait rien, sinon { reste: part de vie, tombe: [pièces qui disparaissent] }.
    tirer(i, x) {
      const d = S[i]?.d[x]; if (!(d > 0) || tombees.has(i)) return null;
      depense[x] = (depense[x] || 0) + 1; pv[i] = Math.max(0, pv[i] - d);
      if (pv[i] > 1e-6) return { reste: pv[i] / S[i].pv, tombe: [] };
      tombees.add(i);
      const { n, b } = reste(), oui = tenues(b), tombe = [i, ...n.filter((_, k) => !oui.has(k))];
      tombe.forEach(k => tombees.add(k));
      return { reste: 0, tombe };
    },
    // La suite la moins chère : { pas, coups: [{ i, x }], cout } ; null s'il n'y a plus de chemin. portes = ne casser que des portes.
    suite(permis, portes = false) {
      const { n, b } = reste(), memo = new Map();
      const prix = (p, id) => { const k = `${id}/${p ? pv[n[p.i]] : ''}`; if (!memo.has(k)) memo.set(k, melangeDe(n[p.i], permis)); return memo.get(k)?.cout ?? Infinity; };
      const c = chemin(lisible(b), (id, p) => portes && p.mat ? Infinity : prix(p, id));
      if (!c || !Number.isFinite(c.cout)) return null;
      return { cout: c.cout, pas: c.pas.map(x => ({ ...x, i: x.p ? n[x.p.i] : null })), tc: n[c.tc.i], coups: c.pas.filter(x => x.p).flatMap(x => { const i = n[x.p.i], m = melangeDe(i, permis).unites; return ORDRE.flatMap(e => Array(m[e] || 0).fill({ i, x: e })); }) };
    },
  };
  function melangeDe(i, permis) { return S[i] && melange({ ...S[i], pv: pv[i] }, permis, x => soufre[x]); }
}
