// Relie les identifiants de prefab lus dans une carte aux fiches de monuments.
// Un identifiant = les 4 premiers octets du MD5 du chemin du prefab, en petit-boutiste.
import { createHash } from 'crypto';

const R = 'assets/bundled/prefabs/autospawn/', id = p => createHash('md5').update(R + p + '.prefab').digest().readUInt32LE(0);
const suite = (base, l) => l.map(x => base + x);
// fiche : [chemins, famille, nom français, nom anglais, icône]
export const LIEUX = {
  'launch-site': [['monument/xlarge/launch_site_1'], 'grand', 'Site de lancement', 'Launch Site', 'fusee'],
  'military-tunnel': [['monument/large/military_tunnel_1'], 'grand', 'Tunnels militaires', 'Military Tunnel', 'tunnel'],
  airfield: [['monument/large/airfield_1'], 'grand', 'Aérodrome', 'Airfield', 'avion'],
  'power-plant': [['monument/large/powerplant_1'], 'grand', 'Centrale électrique', 'Power Plant', 'electricite'],
  'water-treatment': [['monument/large/water_treatment_plant_1'], 'grand', 'Station d’épuration', 'Water Treatment Plant', 'goutte'],
  'train-yard': [['monument/large/trainyard_1'], 'grand', 'Gare de triage', 'Train Yard', 'train'],
  excavator: [['monument/large/excavator_1'], 'grand', 'Excavatrice géante', 'Giant Excavator Pit', 'roue'],
  'missile-silo': [['monument/medium/nuclear_missile_silo'], 'grand', 'Silo à missiles', 'Missile Silo', 'radiation'],
  'desert-base': [suite('monument/military_bases/desert_military_base_', ['a', 'b', 'c', 'd']), 'moyen', 'Base militaire abandonnée', 'Abandoned Military Base', 'char'],
  'arctic-base': [['monument/arctic_bases/arctic_research_base_a'], 'moyen', 'Base de recherche arctique', 'Arctic Research Base', 'flocon'],
  'sewer-branch': [['monument/medium/radtown_small_3'], 'moyen', 'Station d’égouts', 'Sewer Branch', 'egout'],
  junkyard: [['monument/medium/junkyard_1'], 'moyen', 'Casse automobile', 'Junkyard', 'voiture'],
  satellite: [['monument/small/satellite_dish'], 'moyen', 'Antennes satellites', 'Satellite Dish', 'monuments'],
  dome: [['monument/small/sphere_tank'], 'moyen', 'Le Dôme', 'The Dome', 'dome'],
  apartments: [['monument/medium/apartments_complex_1'], 'moyen', 'Complexe d’appartements', 'Apartment Complex', 'immeuble'],
  ziggurat: [['monument/jungle_ruins/jungle_ziggurat_a'], 'moyen', 'Ziggourat de la jungle', 'Jungle Ziggurat', 'monuments'],
  outpost: [['monument/medium/compound'], 'sur', 'Avant-poste', 'Outpost'],
  'bandit-camp': [['monument/medium/bandit_town'], 'sur', 'Camp des bandits', 'Bandit Camp', 'des'],
  'fishing-village': [suite('monument/fishing_village/fishing_village_', ['a', 'b', 'c']), 'sur', 'Village de pêcheurs', 'Fishing Village', 'ancre'],
  ranch: [['monument/small/stables_a'], 'sur', 'Ranch', 'Ranch', 'cheval'],
  barn: [['monument/small/stables_b'], 'sur', 'Grande grange', 'Large Barn', 'grange'],
  'gas-station': [['monument/roadside/gas_station_1'], 'route', 'Station-service', 'Oxum’s Gas Station', 'essence'],
  supermarket: [['monument/roadside/supermarket_1'], 'route', 'Supermarché abandonné', 'Abandoned Supermarket', 'panier'],
  'mining-outpost': [['monument/roadside/warehouse'], 'route', 'Avant-poste minier', 'Mining Outpost', 'minerai'],
  radtown: [['monument/roadside/radtown_1'], 'route', 'Radtown', 'Radtown', 'radiation'],
  'sulfur-quarry': [['monument/small/mining_quarry_a'], 'carriere', 'Carrière de soufre', 'Sulfur Quarry'],
  'stone-quarry': [['monument/small/mining_quarry_b'], 'carriere', 'Carrière de pierre', 'Stone Quarry'],
  'hqm-quarry': [['monument/small/mining_quarry_c'], 'carriere', 'Carrière de métal HQ', 'HQM Quarry'],
  harbor: [suite('monument/harbor/harbor_', ['1', '2']), 'mer', 'Port', 'Harbor', 'ancre'],
  'ferry-terminal': [['monument/harbor/ferry_terminal_1'], 'mer', 'Terminal de ferry', 'Ferry Terminal', 'bateau'],
  lighthouse: [['monument/lighthouse/lighthouse'], 'mer', 'Phare', 'Lighthouse', 'phare'],
  'oil-rig': [['monument/offshore/oilrig_2'], 'mer', 'Plateforme pétrolière', 'Oil Rig', 'derrick'],
  'large-oil-rig': [['monument/offshore/oilrig_1'], 'mer', 'Grande plateforme pétrolière', 'Large Oil Rig', 'derrick'],
  'underwater-lab': [suite('monument/underwater_lab/underwater_lab_', ['a', 'b', 'c', 'd']), 'mer', 'Laboratoire sous-marin', 'Underwater Lab', 'labo'],
  'tunnel-entrance': [suite('tunnel-entrance/entrance_bunker_', ['a', 'b', 'c', 'd']), 'tunnel', 'Entrée du métro', 'Train Tunnel Entrance'],
};
// Lieux sans fiche : [chemins, famille, nom affiché]
const DECOR = [
  [suite('monument/cave/cave_', ['large_hard', 'large_medium', 'large_sewers_hard', 'medium_easy', 'medium_hard', 'medium_medium', 'small_easy', 'small_hard', 'small_medium']), 'grotte', 'Grotte'],
  [suite('monument/tiny/water_well_', ['a', 'b', 'c', 'd', 'e']), 'nature', 'Puits'],
  [suite('monument/swamp/swamp_', ['a', 'b', 'c']), 'nature', 'Marais'],
  [suite('monument/ice_lakes/ice_lake_', ['1', '2', '3', '4']), 'nature', 'Lac gelé'],
  [suite('monument/jungle_ruins/jungle_ruins_', ['a', 'b', 'c', 'd', 'e']), 'nature', 'Ruines de la jungle'],
];
const EAU = [195135006, 675967600, 1241151746, 1272520358, 1464688103, 2909070250];

export const prefabs = Object.fromEntries([
  ...Object.entries(LIEUX).flatMap(([slug, [l, fam]]) => l.map(p => [id(p), [slug, fam]])),
  ...DECOR.flatMap(([l, fam, nom]) => l.map(p => [id(p), [null, fam, nom]])),
  ...EAU.map(i => [i, [null, 'nature', 'Point d’eau']]),
]);
