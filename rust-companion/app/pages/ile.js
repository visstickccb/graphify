import { html, useEffect, useRef, useState, Icone, Btn, annoncer, nb } from '../ui.js';
import { creerIle } from '../ile3d.js';
import { grille } from '../calculs.js';
import { assise, emprise, lisible } from '../construire.js';
import { maillage } from '../plan3d.js';
import { BIOMES } from '../terrain.js';
import ICONES from '../icones.js';

const veut = q => matchMedia(q).matches, PX = 4.2, ROSE = { 0: 'N', 45: 'NE', 90: 'E', 135: 'SE', 180: 'S', 225: 'SO', 270: 'O', 315: 'NO' };
const heureTexte = h => `${Math.floor(h)} h ${String(Math.round(h % 1 * 60) % 60).padStart(2, '0')}`;
const RANG = { ping: 10, moi: 9, choix: 8, grand: 6, sur: 5, moyen: 4, mer: 3, carriere: 2, route: 2, tunnel: 1, grotte: 0, nature: 0 };

/* L'île en 3D. etiquettes : [{ cle, x, z, nom, ic, k (famille, « moi » ou « choix »), c, n, clic }]. */
export default function Ile({ c, relief, depart, bases, etiquettes, choisi, trajet, curseur, marges, calque, metro, quadrillage, surClic, surPos, surMode, surPanne, surPhoto, api }) {
  const toile = useRef(), couche = useRef(), rose = useRef(), infos = useRef(), ile = useRef(), marques = useRef([]), clic = useRef(), amis = useRef(new Map()), foule = useRef();
  const [pret, setPret] = useState(false), [mode, setMode] = useState('survol'), [heure, setHeure] = useState(9.5), [vite, setVite] = useState(1), tactile = veut('(pointer: coarse)');
  clic.current = surClic;

  // Place les noms à chaque image : devant, visibles, et sans se chevaucher.
  const placer = i => {
    const marche = i.mode === 'marche', L = toile.current.clientWidth, H = toile.current.clientHeight, pris = [], [ox, , oz] = i.oeil, loin = marche ? 0 : i.cam.d;
    if (rose.current) rose.current.style.transform = `translateX(${-(i.cap + 180) * PX}px)`;
    if (infos.current) infos.current.textContent = `${grille(ox, oz, c.taille) || 'Au large'}, ${nb(Math.max(0, i.alt(ox, oz)))} m d'altitude, ${BIOMES[i.climat] || ''}`;
    const vus = [];
    for (const m of marques.current) {
      const d = Math.hypot(m.x - ox, m.z - oz), r = RANG[m.k] ?? 0;
      m.d = d; m.p = null;
      if (marche ? d > (r > 7 ? 1e9 : r > 5 ? 2600 : r > 3 ? 1500 : 700) || d < 6 : r < (loin > 3400 ? 5 : loin > 1900 ? 3 : loin > 1000 ? 1 : 0)) continue;
      const y = m.y + (marche ? 14 + d * .05 : r > 5 ? 60 : 34), p = i.projeter(m.x, y, m.z);
      if (!p || p[0] < -40 || p[0] > L + 40 || p[1] < 122 || p[1] > H + 10) continue;
      const g = i.projeter(m.x, m.y, m.z); m.h = Math.max(0, Math.min(140, (g ? g[1] : p[1]) - p[1])); m.p = p; vus.push([r + (m.cle === choisiRef.current ? 20 : 0) - d / 1e5, m]);
    }
    for (const [, m] of vus.sort((a, b) => b[0] - a[0])) {
      const l = m.l / 2 + 4, [x, y] = m.p;
      if (i.cache(m.x, m.y + (marche ? 16 : 44), m.z) && (RANG[m.k] ?? 0) < 9 || pris.some(q => Math.abs(q[0] - x) < q[2] + l && Math.abs(q[1] - y) < 40)) { m.p = null; continue; }
      pris.push([x, y, l]);
    }
    for (const m of marques.current) {
      const on = !!m.p; if (m.on !== on) { m.el.classList.toggle('hors', !on); m.on = on; }
      if (!on) continue;
      m.el.style.transform = `translate(${m.p[0].toFixed(1)}px,${m.p[1].toFixed(1)}px) translate(-50%,-100%)`; m.el.style.setProperty('--h', `${m.h.toFixed(0)}px`);
      if (marche !== m.marche || marche && Math.abs((m.dit || 0) - m.d) > 5) { m.petit.textContent = marche ? (m.d < 995 ? `${Math.round(m.d / 5) * 5} m` : `${nb(m.d / 1000, 1)} km`) : m.n || ''; m.marche = marche; m.dit = m.d; m.l = m.el.offsetWidth; }
    }
  };
  // Les pointeurs des coéquipiers glissent tout seuls : inutile de redessiner l'île pour eux.
  const placerAmis = (i, doux) => { for (const a of amis.current.values()) { const p = i.projeter(a.x, a.y, a.z); a.el.style.transition = doux ? 'transform 340ms linear' : 'none'; a.el.classList.toggle('hors', !p); if (p) a.el.style.transform = `translate(${p[0].toFixed(1)}px,${p[1].toFixed(1)}px)`; } };
  const choisiRef = useRef(); choisiRef.current = choisi;

  useEffect(() => {
    let vivant = true;
    creerIle(toile.current, c, { relief, leger: tactile || navigator.deviceMemory < 4, calme: veut('(prefers-reduced-motion: reduce)'), surVue: i => { placer(i); placerAmis(i); }, surClic: (p, bouton) => p && clic.current(p, bouton), surPanne: () => surPanne('La 3D s’est arrêtée : la carte graphique était trop occupée.') }).then(i => {
      if (!vivant) return i.detruire();
      ile.current = i; api.current = i; i.lumiere(heure); setPret(true);
      const { marcher, survoler } = i; i.marcher = (...a) => { setMode('marche'); surMode('marche'); marcher(...a); }; i.survoler = (...a) => { setMode('survol'); surMode('survol'); survoler(...a); };
      // v : { x, z, nom, c }. Sans rien, tout le monde s'en va.
      i.ami = (q, v) => {
        if (!q) { amis.current.clear(); foule.current.textContent = ''; return; }
        let a = amis.current.get(q); if (!a) { const el = document.createElement('div'); el.className = 'ami'; el.dataset.q = q; el.append(document.createElement('b')); foule.current.append(el); amis.current.set(q, a = { el }); }
        Object.assign(a, { x: v.x, y: Math.max(0, i.alt(v.x, v.z)) + 1, z: v.z }); a.el.style.setProperty('--c', v.c); a.el.firstChild.textContent = v.nom; placerAmis(i, true);
      };
      depart ? i.marcher(depart.x, depart.z) : i.entree(() => i.photo().then(b => b && surPhoto(b)));
    }, x => vivant && surPanne(x.message));
    const esc = e => { if (e.key === 'Escape' && ile.current?.mode === 'marche' && !document.pointerLockElement) { e.stopPropagation(); ile.current.survoler(); } };
    addEventListener('keydown', esc, true);
    return () => { vivant = false; removeEventListener('keydown', esc, true); ile.current?.detruire(); ile.current = api.current = null; };
  }, []);

  useEffect(() => {
    if (!pret) return;
    const i = ile.current;
    couche.current.textContent = '';
    marques.current = etiquettes.map(e => {
      const el = document.createElement('button'), p = document.createElement('i'), b = document.createElement('b'), s = document.createElement('small');
      el.type = 'button'; el.className = `etiq ${e.k} ${e.pale ? 'pale' : ''} hors`; el.tabIndex = -1; if (e.c) el.style.setProperty('--c', e.c);
      p.innerHTML = e.num ? '' : `<svg viewBox="0 0 24 24" width="16" height="16" class="ic"><path d="${ICONES[e.ic] || ICONES.info}"/></svg>`; if (e.num) p.textContent = e.num;
      b.textContent = e.nom; s.textContent = e.n || ''; el.append(p, b, s); el.onclick = () => e.clic(); couche.current.append(el);
      return { ...e, el, petit: s, on: false, y: Math.max(0, i.alt(e.x, e.z)), l: 0 };
    });
    for (const m of marques.current) m.l = m.el.offsetWidth;
    // Un faisceau se voit de loin, même derrière une colline.
    i.tracer('faisceaux', marques.current.filter(m => m.k === 'moi' || m.k === 'choix' || m.k === 'ping').map(m => [[m.x, m.y - 2, m.z], [m.x, m.y + (m.k === 'moi' ? 240 : 170), m.z], [m.pose ? .35 : 2.6, 1.6, -1], i.rgb(m.c, .95)]), { dessous: .3 });
  }, [pret, etiquettes]);
  useEffect(() => { for (const m of marques.current) m.el.classList.toggle('choisi', m.cle === choisi); pret && ile.current.dessiner(); }, [pret, choisi, etiquettes]);
  useEffect(() => { if (!pret) return; const i = ile.current, v = i.rgb('#b9f34a'); i.tracer('trajet', (trajet || []).slice(1).map((p, q) => [[trajet[q][0], trajet[q][1] + 1.3, trajet[q][2]], [p[0], p[1] + 1.3, p[2]], [2.4, 2, 0], v]), { dessous: .28 }); }, [pret, trajet]);
  useEffect(() => { if (!pret) return; const i = ile.current; i.tracer('curseur', curseur ? [[[curseur[0], curseur[1] - 2, curseur[2]], [curseur[0], curseur[1] + 90, curseur[2]], [3, 2, -1], i.rgb('#ffffff')]] : [], { dessous: .5 }); }, [pret, curseur]);
  useEffect(() => { if (!pret) return; let v = true; if (!calque) return ile.current.calque(null); createImageBitmap(calque).then(b => v && ile.current?.calque(b, .82)); return () => { v = false; }; }, [pret, calque]);
  // La base repose sur le point le plus haut du terrain ; ses fondations descendent jusqu'au plus bas.
  useEffect(() => {
    if (!pret) return; const i = ile.current;
    i.bases(bases.map(({ b, x, z, r }) => { const { c: k } = emprise(b), a = assise(b, i.alt, x, z, r), S = maillage(lisible(b)).T, y = a.haut + .12; for (let j = 0; j < S.length; j += 12) { S[j] -= k[0]; S[j + 2] += k[1]; if (S[j + 1] < -.7) S[j + 1] = a.bas - y - .5; } return { sommets: S, x, y, z, rot: r }; }));
  }, [pret, bases]);
  useEffect(() => { pret && ile.current.marges(...marges); }, [pret, marges.join()]);
  useEffect(() => { pret && ile.current.metro(metro); }, [pret, metro]);
  useEffect(() => { pret && ile.current.grille(quadrillage); }, [pret, quadrillage]);
  useEffect(() => { pret && ile.current.lumiere(heure); }, [pret, heure]);
  useEffect(() => { pret && ile.current.vitesse(vite); }, [pret, vite]);

  const bouger = e => { if (!ile.current || mode === 'marche' || e.buttons) return; const p = ile.current.pointer(e.offsetX, e.offsetY); surPos(p ? `${grille(p.x, p.z, c.taille) || ''}, ${nb(p.y)} m` : '', p); };
  return html`<div class=${`ile ${mode}`}>
    <canvas ref=${toile} tabindex="0" aria-label="Île du serveur en 3D. Flèches pour se déplacer, A et E pour tourner." onPointerMove=${bouger}></canvas>
    <div class="etiqs" ref=${couche}></div><div class="etiqs" ref=${foule}></div>
    ${!pret && html`<div class="demarrage"><b>Construction de l'île…</b></div>`}
    <div class="boussole" aria-hidden="true"><div ref=${rose}>${[...Array(97)].map((_, i) => { const a = (i * 7.5 + 180) % 360, r = ROSE[a]; return html`<span key=${i} class=${r ? 'fort' : ''} style=${`left:${i * 7.5 * PX}px`}>${r || (a % 15 ? '' : a)}</span>`; })}</div></div>
    ${mode === 'marche' && html`<div class="marche-infos"><span ref=${infos}></span>${!tactile && html`<small>Clique pour regarder autour. Z Q S D pour marcher, Maj pour courir, Espace pour sauter.</small>`}<div class="rangee"><div class="puces">${[[1, 'Vitesse du jeu'], [5, 'Rapide']].map(([v, t]) => html`<button type="button" aria-pressed=${vite === v} onClick=${() => setVite(v)}>${t}</button>`)}</div><${Btn} k="p s" onClick=${() => ile.current.survoler()}>Reprendre de la hauteur<//></div></div>`}
    ${mode === 'marche' && tactile && html`<div class="manche" aria-hidden="true"></div>`}
    <label class="lumiere"><${Icone} n=${heure > 6 && heure < 20 ? 'soleil' : 'lune'} t="18" /><input type="range" min="0" max="23.9" step=".1" value=${heure} aria-label="Heure du jour" aria-valuetext=${heureTexte(heure)} onInput=${e => setHeure(+e.target.value)} /><span>${heureTexte(heure)}</span></label>
  </div>`;
}
