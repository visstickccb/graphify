// Valeurs que le wiki officiel ne publie pas, ou qui ont changé depuis sa dernière mise à jour.
// À relire à chaque grosse mise à jour du jeu, puis : node outils/import.mjs <dossier du wiki>
export const VERSION = { date: '2026-12-17', patch: 'Roam Alone' };   // dernière mise à jour du jeu prise en compte
export const WIKI = '2026-02-20';                                     // date des fiches d'objets du wiki officiel

/* --- Raid ---------------------------------------------------------------- */
export const EXPLOSIFS = [['explosive.timed', 'C4'], ['ammo.rocket.basic', 'roquettes'], ['ammo.rocket.hv', 'roquettes HV'], ['explosive.satchel', 'sacs explosifs'], ['ammo.rifle.explosive', 'balles explosives'], ['grenade.beancan', 'grenades'], ['ammo.rocket.fire', 'roquettes incendiaires']];
// Points de vie, puis nombre de coups côté dur, dans l'ordre d'EXPLOSIFS. 0 = aucune source fiable.
const PV = {
  paille: [10, 1, 1, 1, 1, 1, 1, 1],
  bois: [250, 1, 2, 9, 3, 49, 0, 1],
  pierre: [500, 2, 4, 32, 10, 185, 46, 0],
  metal: [1000, 4, 8, 67, 23, 400, 112, 0],
  blinde: [2000, 8, 15, 134, 46, 799, 223, 0],
};
const PORTE_BOIS = [200, 1, 1, 4, 2, 19, 6, 1], PORTE_TOLE = [250, 1, 2, 11, 4, 63, 18, 0], PORTE_BLINDEE = [1000, 3, 5, 42, 15, 250, 69, 0];
export const RAID = [
  ['Portes', { 'door.hinged.wood': PORTE_BOIS, 'door.double.hinged.wood': PORTE_BOIS, 'door.hinged.metal': PORTE_TOLE, 'door.double.hinged.metal': PORTE_TOLE, 'wall.frame.garagedoor': [600, 2, 3, 25, 9, 150, 42, 0], 'door.hinged.toptier': PORTE_BLINDEE, 'door.double.hinged.toptier': PORTE_BLINDEE, 'floor.ladder.hatch': PORTE_TOLE, 'floor.triangle.ladder.hatch': PORTE_TOLE, 'floor.ladder.hatch.toptier': [1000, 3, 5, 0, 15, 250, 0, 0], 'floor.triangle.ladder.hatch.toptier': [1000, 3, 5, 0, 15, 250, 0, 0] }],
  ['Murs', PV, 'mur', 'wall', 'Mur'],
  ['Sols', PV, 'sol', 'floor', 'Sol ou toit'],
  ['Fenêtres', PV, 'fenetre', 'wall.window', 'Mur à fenêtre'],
  ['Fenêtres', { 'wall.window.bars.metal': [500, 2, 4, 0, 12, 200, 56, 0], 'wall.window.glass.reinforced': [350, 2, 3, 0, 0, 140, 0, 0], 'wall.window.bars.toptier': [500, 2, 4, 0, 12, 0, 0, 0], 'wall.frame.shopfront.metal': [750, 3, 6, 0, 18, 300, 84, 0] }],
  ['Extérieur', { 'wall.external.high': [500, 2, 3, 18, 6, 98, 26, 1], 'gates.external.high.wood': [500, 2, 3, 18, 6, 98, 26, 1], 'wall.external.high.stone': [500, 2, 4, 0, 10, 185, 46, 0], 'gates.external.high.stone': [500, 2, 4, 0, 10, 185, 46, 0] }],
  ['Autres', { 'cupboard.tool': [100, 1, 1, 2, 1, 10, 0, 0] }],
];
// Dégâts par coup confirmés par plusieurs sources. Sans eux on prend points de vie / nombre de coups, qui ne sous-estime jamais.
const MURS = { 'explosive.timed': 275, 'ammo.rocket.basic': 137.575 };
export const DEGATS = { pierre: MURS, metal: { ...MURS, 'ammo.rifle.explosive': 2.5 }, blinde: MURS };

/* --- Construction et entretien -------------------------------------------- */
export const MATERIAUX = [['paille', 'Paille', 1, 'wood'], ['bois', 'Bois', 3, 'wood'], ['pierre', 'Pierre', 5, 'stones'], ['metal', 'Métal', 8, 'metal.fragments'], ['blinde', 'Blindé', 12, 'metal.refined']];   // heures de decay (wiki officiel)
const PLEIN = [50, 200, 300, 200, 25], OUVERT = [35, 140, 210, 140, 18], DEMI = [25, 100, 150, 100, 13], QUART = [13, 50, 75, 50, 7];
export const BLOCS = [
  ['foundation', 'Fondation', PLEIN, 'M4 12h24v12H4z'], ['foundation.triangle', 'Fondation triangle', DEMI, 'M16 5 28 26H4z'], ['foundation.steps', 'Marches', DEMI, 'M4 26v-5h8v-5h8v-5h8v15z'],
  ['wall', 'Mur', PLEIN, 'M5 4h22v24H5z'], ['wall.doorway', 'Encadrement de porte', OUVERT, 'M5 4h22v24h-7V13h-8v15H5z'], ['wall.window', 'Mur à fenêtre', OUVERT, 'M5 4h22v24H5zM11 11v9h10v-9z'], ['wall.frame', 'Cadre de mur', DEMI, 'M5 4h22v24h-3V7H8v21H5z'],
  ['wall.half', 'Demi-mur', PLEIN, 'M5 15h22v13H5z'], ['wall.low', 'Muret', DEMI, 'M5 20h22v8H5z'],
  ['floor', 'Sol', DEMI, 'M4 13h24v6H4z'], ['floor.triangle', 'Sol triangle', QUART, 'M16 8 26 25H6z'], ['floor.frame', 'Cadre de sol', DEMI, 'M4 4h24v24H4zM9 9v14h14V9z'], ['floor.triangle.frame', 'Cadre de sol triangle', QUART, 'M16 4 29 27H3zM16 12 9 23h14z'],
  ['roof', 'Toit', DEMI, 'M3 25 16 7l13 18z'], ['roof.triangle', 'Toit triangle', DEMI, 'M7 26 16 6l9 20z'], ['block.stair.ushape', 'Escalier en U', PLEIN, 'M5 28V20h6v-6h6V8h10v20z'],
];
// Portes et pièces de fenêtre comptent dans l'entretien, les meubles non (wiki officiel).
export const ENTRETENUS = ['door.hinged.wood', 'door.double.hinged.wood', 'door.hinged.metal', 'door.double.hinged.metal', 'wall.frame.garagedoor', 'door.hinged.toptier', 'door.double.hinged.toptier', 'floor.ladder.hatch', 'floor.triangle.ladder.hatch', 'wall.window.bars.wood', 'wall.window.bars.metal', 'wall.window.glass.reinforced', 'wall.window.bars.toptier', 'shutter.metal.embrasure.a', 'shutter.metal.embrasure.b', 'wall.frame.shopfront', 'wall.frame.shopfront.metal', 'floor.grill', 'floor.triangle.grill', 'wall.external.high', 'gates.external.high.wood', 'wall.external.high.stone', 'gates.external.high.stone'];
export const FIXES = ['wall.external.high', 'gates.external.high.wood', 'wall.external.high.stone', 'gates.external.high.stone'];   // 20 % par jour quelle que soit la base

/* --- Recyclage, récolte, temps --------------------------------------------- */
export const RECYCLEURS = [
  { id: 'jaune', nom: 'Recycleur jaune', ou: 'Zones sûres', taux: .4, t: 8, coul: '#e0b53c' }, { id: 'vert', nom: 'Recycleur vert', ou: 'Autres monuments', taux: .5, t: 5, coul: '#69c271' },
  { id: 'vert+', nom: 'Vert, réseau allumé', ou: 'Dès 4 gros fusibles à la Centrale', taux: .6, t: 5, coul: '#b9f34a' }, { id: 'rouge', nom: 'Recycleur rouge', ou: 'À la Centrale, avec 18 gros fusibles', taux: .75, coul: '#f0684f' }];   // vert : 4,5 s à pleine puissance ; durée du rouge non publiée
export const FILONS = [
  { nom: 'Rocher de pierre', brut: { stones: 1000 }, donne: {} }, { nom: 'Rocher de métal', brut: { 'metal.ore': 600, 'hq.metal.ore': 2 }, donne: {} },
  { nom: 'Rocher de soufre', brut: { 'sulfur.ore': 300 }, donne: { sulfur: 300 } }, { nom: 'Rocher de métal haute qualité', brut: { 'metal.ore': 400, 'hq.metal.ore': 20 }, donne: {} }];
export const VITESSES = [{ id: 'course', nom: 'En courant', ms: 5.5 }, { id: 'marche', nom: 'En marchant', ms: 2.8 }, { id: 'cheval', nom: 'Au galop, cheval lent', ms: 12.6 }, { id: 'mini', nom: 'En minicoptère', ms: 25 }];
export const NUIT = 600;

/* --- Armes ------------------------------------------------------------------ */
// [chargeur, rechargement en secondes] : absents du wiki officiel.
export const CHARGEURS = { 'rifle.ak': [30, 4.4], 'rifle.lr300': [30, 4], 'rifle.semiauto': [16, 4.4], 'lmg.m249': [100, 7.5], 'rifle.bolt': [4, 5], 'rifle.l96': [5, 3], 'rifle.m39': [20, 3.25], 'rifle.sks': [15, 4.4], hmlmg: [60, 6.5], 'pistol.python': [6, 3.75], 'pistol.m92': [15, 2.39], 'pistol.semiauto': [10, 2.9], 'pistol.revolver': [8, 3.4], 'pistol.nailgun': [16, 3.1], 'pistol.eoka': [1, 2], 'smg.thompson': [20, 4], 'smg.mp5': [30, 4], 'smg.2': [30, 4], t1_smg: [18, 4], 'shotgun.pump': [8, 4.01], 'shotgun.spas12': [6, 3.1], 'shotgun.m4': [6, 3.1], 'shotgun.double': [2, 5.5], 'shotgun.waterpipe': [1, 4.5], minigun: [300, 3.5] };
// Munition de référence pour comparer. Fusils de chasse : la balle, car le wiki donne les chevrotines par plomb.
export const MUNITIONS = [['ammo.rifle', '5,56'], ['ammo.pistol', '9 mm'], ['ammo.shotgun.slug', 'Balle de calibre 12'], ['arrow.wooden', 'Flèche en bois'], ['ammo.nailgun.nails', 'Clous'], ['dart.wood', 'Fléchette en bois'], ['speargun.spear', 'Harpon'], ['ammo.grenadelauncher.he', '40 mm'], ['ammo.rocket.basic', 'Roquette'], ['ammo.rocket.seeker', 'Missile']];

/* --- Recettes et fiches absentes du wiki -------------------------------------- */
// e = établi, t = secondes, n = quantité produite, i = ingrédients. t absent = aucune source.
const r = (e, t, n, i) => ({ e, t, n, i });
export const RECETTES = {
  'ammo.rocket.basic': r(3, 10, 1, { explosives: 10, gunpowder: 150, metalpipe: 2 }), 'ammo.rocket.hv': r(2, 10, 1, { gunpowder: 100, metalpipe: 1 }), 'ammo.rocket.fire': r(2, 10, 1, { gunpowder: 150, metalpipe: 2, lowgradefuel: 75 }),
  'ammo.rocket.sam': r(2, undefined, 6, { gunpowder: 30, metalpipe: 1 }), 'submarine.torpedo.straight': r(2, undefined, 5, { gunpowder: 30, metalpipe: 1 }), 'ammo.rocket.seeker': r(2, undefined, 2, { gunpowder: 100, metalpipe: 2, techparts: 1 }), 'ammo.mortar.basic': r(2, undefined, 2, { gunpowder: 300, metalpipe: 1 }),
  'mortar.deployable': r(2, undefined, 1, { 'metal.refined': 15, metalpipe: 1 }), 'generator.water': r(1, undefined, 1, { wood: 500, gears: 2, sheetmetal: 1 }), 'generator.biofuel': r(1, undefined, 1, { 'metal.fragments': 250, wood: 150 }),
};
// Changements postérieurs aux fiches du wiki : notes officielles, chiffres lus dans les fichiers du jeu par rustly.com et vérifiés sur rusthelp.com.
const prix = i => o => { for (const [k, n] of Object.entries(i)) { o.fab.i[k] = n; if (o.rec?.i[k]) o.rec.i[k] = n; } };
const protege = v => o => { for (const [cle, nom, x] of v) { o.armure[cle] = x; o.infos[nom] = `${x} %`; } };
const effet = (nom, texte) => o => { o.infos[nom] = texte; };
const pile = n => o => { o.pile = n; };
const sans = (f, i) => o => { delete o.fab.i[f]; delete o.rec.i[f]; prix(i)(o); };
export const CORRECTIONS = {
  // août 2026
  autoturret: prix({ 'metal.refined': 25 }), blowpipe: prix({ cloth: 10 }), 'clatter.helmet': prix({ 'metal.fragments': 20 }), 'hat.wolf': o => { o.fab.e = 1; },
  'bucket.helmet': o => { prix({ 'metal.fragments': 20 })(o); protege([['balles', 'Balles', 25], ['morsure', 'Morsures', 13]])(o); },
  'jacket.snow': protege([['morsure', 'Morsures', 80], ['froid', 'Froid', 120]]), 'shirt.collared': protege([['balles', 'Balles', 17], ['radiation', 'Radiation', 6]]),
  // septembre 2026
  'pistol.semiauto': prix({ 'metal.refined': 6 }), hmlmg: prix({ 'metal.refined': 30 }), 'heavy.plate.helmet': prix({ 'metal.refined': 8, sheetmetal: 2 }), hazmatsuit: prix({ 'metal.refined': 7, tarp: 4 }),
  'grenade.beancan': pile(4), 'grenade.f1': pile(3), 'grenade.bee': pile(3), 'grenade.flashbang': pile(3), 'grenade.molotov': pile(3),
  'pie.chicken': effet('Croisement des plantes', '+52 %, pendant 10 min'), 'pie.hunters': effet('Résistance au saignement', '+90 %, pendant 30 min'),
  // novembre 2026 : les établis coûtent de la ferraille et plus de fragments, les thés donnent moins
  workbench1: prix({ scrap: 50 }), workbench2: sans('basicblueprintfragment', { 'metal.refined': 25, scrap: 500 }), workbench3: sans('advancedblueprintfragment', { scrap: 1250 }),
  'oretea.advanced': effet('Minerai récolté', '+30 %, pendant 30 min'), 'oretea.pure': effet('Minerai récolté', '+40 %, pendant 30 min'), 'woodtea.pure': effet('Bois récolté', '+150 %, pendant 30 min'),
  'scraptea.advanced': effet('Ferraille des barils', '+200 %, pendant 45 min'), 'scraptea.pure': effet('Ferraille des barils', '+300 %, pendant 1 h'),
  'maxhealthtea.advanced': effet('Vie maximale', '+10 %, pendant 20 min'), 'maxhealthtea.pure': effet('Vie maximale', '+15 %, pendant 20 min'),
  'radiationresisttea.pure': effet('Résistance aux radiations', '+35 %, pendant 30 min'), advanceharvestingtea: effet('Récolte sur les animaux', '+45 %, pendant 20 min'),
  'pie.crocodile': o => { delete o.infos['Vue plus nette']; o.infos.Effet = 'Éloigne les animaux'; }, 'boat.planner': o => { delete o.infos.Recherche; },
};
export const RECHERCHE = { 15: 20, 30: 40, 60: 100, 120: 300 };   // prix à la table de recherche : wiki de février → depuis novembre 2026
export const FLECHETTE = 50;   // dégâts de la fléchette en bois depuis août 2026 (40 avant)
const alerte = (t, ...ids) => ids.map(i => [i, t]);
export const ALERTES = Object.fromEntries([
  ...alerte("Effet réduit en novembre 2026. La nouvelle valeur n'est pas confirmée : celle-ci date de février.", 'woodtea.advanced', 'radiationresisttea.advanced', 'pureharvestingtea', 'advancedcoolingtea', 'purecoolingtea', 'advancedwarmingtea', 'purewarmingtea'),
  ...alerte("Certaines tourtes ont été renforcées en septembre 2026. La nouvelle valeur n'est pas confirmée : celle-ci date de février.", 'pie.bear', 'pie.bigcat', 'pie.fish', 'pie.pork', 'pie.pumpkin', 'pie.survivors'),
  ...alerte("La taille de la pile a été réduite en septembre 2026. Le nouveau chiffre n'est pas confirmé : celui-ci date de février.", 'grenade.smoke'),
]);

/* --- Objets que le wiki officiel n'a pas encore --------------------------------- */
const v = (en, pv, places, conso, prix, ou, plus = {}) => ({ en, infos: { 'Points de vie': pv, Places: places, ...(conso && { Carburant: conso }), ...(prix && { Prix: prix }), ...plus }, trouve: ou ? [ou] : undefined });
export const AJOUTS = {
  minicopter: v('Minicopter', '750', '2', '30 par minute', '750 ferraille', 'Air Wolf, au Camp des bandits'),
  scraptransportheli: v('Scrap Transport Helicopter', '1 000', null, '30 par minute', '1 250 ferraille', 'Air Wolf, au Camp des bandits'),
  attackhelicopter: v('Attack Helicopter', '850', '2', '30 par minute', '2 250 ferraille', 'Air Wolf, au Camp des bandits'),
  hotairballoon: v('Hot Air Balloon', '1 500', null, '12 par minute', '150 ferraille', 'Air Wolf, au Camp des bandits', { Coffre: '18 emplacements' }),
  rowboat: v('Rowboat', '400', '4', '6 par minute', '125 ferraille', 'Village de pêcheurs'), rhib: v('RHIB', '500', '6', '15 par minute', '300 ferraille', 'Village de pêcheurs'),
  submarinesolo: v('Solo Submarine', '500', '1', '7 par minute', '200 ferraille', 'Village de pêcheurs'), submarineduo: v('Duo Submarine', '700', '2', '9 par minute', '300 ferraille', 'Village de pêcheurs'),
  tugboat: v('Tugboat', '3 000', null, '19,8 par minute', null, 'En mer. Il ne se vend pas.', { 'Pour le couler': '8 C4 ou 16 roquettes', 'Decay dehors': '36 h' }),
  motorbike: v('Motorbike', '300', '1', '7,5 par minute', null, 'Casse automobile, Station d’épuration, Aérodrome, Station-service'), motorbike_sidecar: v('Motorbike With Sidecar', '350', '2', null, null, null),
  snowmobile: v('Snowmobile', '300', '2', '9 par minute', null, 'Base de recherche arctique'), bicycle: v('Pedal Bike', '250', '1', 'Aucun', null, null),
  workcart: v('Workcart', null, null, '4 à 4,5 par minute', null, 'Rails et métro. Il ne se vend pas.', { Réservoir: '500' }),
  horse: v('Horse', null, null, null, '75 ferraille, ou gratuit à l’état sauvage', 'Ranch et Grande grange', { Vitesse: '45 à 63 km/h selon la race' }),
  mlrs: v('MLRS', null, null, null, null, 'Base militaire abandonnée', { 'Pause après un tir': '20 min' }), 'vehicle.chassis.2mod': v('Modular Car', null, null, null, null, 'Au bord des routes', { 'Points de vie': 'Ceux de chaque module' }),
  'smg.uzi': { en: 'Uzi', arme: { chargeur: 32, recharge: 3.3, cadence: 750 }, trouve: ['Caisse verrouillée', 'Caisse élite', 'Laboratoire sous-marin'] },
  m16a2: { en: 'M16A2', arme: { degats: 35, cadence: 600, chargeur: 30, recharge: 4, tete: 2, munition: '5,56' }, trouve: ['Caisse verrouillée'] },
  'generator.water': { en: 'Water Wheel', elec: { produit: 30, note: 'dans une rivière' } }, 'generator.biofuel': { en: 'Biofuel Generator', elec: { consomme: 5 } },
  'floor.ladder.hatch.toptier': { en: 'Armored Ladder Hatch' }, 'floor.triangle.ladder.hatch.toptier': { en: 'Armored Triangle Ladder Hatch' }, 'mortar.deployable': { en: 'Mortar' },
  'ammo.mortar.basic': { en: 'Mortar Shell' }, 'ammo.rocket.seeker': { en: 'Homing Missile' }, 'submarine.torpedo.straight': { en: 'Torpedo' },
  'fuse.highgrade': { en: 'Heavy Fuse' }, shears: { en: 'Shears' }, wool: { en: 'Wool' }, milk: { en: 'Milk' }, cream: { en: 'Cream' }, beefmeat: { en: 'Raw Beef' }, 'beefmeat.cooked': { en: 'Cooked Beef' }, muttonmeat: { en: 'Raw Mutton' }, 'muttonmeat.cooked': { en: 'Cooked Mutton' }, 'pie.beef': { en: 'Beef Pie' },
  'blueprint.fragment': { en: 'Blueprint Fragment', trouve: ['Barils et caisses'] }, 'blueprint.page': { en: 'Blueprint Page', trouve: ['Énigmes des monuments'] }, 'blueprint.book': { en: 'Blueprint Book', trouve: ['Caisse verrouillée', 'Site de lancement', 'Tunnels militaires', 'Silo à missiles'] },
  'ballistic.helmet': { en: 'Ballistic Helmet' }, 'ballistic.vest': { en: 'Ballistic Vest' }, 'ballistic.legarmor': { en: 'Ballistic Leg Armor' }, 'bdu.shirt': { en: 'BDU Shirt' }, 'bdu.pants': { en: 'BDU Pants' }, 'bandage.honey': { en: 'Medical Honey Bandage' },
};
// Où trouver ce que le wiki ne liste pas.
export const TROUVE = {
  keycard_green: ['Casse automobile, station-service, supermarché, phare', 'Scientifiques', 'Camp des bandits : 15 ferraille'], keycard_blue: ['Énigmes à carte verte', 'Plateforme pétrolière', 'Camp des bandits : 40 ferraille'], keycard_red: ['Énigmes à carte bleue', 'Camp des bandits : 80 ferraille'],
};
// Objets du wiki à ignorer : réservés aux admins, abandonnés, doublons ou objets de test.
export const EXCLUS = 'gloweyes hazmatsuit_scientist_peacekeeper mining.pumpjack glue battery.small head.bag command.block tool.camera mining.quarry documents bleach surveycharge door.closer twitchrivalsflag partyhat chocholate habrepair minihelicopter.repair scraptransportheli.repair blood teslacoil researchpaper ammo.rocket.smoke basicblueprintfragment advancedblueprintfragment electric.generator.small electric.simplelight sticks ducttape paper'.split(' ');

/* --- Origine de chaque famille de données ------------------------------------------ */
const o = (nom, type, date, url, quoi) => ({ nom, type, date, url, quoi });
export const SOURCES = {
  objets: o('Wiki officiel de Rust', 'officiel', WIKI, 'https://wiki.facepunch.com/rust/', 'Recettes, recyclage, protections, dégâts, effets et chances de butin de chaque objet. Les prix changés depuis sont corrigés avec les fichiers du jeu, relevés par rustly.com.'),
  serveurs: o('Fichier de carte et API des serveurs', 'serveur', VERSION.date, 'https://rust.facepunch.com/', 'Nom, joueurs et carte viennent du serveur choisi. La carte est lue dans le vrai fichier .map.'),
  evenements: o('rust.wiki, page Événements', 'communautaire', '2026-12-21', 'https://rust.wiki/events', 'Fréquences par défaut du jeu : un serveur peut les changer. Le wipe mensuel vient des annonces officielles de Facepunch, son heure des hébergeurs.'),
  raid: o('Tableaux de raid recoupés', 'communautaire', '2026-12-21', 'https://beancan.gg/wiki/raid', 'Facepunch ne publie pas de tableau complet. Chiffres recoupés entre rustly.com, beancan.gg et rustpotato.com, côté dur du mur.'),
  recyclage: o('Notes de mise à jour de Rust', 'officiel', '2026-08-06', 'https://rust.facepunch.com/news/power-trip', "Rendement et durée de chaque recycleur, appliqués aux quantités du wiki officiel."),
  entretien: o('Notes de mise à jour et prix des blocs', 'communautaire', '2026-12-21', 'https://rustpotato.com/wiki/building-blocks/', 'Decay, taxe de groupe et murs extérieurs : officiels. Prix des blocs et tranches de 10 à 33 % : recoupés entre plusieurs sites de joueurs.'),
  recolte: o('Contenu des rochers', 'communautaire', '2026-12-21', 'https://rustpotato.com/wiki/environment/ore-nodes/', 'Rocher miné en entier avec un pic, un piolet de récupération ou un marteau-piqueur.'),
  electricite: o('Wiki officiel de Rust', 'officiel', WIKI, 'https://wiki.facepunch.com/rust/', 'Production, consommation et capacité de chaque appareil.'),
  armes: o('Wiki officiel et sites de joueurs', 'communautaire', '2026-12-21', 'https://rustly.com/rust-guns/', 'Dégâts, cadence et vitesse des balles : wiki officiel. Chargeurs et rechargements : sites de joueurs.'),
  armures: o('Wiki officiel de Rust', 'officiel', WIKI, 'https://wiki.facepunch.com/rust/', 'Protection de chaque pièce, sans insert ni usure.'),
  monuments: o('Guides de joueurs recoupés', 'communautaire', '2026-12-21', 'https://beancan.gg/wiki/guides/keycards-and-puzzles', "Énigmes, caisses et radiation, recoupées entre plusieurs guides. Les règles de remise à zéro sont officielles. La difficulté est notre estimation, d'après les gardes, la radiation et les cartes demandées."),
  commandes: o('Wiki officiel, commandes utiles', 'officiel', '2026-12-21', 'https://wiki.facepunch.com/rust/useful_commands', 'Commandes du jeu lui-même.'),
  builds: o('Plans de Rust Companion', 'calcul', VERSION.date, null, 'Bases dessinées pour cette appli. Coût, entretien et raid sont recalculés avec les données ci-dessus.'),
};
export const MANQUES = [
  "Vitesse à pied et du minicoptère : aucune source officielle. Les temps de trajet sont des estimations, à vol d'oiseau.",
  'Rechargement et chargeur des arcs, arbalètes, Revolver gros calibre et Prototype 17 : non publiés.',
  'Points de vie et coût de raid des tourelles, sites SAM, distributeurs et bombes au propane : les sources se contredisent, on ne les affiche pas.',
  "Temps de fabrication des missiles, torpilles, obus, mortier, roue à eau et générateur de biocarburant : aucune source.",
  "Recettes de l'Uzi, du M16A2, des cisailles, du bandage au miel et de la trappe blindée : aucune source.",
  "Nouvelles valeurs de quelques thés et tourtes après les mises à jour de fin 2026 : non confirmées. La fiche de l'objet le signale.",
  "Chances de butin : elles datent de février 2026. Celles des caisses verrouillées ont un peu baissé en novembre.",
  "Graine et taille d'un serveur : la liste publique des serveurs ne les donne pas toujours. Tu peux les saisir, ou ouvrir le fichier de carte.",
  "Ressources exactes au sol : la carte montre les zones et les biomes, le serveur ne publie pas l'emplacement de chaque rocher.",
];
