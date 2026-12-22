// Les visuels du Discord Visxeur, dessinés comme les logos des applis : un anneau ouvert et un signe blanc dedans.
const COULEURS = { bleu: '#8ea6ff', ciel: '#7fd0ff', violet: '#b18cff', rose: '#ff7ac0', or: '#ffc857', vert: '#5ee6a8', fond: '#0e0f12', gris: '#969ca8' };
const VX = ['ff7ac0', 'b18cff', '8ea6ff', '7fd0ff'].map(c => '#' + c);
const RAD = Math.PI / 180;

// Anneau ouvert en haut à droite : la couleur tourne avec le trait. a0 et tour en degrés.
function anneau(c, x, y, r, w, a0 = 0, tour = 318, cols = VX) {
  const g = c.createConicGradient(a0 * RAD, x, y); cols.forEach((k, i) => g.addColorStop(i / Math.max(1, cols.length - 1) * tour / 360, k));
  c.lineCap = 'butt'; c.lineWidth = w; c.strokeStyle = g; c.beginPath(); c.arc(x, y, r, a0 * RAD, (a0 + tour) * RAD); c.stroke();
  for (const [a, k] of [[a0, cols[0]], [a0 + tour, cols.at(-1)]]) { c.fillStyle = k; c.beginPath(); c.arc(x + r * Math.cos(a * RAD), y + r * Math.sin(a * RAD), w / 2, 0, 7); c.fill(); }
}
function trait(c, d, x, y, e, w, k = '#fff', plein) { c.save(); c.translate(x, y); c.scale(e, e); const p = new Path2D(d); c.lineCap = c.lineJoin = 'round'; c.lineWidth = w; c.strokeStyle = k; c.stroke(p); if (plein) { c.fillStyle = k; c.fill(p); } c.restore(); }

// t de 0 à 1 : l'anneau fait un tour, le V rebondit. À 0 et à 1, le logo est au repos.
const doux = t => t < 0 ? 0 : t > 1 ? 1 : t < .5 ? 4 * t ** 3 : 1 - (-2 * t + 2) ** 3 / 2;
function serveur(c, s, t = 0) {
  const e = s / 512, u = doux((t - .06) / .56), b = Math.sin(Math.min(1, Math.max(0, (t - .3) / .34)) * Math.PI); c.fillStyle = '#101218'; c.fillRect(0, 0, s, s); c.save(); c.scale(e, e);
  anneau(c, 256, 256, 150, 44, u * 360, 318 - 60 * Math.sin(u * Math.PI));
  const z = 1 - .1 * b; c.translate(256, 262); c.scale(z, z); c.translate(-256, -262); trait(c, 'M204 210L256 314L308 210', 0, 0, 1, 42); c.restore();
}
// Le bot : le même anneau, et deux yeux qui clignent puis regardent autour.
function robot(c, s, t = 0) {
  const e = s / 512, f = (a, d) => { const u = (t - a) / d; return u > 0 && u < 1 ? Math.sin(u * Math.PI) : 0; }, ferme = Math.max(f(.1, .06), f(.18, .06), f(.72, .06)), dx = 22 * (doux((t - .32) / .08) - 2 * doux((t - .48) / .1) + doux((t - .64) / .08));
  c.fillStyle = '#101218'; c.fillRect(0, 0, s, s); c.save(); c.scale(e, e); anneau(c, 256, 256, 150, 44, 0, 318, ['#7fd0ff', '#8ea6ff', '#b18cff', '#ff7ac0']);
  const h = 74 * (1 - ferme * .9); c.fillStyle = '#fff'; for (const x of [212, 300]) { c.beginPath(); c.roundRect(x - 19 + dx, 254 - h / 2, 38, h, Math.min(19, h / 2)); c.fill(); } c.restore();
}

const ICONES = {
  main: 'M7.5 12.5V6.8A1.5 1.5 0 0 1 10.5 6.8V11M10.5 11V5A1.5 1.5 0 0 1 13.5 5V11M13.5 11V6.2A1.5 1.5 0 0 1 16.5 6.2V12.5M16.5 12V9.2A1.5 1.5 0 0 1 19.5 9.2V14.5A6.5 6.5 0 0 1 13 21H12.4A6.5 6.5 0 0 1 7 18.2L4 13.6A1.5 1.5 0 0 1 6.5 12L7.5 13.4',
  regles: 'M6 3.5H18V20.5H6ZM9 8H15M9 12H15M9 16H12.5', bas: 'M12 4.5V19M6 13L12 19L18 13', bot: 'M5 8.5H19V19H5ZM12 8.5V4.5M9 12.8V14.2M15 12.8V14.2M2.5 12.5V15M21.5 12.5V15',
  euro: 'M17.5 6.8A6.8 6.8 0 1 0 17.5 17.2M4 10.4H13.5M4 13.6H13.5', manette: 'M7 6.5H17A5 5 0 0 1 22 11.5V14A3.5 3.5 0 0 1 15.8 16.2L14.8 15H9.2L8.2 16.2A3.5 3.5 0 0 1 2 14V11.5A5 5 0 0 1 7 6.5ZM8 9V13M6 11H10M15.5 12.2V12.3M18 9.8V9.9',
  bulle: 'M4 5H20V16H11L7 20V16H4Z', etoile: 'M12 3.5L14.6 9L20.6 9.7L16.2 13.8L17.4 19.8L12 16.8L6.6 19.8L7.8 13.8L3.4 9.7L9.4 9Z', cadenas: 'M8 11V8A4 4 0 0 1 16 8V11M5.5 11H18.5V20H5.5Z',
  // Celles des applis (banana-mixer/native/Icons.h)
  filtre: 'M4 7H13M19 7H20M4 17H5M11 17H20M16 4.5A2.5 2.5 0 1 1 16 9.5A2.5 2.5 0 1 1 16 4.5M8 14.5A2.5 2.5 0 1 1 8 19.5A2.5 2.5 0 1 1 8 14.5', reticule: 'M12 3V9M12 15V21M3 12H9M15 12H21M12 12V12.1', clip: 'M3.5 6.5H15.5V17.5H3.5ZM15.5 11L20.5 8V16L15.5 13',
  ecran: 'M3 5H21V16H3ZM9 20H15M12 16V20M7.5 10.5H16.5M9.5 8.5L7.5 10.5L9.5 12.5M14.5 8.5L16.5 10.5L14.5 12.5', compteur: 'M5.6 18.5A8.8 8.8 0 1 1 18.4 18.5M12 13.5L16 8.8M12 13.5V13.6', touches: 'M3 6H21V18H3ZM7 10V10.1M12 10V10.1M17 10V10.1M8 14H16',
  micro: 'M12 3.5A3 3 0 0 1 15 6.5V11.5A3 3 0 0 1 9 11.5V6.5A3 3 0 0 1 12 3.5ZM5.5 11.5A6.5 6.5 0 0 0 18.5 11.5M12 18V20.5', voix: 'M3 12H5M7.5 8V16M11 4.5V19.5M14.5 8V16M18 10.5V13.5M20.8 12V12.1', sons: 'M4.5 4.5H10V10H4.5ZM14 4.5H19.5V10H14ZM4.5 14H10V19.5H4.5ZM14 14H19.5V19.5H14Z',
  eclair: 'M13 3L5 13.5H11L10 21L19 10H13Z', croix: 'M6 6L18 18M18 6L6 18', coche: 'M5 12.5L10 17.5L19.5 7',
};

// En-tête de salon, 1200 × 300 : titre à gauche, grand anneau coupé à droite avec le signe du salon.
function entete(c, titre, sous, icone, cols = VX) {
  const L = 1200, H = 300, x = 984, y = 166; c.fillStyle = COULEURS.fond; c.fillRect(0, 0, L, H);
  const halo = c.createRadialGradient(x, y, 0, x, y, 760); for (let i = 0; i <= 12; i++) halo.addColorStop(i / 12, cols[2] + Math.round(66 * (1 - i / 12) ** 2.2).toString(16).padStart(2, '0')); c.fillStyle = halo; c.fillRect(0, 0, L, H);
  anneau(c, x, y, 176, 52, 0, 318, cols); icone === 'v' ? trait(c, 'M204 210L256 314L308 210', x - 256 * 1.18, y - 262 * 1.18, 1.18, 42) : trait(c, ICONES[icone], x - 88, y - 88, 7.33, 2);
  c.textBaseline = 'alphabetic'; c.fillStyle = '#fff'; c.font = `800 ${titre.length > 17 ? 62 : 76}px "Inter Display"`; c.letterSpacing = '-2px'; c.fillText(titre, 60, 158); c.letterSpacing = '0px'; c.fillStyle = '#b4bac6'; c.font = '500 29px Inter'; c.fillText(sous, 62, 212);
}

// Émoji du serveur : une icône de l'appli, à la couleur demandée, sur fond transparent.
function emoji(c, s, icone, k) { c.clearRect(0, 0, s, s); trait(c, ICONES[icone], s * .02, s * .02, s * .96 / 24, 2.5, k); }
