import { html, useEffect, useMemo, useState, Icone, Objet, Page, Bloc, Lien, Tag, Quantites, Favori, Vide, nb } from '../ui.js';
import { chercher, D } from '../donnees.js';
import { useEtat, vu } from '../etat.js';
import { decomposer, recycler } from '../calculs.js';
import { poste, temps } from './fabrication.js';

const PAR_PAGE = 96;
const Etagere = ({ l }) => html`<ul class="etagere petite">${l.map(id => html`<li key=${id}><a href=${`#/wiki/${id}`} title=${D.objets.get(id).nom}><${Objet} id=${id} t="48" /><span>${D.objets.get(id).nom}</span></a></li>`)}</ul>`;
let filtre = { q: '', cat: '' };   // gardé quand on revient d'une fiche

export default function Wiki({ id }) { return id ? html`<${Fiche} key=${id} id=${id} />` : html`<${Liste} />`; }

function Liste() {
  const e = useEtat(), [f, setF] = useState(filtre), [n, setN] = useState(PAR_PAGE);
  useEffect(() => { filtre = f; setN(PAR_PAGE); }, [f]);
  const base = useMemo(() => D.listeObjets.filter(x => !f.cat || (f.cat === 'favoris' ? e.favoris.objets.includes(x.id) : D.objets.get(x.id).cat === f.cat)), [f.cat, e.favoris.objets.length]), l = f.q.trim() ? chercher(f.q, base) : base;
  return html`<${Page} titre="Wiki" texte="Chaque objet du jeu, avec sa recette, ce qu'il rend au recycleur et à quoi il sert." source="objets">
    <div class="filtres"><div class="chercher"><${Icone} n="recherche" t="18" /><input type="search" aria-label="Chercher un objet" placeholder="Nom français ou anglais" value=${f.q} onInput=${x => setF({ ...f, q: x.target.value })} /></div>
      <div class="puces" role="group" aria-label="Catégorie">${[['', 'Tout'], ['favoris', 'Favoris'], ...Object.entries(D.categories)].map(([k, t]) => html`<button type="button" aria-pressed=${f.cat === k} onClick=${() => setF({ ...f, cat: k })}>${t}</button>`)}</div></div>
    ${l.length ? html`<p class="petit doux" role="status">${nb(l.length)} objet${l.length > 1 ? 's' : ''}</p><ul class="etagere">${l.slice(0, n).map(x => html`<li key=${x.id}><a href=${`#/wiki/${x.id}`}><${Objet} id=${x.id} t="72" /><span>${x.nom}</span></a></li>`)}</ul>${l.length > n && html`<button type="button" class="btn" style="margin:20px auto;display:flex" onClick=${() => setN(n + PAR_PAGE)}>Afficher la suite</button>`}`
      : html`<${Vide} i=${f.cat === 'favoris' && !f.q ? 'etoile' : 'recherche'} titre=${f.cat === 'favoris' && !f.q ? "Aucun favori pour l'instant" : 'Aucun objet trouvé'}>${f.cat === 'favoris' && !f.q ? "Touche l'étoile sur une fiche pour la retrouver ici." : 'Essaie un autre mot, ou enlève la catégorie.'}<//>`}<//>`;
}

function Fiche({ id }) {
  useEtat();
  const o = D.objets.get(id);
  useEffect(() => { if (o) { vu('objet', id); document.title = `${o.nom} · Rust Companion`; } }, [id]);
  const cherche = fn => D.listeObjets.map(x => x.id).filter(x => fn(D.objets.get(x)));
  const [usages, va] = useMemo(() => [cherche(x => x.fab?.i[id]), cherche(x => x.avec?.includes(id))], [id]);
  if (!o) return html`<${Page} titre="Objet introuvable"><${Lien} href="#/wiki">Retour au wiki<//><//>`;
  const f = o.fab, base = f && decomposer(D.objets, { [id]: f.n || 1 }, new Set([...D.matieres].filter(x => x !== id))).base, S = D.structures.find(s => s.objet === id), infos = Object.entries(o.infos || {});
  const direct = f && JSON.stringify(Object.keys(base).sort()) === JSON.stringify(Object.keys(f.i).sort());
  const gauche = f || o.rec || usages.length || (o.avec || va).length;   // rien à gauche : une seule colonne
  return html`<div class="page fiche"><a class="retour" href="#/wiki"><${Icone} n="chevron" t="18" />Wiki</a>
    <header class="entete"><div class="photo"><${Objet} id=${id} t="150" /></div><div class="mil"><div class="rangee"><h1>${o.nom}</h1><${Favori} type="objets" id=${id} /></div><p class="doux">${o.en !== o.nom ? o.en : ''}</p><div class="rangee" style="margin:12px 0">${o.cat && html`<${Tag}>${D.categories[o.cat]}<//>`}${f && (f.e > 0 || f.st) && html`<${Tag}>${poste(f)}<//>`}${o.pile > 1 && html`<${Tag}>Pile de ${nb(o.pile)}<//>`}${o.note && html`<${Tag}>${o.note}<//>`}</div>${o.desc && html`<p class="desc">${o.desc}</p>`}${(o.alerte || o.neuf) && html`<div class="note att" style="margin-top:14px"><${Icone} n="alerte" /><span>${o.alerte || "Le wiki officiel n'a pas encore de fiche pour cet objet : ce qui manque ici n'est pas publié."}</span></div>`}
      <div class="actions" style="margin-top:16px">${f && html`<${Lien} k="p" i="fabrication" href=${`#/fabrication/${id}`}>Calculer la fabrication<//>`}${o.rec && html`<${Lien} i="recyclage" href=${`#/recyclage/${id}`}>Recycler<//>`}${(o.arme || o.armure) && html`<${Lien} i="comparer" href=${`#/comparer/${id}`}>Comparer<//>`}</div></div></header>
    <div class=${gauche ? 'deux' : 'seule'}><div>
      ${f && html`<${Bloc} titre=${f.n > 1 ? `Recette pour ${f.n}` : 'Recette'}><${Quantites} tas=${f.i} /><p class="petit doux" style="margin-top:10px">${poste(f)}, ${temps(f)}.</p>${!direct && html`<h3 style="margin:18px 0 10px">Matières de base</h3><${Quantites} tas=${base} />`}<//>`}
      ${o.rec && html`<${Bloc} titre="Au recycleur"><div class="defile"><table class="tab"><tbody>${D.jeu.recycleurs.map(r => html`<tr><td style="width:90px"><span class="qte"><i class="pastille" style=${`background:${r.coul}`}></i><span>${Math.round(r.taux * 100)} %</span></span></td><td><${Quantites} tas=${recycler(o, 1, r.taux)} d=${1} vide="Rien" /></td></tr>`)}</tbody></table></div><//>`}
      ${usages.length > 0 && html`<${Bloc} titre="Sert à fabriquer"><${Etagere} l=${usages} /><//>`}
      ${(o.avec || va).length > 0 && html`<${Bloc} titre=${o.avec ? 'Munitions et accessoires' : 'Pour ces armes'}><${Etagere} l=${o.avec || va} /><//>`}
    </div><div>
      ${infos.length > 0 && html`<${Bloc} titre="Caractéristiques"><table class="tab"><tbody>${infos.map(([k, v]) => html`<tr><td class="doux">${k}</td><td class="d"><b>${v}</b></td></tr>`)}</tbody></table><//>`}
      ${S && html`<${Bloc} titre="Pour la casser"><table class="tab"><tbody>${D.explosifs.filter(x => S.d[x.id] > 0).map(x => html`<tr><td><span class="qte"><${Objet} id=${x.id} t="28" /><span>${x.nom}</span></span></td><td class="d"><b>${Math.ceil(S.pv / S.d[x.id] - 1e-9)}</b></td></tr>`)}</tbody></table><${Lien} k="n" i="raid" href="#/raid">Ouvrir le calcul de raid<//><//>`}
      ${o.trouve?.length > 0 && html`<${Bloc} titre="Où en trouver"><table class="tab"><tbody>${o.trouve.map(t => { const [lieu, combien, chance] = [t].flat(); return html`<tr><td>${lieu}</td><td class="d doux">${combien && `× ${combien}`}</td><td class="d">${chance && html`<b>${nb(chance, 1)} %</b>`}</td></tr>`; })}</tbody></table>${o.trouve.some(t => t[2] > 0) && html`<p class="petit doux" style="margin-top:10px">Chance d'en trouver dans une caisse, d'après le wiki officiel de février 2026.</p>`}<//>`}
      ${o.page && html`<a class="source" href=${o.page} target="_blank" rel="noopener"><span class="orig officiel">Officiel</span>Page du wiki Facepunch</a>`}
    </div></div></div>`;
}
