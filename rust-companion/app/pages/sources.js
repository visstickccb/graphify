import { html, useRef, useState, Icone, Page, Bloc, Btn, ORIGINES, annoncer, jour, telecharger } from '../ui.js';
import { D } from '../donnees.js';
import { restaurer, sauvegarde } from '../etat.js';

export default function Sources() {
  const f = useRef(), [sur, setSur] = useState(false);
  const lire = async x => { if (!x) return; try { restaurer(await x.text()); annoncer('Sauvegarde restaurée'); } catch (e) { annoncer(e instanceof SyntaxError ? "Ce fichier n'est pas une sauvegarde Rust Companion" : e.message, 'ko'); } };
  return html`<${Page} titre="Sources des données" texte="Chaque chiffre de l'appli vient de quelque part. S'il manque, on te le dit au lieu de l'inventer.">
    <div class="note bloc"><${Icone} n="info" /><span>Données à jour au ${jour(D.version.date)}, mise à jour du jeu « ${D.version.patch} ».</span></div>
    <div class="deux"><div><${Bloc}><div class="defile"><table class="tab"><thead><tr><th>Données</th><th class="d">Origine et date</th></tr></thead><tbody>${Object.values(D.sources).map(s => html`<tr><td>${s.url ? html`<a class="souligne" href=${s.url} target="_blank" rel="noopener">${s.nom}</a>` : s.nom}${s.quoi && html`<small class="doux" style="display:block">${s.quoi}</small>`}</td><td class="d fixe"><span class=${`orig ${s.type}`}>${ORIGINES[s.type]}</span><small class="doux" style="display:block;margin-top:5px">${s.date ? jour(s.date) : ''}</small></td></tr>`)}</tbody></table></div><//>
      ${D.manques.length > 0 && html`<${Bloc} titre="Ce qui n'est pas disponible"><ul class="puce">${D.manques.map(m => html`<li>${m}</li>`)}</ul><//>`}</div>
      <div class="colle"><div class="boite pile"><h3>Tes données</h3><p class="petit doux">Serveurs, marqueurs, favoris et objectifs restent sur cet appareil. Fais une sauvegarde pour les retrouver ailleurs.</p><${Btn} i="copier" onClick=${() => telecharger(`rust-companion-${new Date().toISOString().slice(0, 10)}.json`, sauvegarde())}>Télécharger une sauvegarde<//><input ref=${f} type="file" accept=".json,application/json" hidden onChange=${x => { lire(x.target.files[0]); x.target.value = ''; }} /><${Btn} i="importer" onClick=${() => f.current.click()}>Restaurer une sauvegarde<//>
        <hr />${sur ? html`<p>Tout effacer sur cet appareil ?</p><div class="rangee"><${Btn} k="danger" onClick=${() => { localStorage.clear(); indexedDB.deleteDatabase('rust-companion'); location.href = '/'; }}>Tout effacer<//><${Btn} k="n" onClick=${() => setSur(false)}>Garder<//></div>` : html`<${Btn} k="n" i="corbeille" onClick=${() => setSur(true)}>Effacer mes données<//>`}
        <hr /><p class="petit doux">Rust Companion est un projet de joueur. Il n'est ni affilié à Facepunch Studios, ni approuvé par eux. Rust et les images des objets appartiennent à Facepunch Studios.</p></div></div></div><//>`;
}
