// Briques d'interface partagées par toutes les pages.
import { html, useEffect, useMemo, useRef, useState } from './lib/preact.js';
import I from './icones.js';
import { D, chercher, nomObjet } from './donnees.js';
import { basculerFavori, estFavori, useEtat } from './etat.js';

export * from './lib/preact.js';

/* ---------- Formats ---------- */
export const nb = (n, d = 0) => !Number.isFinite(n) ? '—' : n.toLocaleString('fr-FR', { maximumFractionDigits: d });
export function duree(s) {
  if (!Number.isFinite(s)) return '—';
  s = Math.round(s);
  const j = Math.floor(s / 86400), h = Math.floor(s % 86400 / 3600), m = Math.floor(s % 3600 / 60), r = s % 60;
  if (j) return `${j} j${h ? ` ${h} h` : ''}`;
  if (h) return `${h} h${m ? ` ${String(m).padStart(2, '0')}` : ''}`;
  if (m) return `${m} min${r ? ` ${String(r).padStart(2, '0')} s` : ''}`;
  return `${r} s`;
}
export const jour = d => new Date(d).toLocaleDateString('fr-FR', { day: 'numeric', month: 'long', year: 'numeric' });
export const ilya = d => { const s = (Date.now() - new Date(d)) / 1000; return s < 90 ? "à l'instant" : `il y a ${duree(s - s % (s > 86400 ? 86400 : s > 3600 ? 3600 : 60))}`; };
export const dans = d => { const s = (new Date(d) - Date.now()) / 1000; return s < 0 ? 'passé' : `dans ${duree(s - s % (s > 86400 ? 3600 : 60))}`; };
export const entier = (v, min = 0, max = 1e6) => Math.min(max, Math.max(min, Math.round(Number(String(v).replace(/\s/g, '').replace(',', '.')) || 0)));

/* ---------- Éléments ---------- */
export const Icone = ({ n, t = 20 }) => html`<svg class="ic" width=${t} height=${t} viewBox="0 0 24 24" aria-hidden="true"><path d=${I[n] || I.info} /></svg>`;

export const urlImage = (id, t) => `https://files.facepunch.com/rust/item/${id}_${t > 48 ? 256 : 64}.png`;
export function Objet({ id, t = 36 }) {
  const [ko, setKo] = useState(false);
  useEffect(() => setKo(false), [id]);
  const img = D.objets.get(id)?.img;
  return html`<span class="objet" style=${`width:${t}px;height:${t}px`}>${ko || img === 0 ? html`<${Icone} n="builds" t=${t * .6} />` : html`<img src=${urlImage(id, t)} alt="" loading="lazy" decoding="async" width=${t} height=${t} onError=${() => setKo(true)} />`}</span>`;
}
// Une ressource et sa quantité ; cliquable vers le wiki.
export const Qte = ({ id, n, d = 0, t = 28 }) => html`<a class="qte" href=${`#/wiki/${id}`} title=${nomObjet(id)}><${Objet} id=${id} t=${t} /><b>${nb(n, d)}</b><span>${nomObjet(id)}</span></a>`;
export const Quantites = ({ tas, d = 0, vide = 'Rien' }) => {
  const l = Object.entries(tas).filter(([, n]) => n > 0).sort((a, b) => b[1] - a[1]);
  return l.length ? html`<div class="qtes">${l.map(([id, n]) => html`<${Qte} key=${id} id=${id} n=${n} d=${d} />`)}</div>` : html`<p class="doux">${vide}</p>`;
};
export const Btn = ({ i, children, k = '', ...p }) => html`<button type="button" class=${`btn ${k}`} ...${p}>${i && html`<${Icone} n=${i} t="18" />`}${children && html`<span>${children}</span>`}</button>`;
export const Lien = ({ i, children, k = '', ...p }) => html`<a class=${`btn ${k}`} ...${p}>${i && html`<${Icone} n=${i} t="18" />`}<span>${children}</span></a>`;
export const Tag = ({ k = '', children }) => html`<span class=${`tag ${k}`}>${children}</span>`;
export const Acces = ({ c }) => html`<span class=${`acces ${c}`} title=${`Carte ${c}`}>${c}</span>`;
export const Vide = ({ i = 'info', titre, children }) => html`<div class="vide"><${Icone} n=${i} t="28" /><b>${titre}</b>${children && html`<div>${children}</div>`}</div>`;

export function Pas({ v, set, min = 0, max = 99999, label, pas = 1 }) {
  return html`<span class="pas"><button type="button" aria-label=${`Moins : ${label}`} disabled=${v <= min} onClick=${() => set(entier(v - pas, min, max))}>−</button><input inputmode="numeric" aria-label=${label} value=${v} onFocus=${e => e.target.select()} onChange=${e => { const n = entier(e.target.value, min, max); set(n); e.target.value = n; }} /><button type="button" aria-label=${`Plus : ${label}`} disabled=${v >= max} onClick=${() => set(entier(v + pas, min, max))}>+</button></span>`;
}
export const Choix = ({ v, set, options, label }) => html`<div class="choix" role="radiogroup" aria-label=${label}>${options.map(([k, t, aide]) => html`<button type="button" role="radio" key=${k} aria-checked=${v === k} title=${aide || null} onClick=${() => set(k)}>${t}</button>`)}</div>`;
export const Champ = ({ label, children, aide }) => html`<label class="champ"><span>${label}</span>${children}${aide && html`<small>${aide}</small>`}</label>`;
export const Case = ({ v, set, children }) => html`<label class="case"><input type="checkbox" checked=${v} onChange=${e => set(e.target.checked)} /><span>${children}</span></label>`;

export function Favori({ type, id }) {
  useEtat();
  const on = estFavori(type, id);
  return html`<button type="button" class=${`fav ${on ? 'on' : ''}`} aria-pressed=${on} aria-label=${on ? 'Retirer des favoris' : 'Ajouter aux favoris'} title=${on ? 'Retirer des favoris' : 'Ajouter aux favoris'} onClick=${e => { e.preventDefault(); e.stopPropagation(); basculerFavori(type, id); }}><${Icone} n="etoile" /></button>`;
}

export const Page = ({ titre, texte, actions, source, children, k = '' }) => html`<div class=${`page ${k}`}>
  <header class="tete"><div><h1>${titre}</h1>${texte && html`<p>${texte}</p>`}</div>${actions && html`<div class="actions">${actions}</div>`}</header>
  ${children}${source && html`<${Source} k=${source} />`}</div>`;
// Ce qui n'est pas indispensable reste plié : on l'ouvre si on en a besoin.
export const Plier = ({ titre, n, ouvert, children, k = '' }) => html`<details class=${`plier ${k}`} open=${ouvert}><summary><${Icone} n="chevron" t="16" /><span>${titre}</span>${n != null && html`<small>${n}</small>`}</summary><div>${children}</div></details>`;
export const Bloc = ({ titre, actions, children, k = '' }) => html`<section class=${`bloc ${k}`}>${titre && html`<header><h2>${titre}</h2>${actions}</header>`}${children}</section>`;

// D'où viennent les chiffres de la page.
export const ORIGINES = { officiel: 'Officiel', communautaire: 'Communautaire', serveur: 'Ton serveur', calcul: 'Calculé' };
export const Source = ({ k }) => { const s = D.sources[k]; return s && html`<a class="source" href="#/sources"><span class=${`orig ${s.type}`}>${ORIGINES[s.type]}</span>${s.nom}${s.date && html`, vérifié le ${jour(s.date)}`}</a>`; };

/* ---------- Choisir un élément dans une longue liste ---------- */
export function Chercher({ label, liste, onChoix, placeholder = 'Chercher…', image }) {
  const [q, setQ] = useState(''), [ouvert, setOuvert] = useState(false), [i, setI] = useState(0), boite = useRef(), champ = useRef();
  const r = useMemo(() => q.trim() ? chercher(q, liste).slice(0, 40) : liste.slice(0, 40), [q, liste]);
  useEffect(() => { const f = e => boite.current?.contains(e.target) || setOuvert(false); addEventListener('pointerdown', f); return () => removeEventListener('pointerdown', f); }, []);
  useEffect(() => { setI(0); }, [q]);
  useEffect(() => { ouvert && boite.current?.querySelector('[aria-selected=true]')?.scrollIntoView({ block: 'nearest' }); }, [i, ouvert]);
  const choisir = o => { onChoix(o.id); setQ(''); setOuvert(false); };
  const touche = e => {
    if (e.key === 'ArrowDown' || e.key === 'ArrowUp') { e.preventDefault(); setOuvert(true); setI((i + (e.key === 'ArrowDown' ? 1 : r.length - 1)) % Math.max(1, r.length)); }
    else if (e.key === 'Enter' && ouvert && r[i]) { e.preventDefault(); choisir(r[i]); } else if (e.key === 'Escape') setOuvert(false);
  };
  return html`<div class="chercher" ref=${boite}><${Icone} n="recherche" t="18" /><input ref=${champ} type="text" role="combobox" aria-expanded=${ouvert} aria-label=${label} autocomplete="off" placeholder=${placeholder} value=${q} onFocus=${() => setOuvert(true)} onClick=${() => setOuvert(true)} onInput=${e => { setQ(e.target.value); setOuvert(true); }} onKeyDown=${touche} />
    ${ouvert && html`<ul role="listbox">${r.map((o, k) => html`<li role="option" key=${o.id} aria-selected=${k === i} onPointerEnter=${() => setI(k)} onClick=${() => choisir(o)}>${image ? image(o) : html`<${Objet} id=${o.id} t="30" />`}<span>${o.nom}</span>${o.sous && html`<small>${o.sous}</small>`}</li>`)}${!r.length && html`<li class="rien">Aucun résultat</li>`}</ul>`}</div>`;
}

/* ---------- Messages courts ---------- */
let montrer = () => {};
export const annoncer = (t, k = '') => montrer({ t, k, n: Date.now() });
export function Annonces() {
  const [m, setM] = useState(null);
  montrer = setM;
  useEffect(() => { if (!m) return; const t = setTimeout(() => setM(null), m.k === 'ko' ? 7000 : 3200); return () => clearTimeout(t); }, [m]);
  return html`<div class="annonces" role="status" aria-live="polite">${m && html`<div class=${`annonce ${m.k}`} key=${m.n}><${Icone} n=${m.k === 'ko' ? 'alerte' : 'ok'} t="18" />${m.t}</div>`}</div>`;
}
export async function copier(texte, message = 'Copié') {
  try { await navigator.clipboard.writeText(texte); annoncer(message); } catch { annoncer('Copie refusée par le navigateur', 'ko'); }
}
export function telecharger(nom, contenu, type = 'application/json') {
  const a = Object.assign(document.createElement('a'), { href: URL.createObjectURL(new Blob([contenu], { type })), download: nom });
  a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
