import { html, useEffect, useMemo, useRef, useState, Icone, Objet, Page, Bloc, Btn, Lien, Tag, Choix, Plier, Quantites, Vide, nb } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, taux, useEtat } from '../etat.js';
import { entretien, melange, plafond, soufreUnite } from '../calculs.js';
import { chemin, pieces } from '../plan.js';
import { creerVue, piloter } from '../plan3d.js';
import { ajouterAuFarm, coutPlan, lignesEntretien } from '../suivi.js';

const joueurs = b => `${b.joueurs[0]} à ${b.joueurs[1]} joueurs`;
const hauteur = b => Math.max(...pieces(b).filter(p => p.t !== 'sol').map(p => p.niv));

/* Prix en soufre pour casser une pièce du plan, avec les données de raid de l'appli. */
const structure = id => D.structures.find(x => x.id === id || x.objet === id);
export function cheminsRaid(b) {
  const soufre = Object.fromEntries(D.explosifs.map(x => [x.id, soufreUnite(D.objets, x.id) || Infinity])), memo = {};
  const prix = id => memo[id] ??= (structure(id) && melange(structure(id), D.explosifs.map(x => x.id), x => soufre[x])?.cout) ?? Infinity;
  return { tout: chemin(b, prix), portes: chemin(b, id => structure(id)?.objet ? prix(id) : Infinity) };
}
const nomPiece = id => (structure(id)?.nom || nomObjet(id)).toLowerCase();

let atelier;
const vignettes = {};
export function vignette(b) {
  if (vignettes[b.id]) return vignettes[b.id];
  atelier ??= creerVue(document.createElement('canvas'), { photo: [640, 420] }) || false;
  if (!atelier) return null;
  atelier.charger(b); Object.assign(atelier.v, { niv: hauteur(b), tour: .6, haut: .6 }); atelier.dessiner();
  return vignettes[b.id] = atelier.canvas.toDataURL('image/webp', .9);
}

export default function Builds({ id }) { useEffect(() => { if (!id) location.replace('#/atelier'); }, [id]); return id && html`<${Fiche} key=${id} id=${id} />`; }

function Fiche({ id }) {
  useEtat();
  const b = D.builds.find(x => x.id === id), [etape, setEtape] = useState(b ? b.etapes.length - 1 : 0), [guide, setGuide] = useState(false);
  useEffect(() => { if (b) document.title = `${b.nom} · VX Roam`; }, [id]);
  const infos = useMemo(() => b && ({ cout: coutPlan(b.compte), ...cheminsRaid(b) }), [id]);
  if (!b) return html`<${Page} titre="Plan introuvable"><${Lien} href="#/atelier">Retour aux bases<//><//>`;
  const { tout, portes, cout } = infos, upk = entretien(lignesEntretien(b.compte), { joueurs: b.joueurs[1], echelle: taux().entretien });
  const aller = i => { setEtape(i); setGuide(true); };
  const compter = c => Object.entries(c.casse.reduce((r, p) => (r[p] = (r[p] || 0) + 1, r), {})).map(([p, n]) => `${n} × ${nomPiece(p)}`).join(', ');
  const versRaid = c => { maj(x => { x.raid.chemin = []; for (const p of c.casse) { const s = structure(p), l = x.raid.chemin.find(y => y.id === s.id); l ? l.n++ : x.raid.chemin.push({ id: s.id, n: 1 }); } }); location.hash = '#/raid'; };
  const versEntretien = () => { maj(x => { x.base.plan = { ...b.compte }; x.base.joueurs = b.joueurs[1]; }); location.hash = '#/entretien'; };
  const arrondi = t => Object.fromEntries(Object.entries(t).map(([k, q]) => [k, plafond(q)]));
  return html`<div class="page fiche"><a class="retour" href="#/atelier"><${Icone} n="chevron" t="18" />Bases</a>
    <header class="tete"><div><h1>${b.nom}</h1><p>${b.texte}</p><div class="rangee" style="margin-top:12px"><${Tag} k="vif">${joueurs(b)}<//></div></div><div class="rangee"><${Lien} k="p" i="raid" href=${`#/atelier/plan-${b.id}?raid`}>La raider<//><${Lien} i="atelier" href=${`#/atelier/plan-${b.id}`}>La modifier<//></div></header>
    <div class="atelier"><${Vue3D} b=${b} etape=${etape} guide=${guide} /><div class="suivi-etapes"><div class="rangee ecart"><h2>Étape ${etape + 1} sur ${b.etapes.length}</h2><div class="rangee" style="gap:6px"><${Btn} k="i tourne" i="chevron" aria-label="Étape précédente" disabled=${!etape} onClick=${() => aller(etape - 1)} /><${Btn} k="i" i="chevron" aria-label="Étape suivante" disabled=${etape === b.etapes.length - 1} onClick=${() => aller(etape + 1)} /></div></div>
      <ol>${b.etapes.map((x, i) => html`<li key=${i} class=${i === etape ? 'ici' : i < etape ? 'faite' : ''}><button type="button" aria-current=${i === etape ? 'step' : null} onClick=${() => aller(i)}><i>${i + 1}</i><span><b>${x.t}</b>${i === etape && html`<small>${x.d}</small>`}</span></button></li>`)}</ol></div></div>
    <div class="deux"><div>
      <${Bloc} titre="Ce qu'il faut réunir" actions=${html`<${Btn} k="s" i="farm" onClick=${() => ajouterAuFarm(cout)}>Mettre dans ma liste de farm<//>`}><${Quantites} tas=${arrondi(cout)} /><//>
      <${Plier} titre="Points forts et points faibles"><ul class="puce plus">${b.forces.map(t => html`<li>${t}</li>`)}</ul><ul class="puce moins">${b.faiblesses.map(t => html`<li>${t}</li>`)}</ul><//>
      <${Plier} titre="Pour aller plus loin"><ul class="puce">${b.ameliorations.map(t => html`<li>${t}</li>`)}</ul><//>
      <${Plier} titre="Liste des pièces"><p class="petit doux">Le total compte la pose en paille. Portes, armoire et mobilier au prix de fabrication, sans les serrures.</p><table class="tab"><tbody>${Object.entries(b.compte).map(([k, n]) => { const [i, m] = k.split(':'), x = D.jeu.blocs.find(y => y.id === i); return html`<tr key=${k}><td>${m ? `${x?.nom || i}, ${D.jeu.materiaux.find(y => y.id === m).nom.toLowerCase()}` : html`<a class="qte" href=${`#/wiki/${i}`}><${Objet} id=${i} t="26" /><span>${nomObjet(i)}</span></a>`}</td><td class="d"><b>${n}</b></td></tr>`; })}</tbody></table><//>
    </div><div class="colle"><div class="boite pile">
      <h3>La raider coûte</h3>${tout && Number.isFinite(tout.cout) ? html`<div><div class="gros">${nb(tout.cout)}<small>soufre</small></div><p class="petit doux">Au plus court : ${compter(tout)}.${portes && Number.isFinite(portes.cout) ? ` Par les portes : ${nb(portes.cout)}.` : " Aucune porte ne mène à l'armoire."}</p></div><${Btn} k="s" i="raid" onClick=${() => versRaid(tout)}>Voir le détail<//>` : html`<p class="doux">Données de raid indisponibles.</p>`}
      <${Plier} titre="Entretien par jour"><${Quantites} tas=${arrondi(upk.jour)} /><p class="petit doux">Pour ${b.joueurs[1]} joueurs autorisés.</p><${Btn} k="s" i="entretien" onClick=${versEntretien}>Ajuster<//><//>
    </div></div></div><p class="petit doux">Essaie-la sur un serveur de construction avant ton wipe : un terrain en pente peut décaler certaines pièces.</p></div>`;
}

function Vue3D({ b, etape, guide }) {
  const c = useRef(), vue = useRef(), pilote = useRef(), haut = hauteur(b), [niv, setNiv] = useState(99), [ko, setKo] = useState(false);
  useEffect(() => {
    const v = vue.current = creerVue(c.current); if (!v) return setKo(true);
    v.charger(b); pilote.current = piloter(v);
    return () => { pilote.current.fin(); v.detruire(); };
  }, [b.id]);
  useEffect(() => { vue.current?.montrer({ etape, niv, seul: guide ? 1 : 0 }); }, [etape, niv, guide]);
  const zoom = k => pilote.current.zoomer(k);
  if (ko) return html`<div class="vue3d"><${Vide} i="builds" titre="La 3D n'est pas disponible">Ton navigateur bloque WebGL. Les étapes à côté restent complètes.<//></div>`;
  return html`<div class="vue3d"><canvas ref=${c} tabindex="0" role="img" aria-label=${`Plan en 3D : ${b.nom}. Flèches pour tourner.`}></canvas>
    <div class="niveaux"><${Choix} label="Étage visible" v=${niv} set=${setNiv} options=${[[99, 'Tout'], ...[...Array(haut + 1)].map((_, i) => [i, i ? `Étage ${i}` : 'Bas'])]} /></div>
    <div class="zoom"><button type="button" aria-label="Zoomer" onClick=${() => zoom(1.25)}><${Icone} n="plus" /></button><button type="button" aria-label="Dézoomer" onClick=${() => zoom(.8)}><${Icone} n="moins" /></button></div></div>`;
}
