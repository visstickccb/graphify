// Bruitages fabriqués à la volée : aucun fichier à charger, rien ne tourne quand il n'y a pas de son.
let ctx, souffle;
export const son = { muet: false, vers: null };   // vers : où envoyer les bruits, à la place du haut-parleur
const sortie = (v, t, dur) => { const g = ctx.createGain(); g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.0008, t + dur); g.connect(son.vers || ctx.destination); return g; };
const pret = () => {
  if (son.muet) return false;
  try { ctx ??= new AudioContext(); if (ctx.state === 'suspended') ctx.resume(); } catch { return false; }
  if (!souffle) { souffle = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate); const d = souffle.getChannelData(0); for (let i = 0; i < d.length; i++) d[i] = Math.random() * 2 - 1; }
  return true;
};
const bruit = (v, dur, grave, aigu, type = 'lowpass') => { const t = ctx.currentTime, s = ctx.createBufferSource(), f = ctx.createBiquadFilter(); s.buffer = souffle; f.type = type; f.frequency.setValueAtTime(aigu, t); f.frequency.exponentialRampToValueAtTime(grave, t + dur); s.connect(f); f.connect(sortie(v, t, dur)); s.start(t, Math.random()); s.stop(t + dur); };
const note = (v, dur, de, a, type = 'sine') => { const t = ctx.currentTime, o = ctx.createOscillator(); o.type = type; o.frequency.setValueAtTime(de, t); o.frequency.exponentialRampToValueAtTime(a, t + dur); o.connect(sortie(v, t, dur)); o.start(t); o.stop(t + dur); };
son.contexte = () => pret() && ctx;
son.boum = f => { if (!pret()) return; bruit(.34 * Math.min(1, .45 + f * .4), .7 + f * .5, 60, 1500); note(.42 * Math.min(1, f), .55, 95, 28); };
son.casse = () => { if (!pret()) return; bruit(.16, .5, 300, 3200, 'bandpass'); };
son.bip = () => { if (pret()) note(.07, .07, 1850, 1850, 'square'); };
son.tir = () => { if (pret()) bruit(.13, .16, 400, 4200); };
son.depart = () => { if (pret()) bruit(.16, .5, 260, 1900, 'bandpass'); };
son.signal = () => { if (pret()) { note(.1, .16, 880, 880); setTimeout(() => note(.1, .26, 1320, 1320), 110); } };
son.pose = () => { if (pret()) { bruit(.09, .09, 200, 1100); note(.09, .07, 190, 110); } };
