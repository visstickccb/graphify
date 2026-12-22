import { html, useState, Icone, Page, Bloc, Btn, Champ, Vide, copier } from '../ui.js';
import { chercher, D } from '../donnees.js';

export default function Commandes() {
  const [q, setQ] = useState(''), [touche, setTouche] = useState('f2'), [cmd, setCmd] = useState('');
  const l = D.commandes.map(c => ({ ...c, id: c.c, nom: c.t, alias: c.c + ' ' + c.g })), r = q.trim() ? chercher(q, l) : l, groupes = [...new Set(r.map(c => c.g))];
  // Le jeu veut des guillemets autour de l'action, sauf si elle en contient déjà.
  const bind = `bind ${touche.trim() || 'f2'} ${cmd.includes('"') ? cmd.trim() : `"${cmd.trim()}"`}`;
  return html`<${Page} titre="Commandes" texte="Ouvre la console avec F1, colle, et valide. Ce sont les commandes du jeu lui-même." source="commandes">
    <div class="deux"><div><div class="chercher bloc"><${Icone} n="recherche" t="18" /><input type="search" aria-label="Chercher une commande" placeholder="fps, réticule, serveur…" value=${q} onInput=${x => setQ(x.target.value)} /></div>
      ${groupes.map(g => html`<${Bloc} titre=${g}><div class="liste">${r.filter(c => c.g === g).map(c => html`<div key=${c.c}><div class="mil"><code>${c.c}</code><small>${c.t}</small></div><${Btn} k="n s i" i="copier" aria-label=${`Copier ${c.c}`} title="Copier" onClick=${() => copier(c.c, 'Commande copiée')} /></div>`)}</div><//>`)}
      ${!r.length && html`<${Vide} i="recherche" titre="Aucune commande trouvée" />`}</div>
      <div class="colle"><div class="boite pile"><h3>Créer un raccourci</h3><${Champ} label="Touche"><input type="text" value=${touche} maxlength="20" onInput=${x => setTouche(x.target.value)} /><//><${Champ} label="Ce qu'elle fait"><select value=${cmd} onChange=${x => setCmd(x.target.value)}><option value="">Choisis une action</option>${D.commandes.filter(c => c.b).map(c => html`<option value=${c.b} selected=${cmd === c.b}>${c.t}</option>`)}</select><//>
        <${Champ} label="Ou ta propre commande"><input type="text" value=${cmd} spellcheck="false" onInput=${x => setCmd(x.target.value)} /><//>${cmd.trim() && html`<code class="rendu">${bind}</code><${Btn} k="p" i="copier" onClick=${() => copier(bind, 'Raccourci copié : colle-le dans la console')}>Copier<//>`}<p class="petit doux">Pour l'enlever : bind ${touche.trim() || 'f2'} ""</p></div></div></div><//>`;
}
