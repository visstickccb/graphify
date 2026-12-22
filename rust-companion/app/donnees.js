// Charge les données de jeu et fournit la recherche. Aucune valeur de jeu n'est écrite dans le code des pages.
export const D = { objets: new Map(), sources: {}, structures: [], explosifs: [], monuments: new Map(), builds: [], evenements: [], commandes: [], electricite: [], armes: [], armures: [], index: [] };

const lire = async f => { const r = await fetch(new URL(`./data/${f}.json`, import.meta.url)); if (!r.ok) throw new Error(`Données « ${f} » introuvables`); return r.json(); };
export const nomObjet = id => D.objets.get(id)?.nom || id;

const norme = s => s.normalize('NFD').replace(/[\u0300-\u036f]/g, '').toLowerCase().replace(/[^a-z0-9]+/g, ' ').trim();
export function chercher(q, liste) {
  const mots = norme(q).split(' ');
  return liste.map(o => {
    const t = o.cle ??= norme([o.nom, o.sous, o.alias, o.id].filter(Boolean).join(' ')), n = o.cleNom ??= norme(o.nom);
    let s = 0;
    for (const m of mots) { const k = t.indexOf(m); if (k < 0) return null; s += n.startsWith(m) ? 0 : (' ' + n).includes(' ' + m) ? 1 : (' ' + t).includes(' ' + m) ? 2 : 4; }
    return { o, s: s + n.length / 1000 };
  }).filter(Boolean).sort((a, b) => a.s - b.s).map(x => x.o);
}

export async function charger(outils) {
  const [o, r, m, b, e, c, s, j] = await Promise.all(['objets', 'raid', 'monuments', 'builds', 'evenements', 'commandes', 'sources', 'jeu'].map(lire));
  for (const x of o.objets) D.objets.set(x.id, x);
  Object.assign(D, { structures: r.structures, explosifs: r.explosifs, builds: b.builds, evenements: e.evenements, commandes: c.commandes, sources: s.sources, manques: s.manques, version: s.version, jeu: j });
  for (const x of m.monuments) D.monuments.set(x.id, x);
  D.prefabs = m.prefabs;
  for (const [cle, champ] of [['electricite', 'elec'], ['armes', 'arme'], ['armures', 'armure']]) D[cle] = o.objets.filter(x => x[champ]).map(x => ({ id: x.id, ...x[champ] }));
  D.categories = o.categories;
  // Ce qu'on ramasse plus souvent qu'on ne le fabrique : une recette détaillée s'arrête là.
  D.matieres = new Set(['lowgradefuel', 'scrap', 'cloth', 'leather', 'charcoal', ...o.objets.filter(x => x.cat === 'composants').map(x => x.id)]);
  D.listeObjets = o.objets.map(x => ({ id: x.id, nom: x.nom, sous: x.en !== x.nom ? x.en : '', alias: x.alias }));
  D.fabricables = D.listeObjets.filter(x => D.objets.get(x.id).fab);
  D.recyclables = D.listeObjets.filter(x => { const y = D.objets.get(x.id); return y.rec; });
  D.index = [
    ...outils.map(x => ({ type: 'Page', id: x.id, nom: x.nom, alias: x.alias, lien: `#/${x.id}`, ic: x.ic })),
    ...m.monuments.map(x => ({ type: 'Monument', id: x.id, nom: x.nom, alias: x.en, lien: `#/monuments/${x.id}`, ic: 'monuments' })),
    ...b.builds.map(x => ({ type: 'Base', id: x.id, nom: x.nom, alias: x.tags.join(' '), lien: `#/builds/${x.id}`, ic: 'builds' })),
    ...D.listeObjets.map(x => ({ ...x, type: 'Objet', lien: `#/wiki/${x.id}`, objet: true })),
    ...e.evenements.map(x => ({ type: 'Événement', id: x.id, nom: x.nom, alias: x.en, lien: '#/evenements', ic: 'evenements' })),
  ];
}
