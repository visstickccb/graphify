import { html, useState, Icone, Page, Bloc, Btn, Case, Vide, copier } from '../ui.js';
import { D, nomObjet } from '../donnees.js';
import { maj, useEtat } from '../etat.js';

const PLAN = [
  ['Repérer', ["Compter les portes et noter leur type", "Repérer l'armoire probable et les pièces à coffres", 'Chercher les tourelles, les pièges et les SAM', "Vérifier qui est connecté et depuis quand", 'Choisir le chemin le moins cher']],
  ['Préparer', ['Explosifs, avec 10 à 20 % de marge', 'Munitions et armes de rechange', 'Soins pour tout le monde', 'Échelles, bois et pierre pour construire sur place', "Une armoire à poser pour bloquer leurs réparations", 'Marteau et plan de construction', 'Sacs de couchage posés près de la cible', "Coffres pour rapatrier le butin"]],
  ["Répartir les rôles", ['Un joueur pose les explosifs', 'Un ou deux joueurs couvrent dehors', 'Un joueur trie et transporte', 'Un chemin de repli décidé à l’avance']],
  ['Juste après', ['Murer ou refermer la base prise', "Prendre l'armoire et retirer les autorisations", 'Ramener le butin en plusieurs trajets', 'Ramasser tes sacs de couchage']],
];

export default function Checklist() {
  const e = useEtat(), { coches, ajouts } = e.checklist, [t, setT] = useState('');
  const tous = [...PLAN.flatMap(p => p[1]), ...ajouts], n = tous.filter(x => coches[x]).length;
  const cocher = (x, v) => maj(y => { v ? y.checklist.coches[x] = 1 : delete y.checklist.coches[x]; });
  const chemin = e.raid.chemin.map(l => ({ ...l, s: D.structures.find(s => s.id === l.id) })).filter(l => l.s);
  return html`<${Page} titre="Checklist de raid" texte="Coche au fur et à mesure. Tout reste enregistré, même si tu fermes l'appli." actions=${html`<${Btn} i="copier" onClick=${() => copier(PLAN.map(([g, l]) => `${g}\n${l.map(x => `${coches[x] ? '✓' : '–'} ${x}`).join('\n')}`).join('\n\n') + (ajouts.length ? `\n\nEn plus\n${ajouts.map(x => `${coches[x] ? '✓' : '–'} ${x}`).join('\n')}` : ''), 'Checklist copiée')}>Copier<//><${Btn} k="n" disabled=${!n} onClick=${() => maj(x => { x.checklist.coches = {}; })}>Tout décocher<//>`}>
    <div class="rangee ecart"><b>${n} sur ${tous.length}</b></div><div class="jauge" style="margin:10px 0 28px"><i style=${`width:${n / tous.length * 100}%`}></i></div>
    <div class="grille2">${PLAN.map(([g, l]) => html`<${Bloc} titre=${g}>${l.map(x => html`<${Case} key=${x} v=${!!coches[x]} set=${v => cocher(x, v)}>${x}<//>`)}${g === 'Préparer' && chemin.length > 0 && html`<a class="note" href="#/raid" style="margin-top:12px"><${Icone} n="raid" /><span>Ton calcul de raid : ${chemin.map(l => `${l.n}× ${l.s.nom.toLowerCase()}`).join(', ')}.</span></a>`}<//>`)}
      <${Bloc} titre="Tes ajouts">${ajouts.map(x => html`<div class="rangee ecart" key=${x}><${Case} v=${!!coches[x]} set=${v => cocher(x, v)}>${x}<//><${Btn} k="n s i" i="croix" aria-label=${`Retirer ${x}`} onClick=${() => maj(y => { y.checklist.ajouts = ajouts.filter(z => z !== x); delete y.checklist.coches[x]; })} /></div>`)}
        <form class="rangee" onSubmit=${ev => { ev.preventDefault(); const v = t.trim(); if (v && !tous.includes(v)) maj(y => { y.checklist.ajouts.push(v); }); setT(''); }}><input type="text" maxlength="120" aria-label="Ajouter une étape" placeholder="Ajouter une étape" value=${t} onInput=${x => setT(x.target.value)} style="flex:1" /><${Btn} type="submit">Ajouter<//></form><//></div><//>`;
}
