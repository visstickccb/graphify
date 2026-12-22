// L'atelier : construire une base en 3D pièce par pièce, voir son prix en direct, puis la raider pour de vrai.
import { html, useEffect, useMemo, useRef, useState, Icone, Objet, Btn, Choix, Lien, Page, Plier, Quantites, Tag, Vide, annoncer, copier, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { etat as memoire, maj, taux, useEtat } from '../etat.js';
import { entretien, plafond, soufreUnite } from '../calculs.js';
import { compter, estCote, OBJET, voisins } from '../plan.js';
import { creerVue, piloter, TAILLE } from '../plan3d.js';
import * as K from '../construire.js';
import { creerAssaut } from '../assaut.js';
import { son } from '../son.js';
import { ajouterAuFarm, coutPlan, lignesEntretien } from '../suivi.js';
import { cheminsRaid, vignette } from './builds.js';

const BLOCS = [['fondation', 4, 'foundation'], ['fondation', 3, 'foundation.triangle'], ['mur', 0, 'wall'], ['porte', 0, 'wall.doorway'], ['fenetre', 0, 'wall.window'], ['cadre', 0, 'wall.frame'], ['demi', 0, 'wall.half'], ['muret', 0, 'wall.low'], ['sol', 4, 'floor'], ['sol', 3, 'floor.triangle'], ['trappe', 4, 'floor.frame'], ['trappe', 3, 'floor.triangle.frame']];
const SIMPLES = [[{ t: 'fondation', forme: 4 }, 'Fondation'], [{ t: 'mur' }, 'Mur'], [{ t: 'tole' }, 'Porte'], [{ t: 'sol', forme: 4 }, 'Toit'], [{ t: 'tc' }, 'Armoire'], [{ t: 'retirer' }, 'Retirer']];
const PLAFOND = new Set(['sol', 'trappe', 'echelle']), COURTS = { 'foundation.triangle': 'Fond. triangle', 'wall.doorway': 'Encadrement', 'wall.window': 'Fenêtre', 'wall.frame': 'Cadre large', 'floor.triangle': 'Sol triangle', 'floor.frame': 'Cadre de sol', 'floor.triangle.frame': 'Cadre triangle' };
const etage = n => n ? `Étage ${n}` : 'Rez-de-chaussée', ROUGE = [1, .25, .18], VERT = [.73, .95, .29];
const arrondi = t => Object.fromEntries(Object.entries(t).map(([k, q]) => [k, plafond(q)]));
const prixSoufre = () => Object.fromEntries(D.explosifs.map(x => [x.id, soufreUnite(D.objets, x.id) || Infinity]));

export default function Atelier({ id }) { return id ? html`<${Ouvrir} key=${id} id=${id} />` : html`<${Accueil} />`; }

/* ---------- Tes bases ---------- */
function Accueil() {
  const e = useEtat();
  const Carte = ({ b, lien, sous, retirer }) => { const img = useMemo(() => vignette({ ...K.lisible(b), id: `${b.id}/${b.date || ''}` }), [b.id, b.date]); return html`<div class="plan-carte"><a class="vue" href=${lien}>${img ? html`<img src=${img} alt="" width="640" height="420" />` : html`<${Icone} n="builds" t="48" />`}<b>${b.nom}</b></a>${sous && html`<p>${sous}</p>`}${retirer && html`<${Btn} k="n i s" i="corbeille" aria-label=${`Supprimer ${b.nom}`} onClick=${retirer} />`}</div>`; };
  return html`<${Page} titre="Bases" texte="Dessine la tienne, ou pars d'un plan qui marche." actions=${html`<${Lien} k="p" i="plus" href="#/atelier/nouveau">Dessiner ma base<//>`} source="raid">
    ${e.bases.length > 0 && html`<h2 class="titre-liste">Tes bases</h2><div class="plans">${e.bases.map(b => html`<${Carte} key=${b.id} b=${b} lien=${`#/atelier/${b.id}`} retirer=${() => { if (confirm(`Supprimer « ${b.nom} » ?`)) maj(x => { x.bases = x.bases.filter(y => y.id !== b.id); }); }} />`)}</div>`}
    <h2 class="titre-liste">Des plans qui marchent</h2><div class="plans">${D.builds.map(b => html`<${Carte} key=${b.id} b=${{ ...K.depuisBuild(b), id: 'plan-' + b.id }} lien=${`#/builds/${b.id}`} sous=${`${b.joueurs[0]} à ${b.joueurs[1]} joueurs. ${b.resume}`} />`)}</div><//>`;
}

function Ouvrir({ id }) {
  const lien = id === 'lien' ? location.hash.split('?b=')[1] : null, plan = id.startsWith('plan-') && D.builds.find(b => b.id === id.slice(5));
  const [b, setB] = useState(() => id === 'nouveau' ? K.vide('Ma base') : plan ? K.depuisBuild(plan) : lien ? undefined : maBase(id));
  useEffect(() => { if (lien) K.depuisLien(lien).then(setB, x => { annoncer(x.message, 'ko'); setB(null); }); }, []);
  if (b === undefined) return html`<div class="demarrage">Chargement…</div>`;
  if (!b) return html`<${Page} titre="Base introuvable" texte="Elle a été supprimée, ou le lien est incomplet."><${Lien} href="#/atelier">Voir les bases<//><//>`;
  return html`<${Editeur} depart=${b} id=${b.id || null} />`;
}
const maBase = id => memoire().bases.find(y => y.id === id) || null;

/* ---------- L'éditeur ---------- */
function Editeur({ depart, id }) {
  useEtat();
  const toile = useRef(), vue = useRef(), pilote = useRef(), moi = useRef(id), [ko, setKo] = useState(false);
  const [h, setH] = useState({ l: [depart], i: 0 }), b = h.l[h.i], [mode, setMode] = useState(/\?raid/.test(location.hash) && depart.p.length ? 'raid' : 'construire');
  const [outil, setOutil] = useState({ t: 'fondation', forme: 4 }), [mat, setMat] = useState('pierre'), [niv, setNiv] = useState(0), [quart, setQuart] = useState(0), [infos, setInfos] = useState(null), [volet, setVolet] = useState(innerWidth > 820), [pret, setPret] = useState(false), [onglet, setOnglet] = useState('murs'), [tout, setTout] = useState(false);
  const haut = b.p.length ? Math.max(...b.p.map(p => p.niv)) : 0, plafonds = PLAFOND.has(outil.t), cibleNiv = niv + (plafonds ? 1 : 0);

  const garder = x => maj(e => { const neuf = !moi.current, o = { ...x, id: moi.current ||= crypto.randomUUID().slice(0, 8), date: Date.now() }, i = e.bases.findIndex(y => y.id === o.id); i < 0 ? e.bases.unshift(o) : e.bases[i] = o; if (neuf) history.replaceState(null, '', `#/atelier/${o.id}`); });
  const changer = (x, muet) => { if (x === b) return false; setH({ l: [...h.l.slice(Math.max(0, h.i - 80), h.i + 1), x], i: Math.min(81, h.i + 1) }); garder(x); if (!muet) son.pose(); return true; };
  const aller = d => { const i = h.i + d; if (h.l[i]) { setH({ ...h, i }); garder(h.l[i]); } };

  // Gestes : tout passe par des références, pour ne rien redessiner côté page pendant qu'on bouge la souris.
  const R = useRef({}); R.current = {
    // Un mur se vise sur le mur lui-même ; le reste, sur le sol de l'étage.
    viser(x, y) { const m = estCote(outil.t) && vue.current.viser(x, y), p = m ? [m.p[0], -m.p[2]] : vue.current.auSol(x, y, cibleNiv * 3), place = p && K.viser(b, outil, cibleNiv, p, quart, TAILLE[outil.t]); return { p, place }; },
    survol(x, y) {
      const V = vue.current; if (mode === 'raid') return R.raid?.survol(x, y);
      if (x === null || !outil.t) { V.fantome(null); V.marquer(null); V.quadriller(null); return; }
      if (outil.t === 'ameliorer' || outil.t === 'retirer') { const o = V.viser(x, y); V.fantome(null); V.quadriller(null); V.marquer(o && (outil.t === 'retirer' || b.p[o.i].mat) ? o.i : null, outil.t === 'retirer' ? ROUGE : VERT, .45); toile.current.style.cursor = o ? 'pointer' : ''; return; }
      const { p, place } = R.current.viser(x, y); V.marquer(null); V.quadriller(cibleNiv ? null : p); toile.current.style.cursor = place ? 'pointer' : '';
      if (!place) return V.fantome(null);
      const f = [{ t: outil.t, mat: K.CADRE[outil.t] || K.MEUBLES.includes(outil.t) ? null : mat, niv: cibleNiv, r: place.r || 'x' }]; if (K.CADRE[outil.t] && !b.p.some(q => q.niv === cibleNiv && q.t === K.CADRE[outil.t] && String(q.r) === String(place.r))) f.push({ ...f[0], t: K.CADRE[outil.t], mat });
      V.fantome(K.lisible({ cellules: place.r ? b.cellules : { x: place.pts }, p: f }));
    },
    clic(x, y, bouton, type) {
      const V = vue.current; if (mode === 'raid') return R.raid?.clic(x, y, bouton);
      if (bouton === 2 || outil.t === 'retirer') { const o = V.viser(x, y); if (o) changer(K.retirer(b, o.i)); V.marquer(null); return; }
      if (outil.t === 'ameliorer') { const o = V.viser(x, y); if (o) changer(K.ameliorer(b, o.i, mat)); return; }
      const { place } = R.current.viser(x, y); if (!place) return outil.t && annoncer(aide(outil.t, b, niv), 'ko');
      changer(K.poser(b, { t: outil.t, mat }, cibleNiv, place)); if (type === 'touch') V.fantome(null);
    },
    touche(e) {
      if (/INPUT|TEXTAREA|SELECT/.test(e.target.tagName)) return;
      const k = e.key.toLowerCase(), c = e.ctrlKey || e.metaKey;
      if (c && k === 'z') { e.preventDefault(); aller(e.shiftKey ? 1 : -1); } else if (c && k === 'y') { e.preventDefault(); aller(1); } else if (c || mode === 'raid') return;
      else if (k === 'r') setQuart(q => (q + 1) % 4); else if (k === 'pageup') { e.preventDefault(); monter(1); } else if (k === 'pagedown') { e.preventDefault(); monter(-1); } else if (k >= '1' && k <= '5') setMat(K.MATS[k - 1]); else if (k === 'delete' || k === 'x') setOutil({ t: 'retirer' }); else if (k === 'escape') setOutil({ t: null });
    },
  };
  const monter = d => setNiv(n => Math.min(K.LIMITE.niveaux - 1, haut + 1, Math.max(0, n + d)));
  useEffect(() => {
    const V = vue.current = creerVue(toile.current); if (!V) { setKo(true); return; }
    if (location.hostname === 'localhost') window.VUE = V;
    setPret(true);
    let att = 0, der; pilote.current = piloter(V, { molette: true, clic: (...a) => { R.current.clic(...a); if (a[3] !== 'touch') requestAnimationFrame(() => R.current.survol(a[0], a[1])); }, survol: (...a) => { der = a; if (!att) att = requestAnimationFrame(() => { att = 0; R.current.survol(...der); }); } });
    const f = e => R.current.touche(e); addEventListener('keydown', f);
    return () => { removeEventListener('keydown', f); cancelAnimationFrame(att); pilote.current.fin(); V.detruire(); };
  }, []);
  const premier = useRef(true);
  useEffect(() => { if (!vue.current || mode === 'raid') return; vue.current.charger(K.lisible(b), { cadrer: premier.current }); premier.current = false; }, [b, mode]);
  useEffect(() => { if (mode === 'construire') vue.current?.montrer({ niv: outil.t === null ? 99 : niv + (plafonds ? .1 : 0) }); }, [mode, niv, plafonds, outil.t === null]);
  useEffect(() => { const t = setTimeout(() => { const c = compter(K.lisible(b)); setInfos({ c, cout: coutPlan(c), upk: entretien(lignesEntretien(c), { joueurs: 1, echelle: taux().entretien }).jour, ...cheminsRaid(K.lisible(b)), tc: b.p.some(p => p.t === 'tc') }); }, 90); return () => clearTimeout(t); }, [b]);

  // La base se centre dans la place laissée libre par les panneaux.
  useEffect(() => { const c = toile.current?.getBoundingClientRect(), r = s => document.querySelector(s)?.getBoundingClientRect(), g = r('.palette-pieces'), d = r('.prix-base'); if (!c || !vue.current) return; innerWidth > 820 ? vue.current.marges(g ? g.right - c.left : 0, d && d.height > 90 ? c.right - d.left : 0, 50, 0) : vue.current.marges(0, 0, d ? d.bottom - c.top : 100, g ? c.bottom - g.top : 0); });
  const partager = async () => copier(`${location.origin}${location.pathname}#/atelier/lien?b=${await K.versLien(b)}`, 'Lien copié : colle-le dans Discord');
  const photo = () => { const c = document.createElement('canvas'), V = creerVue(c, { photo: [1920, 1200] }); V.charger(K.lisible(b)); Object.assign(V.v, { tour: vue.current.v.tour, haut: Math.max(.3, vue.current.v.haut), niv: mode === 'raid' ? 99 : outil.t === null ? 99 : niv }); V.dessiner(); const s = document.createElement('canvas'), g = s.getContext('2d'); s.width = 1920; s.height = 1200; const d = g.createRadialGradient(960, 660, 100, 960, 660, 1200); d.addColorStop(0, '#232920'); d.addColorStop(1, '#0e100e'); g.fillStyle = d; g.fillRect(0, 0, 1920, 1200); g.drawImage(c, 0, 0); s.toBlob(o => { const a = document.createElement('a'); a.href = URL.createObjectURL(o); a.download = `${b.nom}.png`; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000); V.detruire(); }); };
  const tuile = (o, img, nom) => html`<button type="button" class="tuile" key=${nom} aria-pressed=${outil.t === o.t && (outil.forme || 0) === (o.forme || 0)} onClick=${() => setOutil(o)}>${img}<small>${nom}</small></button>`;
  // La prochaine chose à faire, tant que la base n'est pas complète.
  const a = t => b.p.some(p => p.t === t), suite = !b.p.length ? ['Clique dans l’herbe pour poser ta première fondation.'] : !a('mur') && !a('porte') ? ['Tu as le sol. Ensuite, les murs.', 'Entourer de murs', () => changer(K.entourer(b, mat, 0))] : !a('sol') && !a('trappe') ? ['Il te manque un toit.', 'Poser le toit', () => changer(K.couvrir(b, mat, 0))]
    : !Object.keys(K.CADRE).some(a) ? ['Choisis « Porte » et clique sur un mur pour entrer.'] : !a('tc') ? ['Pose l’armoire dedans : sans elle, ta base se dégrade.'] : null;
  if (ko) return html`<${Page} titre="Bases"><${Vide} i="builds" titre="La 3D n'est pas disponible">Ton navigateur bloque WebGL. Active l'accélération graphique dans ses réglages, puis recharge.<//><//>`;

  return html`<div class=${`plan chantier ${mode}`}><h1 class="cache">${b.nom}</h1>
    <canvas ref=${toile} tabindex="0" role="img" aria-label="Ta base en 3D"></canvas>
    <div class="barre-carte"><a class="btn i" href="#/atelier" aria-label="Toutes les bases" title="Toutes les bases"><${Icone} n="chevron" /></a>
      <input type="text" class="nom-base" maxlength="60" aria-label="Nom de la base" value=${b.nom} onInput=${x => { const o = { ...b, nom: x.target.value }; setH({ ...h, l: h.l.map((y, i) => i === h.i ? o : y) }); garder(o); }} />
      <${Choix} label="Mode" v=${mode} set=${m => { if (m === 'raid' && !b.p.length) return annoncer("Pose d'abord quelques pièces", 'ko'); vue.current.fantome(null); vue.current.marquer(null); vue.current.quadriller(null); setMode(m); }} options=${[['construire', 'Construire'], ['raid', 'Raider']]} />
      ${mode === 'construire' && html`<${Btn} k="i" i="annuler" aria-label="Annuler" title="Annuler (Ctrl Z)" disabled=${!h.i} onClick=${() => aller(-1)} /><${Btn} k="i" i="retablir" aria-label="Rétablir" title="Rétablir (Ctrl Y)" disabled=${h.i === h.l.length - 1} onClick=${() => aller(1)} />`}
      <span class="pousse"></span><${Btn} i="partager" onClick=${partager}>Partager<//></div>
    ${mode === 'raid' ? pret && html`<${Raid} b=${b} vue=${vue} R=${R} />` : html`
      <aside class="volet gauche palette-pieces"><div class="mats" role="radiogroup" aria-label="Matériau">${K.MATS.map(m => html`<button type="button" role="radio" key=${m} class=${m} aria-checked=${mat === m} onClick=${() => { setMat(m); if (outil.t === null) setOutil({ t: 'ameliorer' }); }}>${D.jeu.materiaux.find(x => x.id === m).nom}</button>`)}</div>
        ${tout ? html`<div class="onglets"><${Choix} label="Type de pièce" v=${onglet} set=${setOnglet} options=${[['murs', 'Structure'], ['portes', 'Portes'], ['objets', 'Objets']]} /></div>
        <div class="tuiles">${onglet === 'murs' ? BLOCS.map(([t, forme, bloc]) => { const x = D.jeu.blocs.find(y => y.id === bloc); return tuile({ t, forme: forme || undefined }, html`<svg class=${`forme ${mat}`} viewBox="0 0 32 32" aria-hidden="true"><path d=${x.forme} /></svg>`, COURTS[bloc] || x.nom); })
          : (onglet === 'portes' ? Object.keys(K.CADRE) : K.MEUBLES).map(t => tuile({ t }, html`<${Objet} id=${OBJET[t]} t="38" />`, nomObjet(OBJET[t])))}</div>
        <div class="rangee outils-base"><${Btn} k=${`s ${outil.t === 'ameliorer' ? 'on' : ''}`} i="fabrication" aria-pressed=${outil.t === 'ameliorer'} onClick=${() => setOutil({ t: 'ameliorer' })}>Améliorer<//><${Btn} k=${`s ${outil.t === 'retirer' ? 'on' : ''}`} i="corbeille" aria-pressed=${outil.t === 'retirer'} onClick=${() => setOutil({ t: 'retirer' })}>Retirer<//><${Btn} k=${`s ${outil.t === null ? 'on' : ''}`} i="oeil" aria-pressed=${outil.t === null} onClick=${() => setOutil({ t: null })}>Regarder<//></div>
        ${b.p.length > 0 && html`<div class="rangee outils-base"><${Btn} k="s" onClick=${() => changer(K.toutEn(b, mat))}>Passer tout en ${D.jeu.materiaux.find(x => x.id === mat).nom.toLowerCase()}<//></div>`}
        <p class="petit doux">Clic droit sur une pièce : la retirer. ${K.MEUBLES.includes(outil.t) ? 'R : pivoter.' : 'Page haut et bas : changer d’étage.'}</p>`
        : html`<div class="tuiles">${SIMPLES.map(([o, nom]) => tuile(o, OBJET[o.t] ? html`<${Objet} id=${OBJET[o.t]} t="38" />` : o.t === 'retirer' ? html`<${Icone} n="corbeille" t="30" />` : html`<svg class=${`forme ${mat}`} viewBox="0 0 32 32" aria-hidden="true"><path d=${D.jeu.blocs.find(y => y.id === BLOCS.find(z => z[0] === o.t && z[1] === (o.forme || 0))[2]).forme} /></svg>`, nom))}</div>`}
        <${Btn} k="n s" i=${tout ? 'moins' : 'plus'} aria-expanded=${tout} onClick=${() => setTout(!tout)}>${tout ? 'Moins de pièces' : 'Toutes les pièces'}<//></aside>
      ${suite && html`<div class="bandeau guide"><span>${suite[0]}</span>${suite[1] && html`<${Btn} k="p s" onClick=${suite[2]}>${suite[1]}<//>`}</div>`}
      <div class="etages"><button type="button" aria-label="Étage du dessous" disabled=${!niv} onClick=${() => monter(-1)}><${Icone} n="moins" /></button><b>${etage(niv)}</b><button type="button" aria-label="Étage du dessus" disabled=${niv > haut} onClick=${() => monter(1)}><${Icone} n="plus" /></button></div>
      <aside class=${`volet droite prix-base ${volet ? 'ouvert' : ''}`}><button type="button" class="poignee" aria-expanded=${volet} onClick=${() => setVolet(!volet)}><b>${b.p.length} pièce${b.p.length > 1 ? 's' : ''}</b><${Icone} n="chevron" /></button>
        ${!b.p.length ? html`<p class="doux">Choisis une pièce, puis clique dans l'herbe. Le prix s'affichera ici.</p>` : infos && html`
          <h3>La raider coûte</h3>${!infos.tc ? html`<p class="doux petit">Pose une armoire pour le savoir.</p>` : !infos.tout || !Number.isFinite(infos.tout.cout) ? html`<p class="doux petit">Impossible à calculer pour ce plan.</p>` : infos.tout.cout < 1 ? html`<p class="att">Ta base est ouverte : on arrive à l'armoire sans rien casser.</p>` : html`<div class="gros">${nb(infos.tout.cout)}<small>soufre</small></div>`}
          <${Plier} titre="Ce qu'il faut réunir"><${Quantites} tas=${arrondi(infos.cout)} /><${Btn} k="s" i="farm" onClick=${() => ajouterAuFarm(infos.cout)}>Mettre dans ma liste de farm<//><//>
          <${Plier} titre="Entretien par jour"><${Quantites} tas=${arrondi(infos.upk)} /><${Btn} k="s" i="entretien" onClick=${() => { maj(x => { x.base.plan = { ...infos.c }; }); location.hash = '#/entretien'; }}>Ajuster<//><//>
          <div class="actions-fiche"><${Lien} k="s" i="carte" href=${`#/carte?base=${moi.current || ''}`}>Poser sur ma carte<//><${Btn} k="s" i="photo" onClick=${photo}>En image<//></div>`}</aside>`}
    <div class="zoom"><button type="button" aria-label="Zoomer" onClick=${() => pilote.current.zoomer(1.25)}><${Icone} n="plus" /></button><button type="button" aria-label="Dézoomer" onClick=${() => pilote.current.zoomer(.8)}><${Icone} n="moins" /></button><button type="button" aria-label="Recentrer" onClick=${() => { const w = vue.current.v; w.zoom = 1; w.x = w.y = w.z = 0; mode === 'construire' && vue.current.charger(K.lisible(b)); vue.current.demander(); }}><${Icone} n="cible" /></button></div>
  </div>`;
}
const aide = (t, b, niv) => !b.p.length ? 'Commence par une fondation' : t === 'fondation' ? niv ? 'Les fondations se posent au rez-de-chaussée' : 'Vise le bord d’une fondation' : PLAFOND.has(t) ? 'Il faut un mur en dessous, ou un sol à côté' : estCote(t) ? 'Vise le bord d’un sol de cet étage' : 'Vise un sol de cet étage';

/* ---------- Raider ---------- */
const TIR = { 'explosive.timed': ['charge', 1.6, 4], 'explosive.satchel': ['charge', 1.15, 3], 'grenade.beancan': ['charge', .75, 2], 'ammo.rocket.basic': ['roquette', 1.35], 'ammo.rocket.hv': ['roquette', 1], 'ammo.rocket.fire': ['roquette', .8], 'ammo.rifle.explosive': ['balle', .16] };
function Raid({ b, vue, R }) {
  const e = useEtat(), soufre = useMemo(prixSoufre, []), A = useRef(), jeton = useRef(0), barre = useRef(), [arme, setArme] = useState('ammo.rocket.basic'), [permis, setPermis] = useState(D.explosifs.map(x => x.id).filter(x => !(e.raid.exclus || []).includes(x)));
  const [etat, setEtat] = useState({ joue: false, fini: null, depense: {}, casse: 0 }), [vite, setVite] = useState(2), [muet, setMuet] = useState(son.muet), [coupe, setCoupe] = useState(false), viteR = useRef(vite); viteR.current = vite; son.muet = muet;
  const plan = useMemo(() => K.lisible(b), [b]), V = useMemo(() => voisins(b.cellules), [b]), attendre = ms => new Promise(ok => setTimeout(ok, ms / viteR.current));
  const recommencer = () => { jeton.current++; A.current = creerAssaut(b, { structures: D.structures, soufre }); vue.current.calmer(); vue.current.charger(plan, { cadrer: true }); vue.current.montrer({ niv: 99, seul: 0 }); setCoupe(false); if (barre.current) barre.current.hidden = true; setEtat({ joue: false, fini: null, depense: {}, casse: 0 }); };
  useEffect(() => { recommencer(); return () => { jeton.current++; vue.current.calmer(); }; }, [b]);
  const noter = plus => setEtat(x => ({ ...x, depense: { ...A.current.depense }, casse: A.current.tombees.size, ...plus }));
  const centre = i => vue.current.milieu(i), nomDe = i => { const s = A.current.S[i], p = b.p[i]; return s?.nom || (p.t === 'fondation' ? 'Fondation' : nomObjet(OBJET[p.t])); };
  // Points de vie au-dessus de la pièce visée.
  const montrerVie = i => { const el = barre.current, a = A.current; if (!el || !a.S[i]) return; el.hidden = false; const [x, y] = vue.current.projeter(centre(i)); el.style.transform = `translate(${x}px,${y}px) translate(-50%,-140%)`; el.firstChild.textContent = nomDe(i); el.querySelector('i').style.width = `${a.pv[i] / a.S[i].pv * 100}%`; el.lastChild.textContent = `${nb(Math.ceil(a.pv[i]))} / ${nb(a.S[i].pv)}`; };

  // Un coup complet : le projectile part, touche, puis la pièce encaisse. Rend vrai si la pièce est tombée.
  const coup = async (i, x, de, vers, j, fois = 1) => {
    const W = vue.current, a = A.current, [type, force, bips] = TIR[x], d = vers.map((q, k) => q - de[k]), L = Math.hypot(...d) || 1, dir = d.map(q => q / L);
    type === 'balle' ? son.tir() : type === 'roquette' && son.depart();
    await new Promise(ok => W.tirer(de, vers.map((q, k) => q - dir[k] * .12), type, ok, viteR.current)); if (j !== jeton.current) return false;
    if (bips) for (let k = 0; k < bips; k++) { son.bip(); W.fumer(vers.map((q, n) => q - dir[n] * .25), { vie: .12, t0: .16, t1: .05, a: 1, c: [3, .25, .1], feu: 1, monte: 0 }); await attendre(230); if (j !== jeton.current) return false; }
    let r; for (let k = 0; k < fois && !r?.tombe.length; k++) r = a.tirer(i, x); W.explosion(vers.map((q, k) => q - dir[k] * .2), force); son.boum(force);
    if (!r) { annoncer(`${D.explosifs.find(y => y.id === x).nom} : aucun effet sur cette pièce`, 'ko'); return false; }
    if (r.tombe.length) { son.casse(); r.tombe.forEach((k, n) => W.briser(k, n ? [0, -.2, 0] : dir, n ? .5 : force)); W.charger(plan, { cadrer: false, sans: a.tombees }); if (barre.current) barre.current.hidden = true; } else montrerVie(i);
    W.fissurer(new Map(a.pv.map((v, k) => [k, a.S[k] ? 1 - v / a.S[k].pv : 0]).filter(([k, v]) => v > 0 && !a.tombees.has(k)))); noter(); return r.tombe.length > 0;
  };
  // D'où part le tir : devant le mur si on est dehors, du milieu de la pièce sinon.
  const poste = pas => {
    const p = b.p[pas.i], c = centre(pas.i); if (pas.de !== 'dehors') { const [n, h] = pas.de.split('@'), g = K.milieu(b.cellules[n]); return estCote(p.t) ? [g[0], h * 3 + 1.4, -g[1]] : [c[0] + .3, c[1] + (p.niv > +h ? -2.2 : 2.2), c[2] + .3]; }
    if (!estCote(p.t)) return [c[0] + 3, c[1] + 6, c[2] + 5];
    const [q, o] = [b.cellules[p.r[0]][p.r[1]], b.cellules[p.r[0]][(p.r[1] + 1) % b.cellules[p.r[0]].length]], k = [(o[1] - q[1]) / 3, (q[0] - o[0]) / 3], s = V.de(...p.r) && `${p.r[0]}@${p.niv}` !== pas.vers ? -1 : 1; return [c[0] + k[0] * 11 * s, 1.5, c[2] - k[1] * 11 * s];
  };
  const cadrer = (pas, de) => { const W = vue.current, c = centre(pas.i), dehors = pas.de === 'dehors'; W.cadrer(c, dehors ? 17 : 11); W.montrer({ niv: dehors ? 99 : b.p[pas.i].niv }); setCoupe(!dehors); W.v.tour = plusPres(W.v.tour, Math.atan2(de[0] - c[0], de[2] - c[2]) + .55); W.v.haut = dehors ? .3 : .92; W.demander(); };
  const attaquer = async portes => {
    const j = ++jeton.current; if (!permis.length) return annoncer('Choisis au moins un explosif', 'ko'); noter({ joue: true, fini: null });
    for (let tour = 0; tour < 200; tour++) {
      const s = A.current.suite(permis, portes);
      if (!s) { noter({ joue: false, fini: b.p.some(p => p.t === 'tc') ? 'rien' : 'sanstc' }); return; }
      if (!s.coups.length) {
        // L'armoire vue du milieu de sa pièce, sans le toit.
        const c = centre(s.tc), W = vue.current, g = K.milieu(b.cellules[b.p[s.tc].r[0]]); W.marquer(s.tc, VERT, .5); W.cadrer(c, 10); W.montrer({ niv: b.p[s.tc].niv }); setCoupe(true); W.v.haut = .95; if (Math.hypot(g[0] - c[0], g[1] + c[2]) > .2) W.v.tour = plusPres(W.v.tour, Math.atan2(g[0] - c[0], -g[1] - c[2])); for (let k = 0; k < 24; k++) vue.current.fumer(c, { v: [Math.random() * 3 - 1.5, 3 + Math.random() * 2, Math.random() * 3 - 1.5], vie: 1.1, t0: .09, t1: .03, a: 1, c: [1.4, 2.6, .5], feu: 1, monte: -4 });
        noter({ joue: false, fini: 'ok' }); return;
      }
      const i = s.coups[0].i, pas = s.pas.find(p => p.i === i), de = poste(pas); cadrer(pas, de); vue.current.marquer(i, ROUGE, .3); await attendre(650); if (j !== jeton.current) return; vue.current.marquer(null);
      // Les balles explosives se comptent par centaines : on les tire par rafales.
      const liste = s.coups.filter(c => c.i === i), lot = Math.ceil(liste.filter(c => TIR[c.x][0] === 'balle').length / 24);
      while (liste.length) { const c = liste.shift(), fois = TIR[c.x][0] === 'balle' ? lot : 1; for (let k = 1; k < fois && liste[0]?.x === c.x; k++) liste.shift(); const m = centre(i), h = c.x === 'ammo.rifle.explosive' ? .9 : .35, vers = m.map((q, k) => q + (Math.random() - .5) * h * (k === 1 ? 1.4 : 1)), tombe = await coup(i, c.x, de, vers, j, fois); if (j !== jeton.current) return; await attendre(c.x === 'ammo.rifle.explosive' ? 20 : 260); if (j !== jeton.current) return; if (tombe) break; }
      await attendre(420); if (j !== jeton.current) return;
    }
  };
  const relancer = portes => { if (etat.fini === 'ok') recommencer(); attaquer(portes); };
  R.raid = {
    survol(x, y) { const W = vue.current; if (etat.joue) return; const o = x === null ? null : W.viser(x, y); W.marquer(o && A.current.S[o.i] ? o.i : null, ROUGE, .3); toile(o); if (o && A.current.S[o.i]) montrerVie(o.i); else if (barre.current) barre.current.hidden = true; },
    clic(x, y, bouton) { if (bouton || etat.joue) return; const W = vue.current, o = W.viser(x, y); if (!o || !A.current.S[o.i]) return; const c = W.rayon(x, y).o, L = Math.hypot(...o.p.map((q, k) => q - c[k])), f = Math.max(0, 1 - 13 / L), de = o.p.map((q, k) => c[k] + (q - c[k]) * f); de[1] = Math.max(.8, de[1] - 1.2); coup(o.i, arme, de, o.p, jeton.current); },
  };
  const toile = o => { vue.current.canvas.style.cursor = o ? 'crosshair' : ''; };
  const total = Object.entries(etat.depense).reduce((t, [x, n]) => t + n * soufre[x], 0), pause = () => { jeton.current++; noter({ joue: false }); };
  return html`<div class="pv" ref=${barre} hidden><b></b><span><i></i></span><small></small></div>
    <aside class="volet gauche palette-pieces"><h2>Raider cette base</h2><p class="petit doux">Avec les vrais points de vie et les vrais dégâts.</p>
      ${etat.joue ? html`<${Btn} k="p" i="arret" onClick=${pause}>Arrêter<//>` : html`<div class="pile" style="gap:8px"><${Btn} k="p" i="lecture" onClick=${() => relancer(false)}>${etat.fini === 'ok' ? 'Rejouer' : etat.casse ? 'Finir le raid' : 'Lancer le raid'}<//><${Btn} i="lecture" onClick=${() => relancer(true)}>Seulement par les portes<//></div>`}
      <div class="rangee ecart"><${Choix} label="Vitesse" v=${vite} set=${setVite} options=${[[1, '×1'], [2, '×2'], [5, '×5']]} /><${Btn} k="i" i=${muet ? 'muet' : 'sonore'} aria-label=${muet ? 'Remettre le son' : 'Couper le son'} aria-pressed=${muet} onClick=${() => setMuet(!muet)} /></div>
      <${Plier} titre="Tirer moi-même"><div class="tuiles">${D.explosifs.map(x => html`<button type="button" class="tuile" key=${x.id} aria-pressed=${arme === x.id} onClick=${() => setArme(x.id)}><${Objet} id=${x.id} t="38" /><small>${Maj(x.court)}</small></button>`)}</div><p class="petit doux">Choisis un explosif, puis clique sur une pièce de la base.</p><//>
      <${Plier} titre="Explosifs autorisés"><div class="puces">${D.explosifs.map(x => html`<button type="button" key=${x.id} aria-pressed=${permis.includes(x.id)} onClick=${() => setPermis(permis.includes(x.id) ? permis.filter(y => y !== x.id) : [...permis, x.id])}>${Maj(x.court)}</button>`)}</div><//></aside>
    <aside class="volet droite prix-base ouvert"><h3>Dépensé</h3><div class="gros">${nb(total)}<small>soufre</small></div>${Object.keys(etat.depense).length > 0 && html`<${Quantites} tas=${etat.depense} />`}
      <p>${etat.casse ? `${etat.casse} pièce${etat.casse > 1 ? 's' : ''} tombée${etat.casse > 1 ? 's' : ''}` : html`<span class="doux">Rien de cassé pour l'instant.</span>`}</p>
      ${etat.fini === 'ok' && html`<p class="bien"><b>Armoire atteinte.</b> ${total ? `Il a fallu ${nb(total)} de soufre.` : ''}</p>`}${etat.fini === 'rien' && html`<p class="att">Aucun chemin possible avec ces explosifs. Autorises-en d'autres, ou attaque sans passer par les portes.</p>`}${etat.fini === 'sanstc' && html`<p class="att">Il n'y a plus d'armoire à atteindre dans cette base.</p>`}
      <div class="actions-fiche"><${Btn} k="s" i="annuler" disabled=${!etat.casse && !total} onClick=${recommencer}>Reconstruire<//><${Btn} k=${`s ${coupe ? 'on' : ''}`} i="oeil" aria-pressed=${coupe} onClick=${() => { setCoupe(!coupe); vue.current.montrer({ niv: coupe ? 99 : 0 }); }}>Voir dedans<//></div>
      <p class="petit doux">Les dégâts de zone sur les pièces voisines ne sont pas comptés : un vrai raid peut coûter un peu moins.</p></aside>`;
}
const Maj = s => s[0].toUpperCase() + s.slice(1);
const plusPres = (de, a) => a + 2 * Math.PI * Math.round((de - a) / (2 * Math.PI));
