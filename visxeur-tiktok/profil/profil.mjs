// Photo de profil et bannières TikTok, avec les logos du Discord. Lancer : NODE_PATH=$(npm root -g) node profil.mjs   (demande Playwright)
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
const { chromium } = createRequire(import.meta.url)('playwright'), ici = new URL('./', import.meta.url).pathname;
const b = await chromium.launch(), p = await b.newPage();
await p.setContent('<canvas></canvas>'); await p.addScriptTag({ content: readFileSync(ici + '../../visxeur-discord/dessin.js', 'utf8') });
await p.evaluate(() => Promise.all(['800 60px "Inter Display"', '600 29px Inter', '500 29px Inter'].map(f => document.fonts.load(f))));
await p.addScriptTag({ content: `
  const ROSE = ['#ff9ed2', '#ff7ac0', '#e06be0'], BLEUS = ['#8ea6ff', '#8ea6ff', '#7fd0ff'];
  const alpha = v => Math.round(255 * v).toString(16).padStart(2, '0');
  function halo(c, x, y, r, k, force) { const g = c.createRadialGradient(x, y, 0, x, y, r); for (let i = 0; i <= 16; i++) g.addColorStop(i / 16, k + alpha(force * (1 - i / 16) ** 2.2)); c.fillStyle = g; c.fillRect(x - r, y - r, 2 * r, 2 * r); }
  // Les trois signes, à l'échelle du rayon de l'anneau
  function signe(c, quoi, x, y, r) {
    anneau(c, x, y, r, r * .293, 0, 318, quoi === 'v' ? VX : quoi === 'audio' ? ROSE : BLEUS); c.fillStyle = '#fff';
    if (quoi === 'v') { const e = r / 150; trait(c, 'M204 210L256 314L308 210', x - 256 * e, y - 262 * e, e, 42); }
    if (quoi === 'optic') { c.beginPath(); c.arc(x, y, r * .37, 0, 7); c.fill(); }
    if (quoi === 'audio') for (const [dx, h] of [[-.36, .46], [0, .88], [.36, .46]]) { c.beginPath(); c.roundRect(x + (dx - .115) * r, y - h * r / 2, .23 * r, h * r, .115 * r); c.fill(); }
  }
  function mot(c, t, x, y, taille, k, police, serre) { c.textAlign = 'center'; c.textBaseline = 'alphabetic'; c.font = police.replace('$', taille + 'px'); c.letterSpacing = serre * taille + 'px'; c.fillStyle = k; c.fillText(t, x + serre * taille / 2, y); c.letterSpacing = '0px'; }
  const GROS = '800 $ "Inter Display"', FIN = '500 $ Inter';
  // TikTok recadre en rond : tout le dessin tient dans le cercle, l'anneau en occupe 88 %
  function profil(c, L) { c.fillStyle = '#101218'; c.fillRect(0, 0, L, L); halo(c, L / 2, L / 2, L * .62, '#8ea6ff', .3); signe(c, 'v', L / 2, L / 2, L * .384); }
  function banniere(c, L, H) {
    c.fillStyle = COULEURS.fond; c.fillRect(0, 0, L, H); halo(c, L * .06, H * .55, L * .42, '#ff7ac0', .34); halo(c, L * .94, H * .55, L * .42, '#8ea6ff', .4);
    signe(c, 'audio', L * .085, H * .55, H * .44); signe(c, 'optic', L * .915, H * .55, H * .44);
    mot(c, 'Visxeur', L / 2, H * .5, H * .3, '#fff', GROS, -.018); mot(c, 'Entends mieux. Vois mieux.', L / 2, H * .69, H * .088, '#c3c8d4', FIN, -.01);
  }
  // Trois couvertures de vidéo côte à côte : TikTok ne montre que le centre (3:4) de chacune dans la grille du profil
  function grille(c, L, H) {
    const T = L / 3, y = H * .44, r = T * .27; c.fillStyle = COULEURS.fond; c.fillRect(0, 0, L, H);
    halo(c, T * .5, y, T * 1.05, '#ff7ac0', .34); halo(c, T * 1.5, y, T * 1.05, '#b18cff', .34); halo(c, T * 2.5, y, T * 1.05, '#8ea6ff', .4);
    const g = c.createLinearGradient(0, 0, L, 0); ['#ff7ac0', '#b18cff', '#8ea6ff', '#7fd0ff'].forEach((k, i) => g.addColorStop(i / 3, k));
    // L'onde qui relie les trois images, coupée derrière chaque anneau
    c.fillStyle = g; const pas = T / 24; for (let i = 0; i < 72; i++) { const x = (i + .5) * pas, d = Math.min(...[.5, 1.5, 2.5].map(k => Math.abs(x - k * T))); if (d < r * 1.32) continue;
      const h = T * (.03 + .13 * Math.abs(Math.sin(i * 1.7) * Math.cos(i * .63))); c.globalAlpha = .9; c.beginPath(); c.roundRect(x - pas * .2, y - h / 2, pas * .4, h, pas * .2); c.fill(); } c.globalAlpha = 1;
    [['audio', 'Visxeur Audio', 'Ta voix, tes sons'], ['v', 'Visxeur', 'Gratuit sur Windows'], ['optic', 'VX Optic', 'Ton écran, tes clips']].forEach(([s, t, d], i) => { const x = T * (i + .5); signe(c, s, x, y, r);
      mot(c, t, x, y + r * 1.98, T * .118, '#fff', GROS, -.018); mot(c, d, x, y + r * 2.32, T * .05, '#c3c8d4', FIN, -.01); });
  }` });
const png = async (nom, l, h, code) => writeFileSync(ici + nom, Buffer.from((await p.evaluate(([l, h, code]) => { const k = document.querySelector('canvas'); k.width = l; k.height = h; new Function('c', 'L', 'H', code)(k.getContext('2d'), l, h); return k.toDataURL('image/png'); }, [l, h, code])).split(',')[1], 'base64'));
await png('photo-de-profil.png', 1080, 1080, 'profil(c, L)');
await png('banniere.png', 2700, 900, 'banniere(c, L, H)');
for (const i of [0, 1, 2]) await png(`banniere-grille-${i + 1}.png`, 1080, 1920, `c.translate(${-i} * L, 0); grille(c, L * 3, H)`);
await b.close();
