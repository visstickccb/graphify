// Dessine tous les visuels du Discord dans images/. Lancer : NODE_PATH=$(npm root -g) node visuels.mjs   (demande Playwright et ffmpeg)
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync, mkdirSync, rmSync } from 'node:fs';
import { execFileSync } from 'node:child_process';
const { chromium } = createRequire(import.meta.url)('playwright'), ici = new URL('./', import.meta.url).pathname, img = ici + 'images/', tmp = '/tmp/vx-gif/';
rmSync(img, { recursive: true, force: true }); mkdirSync(img, { recursive: true });
const b = await chromium.launch(), p = await b.newPage(); await p.setContent('<canvas></canvas>'); await p.addScriptTag({ content: readFileSync(ici + 'dessin.js', 'utf8') });
await p.evaluate(() => Promise.all(['800 60px "Inter Display"', '500 29px Inter'].map(f => document.fonts.load(f))));
const png = async (nom, l, h, code, z = 1) => { const u = await p.evaluate(([l, h, code, z, type]) => { const k = document.querySelector('canvas'); k.width = l * z; k.height = h * z; const c = k.getContext('2d'); c.scale(z, z); new Function('c', 'L', 'H', code)(c, l, h); return k.toDataURL(type, .93); }, [l, h, code, z, nom.endsWith('.jpg') ? 'image/jpeg' : 'image/png']); writeFileSync(nom.startsWith('/') ? nom : img + nom, Buffer.from(u.split(',')[1], 'base64')); };
const gif = async (nom, dessin, images, s = 320) => { rmSync(tmp, { recursive: true, force: true }); mkdirSync(tmp); for (let i = 0; i < images; i++) await png(tmp + String(i).padStart(3, '0') + '.png', s, s, `${dessin}(c, L, ${i / images})`);
  execFileSync('ffmpeg', ['-y', '-v', 'error', '-framerate', '25', '-i', tmp + '%03d.png', '-filter_complex', 'split[a][b];[a]palettegen=max_colors=200:stats_mode=full[p];[b][p]paletteuse=dither=sierra2_4a:diff_mode=rectangle', '-loop', '0', img + nom]); rmSync(tmp, { recursive: true }); };

await png('serveur.png', 1024, 1024, 'serveur(c, L)'); await gif('serveur.gif', 'serveur', 90); await png('bot.png', 1024, 1024, 'robot(c, L)'); await gif('bot.gif', 'robot', 100);
const decor = (x, y, r, w) => `c.fillStyle = COULEURS.fond; c.fillRect(0, 0, L, H); const g = c.createRadialGradient(${x}, ${y}, 0, ${x}, ${y}, L * .62); for (let i = 0; i <= 12; i++) g.addColorStop(i / 12, '#8ea6ff' + Math.round(66 * (1 - i / 12) ** 2.2).toString(16).padStart(2, '0')); c.fillStyle = g; c.fillRect(0, 0, L, H); anneau(c, ${x}, ${y}, ${r}, ${w});`;
await png('bot-banniere.jpg', 680, 240, decor(520, 150, 158, 46) + "trait(c, 'M204 210L256 314L308 210', 520 - 256 * 1.05, 150 - 262 * 1.05, 1.05, 42)", 2);
await png('invitation.jpg', 1920, 1080, decor(1300, 560, 400, 118) + "trait(c, 'M204 210L256 314L308 210', 1300 - 256 * 2.67, 560 - 262 * 2.67, 2.67, 42)");
for (const [n, t, s, i] of [['telechargement', 'Téléchargement', 'Gratuit, pour Windows 10 et 11', 'bas'], ['reglement', 'Règlement', 'Six règles, et tout le monde est tranquille', 'regles'], ['visstick-bot', 'Visstick Bot', 'Ton staff FiveM, rangé au même endroit', 'bot'], ['tarifs', 'Tarifs', 'Visstick Bot et bots sur mesure', 'euro'],
  ['patch-notes', 'Patch-notes', 'Ce qui change dans tes applis', 'compteur'],
  ['demo', 'Démo', 'Le vrai site, sur un faux serveur', 'manette'], ['avis', 'Avis clients', 'Ce qui aide le plus, ce qui manque', 'etoile'], ['support', 'Support', 'Une question, un bug ? C\'est ici', 'bulle'], ['clients', 'Espace clients', 'Réservé aux acheteurs', 'cadenas']]) await png(n + '.jpg', 1200, 300, `entete(c, ${JSON.stringify(t)}, ${JSON.stringify(s)}, '${i}')`);
await png('bienvenue.jpg', 1200, 300, "entete(c, 'Bienvenue', 'Le Discord des applis Visxeur', 'v')");
for (const [n, i, k] of [['filtre', 'filtre', 'bleu'], ['reticule', 'reticule', 'rose'], ['clips', 'clip', 'violet'], ['ecran', 'ecran', 'ciel'], ['perf', 'compteur', 'or'], ['touches', 'touches', 'vert'], ['micro', 'micro', 'rose'], ['voix', 'voix', 'violet'], ['sons', 'sons', 'or'], ['bot', 'bot', 'ciel'], ['etoile', 'etoile', 'or'], ['coche', 'coche', 'vert']]) await png(`e-${n}.png`, 128, 128, `emoji(c, L, '${i}', COULEURS.${k})`);
// Les logos des deux applis et du bot, en vignettes et en émojis
const logo = async (nom, f, s) => { const u = 'data:image/png;base64,' + readFileSync(f).toString('base64'); await p.evaluate(async u => { window.im = new Image(); im.src = u; await im.decode(); }, u); await png(nom, s, s, `c.clearRect(0, 0, L, L); c.imageSmoothingQuality = 'high'; c.beginPath(); c.roundRect(0, 0, L, L, L * .24); c.clip(); c.drawImage(im, 0, 0, L, L)`); };
for (const [n, f] of [['optic', ici + '../visxeur-vision/native/assets/logo.png'], ['audio', ici + '../banana-mixer/native/assets/logo.png'], ['visxeur', img + 'serveur.png'], ['vx', img + 'bot.png']]) { await logo(`e-${n}.png`, f, 128); await logo(`logo-${n}.png`, f, 256); }
await b.close();
