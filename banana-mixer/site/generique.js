// Page « Le générique de ton année » : /visxeur/generique et /visxeur/credits. Un pseudo, des potes, et un vrai générique de fin de film se joue, avec la scène cachée

// Le scénario et la musique, sans page : testés dans Node, utilisés dans le navigateur. Le même film donne toujours les mêmes rôles : il tient dans son lien
function vxGenerique() {
  const TITRES = 6, ROLES = 10, LIGNES = 12, propre = s => Array.from(String(s || "").normalize("NFKC").replace(/[^\p{L}\p{N} ._-]/gu, "").trim()).slice(0, 12).join("");
  const hasard = g => () => (g = g * 16807 % 2147483647) / 2147483647, tirer = (r, n, k) => { const l = Array.from({ length: n }, (_, i) => i); for (let i = 0; i < k; i++) { const j = i + Math.floor(r() * (n - i)); [l[i], l[j]] = [l[j], l[i]]; } return l.slice(0, k); };
  // f : n le pseudo, p les potes (quatre au plus), j le jeu, h les heures (0 : pas dites), s le tirage
  function film(f) {
    const r = hasard(f.s * 7919 + 13); r(); const titre = Math.floor(r() * TITRES), roles = tirer(r, ROLES, f.p.length), lignes = tirer(r, LIGNES, 5), S = []; let t = 0;
    for (const [q, d, k] of [["titre", 3.1], ["heros", 2.8], ...f.p.map((_, i) => ["pote", 2.7, i]), ["lag", 2.7], ["roule", 5.6], ["fin", 2.6], ["cachee", 5]]) { S.push({ q, d, k, t }); t += d; }
    return Object.assign({}, f, { titre, roles, lignes, S, FIN: t });
  }
  const lien = f => "?n=" + encodeURIComponent(f.n) + (f.p.length ? "&p=" + f.p.map(encodeURIComponent).join("~") : "") + "&j=" + f.j + (f.h ? "&h=" + f.h : "") + "&s=" + f.s;
  function lire(q) {
    const n = propre(q.get("n")), nb = (k, m) => { const v = q.get(k) || ""; return /^\d{1,5}$/.test(v) && Number(v) <= m ? Number(v) : 0; };
    return n ? { n, p: (q.get("p") || "").split("~").map(propre).filter(Boolean).slice(0, 4), j: nb("j", 9), h: nb("h", 99999), s: nb("s", 999) } : null;
  }

  // ---- La musique et les bruits : un western, sifflé, qui bégaie quand le lag entre en scène. Rend deux pistes
  function son(F, sr) {
    const N = Math.ceil((F.FIN + .1) * sr), G = new Float32Array(N), D = new Float32Array(N), E = new Float32Array(N), TAU = 2 * Math.PI, r = hasard(77), mi = n => 440 * 2 ** ((n - 69) / 12), ou = q => F.S.find(s => s.q === q).t;
    const poser = (x, t, g, pan, echo) => { const a = Math.round(t * sr), pg = g * Math.sqrt((1 - (pan || 0)) / 2) * 1.41, pd = g * Math.sqrt((1 + (pan || 0)) / 2) * 1.41; for (let i = 0; i < x.length && a + i < N; i++) { G[a + i] += x[i] * pg; D[a + i] += x[i] * pd; if (echo) E[a + i] += x[i] * g * echo; } };
    const onde = (d, f) => { const x = new Float32Array(Math.round(d * sr)); for (let i = 0; i < x.length; i++) x[i] = f(i / sr, i); return x; };
    const glisse = (a, b, d, env) => { let p = 0; return onde(d, t => { p += TAU * a * (b / a) ** (t / d) / sr; return Math.sin(p) * env(t); }); };
    const souffle = (d, bas, haut, env) => { let a = 0, b = 0; const ka = 1 - Math.exp(-TAU * haut / sr), kb = 1 - Math.exp(-TAU * bas / sr); return onde(d, t => { a += ka * (r() * 2 - 1 - a); b += kb * (a - b); return (a - b) * env(t); }); };
    const cordes = {}, corde = n => cordes[n] = cordes[n] || (() => { const L = Math.round(sr / mi(n)), l = Array.from({ length: L }, () => r() * 2 - 1), c = l.map((v, i) => (v + l[(i + 1) % L] + l[(i + 2) % L]) / 3); let v = 0; return onde(1.6, (t, i) => { const k = i % L, y = c[k]; c[k] = .996 * .5 * (y + c[(k + 1) % L]); v += .5 * (y - v); return v * Math.min(1, (1.6 - t) / .1); }); })();
    const finit = ou("fin"), T = 60 / 100, ACC = [[45, 57, 60, 64], [41, 53, 57, 60], [48, 55, 60, 64], [43, 55, 59, 62], [45, 57, 60, 64], [50, 57, 62, 65], [40, 56, 59, 64], [45, 57, 60, 64]];
    const AIR = [[0, 81, 1.4], [1.5, 84, .4], [2, 88, 1.9], [4, 86, .9], [5, 84, .4], [5.5, 81, .4], [6, 84, 1.8], [8, 79, 1.4], [9.5, 84, .4], [10, 88, 1.4], [11.5, 86, .4], [12, 86, 3], [16, 81, 1.4], [17.5, 84, .4], [18, 88, .9], [19, 91, .9], [20, 89, 1.4], [21.5, 88, .4], [22, 86, 1.8], [24, 88, .9], [25, 86, .4], [25.5, 84, .4], [26, 83, 1.8], [28, 81, 3.4]];
    const siffler = (t, n, d, g) => { let p = 0, q = 0; const f = mi(n), x = onde(d, u => { const v = f * (1 - .035 * Math.exp(-u * 26)) * (1 + .007 * Math.sin(TAU * 5.4 * u) * Math.min(1, Math.max(0, u - .18) * 5)); p += TAU * v / sr; q += .2 * (r() * 2 - 1 - q); return (Math.sin(p) + .06 * Math.sin(2 * p) + .1 * q) * Math.min(1, u / .035, (d - u) / .07); }); poser(x, t, g, .12, .55); };
    for (let b = 0; b * T < finit - .05; b++) { // une mesure à quatre temps : la basse, la guitare au galop, le tambour
      const t = b * T, A = ACC[(b >> 2) % 8], fort = Math.min(1, .55 + t / 14); if (b % 2 === 0) poser(corde(b % 4 ? A[1] - 5 : A[0]), t, .5, -.1, .12);
      for (const d of [0, .5, .75]) A.slice(1).forEach((n, i) => poser(corde(n), t + d * T + i * .009, (d ? .13 : .2) * fort, -.35, .15)); if (b % 4 === 2) A.slice(1).forEach((n, i) => poser(corde(n + 12), t + i * .016, .13 * fort, .4, .2));
      if (t > 3) { poser(glisse(b % 2 ? 150 : 105, b % 2 ? 90 : 42, .3, u => Math.exp(-u * (b % 2 ? 22 : 12))), t, b % 2 ? .3 : .75); poser(souffle(.07, 5000, 14000, u => Math.exp(-u * 60)), t + T / 2, .32, .3); if (b % 2) poser(souffle(.16, 900, 6000, u => Math.exp(-u * 28)), t, .3 * fort, .1, .25); }
      if (t > 5.5 && b % 4 === 0) A.slice(1).forEach((n, i) => { let p = 0, q = 0, v = 0; const d = 4 * T; poser(onde(d, u => { p = (p + mi(n + 12) / sr) % 1; q = (q + mi(n + 12) * 1.006 / sr) % 1; v += .09 * (p + q - 1 - v); return v * Math.min(1, u / .5, (d - u) / .3); }), t, .16 * fort, [-.6, 0, .6][i], .4); });
    }
    for (let k = 0; k * 32 * T < finit; k++) for (const [b, n, d] of AIR) { const t = (k * 32 + b) * T; if (t < finit - .3) siffler(t, n, Math.min(d * T, finit - t), .2); }

    // Le lag : la musique reste coincée sur un bout, puis repart
    const l0 = ou("lag") + .55; [[0, .13, 5], [.65, .07, 9], [1.28, .19, 3]].forEach(([d, l, n]) => { const a = Math.round((l0 + d) * sr), L = Math.round(l * sr); for (const x of [G, D, E]) for (let i = L; i < n * L && a + i < N; i++) x[a + i] = x[a + i % L] * (x === E ? .4 : 1); });

    // Les bruits de chaque rôle
    const boum = (t, g, lent) => { poser(glisse(95, 34, 1.2, u => Math.exp(-u * (lent || 6))), t, g, 0, .3); poser(souffle(.5, 40, 900, u => Math.exp(-u * 14)), t, g * .9, 0, .3); }, tape = (t, g, pan) => poser(souffle(.07, 180, 1500, u => Math.exp(-u * 55)), t, g, pan);
    const BRUITS = [
      t => { poser(glisse(900, 260, .32, u => Math.min(1, u * 30, (.32 - u) * 30)), t + .85, .22, 0, .2); boum(t + 1.17, .8, 12); [.1, .2, .33].forEach(d => tape(t + 1.17 + d, .5, .3)); },
      t => { for (let i = 0; i < 13; i++) tape(t + .1 + i * .105, .5, -.8 + i * .06); [1.65, 2.05, 2.42].forEach((d, i) => poser(souffle(.26, 500, i % 2 ? 1800 : 3200, u => Math.sin(Math.PI * u / .26) ** 2), t + d, .6)); },
      t => { for (let i = 0; i < 12; i++) { const f = 1900 + r() * 2600; poser(onde(.3, u => (Math.sin(TAU * f * u) + .5 * Math.sin(TAU * f * 2.76 * u)) * Math.exp(-u * 18)), t + .2 + i * .2 + r() * .06, .09, r() * 1.2 - .6, .2); } },
      t => [.35, 1.55].forEach(d => { let q = 0; poser(onde(.75, u => { const p = u * 62 % 1; q += .16 * (p * 2 - 1 + (r() - .5) * 1.5 - q); return q * Math.sin(Math.PI * u / .75) ** 1.4; }), t + d, 1.1, -.1, .1); poser(glisse(620, 980, .42, u => Math.sin(Math.PI * u / .42) ** 2), t + d + .74, .07); }),
      t => [.25, .85, 1.45, 2.05].forEach((d, i) => { poser(glisse(210 + i * 25, 620 + i * 70, .24, u => Math.exp(-u * 9)), t + d, .32); tape(t + d + .5, .5); }),
      t => { let p = 0; const f = [0, 0, 0].map(() => [0, 0]), x = onde(1.45, u => { const h = 330 + 160 * Math.sin(Math.PI * Math.min(1, u * 1.1)) + 14 * Math.sin(u * 44); p = (p + h / sr) % 1; const e = p * 2 - 1 + (r() - .5) * .5; let s = 0; [[820, 60], [1350, 90], [2700, 160]].forEach(([c, b], i) => { const R = Math.exp(-Math.PI * b / sr), y = e * (1 - R) + 2 * R * Math.cos(TAU * c / sr) * f[i][0] - R * R * f[i][1]; f[i][1] = f[i][0]; f[i][0] = y; s += y * [1, .8, .5][i]; }); return Math.tanh(s * 5) * Math.min(1, u / .05, (1.45 - u) / .3); }); poser(x, t + .55, .3, 0, .9); },
      t => { poser(souffle(.05, 1500, 9000, u => Math.exp(-u * 90)), t + .75, .5); poser(souffle(.9, 60, 7000, u => Math.exp(-u * 13)), t + 1.25, 1.5, 0, .7); boum(t + 1.25, .7, 9); boum(t + 1.85, .5, 16); },
      t => { [.75, 1.22, 1.4].forEach((d, i) => poser(onde(.25, u => (Math.sin(TAU * 410 * u) + .6 * Math.sin(TAU * 1130 * u)) * Math.exp(-u * 24)), t + .55 + d, .34 / (i + 1), .4, .2)); for (let i = 0; i < 6; i++) tape(t + 1.25 + i * .24, .5, -.1 - i * .13); },
      t => { [.1, .22, .4, .9, 1.7].forEach(d => poser(souffle(.12, 2500, 9000, u => Math.exp(-u * 30) * (r() > .5 ? 1 : .3)), t + d, .35, .3)); poser(glisse(330, 520, .3, u => Math.sin(Math.PI * u / .3)), t + 1.2, .18); poser(glisse(300, 470, .34, u => Math.sin(Math.PI * u / .34)), t + 2.05, .18); },
      t => { for (let i = 0; i < 6; i++) { poser(glisse(170, 44, .22, u => Math.exp(-u * 13)), t + .15 + i * .42, 1); poser(souffle(.05, 6000, 15000, u => Math.exp(-u * 70)), t + .36 + i * .42, .5); poser(onde(.16, u => (Math.sign(Math.sin(TAU * 562 * u)) + Math.sign(Math.sin(TAU * 845 * u))) * Math.exp(-u * 26)), t + .15 + i * .42 + (i % 3 === 2 ? .1 : 0), .1, .35); } },
    ];
    for (const s of F.S) { if (s.q === "pote") BRUITS[F.roles[s.k]](s.t); if (s.t && s.t < finit) boum(s.t, .32, 7); }

    // Le mot « Fin », puis plus rien, puis l'ordinateur se rallume
    [45, 52, 57, 60, 64, 69].forEach((n, i) => poser(corde(n), finit + i * .035, .5, -.2 + i * .08, .5)); boum(finit, .8, 3); siffler(finit + .1, 81, 1.5, .16); poser(glisse(700, 90, .5, u => Math.sin(Math.PI * u / .5)), finit + 1.75, .12);
    const c = ou("cachee"); poser(souffle(.03, 1500, 8000, u => Math.exp(-u * 160)), c + .6, .8); poser(souffle(1.75, 90, 700, u => Math.min(1, u * 2, (1.75 - u) * 3)), c + .65, .2); [[1175, 0], [1568, .11]].forEach(([f, d]) => poser(onde(.6, u => (Math.sin(TAU * f * u) + .3 * Math.sin(TAU * f * 2 * u)) * Math.exp(-u * 8)), c + 1.15 + d, .2, .3, .2));
    boum(c + 2.4, 1.3, 1.9); [33, 45, 52, 57, 60].forEach((n, i) => { let p = 0, v = 0; poser(onde(2.4, u => { p = (p + mi(n) * (1 + .002 * i) / sr) % 1; v += (.05 + .2 * Math.exp(-u * 3)) * (p * 2 - 1 - v); return v * Math.min(1, u / .02, (2.4 - u) / 1.2); }), c + 2.4, .34, i * .2 - .4, .5); });

    // Une grande vallée autour de tout ça, puis le volume des autres vidéos
    const peignes = [.0353, .0411, .0467, .0529].map((d, i) => ({ b: new Float32Array(Math.round(d * sr)), i: 0, v: 0, g: i % 2 })); let e = 0;
    for (let i = 0; i < N; i++) { let g = 0, d = 0; for (const p of peignes) { const y = p.b[p.i]; p.v += .35 * (y - p.v); p.b[p.i] = E[i] + p.v * .8; p.i = (p.i + 1) % p.b.length; if (p.g) g += y; else d += y; } G[i] += g * .3; D[i] += d * .3; e += G[i] * G[i] + D[i] * D[i]; }
    const v = .135 / Math.sqrt(e / N / 2); for (const x of [G, D]) for (let i = 0; i < N; i++) x[i] = .86 * Math.tanh(x[i] * v / .86) * Math.min(1, (N - i) / sr / .15);
    return [G, D];
  }
  return { film, lien, lire, propre, son };
}

const VX_GENERIQUE = {
  titre: ["Le générique de ton année de jeu : tes potes jouent dans ton film · Visxeur", "End credits for your gaming year: your friends star in it · Visxeur"],
  resume: ["Tape ton pseudo et ceux de tes potes : un vrai générique de fin de film se joue, avec bêtisier et scène cachée. Vidéo à garder. Gratuit, sans compte.", "Type your name and your friends’ names: real end credits roll, with bloopers and a post-credits scene. Save the video. Free, no account."],
  h1: ["Le générique de ton année", "Roll the credits on your year"], intro: ["Ton année de jeu finit comme un film. Tes potes jouent dedans, et ils ne choisissent pas leur rôle.", "Your gaming year ends like a movie. Your friends are in it, and they don’t get to pick their part."],
  invite: ["%s sort son film de l'année.", "%s made a movie of the year."], invite2: ["Regarde si tu joues dedans.", "See if you’re in it."], regarder: ["Regarder", "Watch"], tien: ["Et le tien ?", "Now make yours"],
  pseudo: ["Ton pseudo", "Your name"], potes: ["Tes potes", "Your friends"], pote: ["Pote %s", "Friend %s"], jeu: ["Ton jeu de l'année", "Your game of the year"], heures: ["Tes heures (si tu oses)", "Your hours (if you dare)"], lancer: ["Lancer le film", "Start the movie"],
  jeux: [["Rust", "Valorant", "CS2", "Fortnite", "LoL", "Minecraft", "GTA", "Roblox", "EA FC", "Un autre"], ["Rust", "Valorant", "CS2", "Fortnite", "LoL", "Minecraft", "GTA", "Roblox", "EA FC", "Another one"]],
  titres: [[["Une dernière", "et j'arrête"], ["C'était", "le lag"], ["Je l'avais", "presque"], ["Demain,", "je dors"], ["Y avait personne", "derrière"], ["Le dernier", "chargeur"]], [["One last", "game"], ["It was", "the lag"], ["I almost", "had them"], ["Sleep is", "for tomorrow"], ["Nobody", "behind us"], ["The last", "magazine"]]],
  film: ["%a, le film de %n", "%a, a movie by %n"], heros: ["Dans le rôle principal", "Starring"], vrai: ["D'après une histoire vraie", "Based on a true story"], vraies: ["D'après %s heures vraies", "Based on %s real hours"],
  roles: [["Dans le rôle du boulet", "Toujours en retard", "Garde tout le loot", "Dort en vocal", "Saute sans raison", "Crie dans son micro", "Tire sur ses potes", "Ragequit, deux fois", "Se perd encore", "Danse au lieu de tirer"], ["As the dead weight", "Always late", "Keeps all the loot", "Asleep in voice chat", "Jumps for no reason", "Yells into the mic", "Shoots their own team", "Ragequits, twice", "Lost again", "Dances instead of shooting"]],
  lag: [["Dans son propre rôle", "Le lag"], ["As itself", "The lag"]],
  lignes: [[["Repas", "des pâtes, encore"], ["Sommeil", "coupé au montage"], ["Dialogues", "« j'arrive », « attends »"], ["Effets spéciaux", "le PC qui chauffe"], ["Excuses", "la connexion"], ["Figurants", "les randoms"], ["Costumes", "le même pull"], ["Lumière", "l'écran, à 4 h"], ["Musique", "le ventilateur"], ["Régie", "maman, derrière la porte"], ["Claviers", "deux, paix à leur âme"], ["Talent", "toujours recherché"]],
    [["Catering", "pasta, again"], ["Sleep", "cut in editing"], ["Dialogue", "“coming”, “wait”"], ["Special effects", "the PC overheating"], ["Excuses", "the connection"], ["Extras", "the randoms"], ["Costumes", "the same hoodie"], ["Lighting", "the screen, at 4 a.m."], ["Music", "the PC fan"], ["Stage manager", "mom, behind the door"], ["Keyboards", "two, rest in peace"], ["Talent", "still missing"]]],
  duJeu: [[["Décors", "ma base, avant le raid"], ["Soins", "jamais reçus"], ["Armurier", "un couteau à crédit"], ["Architecte", "détruit en 2 secondes"], ["Dialogues", "coupés par la modération"], ["Décors", "en terre, « temporaires »"], ["Véhicules", "empruntés"], ["Costumes", "40 € de Robux"], ["Arbitre", "contre moi"], ["Scénario", "improvisé"]],
    [["Sets", "my base, before the raid"], ["Healing", "never received"], ["Armorer", "a knife on credit"], ["Architect", "destroyed in 2 seconds"], ["Dialogue", "cut by moderation"], ["Sets", "dirt, “temporary”"], ["Vehicles", "borrowed"], ["Costumes", "$40 of Robux"], ["Referee", "against me"], ["Script", "improvised"]]],
  aucun: ["Aucun adversaire n'a été blessé. On a essayé.", "No opponents were harmed. We tried."], fin: ["Fin", "The End"], une: ["Une dernière ?", "One last game?"], revient: ["reviendra en %s", "will return in %s"],
  video: ["Créer ma vidéo", "Make my video"], garder: ["Garder ma vidéo", "Save my video"], affiche: ["L'affiche", "The poster"], envoyer: ["Envoyer", "Send"], melanger: ["Changer les rôles", "Swap the parts"], revoir: ["Revoir", "Replay"], fermer: ["Fermer", "Close"], son: ["Son", "Sound"],
  prepare: ["La musique arrive…", "The music is coming…"], cree: ["Ta vidéo se crée : encore %s s, reste sur cette page.", "Making your video: %s s left, stay on this page."], prete: ["Ta vidéo est prête.", "Your video is ready."], sans: ["Ce navigateur ne sait pas créer de vidéo. Prends l'affiche, ou ouvre la page dans Chrome.", "This browser can’t make videos. Take the poster, or open the page in Chrome."],
  copie: ["Lien copié", "Link copied"], message: ["Mon année de jeu a son générique. Regarde ton rôle :", "My gaming year has end credits. Look at your part:"],
  aide: [[
    ["Comment avoir la vidéo ?", "Regarde ton film, puis touche « Créer ma vidéo ». Elle se fabrique dans ton navigateur le temps d'une lecture, en vertical, prête pour TikTok, Reels et Shorts."],
    ["Je peux choisir les rôles ?", "Non, c'est le casting qui décide. Si un rôle fait trop mal, touche « Changer les rôles » : tout est tiré à nouveau."],
    ["Et avec tout mon Discord ?", 'Oui : <a href="/visxeur/bot">ajoute la commande /generique</a>. Chacun clique pour jouer dedans, et son rôle tombe devant tout le salon.'],
    ["Les pseudos sont gardés quelque part ?", "Non. Tout se passe dans ton navigateur. Le lien pour tes potes contient les pseudos que tu as tapés : c'est toi qui choisis à qui tu l'envoies."],
  ], [
    ["How do I get the video?", "Watch your movie, then tap “Make my video”. Your browser records it in one playthrough, vertical, ready for TikTok, Reels and Shorts."],
    ["Can I pick the parts?", "No, casting decides. If a part hurts too much, tap “Swap the parts”: everything is drawn again."],
    ["Can my whole Discord be in it?", 'Yes: <a href="/visxeur/bot">add the /credits command</a>. Everyone clicks to join, and gets a part in front of the whole channel.'],
    ["Are the names stored anywhere?", "No. Everything happens in your browser. The link for your friends holds the names you typed: you choose who gets it."],
  ]],
};
const VX_GENERIQUE_ADRESSES = ["/visxeur/generique", "/visxeur/credits"];
const vxGeneriqueAnnee = () => { const d = new Date(Date.now() + 36e5); return d.getUTCFullYear() - (d.getUTCMonth() < 2 ? 1 : 0); }; // en janvier et février, on parle encore de l'année finie

async function vxGeneriquePage(env, request, url) {
  const en = url.pathname === VX_GENERIQUE_ADRESSES[0] ? 0 : 1, x = {}, lu = vxGenerique().lire(url.searchParams), annee = vxGeneriqueAnnee();
  for (const k in VX_GENERIQUE) x[k] = JSON.parse(JSON.stringify(VX_GENERIQUE[k][en]).replace(/ ([?!:;»])/g, "\u00a0$1").replace(/« /g, "«\u00a0"));
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "generique");
  const adresses = VX_GENERIQUE_ADRESSES.map(p => env.URL_BOT + p), dit = Object.fromEntries(["jeux", "titres", "film", "heros", "vrai", "vraies", "roles", "lag", "lignes", "duJeu", "aucun", "fin", "une", "revient", "prepare", "cree", "prete", "sans", "copie", "message"].map(k => [k, x[k]]));
  const invite = lu && x.invite.replace("%s", lu.n), rond = (id, nom, dessin, plus) => '<button type="button" class="rond" id="' + id + '" aria-label="' + nom + '"' + (plus || "") + '><svg width="22" height="22" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true">' + dessin + "</svg></button>";
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">' +
    "<title>" + x.titre + "</title>" + vxApercu(lu ? invite + " " + x.invite2 : x.h1, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Barlow+Condensed:wght@500;600&family=Gloock&family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_HEURES + VX_CSS_GENERIQUE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    '<main><div class="haut"><div>' + (lu ? "<h1>" + invite + '</h1><p class="intro">' + x.invite2 + '</p><button type="button" class="aller" id="regarder">' + x.regarder + '</button><h2 class="tien">' + x.tien + "</h2>" : "<h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>") +
    '<form id="demande"><label class="champ" for="n">' + x.pseudo + '</label><input id="n" maxlength="12" autocomplete="nickname" required><fieldset><legend>' + x.potes + '</legend><div class="potes">' + [1, 2, 3, 4].map(i => '<input maxlength="12" autocomplete="off" aria-label="' + x.pote.replace("%s", i) + '" placeholder="' + x.pote.replace("%s", i) + '">').join("") +
    "</div></fieldset><fieldset><legend>" + x.jeu + '</legend><div class="jeux">' + x.jeux.map((n, i) => '<label><input type="radio" name="jeu" value="' + i + '"' + (i ? "" : " checked") + "><span>" + n + "</span></label>").join("") +
    '</div></fieldset><label class="champ" for="h">' + x.heures + '</label><input id="h" inputmode="numeric" maxlength="6" autocomplete="off" placeholder="1200"><button type="submit" class="aller">' + x.lancer + "</button></form></div>" +
    '<div class="recit" id="scene"><canvas id="ecran" width="1080" height="1920" aria-hidden="true"></canvas>' + rond("son", x.son, '<path d="M4 10v4h4l5 4V6L8 10z"/><path class="onde" d="M17 9a4 4 0 0 1 0 6"/><path class="barre" d="M17 9l5 6M22 9l-5 6"/>', ' aria-pressed="true"') + rond("fermer", x.fermer, '<path d="M6 6l12 12M18 6L6 18"/>') +
    '<div class="suite" id="suite" hidden><p id="dit" role="status"></p><button type="button" class="fort" id="video">' + x.video + '</button><a class="fort" id="garder" hidden>' + x.garder + '</a><div><button type="button" id="affiche">' + x.affiche + '</button><button type="button" id="envoyer">' + x.envoyer + '</button><button type="button" id="melanger">' + x.melanger + '</button><button type="button" id="revoir">' + x.revoir + "</button></div></div></div></div>" +
    '<ul id="lu" class="lu" hidden></ul><section class="questions">' + x.aide.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "generique") + "</main>" +
    "<script>(" + vxGeneriqueJeu + ")(" + vxGenerique + "," + JSON.stringify({ dit, en, annee, lu, page: adresses[en], court: VX_COURT + ["generique", "credits"][en] }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"] + "; worker-src blob:" }) });
}

// ---------- /generique (/credits) sur Discord, dans tous les serveurs et en privé : chacun clique, son rôle tombe devant tout le salon ----------
// Le film entier tient dans l'adresse du bouton « Voir le film » : rien n'est gardé. shortcut: deux clics au même instant, le dernier gagne ; garder la troupe en base si ça gêne
const VX_GENERIQUE_BOT = {
  jouer: ["Je joue dedans", "I'm in it"], voir: ["Voir le film", "Watch the movie"], roles: ["Changer les rôles", "Swap the parts"], partout: ["Avoir /generique partout", "Get /credits everywhere"],
  appel: ["Qui joue dedans ? Personne ne choisit son rôle.", "Who's in it? Nobody picks their part."], places: ["Encore %s places", "%s parts left"], place: ["Encore une place", "One part left"], complet: ["Casting complet", "Cast complete"], deja: ["Tu joues déjà dedans.", "You're already in it."], joueur: ["Joueur", "Player"],
};
function vxGeneriqueMessage(env, en, f) {
  const x = k => VX_GENERIQUE_BOT[k][en], M = vxGenerique(), dit = k => VX_GENERIQUE[k][en], adresse = () => env.URL_BOT + VX_GENERIQUE_ADRESSES[en] + M.lien(f), reste = 4 - f.p.length;
  if (adresse().length > 512) { const court = n => Array.from(n).slice(0, 6).join("").trim(); f = Object.assign({}, f, { n: court(f.n), p: f.p.map(court) }); } // la limite de Discord pour un bouton
  const F = M.film(f), bouton = (style, label, plus) => Object.assign({ type: 2, style, label }, plus);
  return { allowed_mentions: { parse: [] }, embeds: [{
    color: 0xFFB45E, author: { name: dit("film").replace("%a", vxGeneriqueAnnee()).replace("%n", f.n) }, title: dit("titres")[F.titre].join(" "),
    description: [[f.n, dit("heros")], ...f.p.map((n, i) => [n, dit("roles")[F.roles[i]]]), dit("lag").slice().reverse()].map(l => "**" + vxDuoNom(l[0]) + "** · " + l[1]).join("\n") + (reste ? "\n\n" + x("appel") : ""),
    image: { url: VX_IMAGES + "lien-generique-" + ["fr", "en"][en] + ".jpg" }, footer: { text: reste > 1 ? x("places").replace("%s", reste) : x(reste ? "place" : "complet") } }],
  components: [{ type: 1, components: [bouton(1, x("jouer"), { custom_id: "gen:" + en, disabled: !reste }), bouton(5, x("voir"), { url: adresse() }), bouton(2, x("roles"), { custom_id: "gen:" + en + ":s" }), bouton(5, x("partout"), { url: env.URL_BOT + "/visxeur/bot" })] }] };
}
function vxGeneriqueCmd(env, it) {
  const u = it.user || it.member.user, clic = it.type === 3 && it.data.custom_id.split(":"), en = clic ? Number(clic[1]) : /^fr/.test(it.locale || "fr") ? 0 : 1, nom = vxPseudo((it.member && it.member.nick) || u.global_name || u.username) || VX_GENERIQUE_BOT.joueur[en], tirage = () => Math.floor(Math.random() * 1000);
  if (!clic) return Response.json({ type: 4, data: vxGeneriqueMessage(env, en, { n: nom, p: [], j: ((it.data.options || []).find(o => o.name === "jeu") || { value: 9 }).value, h: 0, s: tirage() }) });
  const f = vxGenerique().lire(new URL(it.message.components[0].components[1].url).searchParams);
  const non = !clic[2] && (f.n === nom || f.p.includes(nom) ? "deja" : f.p.length > 3 ? "complet" : ""); if (non) return Response.json({ type: 4, data: { flags: 64, content: VX_GENERIQUE_BOT[non][en] } });
  if (clic[2]) f.s = tirage(); else f.p.push(nom);
  return Response.json({ type: 7, data: vxGeneriqueMessage(env, en, f) });
}

function vxGeneriqueJeu(fabrique, R) {
  "use strict";
  const M = fabrique(), un = s => document.querySelector(s), X = R.dit, W = 1080, H = 1920, SOL = 1420, TAU = 2 * Math.PI, NOIR = "#150a12", CREME = "#fff1d6", calme = matchMedia("(prefers-reduced-motion: reduce)").matches, doigt = matchMedia("(pointer: coarse)").matches; let G = un("#ecran").getContext("2d");
  const nb = v => v.toLocaleString(["fr", "en"][R.en]), seuil = (v, a, b) => Math.max(0, Math.min(1, (v - a) / (b - a))), doux = x => x * x * (3 - 2 * x), sort = x => 1 - (1 - x) ** 3, entre = (a, b, x) => a + (b - a) * x;
  const mele = (l, x) => { const n = Math.min(l.length - 2, Math.floor(x * (l.length - 1))), u = x * (l.length - 1) - n, c = [1, 3, 5].map(i => Math.round(entre(parseInt(l[n].substr(i, 2), 16), parseInt(l[n + 1].substr(i, 2), 16), u))); return "rgb(" + c + ")"; };
  const rond = (x, y, r, c) => { G.fillStyle = c; G.beginPath(); G.arc(x, y, r, 0, TAU); G.fill(); }, rect = (x, y, l, h, r, c) => { G.fillStyle = c; G.beginPath(); G.roundRect(x, y, l, h, r); G.fill(); };
  function ecrire(s, x, y, t, c, max, fin, al) { G.textAlign = al || "center"; G.fillStyle = c; const p = v => { G.font = fin ? "500 " + v + "px 'Barlow Condensed',sans-serif" : v + "px Gloock,Georgia,serif"; }; p(t); const l = G.measureText(s).width; if (l > max) p(t * max / l); G.fillText(s, x, y); }
  const paru = (a, f) => { if (a <= 0) return; G.save(); G.globalAlpha *= Math.min(1, a); G.translate(0, 26 * (1 - sort(Math.min(1, a)))); f(); G.restore(); };

  // ---- Les acteurs, à contre-jour. Tout est en centièmes de leur taille, les angles partent du bas et vont vers l'avant
  const marche = p => { const a = Math.sin(p), c = Math.cos(p), j = s => { const h = .5 * a * s; return [h, h - .1 - .62 * Math.max(0, c * s)]; }; return { j: [j(1), j(-1)], b: [[-.55 * a, -.55 * a + .35], [.55 * a, .55 * a + .35]], a: .05 }; };
  const court = p => { const a = Math.sin(p), c = Math.cos(p), j = s => { const h = .95 * a * s + .15; return [h, h - .35 - .95 * Math.max(0, c * s)]; }; return { j: [j(1), j(-1)], b: [[-.9 * a, -.9 * a + 1.4], [.9 * a, .9 * a + 1.4]], a: .3 }; };
  const DEBOUT = { j: [[.06, .02], [-.08, -.12]], b: [[.05, .2], [-.05, .12]], a: 0 };
  function acteur(x, y, k, o, tenue, t) {
    const forme = () => {
      const u = 1, membre = (d, l, e, f) => { const a = [d[0] + Math.sin(l[0]) * e[0], d[1] + Math.cos(l[0]) * e[0]], b = [a[0] + Math.sin(l[1]) * e[1], a[1] + Math.cos(l[1]) * e[1]]; G.lineWidth = f; G.beginPath(); G.moveTo(d[0], d[1]); G.lineTo(a[0], a[1]); G.lineTo(b[0], b[1]); G.stroke(); return b; };
      G.lineCap = G.lineJoin = "round"; const bas = o.j.map(l => Math.cos(l[0]) * 24 + Math.cos(l[1]) * 21), hy = -Math.max(bas[0], bas[1]) - 3 - (o.saut || 0), hanche = [0, hy], a = o.a || 0, ep = [Math.sin(a) * 30, hy - Math.cos(a) * 30], tete = [ep[0] + Math.sin(a + (o.tete || 0)) * 14, ep[1] - Math.cos(a + (o.tete || 0)) * 14];
      const bras = i => { const m = membre(ep, o.b[i], [15, 14], 6.2); rond(m[0], m[1], 3.4, G.strokeStyle); return m; }, jambe = i => { const p = membre(hanche, o.j[i], [24, 21], 8.6); G.save(); G.translate(p[0], p[1]); G.rotate(-(o.j[i][1]) * .7); G.beginPath(); G.roundRect(-4.6, -3, 14.5, 7, 3); G.fill(); G.restore(); };
      if (tenue === 1) { G.save(); G.translate(ep[0], ep[1]); G.rotate(a); G.beginPath(); G.roundRect(-23, -4, 19, 31, 6); G.fill(); G.beginPath(); G.roundRect(-25, -10, 21, 8, 4); G.fill(); G.restore(); } // le gros sac
      const m1 = bras(1); jambe(1); G.lineWidth = 15; G.beginPath(); G.moveTo(hanche[0], hanche[1]); G.lineTo(ep[0], ep[1] + 4); G.stroke(); G.lineWidth = 7; G.beginPath(); G.moveTo(hanche[0] - 6.5, hanche[1] + 4); G.lineTo(ep[0] - 5.5, ep[1] + 2); G.lineTo(ep[0] + 5, ep[1] + 2); G.lineTo(hanche[0] + 5.5, hanche[1] + 4); G.closePath(); G.fill(); G.stroke(); jambe(0);
      if (tenue === 0) { G.lineWidth = 3.4; G.beginPath(); G.moveTo(ep[0] - 16, ep[1] + 26); G.lineTo(ep[0] + 9, ep[1] - 16); G.stroke(); G.lineWidth = 5; G.beginPath(); G.moveTo(ep[0] - 16, ep[1] + 26); G.lineTo(ep[0] - 9, ep[1] + 14); G.stroke(); G.lineWidth = 4.4; G.beginPath(); G.moveTo(ep[0], ep[1] - 3); for (let i = 1; i < 8; i++) G.lineTo(ep[0] - i * 3.6, ep[1] - 3 + i * .5 + Math.sin(t * 9 - i * .9) * i * .55); G.stroke(); } // le fusil dans le dos et l'écharpe au vent
      G.lineWidth = 7; G.beginPath(); G.moveTo(ep[0], ep[1]); G.lineTo(tete[0], tete[1]); G.stroke(); G.save(); G.translate(tete[0], tete[1]); G.rotate(a + (o.tete || 0)); G.beginPath(); G.ellipse(0, 0, 7.4, 8.4, 0, 0, TAU); G.fill(); G.beginPath(); G.moveTo(6.6, -1); G.lineTo(9.2, 2.4); G.lineTo(6, 3.6); G.fill();
      if (!o.nue) {
        if (tenue === 0) { G.beginPath(); G.arc(-.4, -2, 8.6, Math.PI, 0); G.lineTo(16, -1.4); G.lineTo(15, .6); G.lineTo(-9, .4); G.fill(); } if (tenue === 1) { G.beginPath(); G.arc(-.6, -2.4, 8.8, Math.PI * .94, .1); G.fill(); rond(-2, -13, 3.6, G.fillStyle); }
        if (tenue === 2) { G.lineWidth = 5.4; G.beginPath(); G.moveTo(-5, -5); G.quadraticCurveTo(-15, -5, -16 - Math.sin(t * 6) * 2, 8 + Math.cos(t * 6) * 2); G.stroke(); rond(-2, -3, 8.2, G.fillStyle); } if (tenue === 3) { G.beginPath(); G.moveTo(5, -9); G.quadraticCurveTo(-8, -15, -12, -3); G.quadraticCurveTo(-13, 9, -6, 15); G.lineTo(5, 9); G.fill(); }
        if (tenue === 4) { G.beginPath(); G.ellipse(0, -4, 17, 2.6, -.06, 0, TAU); G.fill(); G.beginPath(); G.roundRect(-7.6, -14, 15, 10, 3.5); G.fill(); }
      }
      G.restore(); const m0 = bras(0); if (o.tient) o.tient(m0, m1, ep, tete); return u;
    };
    G.save(); G.translate(x, y); if (o.tourne) G.rotate(o.tourne); G.scale((o.dir || 1) * k / 100, k / 100);
    const c = o.c || NOIR; if (!o.plat) { G.save(); G.translate(0, -1); G.strokeStyle = G.fillStyle = o.bord || "#ffb45e"; forme(); G.restore(); } G.strokeStyle = G.fillStyle = c; forme(); G.restore();
  }

  // ---- Le décor : un seul long plan, le soleil se couche du titre jusqu'au mot « Fin »
  const relief = Array.from({ length: 3 }, (_, k) => { const r = (g => () => (g = g * 16807 % 2147483647) / 2147483647)(91 + k * 17), a = Array.from({ length: 5 }, (_, i) => [r() * TAU, (i + 1) * (1 + (k > 1)), 1 / (i + 1)]); return x => a.reduce((s, [p, f, g]) => s + Math.sin(x / 2400 * TAU * f + p) * g, 0); });
  const grain = document.createElement("canvas"); grain.width = grain.height = 256; { const g = grain.getContext("2d"), d = g.createImageData(256, 256); for (let i = 0; i < d.data.length; i += 4) { const v = Math.random(); d.data[i] = d.data[i + 1] = d.data[i + 2] = v < .5 ? 0 : 255; d.data[i + 3] = Math.abs(v - .5) * 28; } g.putImageData(d, 0, 0); }
  const sol = x => SOL + Math.sin(x * .0041) * 13 + Math.sin(x * .0113 + 1) * 6;
  function decor(t, q, pas) {
    const ciel = G.createLinearGradient(0, 0, 0, SOL); ciel.addColorStop(0, mele(["#a92f2b", "#7a1f3c", "#2a1236"], q)); ciel.addColorStop(.55, mele(["#e2642c", "#cf3f30", "#6b1c42"], q)); ciel.addColorStop(1, mele(["#ffc05a", "#ff8a3a", "#d2402f"], q)); G.fillStyle = ciel; G.fillRect(0, 0, W, H);
    const sy = entre(930, 1690, q ** 1.35), c = mele(["#fff2bd", "#ffd06a", "#ff7a3a"], q), h = G.createRadialGradient(540, sy, 200, 540, sy, 900); h.addColorStop(0, "rgba(255,226,150,.55)"); h.addColorStop(1, "rgba(255,160,80,0)"); G.fillStyle = h; G.fillRect(0, 0, W, H); rond(540, sy, 335, c);
    G.fillStyle = mele(["#ffb765", "#e9583a", "#7d2247"], q); G.globalAlpha = .55; for (const [x, y, l, e] of [[120, 700, 520, 13], [700, 770, 620, 17], [380, 1010, 760, 15], [900, 1090, 480, 11], [60, 1150, 560, 12]]) { const a = ((x - pas * .05) % 1700 + 1700) % 1700 - 320; G.beginPath(); G.ellipse(a, y, l / 2, e, 0, 0, TAU); G.fill(); } G.globalAlpha = 1;
    [[1230, 46, .12, ["#f08a42", "#c04436", "#5d1d43"]], [1290, 40, .25, ["#c4542f", "#8f2c37", "#40153a"]], [1360, 30, .5, ["#74292a", "#561c30", "#280f2a"]]].forEach(([y, a, v, l], k) => { G.fillStyle = mele(l, q); G.beginPath(); G.moveTo(0, H); for (let x = 0; x <= W; x += 12) G.lineTo(x, y - relief[k](x + pas * v) * a); G.lineTo(W, H); G.fill(); });
    if (q < .8) for (let i = 0; i < 5; i++) { const x = ((i * 90 + t * 70) % 1500) - 200, y = 640 + i % 3 * 44 - i * 9, b = Math.sin(t * 9 + i) * 11; G.strokeStyle = NOIR; G.lineWidth = 5; G.lineCap = "round"; G.beginPath(); G.moveTo(x - 20, y - b); G.quadraticCurveTo(x - 7, y - 7, x, y); G.quadraticCurveTo(x + 7, y - 7, x + 20, y - b); G.stroke(); }
  }
  function terre(t, pas) {
    G.fillStyle = NOIR; G.beginPath(); G.moveTo(0, H); for (let x = 0; x <= W; x += 10) G.lineTo(x, sol(x + pas)); G.lineTo(W, H); G.fill(); G.strokeStyle = NOIR; G.lineCap = "round"; G.lineWidth = 3.5;
    for (let i = Math.floor(pas / 26) - 1; i < (pas + W) / 26 + 1; i++) { const s = Math.abs(Math.sin(i * 12.9898) * 43758.5453) % 1; if (s < .45) continue; const x = i * 26 + s * 20 - pas, y = sol(x + pas), h = 12 + s * 34; G.beginPath(); G.moveTo(x, y + 4); G.quadraticCurveTo(x + 2, y - h * .6, x + 8 + Math.sin(t * 2.4 + i) * 7, y - h); G.stroke(); }
    for (let i = Math.floor(pas / 1300) - 1; i < (pas + W) / 1300 + 1; i++) { const x = i * 1300 + 900 - pas, y = sol(x + pas); if (i % 2) { G.lineWidth = 16; const b = (a, c, l, e, n) => { const p = a + Math.sin(c) * l, q = e - Math.cos(c) * l; G.lineWidth = 4 + n * 4; G.beginPath(); G.moveTo(a, e); G.lineTo(p, q); G.stroke(); if (n) { b(p, c - .5, l * .68, q, n - 1); b(p, c + .42, l * .74, q, n - 1); } }; b(x, .06, 130, y, 3); } else { G.save(); G.translate(x, y); G.rotate(.05); rect(-7, -190, 14, 200, 3, NOIR); rect(-74, -196, 148, 66, 8, NOIR); G.restore(); } }
  }
  const poussiere = (x, y, a, n) => { if (a <= 0 || a >= 1) return; G.globalAlpha = 1 - a; for (let i = 0; i < n; i++) { const d = (i / (n - 1) - .5) * 2; rond(x + d * 210 * sort(a), y - 26 * Math.abs(Math.sin(i * 7)) - 60 * a, 15 + 26 * a * Math.abs(Math.cos(i * 3)), "#3b1620"); } G.globalAlpha = 1; };

  // ---- Les dix rôles. u : les secondes depuis l'entrée en scène, pas : où en est la marche
  const K = 580, y0 = (x, pas) => sol(x + pas) + 4;
  const JOUE = [
    (u, t, pas, g) => { const c = seuil(u, .85, 1.17), p = u < .85 ? marche(u * 8.4) : { j: [[.3 - c * .4, -.2 + c * .4], [-.4 + c * .3, -1 + c * (.8 + .35 * Math.sin(u * 9))]], b: [[2.2 * c, 2.6 * c], [1.9 * c, 2.4 * c]], a: .05 + c * .1 }, x = 270 + 40 * c; poussiere(x + 330, y0(x, pas), seuil(u, 1.17, 2.2), 9); acteur(x, y0(x, pas) - (c > .9 ? 34 : 0), K, Object.assign(p, { tourne: c * c * 1.5, nue: c > .6 }), g, t); const v = seuil(u, 1.1, 1.9); if (v && v < 1) rond(x + 520 + v * 420, y0(x, pas) - 60 - Math.sin(v * Math.PI) * 230, 24, NOIR); },
    (u, t, pas, g) => { const c = doux(seuil(u, 0, 1.45)), x = -260 + 800 * c, r = Math.sin(u * 13) * .06; acteur(x, y0(x, pas), K, u < 1.45 ? court(u * 15) : { j: [[.42, -.12], [.1, -.4]], b: [[-.25 + r, .15], [-.1 + r, .3]], a: .95 + r, tete: -.15 - r }, g, t); for (let i = 0; i < 4; i++) poussiere(x - 120 - i * 90, y0(x, pas), seuil(u, .1 + i * .3, .8 + i * .3), 4); if (u > 1.5) for (let i = 0; i < 3; i++) { const v = (u * 1.4 + i / 3) % 1; rond(x + 250 + i * 14, y0(x, pas) - 300 + v * 300, 8, "#ffd9a0"); } },
    (u, t, pas, g) => { const x = 560, y = y0(x, pas), p = marche(u * 6.2), b = Math.sin(u * 6.2) * .035; p.a = .5; p.b = [[-.6, -2.4], [-.4, -2.2]]; const tas = [[0, 0, 250, 150], [30, -148, 200, 130], [-34, -276, 230, 110], [22, -384, 150, 100], [-6, -482, 112, 80]]; G.save(); G.translate(x - 90, y - 330); G.rotate(-.12 + b * 2.4); tas.forEach(([a, c, l, h], i) => { G.save(); G.translate(a + Math.sin(u * 6.2 - i * .5) * i * 7, c); rect(-l / 2 - 3, -h - 3, l + 3, h, 12, "#ffb45e"); rect(-l / 2, -h, l, h, 12, NOIR); rect(-l / 2 + 14, -h * .62, l - 28, 5, 2, "#7a2b28"); rect(-12, -h * .7, 24, 24, 5, "#ffb45e"); G.restore(); }); G.restore(); acteur(x, y, K * .94, p, g, t); for (let i = 0; i < 6; i++) { const v = (u * .8 + i / 6) % 1; G.save(); G.translate(x - 230 - v * 160 - i * 16, y - 560 + v * v * 560); G.rotate(v * 7 + i); rect(-17, -17, 34, 34, 7, NOIR); G.restore(); } },
    (u, t, pas, g) => { const x = 470, y = y0(x, pas); G.strokeStyle = NOIR; G.lineWidth = 8; G.beginPath(); G.moveTo(x + 210, y - 54); G.quadraticCurveTo(x + 380, y - 30 + Math.sin(u * 6) * 14, 1120, y - 250); G.stroke(); acteur(x - 260, y - 40 - Math.abs(Math.sin(u * 6)) * 8, K, { j: [[.05, 0], [-.05, .04]], b: [[-2.6, -2.9 + Math.sin(u * 6) * .1], [.1, .3]], a: 0, tourne: -Math.PI / 2 + Math.PI, dir: 1 }, g, t); for (let i = 0; i < 4; i++) { const v = (u * .42 + i / 4) % 1; G.globalAlpha = Math.min(1, v * 6, (1 - v) * 3); ecrire("Z", x + 90 + Math.sin(v * 7) * 40 + v * 60, y - 170 - v * 480, 80 + v * 110, NOIR, 300); } G.globalAlpha = 1; },
    (u, t, pas, g) => { const v = (u + .35) % .6 / .6, s = Math.sin(v * Math.PI), x = 540, n = Math.floor((u + .35) / .6); acteur(x, y0(x, pas), K, { j: [[.9 * s, -.7 * s], [.3 * s, -1.4 * s]], b: [[2.7 * s, 2.9 * s], [-2.7 * s, -2.9 * s]], a: 0, saut: 48 * s, dir: n % 2 ? -1 : 1 }, g, t); if (v < .3) poussiere(x, y0(x, pas), v / .3, 6); },
    (u, t, pas, g) => { const c = seuil(u, .45, .6) * (1 - seuil(u, 2, 2.2)), x = 430, y = y0(x, pas), s = c * Math.sin(u * 60) * 5; acteur(x + s, y, K, { j: DEBOUT.j, b: [[.9 + c * .7, 2.5 + c * .5], [-.9 * c, -.4 * c - .1]], a: -.16 * c, tete: -.3 * c }, g, t); G.lineCap = "round"; for (let i = 0; i < 5; i++) { const v = (u * 1.9 + i / 5) % 1; G.globalAlpha = c * (1 - v); G.strokeStyle = CREME; G.lineWidth = 16; G.beginPath(); G.arc(x + 40, y - 545, 100 + v * 640, -.75, .35); G.stroke(); } G.globalAlpha = 1; },
    (u, t, pas, g) => { const v = seuil(u, .55, .8) * (1 - seuil(u, 2.1, 2.4)), x = 300, y = y0(x, pas), tir = seuil(u, 1.25, 1.5), c = seuil(u, 1.5, 1.95), xh = 850; acteur(x, y, K, Object.assign(u < .5 ? marche(u * 8) : { j: [[.25, .1], [-.3, -.4]], b: [[.1, .2], [.05, .1]], a: .06 }, v ? { b: [[1.45 * v, 1.55 * v], [1.1 * v, 1.7 * v]], tient: m => { G.save(); G.translate(m[0], m[1]); G.rotate(-.04 - (tir && tir < 1 ? .16 * (1 - tir) : 0)); G.beginPath(); G.roundRect(-26, -5, 58, 5.4, 1.5); G.fill(); G.beginPath(); G.roundRect(-30, -4, 14, 9, 2); G.fill(); G.restore(); } } : {}), g, t);
      if (tir && tir < .4) { const m = 3 - tir * 5; G.save(); G.translate(x + 372, y - 432); G.fillStyle = "#fff6cf"; G.beginPath(); for (let i = 0; i < 16; i++) { const a = i / 16 * TAU, r = (i % 2 ? 34 : 95) * m * .62; G.lineTo(Math.cos(a) * r * 1.2, Math.sin(a) * r); } G.fill(); G.restore(); }
      acteur(xh + c * 30, y0(xh, pas) - (c > .9 ? 30 : 0), K * .9, c ? { j: [[.1 + c * .3, 0], [-.2, -.3 - c]], b: [[2.4 * c, 2.8 * c], [-1.2 * c, -1.6 * c]], a: -.1, tourne: c * c * 1.5, nue: c > .5 } : u < 1.25 ? marche(u * 8) : DEBOUT, 0, t); poussiere(xh + 330, y0(xh, pas), seuil(u, 1.9, 2.7), 7); },
    (u, t, pas, g) => { const v = seuil(u, .3, .6), jet = seuil(u, .6, 1.3), part = seuil(u, 1.2, 2.7), x = 560 - part * 620, y = y0(x, pas); acteur(x, y, K, Object.assign(part ? marche(u * 9.5) : { j: DEBOUT.j, b: [[2.6 * v * (1 - seuil(u, .6, .7) * .7), 2.9 * v * (1 - seuil(u, .6, .7) * .8)], [.1, .2]], a: 0 }, { dir: part ? -1 : 1, nue: u > .6, tete: part ? .28 : 0 }), g, t); if (jet) { const b = seuil(u, 1.3, 1.7), xx = 640 + jet * 230 + b * 90, yy = y - 640 * (1 - jet) * (1 + jet * 1.3) - Math.sin(b * Math.PI) * 90 - 26; G.save(); G.translate(xx, yy); G.rotate(u * 9 * (1 - b)); G.fillStyle = NOIR; G.beginPath(); G.arc(0, 0, 44, Math.PI, 0); G.lineTo(66, 6); G.lineTo(-48, 6); G.fill(); G.restore(); } if (part) paru(seuil(u, 1.3, 1.5), () => ecrire("#@!%", x - 40, y - 640, 120, NOIR, 500)); },
    (u, t, pas, g) => { const x = 900 - u * 250, y = y0(x, pas), s = Math.sin(u * 7) * .05, regarde = Math.sin(u * 4) * .28; [0, 1].forEach(i => { const a = 180 + i * 260 + u * 60; acteur(a, y0(a, pas), K * .5, marche(u * 8.4 + i), (g + 1 + i) % 5, t); }); acteur(x, y, K, Object.assign(marche(u * 6.5), { dir: -1, tete: regarde, b: [[1.05, 1.9 + s], [.95, 1.8 + s]], tient: m => { G.save(); G.translate(m[0] + 2, m[1] - 2); G.rotate(.25 + s); G.save(); G.fillStyle = "#ffe2ac"; G.beginPath(); G.moveTo(-3, -15); G.lineTo(8, -18); G.lineTo(19, -14); G.lineTo(20, 11); G.lineTo(9, 7); G.lineTo(-2, 11); G.fill(); G.restore(); G.restore(); } }), g, t); paru(seuil(u, 1.1, 1.3), () => ecrire("?", x - 40, y - 640, 190, NOIR, 300)); },
    (u, t, pas, g) => { const b = u / .42 * Math.PI, s = Math.sin(b), c = Math.sin(b / 2), x = 540 + c * 60; for (let i = 0; i < 10; i++) { const a = i / 10 * TAU + u * .7; G.save(); G.translate(540, 930); G.rotate(a); G.globalAlpha = .16; G.fillStyle = CREME; G.beginPath(); G.moveTo(0, 0); G.lineTo(-90, -1300); G.lineTo(90, -1300); G.fill(); G.restore(); } acteur(x, y0(x, pas), K, { j: [[.35 + .3 * s, -.3 - .3 * s], [-.35 + .3 * s, -.5 + .4 * s]], b: c > 0 ? [[2.5 + .25 * s, 2.7], [-.5, -1.7]] : [[.5, 1.7], [-2.5 - .25 * s, -2.7]], a: .1 * c, tete: -.12 * c, saut: 5 * Math.abs(s) }, g, t); },
  ];
  // Toute la troupe, petite, qui marche vers la droite
  const troupe = (F, t, pas, k, x0, ecart) => { for (let i = F.p.length; i >= 0; i--) { const x = x0 - i * ecart; acteur(x, y0(x, pas), k * (1 - (i % 2) * .07), marche(t * 8 + i * 1.3), i, t); } };
  const annonce = (u, haut, bas) => { paru(seuil(u, .06, .24), () => ecrire(haut, 540, 300, 74, CREME, 850, 1)); paru(seuil(u, .16, .36), () => ecrire(bas, 540, 490, 200, CREME, 850)); };

  const SCENES = {
    titre: (u, t, F, pas) => { troupe(F, t, pas, 330, 760 + u * 22, 150); const l = X.titres[F.titre]; l.forEach((s, i) => paru(seuil(u, .02 + i * .22, .3 + i * .22), () => ecrire(s, 540, 350 + i * 190, 200, CREME, 850))); paru(seuil(u, .9, 1.2), () => ecrire(X.film.replace("%a", R.annee).replace("%n", F.n), 540, 1600, 72, CREME, 850, 1)); },
    heros: (u, t, F, pas) => { acteur(540, y0(540, pas), 640, marche(t * 7), 0, t); annonce(u, X.heros, F.n); paru(seuil(u, .7, .95), () => ecrire(F.h ? X.vraies.replace("%s", nb(F.h)) : X.vrai, 540, 590, 58, CREME, 850, 1)); },
    pote: (u, t, F, pas, s) => { JOUE[F.roles[s.k]](u, t, pas, 1 + s.k % 4); annonce(u, X.roles[F.roles[s.k]], F.p[s.k]); },
    lag: (u, t, F, pas) => {
      const gele = u > .5 && u < 2.1, n = Math.floor((u - .5) * 3.4), v = gele ? [.5, .2, .34, .1, .42, .5][n % 6] : u; troupe(F, t - u + v, pas, 400, 780 + (gele ? [0, -160, 60, -230, -40, 0][n % 6] : 0), 185); annonce(u, X.lag[0], "");
      const f = (x, c) => paru(seuil(u, .16, .36), () => ecrire(X.lag[1], 540 + x, 490, 210, c, 850)); if (gele && !calme) { f(-13, "#43e0ff"); f(13, "#ff3b6b"); } f(0, CREME); if (!gele) return;
      if (!calme) for (let i = 0; i < 5; i++) { const y = 230 + (n * 137 + i * 83) % 330, h = 14 + (n * 31 + i * 17) % 34; G.drawImage(G.canvas, 0, y, W, h, ((n * 53 + i * 41) % 90) - 45, y, W, h); }
      for (let i = 0; i < 10; i++) { const a = i / 10 * TAU; G.globalAlpha = .15 + .85 * (((i - Math.floor(u * 12)) % 10 + 10) % 10) / 10; rond(540 + Math.cos(a) * 92, 860 + Math.sin(a) * 92, 17, CREME); } G.globalAlpha = 1;
    },
    roule: (u, t, F, pas) => {
      G.fillStyle = "rgba(20,8,24,.3)"; G.fillRect(0, 0, W, SOL + 30); troupe(F, t, pas, 230, 690, 110); const l = [...F.lignes.map(i => X.lignes[i]), X.duJeu[F.j]], y = 1240 - u * 270;
      [...l, [X.aucun]].forEach((s, i) => { const a = y + i * 152, v = Math.min(1, (a - 150) / 130, (1190 - a) / 110); if (v <= 0) return; G.globalAlpha = v; if (s.length > 1) { ecrire(s[0], 540, a - 48, 50, "#ffc98a", 850, 1); ecrire(s[1], 540, a + 22, 74, CREME, 850); } else ecrire(s[0], 540, a + 10, 50, CREME, 850, 1); G.globalAlpha = 1; });
    },
    fin: (u, t, F, pas) => {
      acteur(540, y0(540, pas), 400, u < .5 ? marche(t * 7) : Object.assign({}, DEBOUT, { tete: -.08 }), 0, t); F.p.forEach((_, i) => { const x = 540 - (i + 1) * 120 - 20; if (x > 0) acteur(x, y0(x, pas), 340, u < .5 ? marche(t * 8 + i) : DEBOUT, i + 1, t); });
      paru(seuil(u, .05, .4), () => ecrire(X.fin, 540, 640, 330, CREME, 850)); const a = u < 1.7 ? 1 - doux(seuil(u, 1.05, 1.6)) * .93 : .07 * (1 - doux(seuil(u, 1.95, 2.15))); if (u > 1.05) { G.fillStyle = "#000"; G.beginPath(); G.rect(0, 0, W, H); if (a > 0) G.arc(548, y0(540, pas) - 362, 1750 * a, 0, TAU, true); G.fill("evenodd"); }
    },
    cachee: (u, t, F) => {
      G.fillStyle = "#000"; G.fillRect(0, 0, W, H); if (u < .6) return; const a = u < .66 ? .5 : u < .72 ? .15 : 1, grand = u > 2.4;
      if (!grand) {
        G.globalAlpha = a; const l = G.createRadialGradient(735, 1010, 20, 700, 1010, 900); l.addColorStop(0, "#5fc4ff"); l.addColorStop(.3, "#1d5c96"); l.addColorStop(1, "#05070d"); G.fillStyle = l; G.fillRect(0, 0, W, H);
        G.fillStyle = "#04060b"; G.fillRect(0, 1240, W, 700); rect(560, 1180, 470, 26, 8, "#04060b"); rect(960, 1190, 24, 330, 4, "#04060b"); G.save(); G.translate(790, 1180); G.transform(1, 0, -.12, 1, 0, 0); rect(-13, -300, 26, 262, 8, "#d8f1ff"); rect(8, -304, 26, 270, 8, "#04060b"); rect(6, -60, 22, 60, 2, "#04060b"); G.restore();
        const bouge = seuil(u, 1.35, 1.6); acteur(400, 1525, 640, { j: [[1.5, .1], [1.42, -.05]], b: [[.85, 1.65], [.75, 1.6]], a: .16 - .2 * bouge, tete: .12 - .14 * bouge, c: "#04060b", bord: "#7fd0ff" }, 0, t * .2); rect(296, 1010, 34, 330, 17, "#04060b"); rect(296, 1290, 230, 40, 18, "#04060b"); rect(396, 1320, 24, 220, 6, "#04060b"); rect(316, 1520, 190, 22, 10, "#04060b");
        paru(seuil(u, 1.15, 1.3), () => { const n = F.p[0] || F.n; rect(330, 600, 640, 214, 40, "#e9f6ff"); G.fillStyle = "#e9f6ff"; G.beginPath(); G.moveTo(760, 800); G.lineTo(830, 870); G.lineTo(850, 800); G.fill(); ecrire(n, 380, 680, 54, "#2b6c9c", 540, 1, "left"); ecrire(X.une, 380, 768, 82, "#071019", 540, 0, "left"); }); G.globalAlpha = 1; return;
      }
      const v = u - 2.4, z = 1 + .05 * sort(seuil(v, 0, 2.6)); G.save(); G.translate(540, 900); G.scale(z, z); ecrire(F.n, 0, 0, 230, CREME, 850); ecrire(X.revient.replace("%s", R.annee + 1), 0, 112, 92, "#ffb45e", 850); G.restore(); paru(seuil(v, 1, 1.4), () => ecrire(R.court, 540, 1270, 52, "#b9a68e", 850, 1)); if (v < .18) { G.fillStyle = "rgba(255,241,214," + .7 * (1 - v / .18) * (calme ? 0 : 1) + ")"; G.fillRect(0, 0, W, H); }
    },
  };
  let F = M.film(R.lu || { n: "Nova", p: ["Max", "Zoé", "Tom"], j: 0, h: 0, s: 4 });
  function image(t) {
    const s = F.S.reduce((m, x) => t >= x.t ? x : m), u = t - s.t, dehors = s.q !== "cachee", fin = F.S.find(x => x.q === "fin").t, arret = Math.min(t, fin + .5), pas = arret * 150; G.setTransform(1, 0, 0, 1, 0, 0); G.globalAlpha = 1; G.textBaseline = "alphabetic"; G.save();
    if (dehors) { const c = s.q === "pote" && F.roles[s.k] === 5 && !calme ? 9 * seuil(u, .45, .6) * (1 - seuil(u, 2, 2.2)) : 0, z = 1.012 + (s.t && !calme ? .03 * Math.exp(-u * 9) : 0); G.translate(540 + Math.sin(t * 71) * c, 960 + Math.cos(t * 83) * c); G.scale(z, z); G.translate(-540, -960); decor(t, Math.min(1, arret / fin), pas); if (s.q === "lag" || s.q === "roule" || s.q === "titre" || s.q === "fin") { terre(t, pas); SCENES[s.q](u, t, F, pas, s); } else { SCENES[s.q](u, t, F, pas, s); terre(t, pas); } } else SCENES.cachee(u, t, F);
    G.restore(); if (s.t && dehors && u < .1 && !calme) { G.fillStyle = "rgba(255,226,160," + .5 * (1 - u / .1) + ")"; G.fillRect(0, 0, W, H); } if (dehors) { const n = Math.floor(t * 24); G.save(); G.translate(-(n * 97 % 256), -(n * 61 % 256)); G.fillStyle = G.createPattern(grain, "repeat"); G.fillRect(0, 0, W + 256, H + 256); G.restore(); }
  }
  function affiche() { // l'affiche du film : le titre, toute la troupe, et le petit texte serré du bas
    G.setTransform(1, 0, 0, 1, 0, 0); G.globalAlpha = 1; G.textBaseline = "alphabetic"; decor(0, .3, 300); troupe(F, .32, 300, F.p.length > 2 ? 450 : 520, F.p.length ? 700 + F.p.length * 45 : 560, 205); terre(0, 300); const l = X.titres[F.titre]; ecrire([...F.p.slice().reverse(), F.n].join("   "), 540, 190, 62, CREME, 850, 1); l.forEach((s, i) => ecrire(s, 540, 420 + i * 185, 210, CREME, 850));
    const b = [X.film.replace("%a", R.annee).replace("%n", F.n), ...F.p.map((n, i) => X.roles[F.roles[i]] + " : " + n)]; b.forEach((s, i) => ecrire(s, 540, 1530 + i * 58, i ? 46 : 58, i ? "#c9a184" : CREME, 850, 1)); ecrire(R.court, 540, 1850, 44, "#ffb45e", 850, 1);
  }

  // ---- Le son se fabrique à part, pendant qu'on regarde l'affiche
  let c = null, sortie = null, source = null, muet = false, piste = null, atelier = null, jeton = 0;
  const contexte = () => { c = c || new (window.AudioContext || window.webkitAudioContext)(); if (c.state === "suspended") c.resume(); return c; };
  function musique() {
    const n = ++jeton, sr = 44100, f = F; piste = null;
    return piste = new Promise(ok => { const rendre = l => { const b = new AudioBuffer({ length: l[0].length, sampleRate: sr, numberOfChannels: 2 }); l.forEach((x, i) => b.copyToChannel(x, i)); ok(n === jeton ? b : null); };
      try { if (atelier) atelier.terminate(); const u = URL.createObjectURL(new Blob(["const M=(" + fabrique + ")();onmessage=e=>{const l=M.son(e.data[0],e.data[1]);postMessage(l,l.map(x=>x.buffer))}"], { type: "text/javascript" })); atelier = new Worker(u); atelier.onmessage = e => rendre(e.data); atelier.onerror = () => rendre(M.son(f, sr)); atelier.postMessage([f, sr]); } catch (e) { rendre(M.son(f, sr)); } });
  }
  const taire = () => { if (source) { source.onended = null; source.stop(); source.disconnect(); source = null; } };
  function sonner(b, vers) { taire(); sortie = sortie || c.createGain(); if (!sortie.vu) { sortie.connect(c.destination); sortie.vu = true; } sortie.gain.value = muet ? 0 : 1; source = c.createBufferSource(); source.buffer = b; source.connect(sortie); if (vers) source.connect(vers); const t = c.currentTime + .08; source.start(t); return t; }

  // ---- La projection
  const scene = un("#scene"), suite = un("#suite"); let depart = 0, debut = 0, fige = 0, joue = false, enreg = null, jet = 0;
  function battre() {
    if (!joue) return; const mur = performance.now() / 1000; if (c.currentTime === fige && mur - debut > 1.5) { fige = -1; debut = mur; } // sans carte son, l'horloge du son ne part jamais : celle de la page prend le relais
    const t = Math.max(0, Math.min(F.FIN - .001, fige < 0 ? mur - debut : c.currentTime - depart)); image(t); if (enreg) un("#dit").textContent = X.cree.replace("%s", Math.ceil(F.FIN - t));
    if (t < F.FIN - .01) { jet = requestAnimationFrame(battre); return; } joue = false; if (enreg) { const e = enreg; enreg = null; e.stop(); } fini();
  }
  function fini() { suite.hidden = false; suite.classList.remove("cree"); un("#dit").textContent = un("#garder").hidden ? "" : X.prete; const lu = un("#lu"); lu.hidden = false; lu.replaceChildren(...[X.heros + " : " + F.n, ...F.p.map((n, i) => X.roles[F.roles[i]] + " : " + n)].map(s => { const l = document.createElement("li"); l.textContent = s; return l; })); }
  async function projeter(mag, vers) {
    cancelAnimationFrame(jet); joue = false; taire(); contexte(); scene.classList.add("ouverte"); document.body.classList.add("story"); suite.hidden = false; suite.classList.add("cree"); un("#dit").textContent = X.prepare; if (!mag) affiche(); const f = F, b = await (piste || musique()); if (!b || f !== F || !scene.classList.contains("ouverte")) return; suite.hidden = !mag; un("#dit").textContent = "";
    if (mag) { image(0); mag.start(); enreg = mag; } fige = c.currentTime; debut = performance.now() / 1000; depart = sonner(b, vers); joue = true; battre();
  }
  const oublier = () => { un("#garder").hidden = true; un("#video").hidden = false; un("#dit").textContent = ""; };
  function fermer() { if (enreg) return; joue = false; taire(); scene.classList.remove("ouverte"); document.body.classList.remove("story"); suite.hidden = true; affiche(); }
  un("#demande").onsubmit = e => {
    e.preventDefault(); const n = M.propre(un("#n").value); if (!n || enreg) return un("#n").focus();
    const f = { n, p: [...document.querySelectorAll(".potes input")].map(i => M.propre(i.value)).filter(Boolean), j: Number(un("[name=jeu]:checked").value), h: Number(un("#h").value.replace(/\D/g, "").slice(0, 5)), s: Math.floor(Math.random() * 1000) }; F = M.film(f); oublier(); if (document.activeElement) document.activeElement.blur(); musique(); projeter(); if (!doigt) scene.scrollIntoView({ block: "nearest", behavior: calme ? "auto" : "smooth" });
  };
  if (un("#regarder")) un("#regarder").onclick = () => { if (!enreg) projeter(); };
  un("#h").oninput = e => { const v = e.target.value.replace(/\D/g, "").slice(0, 5); e.target.value = v ? nb(Number(v)) : ""; };
  un("#fermer").onclick = fermer; un("#revoir").onclick = () => { if (!enreg) projeter(); }; un("#melanger").onclick = () => { if (enreg) return; F = M.film({ n: F.n, p: F.p, j: F.j, h: F.h, s: (F.s + 1 + Math.floor(Math.random() * 998)) % 1000 }); oublier(); musique(); projeter(); };
  un("#son").onclick = () => { muet = !muet; un("#son").setAttribute("aria-pressed", String(!muet)); if (sortie) sortie.gain.value = muet ? 0 : 1; };
  addEventListener("keydown", e => { if (e.key === "Escape" && scene.classList.contains("ouverte")) fermer(); });

  // ---- La vidéo, l'affiche, le lien
  async function donner(f) {
    if (doigt && navigator.canShare && navigator.canShare({ files: [f] })) return navigator.share({ files: [f] }).catch(() => 0);
    const a = document.createElement("a"); a.href = URL.createObjectURL(f); a.download = f.name; a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 9000);
  }
  un("#video").onclick = () => {
    const type = ["video/mp4;codecs=avc1.640028,mp4a.40.2", "video/mp4;codecs=avc1.42E028,mp4a.40.2", "video/webm;codecs=vp9,opus", "video/webm", "video/mp4"].find(x => window.MediaRecorder && MediaRecorder.isTypeSupported(x)), toile = un("#ecran"); if (!type || !toile.captureStream) { un("#dit").textContent = X.sans; return; }
    contexte(); const s = c.createMediaStreamDestination(), flux = toile.captureStream(30), bouts = []; flux.addTrack(s.stream.getAudioTracks()[0]); const mag = new MediaRecorder(flux, { mimeType: type, videoBitsPerSecond: 12e6, audioBitsPerSecond: 192e3 }); mag.ondataavailable = e => { if (e.data.size) bouts.push(e.data); };
    mag.onstop = () => { const f = new File(bouts, "generique." + (type.indexOf("mp4") > 0 ? "mp4" : "webm"), { type: type.split(";")[0] }), g = un("#garder"); if (g.href) URL.revokeObjectURL(g.href); g.href = URL.createObjectURL(f); g.download = f.name; g.hidden = false; un("#video").hidden = true; un("#dit").textContent = X.prete; g.onclick = e => { if (doigt && navigator.canShare && navigator.canShare({ files: [f] })) { e.preventDefault(); donner(f); } }; };
    projeter(mag, s);
  };
  un("#affiche").onclick = async () => { if (enreg) return; joue = false; taire(); affiche(); await donner(new File([await new Promise(ok => un("#ecran").toBlob(ok, "image/png"))], "affiche.png", { type: "image/png" })); };
  un("#envoyer").onclick = async e => {
    const b = e.currentTarget, nom = b.textContent, url = R.page + M.lien(F); if (doigt && navigator.share) return navigator.share({ text: X.message, url }).catch(() => 0);
    try { await navigator.clipboard.writeText(X.message + " " + url); } catch (e) { return prompt("", url); } b.textContent = X.copie; b.disabled = true; setTimeout(() => { b.textContent = nom; b.disabled = false; }, 2500);
  };
  const premiere = () => { if (!joue && !scene.classList.contains("ouverte")) affiche(); }; premiere(); Promise.all(["40px Gloock", "500 40px 'Barlow Condensed'"].map(f => document.fonts.load(f, "éà"))).then(premiere, premiere); if (R.lu) musique();
  window.vxGeneriqueTest = { image, affiche, regler: f => { F = M.film(f); return F; }, toile: g => { G = g; } }; // pour fabriquer la même vidéo image par image
}

const VX_CSS_GENERIQUE = [
  ":root{--a:#ffb45e}h1{text-wrap:balance}form input:not([type=radio]){width:100%;height:58px;padding:0 20px;border:0;border-radius:16px;background:var(--carte);font-size:19px;font-weight:600}form input::placeholder{color:#5d626e;font-weight:500}#n,#h,.potes{max-width:520px}#n,.potes{margin-bottom:24px}.potes{display:grid;grid-template-columns:1fr 1fr;gap:10px}#h{display:block;max-width:220px}.jeux input:checked+span{background:var(--a)}",
  ".aller{display:inline-flex;align-items:center;justify-content:center;height:64px;margin-top:26px;padding:0 34px;border-radius:18px;background:var(--a);color:#150a12;font-size:20px;font-weight:700}#regarder{margin:0}.tien{margin-top:56px;font-size:30px}.recit{background:#150a12}.suite{background:linear-gradient(#0000,#000000f0 64px)}.suite .fort{background:var(--a);color:#150a12}",
].join("");
