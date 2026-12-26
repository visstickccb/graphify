// Fabrique app/data/*.json à partir du wiki officiel, de noms.txt, de jeu.mjs et de fiches.mjs.
// node outils/import.mjs <dossier du wiki>   (dossier rempli par outils/wiki.mjs)
import { readFileSync, readdirSync, writeFileSync } from 'fs';
import { join } from 'path';
import { fileURLToPath } from 'url';
import { LIEUX, prefabs } from './monuments.mjs';
import * as J from './jeu.mjs';
import { CARTES_ACCES, COMMANDES, EVENEMENTS, MONUMENTS, REGLE_ENIGMES } from './fiches.mjs';

const CATEGORIES = { armes: 'Armes', accessoires: "Accessoires d'armes", munitions: 'Munitions', explosifs: 'Explosifs et grenades', outils: 'Outils', vetements: 'Vêtements et armures', composants: 'Composants', ressources: 'Ressources', medical: 'Soins', cartes: "Cartes d'accès et fusibles", plans: 'Plans et établis', pieges: 'Pièges et défenses', construction: 'Construction', meubles: 'Mobilier et stockage', vehicules: 'Véhicules et montures', electricite: 'Électricité', nourriture: 'Nourriture et plantes', loisirs: 'Loisirs et musique', deco: 'Décoration', divers: 'Divers' };
const NUTRITION = { Calories: 'Calories', Hydration: 'Hydratation', 'Instant Health': 'Soin immédiat', 'Healing Over Time': 'Soin progressif', Poison: 'Poison', Radiation: 'Radiation', Bleeding: 'Saignement' };
const EFFETS = { Cooling: 'Rafraîchit', Warming: 'Réchauffe', 'Max Temperature': 'Chaleur supportée', 'Min Temperature': 'Froid supporté', 'Max Health': 'Vie maximale', 'Vision Clarity': 'Vue plus nette', 'Rad. Resistance': 'Résistance aux radiations', 'Crafting Quality': 'Qualité de fabrication', 'Horse Speed': 'Vitesse du cheval', 'Bleed Resistance': 'Résistance au saignement', 'Wood Yield': 'Bois récolté', 'Ore Yield': 'Minerai récolté', 'Scrap Yield': 'Ferraille des barils', 'Harvest Yield': 'Récolte sur les animaux', 'Horse Dung Output': 'Crottin du cheval', Comfort: 'Confort', 'Farming Genetics': 'Croisement des plantes', 'Night Vision': 'Vision de nuit', 'Tea Potency': 'Force des thés', 'Nutrition Boost': 'Valeur nutritive', 'Metabolism Speed': 'Vitesse de digestion' };
const ACCESSOIRES = { Recoil: 'Recul', 'Fire Rate': 'Cadence', 'Aim Cone': 'Dispersion au viseur', 'Hip Aim Cone': 'Dispersion à la hanche', 'Aim Sway': 'Tremblement', Magazine: 'Chargeur', Zoom: 'Grossissement', Damage: 'Dégâts', Velocity: 'Vitesse des balles', 'Durability Loss': 'Usure' };
const GENES = { 'Movement Speed Reduction': ['Ralentit de', x => `${Math.round(x * 100)} %`], 'Prevents Mounting': ['À cheval', () => 'Impossible'], 'Prevents Map': ['Carte', () => 'Bloquée'], 'Blocks Aiming': ['Viser', () => 'Impossible'] };
const PROTECTION = { Projectile: ['balles', 'Balles'], Melee: ['melee', 'Corps à corps'], Bite: ['morsure', 'Morsures'], Radiation: ['radiation', 'Radiation'], Cold: ['froid', 'Froid'], Explosion: ['explosion', 'Explosion'] };
const ZONES = { Head: 'Tête', Chest: 'Torse', Legs: 'Jambes', Hands: 'Mains', Feet: 'Pieds', 'Full Body': 'Corps entier' };
const FOURS = { Furnace: 'Au four', 'Large Furnace': 'Au grand four', 'Electric Furnace': 'Au four électrique', 'Camp Fire': 'Au feu de camp', Barbeque: 'Au barbecue' };
const RECOLTE = { Flesh: 'Sur une carcasse', Ore: 'Sur le minerai', Tree: 'Sur un arbre' };
const ANIMAUX = { Pig: 'Sanglier', Bear: 'Ours', 'Polar Bear': 'Ours polaire', Wolf: 'Loup', Crocodile: 'Crocodile', Panther: 'Panthère', Tiger: 'Tigre', Deer: 'Cerf', Horse: 'Cheval', Shark: 'Requin', Snake: 'Serpent', Chicken: 'Poule', 'Player Corpse': 'Corps de joueur', Scientist: 'Corps de scientifique' };
const ORIGINES = [['Halloween', "Événement d'Halloween"], ['Christmas', 'Événement de Noël'], ['Easter', 'Événement de Pâques'], ['Rust Birthday', 'Anniversaire de Rust']];
// Premier motif qui correspond au nom anglais ; null = source ignorée (test, tutoriel, mission).
const BUTIN = [
  [/tutorial|test|mission|arena|outbreak|stash|logstash|dungeon|present|halloween|christmas/i, null], [/bradley (heavy )?scientist|heavy/i, 'Scientifique lourd'], [/scientist|gunner/i, 'Scientifique'], [/tunnel dweller/i, 'Habitant du métro'], [/lab dweller/i, 'Habitant du laboratoire'], [/bandit guard/i, 'Garde bandit'],
  [/locked crate/i, 'Caisse verrouillée'], [/elite crate/i, 'Caisse élite'], [/helicopter crate/i, "Caisse de l'hélicoptère"], [/bradley crate/i, 'Caisse du Bradley'], [/airdrop/i, 'Largage'], [/medical/i, 'Caisse médicale'], [/brown crate \(food\)|food (box|crate|cache)/i, 'Caisse de nourriture'],
  [/military crate|underwater advanced/i, 'Caisse militaire'], [/brown crate|underwater basic/i, 'Caisse normale'], [/basic crate/i, 'Caisse en bois'], [/tools? crate/i, "Caisse d'outils"], [/ammunition/i, 'Caisse de munitions'], [/vehicle parts/i, 'Caisse de pièces auto'], [/tech parts/i, 'Caisse high-tech'], [/fuel crate/i, 'Caisse de carburant'], [/minecart|mine crate/i, 'Caisse de mine'], [/shore|cannon|jungle/i, 'Caisse de plage ou de jungle'],
  [/oil barrel/i, 'Baril de pétrole'], [/diesel/i, 'Baril de diesel'], [/barrel/i, 'Baril'], [/roadsign/i, 'Panneau routier'], [/trash/i, "Tas d'ordures"], [/tacklebox/i, 'Boîte de pêche'], [/beehive/i, 'Ruche sauvage'],
];

/* --- Lecture d'une page du wiki --- */
const NUL = /^\|[ :|-]+\|$/;
const rangs = corps => (corps || '').split('\n').filter(l => l.startsWith('|') && !NUL.test(l)).map(l => l.replace(/^\||\|$/g, '').split('|').map(c => c.trim()));
function lirePage(fichier) {
  const brut = JSON.parse(readFileSync(fichier)).markup.replace(/\r\n?/g, '\n'), refs = new Map([...brut.matchAll(/^\[(item-[^\]]+)\]: \/rust\/item\/(\S+)$/gm)].map(m => [m[1], m[2]]));
  const texte = brut.replace(/!\[[^\]]*\]\[[^\]]*\] ?/g, '').replace(/^\[[^\]]+\]: .*$/gm, ''), S = {};
  for (const p of texte.split(/\n(?=#+ )/).slice(1)) { const k = p.indexOf('\n'); S[p.slice(0, k < 0 ? undefined : k).replace(/^#+ /, '').trim()] ??= k < 0 ? '' : p.slice(k + 1); }
  const lien = c => refs.get(c.match(/\]\[(item-[^\]]+)\]/)?.[1]), nom = c => c.match(/\[([^\]]*)\]/)?.[1] || c;
  return { en: texte.match(/<name>([^<]*)/)?.[1].trim(), texte, S, lien, nom, table: t => rangs(S[t]).slice(1), valeurs: t => Object.fromEntries(rangs(S[t]).slice(1).map(l => [nom(l[0]), l[1]])) };
}

/* --- Écriture des valeurs en français --- */
const nombre = s => parseFloat(String(s).replace(/[×x%,]/g, ''));
const secondes = s => { let t = 0; for (const [, n, u] of String(s).matchAll(/([\d.]+) ?(sec|min|hour)/g)) t += n * { sec: 1, min: 60, hour: 3600 }[u]; return t; };
const duree = s => s >= 3600 ? `${s / 3600} h` : s >= 60 ? `${Math.floor(s / 60)} min${s % 60 ? ` ${Math.round(s % 60)} s` : ''}` : `${String(s).replace('.', ',')} s`;
const chiffre = s => String(s).replace(/^-/, '−').replace('.', ',').replace(/(\d)%/, '$1 %');
const effet = v => { const [, q, t] = v.match(/^(\S+)(?: over (.+))?$/) || [null, v]; return chiffre(q) + (t ? ` en ${duree(secondes(t))}` : ''); };
const rond = (n, d = 3) => Math.round(n * 10 ** d) / 10 ** d;

function lireObjet(id, f) {
  const p = lirePage(f), v = p.valeurs('Item Data'), o = { en: p.en, pile: nombre(v['Stack Size']) || 1, infos: {} }, I = o.infos;
  const base = p.valeurs('Craft'), tas = t => Object.fromEntries(p.table(t).filter(l => p.lien(l[0]) && /^\d/.test(l[1])).map(l => [p.lien(l[0]), nombre(l[1])]));
  if (base['Workbench Requirement']) o.fab = { e: +(base['Workbench Requirement'].match(/Level (\d)/)?.[1] || 0), t: secondes(p.table('Craft Time by Workbench')[0]?.[1]), n: nombre(base.Yield) || 1, i: tas('Craft') };
  const melange = rangs(p.S.Mixing), k = melange.findIndex(l => l[0] === 'Station');
  if (k > 0) {
    const i = {}, combien = melange.slice(1, k)[0] || [];
    melange[0].forEach((c, n) => { const x = parNom.get(c); if (!x) throw new Error(`${id} : ingrédient « ${c} » inconnu`); i[x] = (i[x] || 0) + (nombre(combien[n]) || 1); });
    const [st, t, n] = melange[k + 1], m = { e: 0, t: secondes(t), n: nombre(n), i, st: p.lien(st) };
    if (o.fab) I['À la table de mélange'] = `${m.n} en ${duree(m.t)}`; else o.fab = m;
  }
  const rec = {};
  for (const [c, q, chance] of rangs((p.S.Recycle || '').split('[Safe Zone Recycler]')[0]).slice(1)) if (p.lien(c)) rec[p.lien(c)] = (rec[p.lien(c)] || 0) + nombre(q) * nombre(chance) / 100;
  const { scrap, ...reste } = rec;   // le wiki donne un recycleur à 60 % ; l'appli stocke la ferraille à 50 % et le reste à 100 %
  if (Object.keys(rec).length) o.rec = { ...(scrap && { scrap: rond(scrap / 1.2) }), i: Object.fromEntries(Object.entries(reste).map(([x, q]) => [x, rond(q / .6)])) };

  const butin = new Map();
  for (const [c, q, chance] of p.table('Loot Sources')) {
    if (/#note/.test(c)) continue;
    const nom = (BUTIN.find(([r]) => r.test(p.nom(c))) || (inconnus.add(p.nom(c)), []))[1], x = nombre(chance);
    const [a, b] = q.split('-').map(Number);
    if (nom && x > 0 && !(butin.get(nom)?.[2] >= x)) butin.set(nom, [nom, b > a ? `${a} à ${b}` : a > 1 ? String(a) : '', rond(x, 1)]);
  }
  const trouve = [...butin.values()].sort((a, b) => b[2] - a[2]).slice(0, 10);
  for (const [c, q] of p.table('Gathered From')) if (ANIMAUX[p.nom(c)]) trouve.push([ANIMAUX[p.nom(c)], q]);
  if (trouve.length) o.trouve = trouve;

  /* Armes à feu et de mêlée */
  const tirs = p.table('Ammo Compatibility').map(l => ({ id: p.lien(l[0]), degats: nombre(l[1]), dps: nombre(l[2]), vitesse: nombre(l[3]), tete: nombre(l[4]) })).filter(t => t.id && !J.EXCLUS.includes(t.id));
  const ref = J.MUNITIONS.map(([x, nom]) => ({ ...tirs.find(t => t.id === x), nom })).find(t => t.id);
  if (ref) {
    const mods = p.table('Compatible Modifications').map(l => p.lien(l[0])).filter(Boolean), [chargeur, recharge] = J.CHARGEURS[id] || [];
    if (id === 'blowpipe') ref.dps = rond(ref.dps * J.FLECHETTE / ref.degats, 1), ref.degats = tirs.find(t => t.id === 'dart.wood').degats = J.FLECHETTE;
    o.arme = { degats: ref.degats, cadence: ref.degats ? Math.round(ref.dps / ref.degats * 60) : undefined, dps: ref.dps || undefined, tete: ref.tete, chargeur, recharge, vitesse: ref.vitesse, modules: mods.length || undefined, munition: ref.nom };
    o.avec = [...tirs.map(t => t.id), ...mods];
    if (o.arme.cadence) I.Cadence = `${o.arme.cadence} coups/min`;
    if (chargeur) I.Chargeur = String(chargeur), I.Rechargement = duree(recharge);
    I['Tir à la tête'] = `×${chiffre(ref.tete)}`;
    for (const t of tirs) if (noms.has(t.id) && t.degats) I[noms.get(t.id).nom] = `${chiffre(t.degats)} dégâts${/shotgun|handmade/.test(t.id) && t.id !== 'ammo.shotgun.slug' ? ' par plomb' : ''}${t.vitesse ? `, ${chiffre(t.vitesse)} m/s` : ''}`;
  }
  const m = p.valeurs('Weapon Stats');
  if (+m['Damage Total']) {
    o.arme = { degats: nombre(m['Damage Total']), rythme: nombre(m['Attack Rate']), allonge: nombre(m['Range Max']), tete: nombre(m['Headshot Multiplier']) };
    Object.assign(I, { Dégâts: chiffre(o.arme.degats), 'Coups par seconde': chiffre(o.arme.rythme), Allonge: `${chiffre(o.arme.allonge)} m` });
  }
  for (const [c, d] of p.table('Gather Rates')) if (RECOLTE[c]) I[RECOLTE[c]] = `${chiffre(d)} par coup`;

  /* Tenues */
  const prot = p.valeurs('Protection'), zones = [...new Set(p.table('Clothing Slots').map(l => ZONES[l[0]]).filter(Boolean))].join(', ');
  if (Object.keys(prot).length) { o.armure = { zones }; for (const [c, [cle, nom]] of Object.entries(PROTECTION)) if (prot[c]) { o.armure[cle] = nombre(prot[c]); I[nom] = chiffre(prot[c]); } }
  if (zones) I['Se porte sur'] = zones;
  for (const [c, x] of Object.entries(p.valeurs('Debuffs'))) if (GENES[c]) { I[GENES[c][0]] = GENES[c][1](+x); if (c === 'Movement Speed Reduction' && o.armure) o.armure.ralentit = x * 100; }

  /* Nourriture, effets, accessoires, cuisson */
  for (const [c, x] of Object.entries(p.valeurs('Nutrition'))) if (NUTRITION[c]) I[NUTRITION[c]] = effet(x);
  for (const [c, x, t] of p.table('Buffs')) if (EFFETS[c]) I[EFFETS[c]] = `${/^\+1$/.test(x) ? 'Oui' : chiffre(x)}, pendant ${duree(secondes(t))}`;
  for (const [c, x] of Object.entries(p.valeurs('Modifier Stats'))) if (ACCESSOIRES[c]) I[ACCESSOIRES[c]] = chiffre(x);
  for (const t of ['Cooking', 'Smelting']) for (const [c, , x] of p.table(t)) if (FOURS[p.nom(c)]) I[FOURS[p.nom(c)]] = duree(+x);

  /* Électricité. Boutons et plaques émettent un signal : ce ne sont pas des sources. */
  const e = p.valeurs('Power Profile'), rw = c => nombre(e[c]) || undefined;
  if (rw('Power Capacity')) o.elec = { capacite: rw('Power Capacity'), debit: rw('Power Production') };
  else if (rw('Power Consumption')) o.elec = { consomme: rw('Power Consumption') };
  else if (rw('Power Production') >= 20) o.elec = { produit: rw('Power Production'), note: { 'electric.solarpanel.large': 'selon le soleil', 'generator.wind.scrap': 'selon le vent et la hauteur', 'electric.fuelgenerator.small': 'avec du carburant' }[id] };

  const recherche = p.S.Research?.match(/Research Table\][^|]*\| (\d+)/)?.[1];
  if (/known by default/.test(p.texte)) I['Connu dès le départ'] = 'Oui'; else if (recherche) I.Recherche = `${J.RECHERCHE[recherche]} ferraille`;
  if (secondes(v['Despawn Time'])) I['Reste au sol'] = duree(secondes(v['Despawn Time']));
  const saison = p.texte.match(/Seasonal item \(available during ([^)]*)/)?.[1];
  o.note = saison ? ORIGINES.find(([x]) => saison.includes(x))?.[1] : /Requires DLC/.test(p.texte) ? "Contenu d'un pack payant" : /in-game item store|Workshop skin/.test(p.texte) ? 'Vendu dans la boutique du jeu' : /Steam Community Market/.test(p.texte) ? 'Vendu sur le marché Steam' : undefined;
  o.page = `https://wiki.facepunch.com/rust/item/${id}`;
  return o;
}

/* --- Assemblage --- */
const dossier = process.argv[2];
if (!dossier) { console.error('Usage : node outils/import.mjs <dossier du wiki>'); process.exit(1); }
const inconnus = new Set(), noms = new Map(), ordre = [];
{ let cat, defaut;
  for (const l of readFileSync(new URL('noms.txt', import.meta.url), 'utf8').split('\n')) {
    if (!l.trim() || l[0] === '#') continue;
    const s = l.match(/^\[([a-z]+)\] ?(.*)/);
    if (s) { [, cat, defaut] = s; if (!CATEGORIES[cat]) throw new Error(`Catégorie inconnue : ${cat}`); continue; }
    const [id, nom, desc, alias] = l.split('|');
    if (noms.has(id)) throw new Error(`Objet en double : ${id}`);
    noms.set(id, { nom, desc: desc || defaut || undefined, alias: alias || undefined, cat }); ordre.push(id);
  } }
const surLeWiki = new Map(readdirSync(dossier).filter(f => /^item__.+\.json$/.test(f)).map(f => [f.slice(6, -5), join(dossier, f)]));
for (const id of surLeWiki.keys()) if (!noms.has(id) && !J.EXCLUS.includes(id)) console.warn(`À nommer dans noms.txt : ${id}`);

// Les recettes de mélange citent les ingrédients par leur nom anglais.
const parNom = new Map([...surLeWiki].filter(([id]) => noms.has(id)).reverse().map(([id, f]) => [lirePage(f).en, id]));
const objets = new Map();
for (const id of ordre) {
  const n = noms.get(id), plus = J.AJOUTS[id] || {}, lu = surLeWiki.has(id) ? lireObjet(id, surLeWiki.get(id)) : null;
  if (!lu && !plus.en && !J.RECETTES[id]) throw new Error(`${id} : ni sur le wiki, ni dans jeu.mjs`);
  const o = { id, ...n, en: n.nom, pile: 1, ...lu, ...plus, infos: { ...lu?.infos, ...plus.infos }, neuf: lu ? undefined : true };
  if (J.RECETTES[id]) o.fab ??= J.RECETTES[id];
  if (plus.arme?.cadence) Object.assign(o.infos, { Cadence: `${plus.arme.cadence} coups/min`, Chargeur: String(plus.arme.chargeur), Rechargement: duree(plus.arme.recharge) });
  if (plus.elec) o.infos[plus.elec.produit ? 'Production' : 'Consommation'] = `${plus.elec.produit || plus.elec.consomme} rW`;
  else if (o.elec) Object.assign(o.infos, o.elec.capacite ? { Réserve: `${o.elec.capacite.toLocaleString('fr-FR')} rW-minutes`, 'Sortie maximale': `${o.elec.debit} rW` } : o.elec.produit ? { Production: `${o.elec.produit} rW au mieux` } : { Consommation: `${o.elec.consomme} rW` });
  if (J.TROUVE[id]) o.trouve = J.TROUVE[id];
  if (J.ALERTES[id]) o.alerte = J.ALERTES[id];
  J.CORRECTIONS[id]?.(o);
  if (!o.fab && o.infos.Recherche) delete o.infos.Recherche;
  for (const k of Object.keys(o.infos)) if (o.infos[k] == null) delete o.infos[k];
  objets.set(id, o);
}
if (inconnus.size) console.warn('Sources de butin à traduire :', [...inconnus].join(', '));
// Tout ce qui est cité doit exister.
for (const o of objets.values()) {
  for (const i of [...Object.keys(o.fab?.i || {}), ...Object.keys(o.rec?.i || {}), ...(o.fab?.st ? [o.fab.st] : [])]) if (!objets.has(i)) throw new Error(`${o.id} cite « ${i} », qui n'existe pas`);
  if (o.avec) o.avec = o.avec.filter(i => objets.has(i));
}

const MAT = { paille: 'en paille', bois: 'en bois', pierre: 'en pierre', metal: 'en métal', blinde: 'blindé' }, structures = [];
for (const [fam, liste, prefixe, bloc, nom] of J.RAID) for (const [cle, [pv, ...coups]] of Object.entries(liste)) {
  if (!prefixe && !objets.has(cle)) throw new Error(`Structure inconnue : ${cle}`);
  const d = Object.fromEntries(J.EXPLOSIFS.map(([ex], i) => [ex, coups[i]]).filter(([, n]) => n).map(([ex, n]) => [ex, (prefixe && J.DEGATS[cle]?.[ex]) || pv / n]));
  structures.push(prefixe ? { id: `${prefixe}.${cle}`, nom: `${nom} ${MAT[cle]}`, fam, pv, d, mat: cle, bloc } : { id: `objet.${cle}`, nom: objets.get(cle).nom, fam, pv, d, objet: cle });
  if (!prefixe) objets.get(cle).infos = { 'Points de vie': pv.toLocaleString('fr-FR'), ...objets.get(cle).infos };
}
for (const id of [...J.ENTRETENUS, ...J.FIXES]) if (!objets.get(id)?.fab) throw new Error(`Entretien : ${id} n'a pas de recette`);
for (const id of Object.keys(LIEUX)) if (!MONUMENTS[id]) throw new Error(`Monument sans fiche : ${id}`);

const app = fileURLToPath(new URL('../app/', import.meta.url)), ICONE = readFileSync(join(app, 'icones.js'), 'utf8');
for (const e of EVENEMENTS) if (!new RegExp(`\\b${e.ic}:`).test(ICONE)) throw new Error(`Icône inconnue : ${e.ic}`);

// Images du CDN officiel : on note celles qui n'existent pas, pour afficher une icône à la place.
const file = [...objets.keys()]; let sansImage = 0;
await Promise.all(Array.from({ length: 24 }, async () => { for (let id; (id = file.pop());) { const r = await fetch(`https://files.facepunch.com/rust/item/${id}_64.png`, { method: 'HEAD' }).catch(() => null); if (r?.status === 404) { objets.get(id).img = 0; sansImage++; } } }));

const ecrire = (f, d) => writeFileSync(join(app, 'data', `${f}.json`), JSON.stringify(d));
ecrire('objets', { categories: CATEGORIES, objets: [...objets.values()] });
ecrire('raid', { explosifs: J.EXPLOSIFS.map(([id, court]) => ({ id, court, nom: objets.get(id).nom })), structures });
ecrire('monuments', { monuments: Object.entries(LIEUX).map(([id, [, famille, nom, en, ic]]) => ({ id, nom, en, famille, ic, ...MONUMENTS[id] })), prefabs });
ecrire('evenements', { evenements: EVENEMENTS });
ecrire('commandes', { commandes: COMMANDES.map(([g, c, t, b]) => ({ c, t, g, b })) });
ecrire('sources', { sources: J.SOURCES, manques: J.MANQUES, version: J.VERSION });
ecrire('jeu', {
  vitesses: J.VITESSES, recycleurs: J.RECYCLEURS, filons: J.FILONS, nuit: J.NUIT, resetEnigme: 1800, regleEnigmes: REGLE_ENIGMES, cartesAcces: CARTES_ACCES, entretenus: J.ENTRETENUS, entretienFixe: Object.fromEntries(J.FIXES.map(i => [i, .2])),
  materiaux: J.MATERIAUX.map(([id, nom, h]) => ({ id, nom, decay: h * 3600 })), blocs: J.BLOCS.map(([id, nom, cout, forme]) => ({ id, nom, forme, cout: Object.fromEntries(J.MATERIAUX.map(([m, , , res], i) => [m, { [res]: cout[i] }])) })),
});
console.log(`${objets.size} objets (${sansImage} sans image), ${structures.length} structures, ${Object.keys(LIEUX).length} monuments, ${EVENEMENTS.length} événements, ${COMMANDES.length} commandes`);
