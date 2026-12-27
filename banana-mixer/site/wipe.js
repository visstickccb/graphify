// Page « Prochain wipe Rust » : /visxeur/wipe et /visxeur/next-wipe, l'agenda /visxeur/wipe.ics, et /wipe sur Discord
// La règle de Facepunch : le premier jeudi du mois, vers 19 h à Londres. Vérifiée sur les annonces Steam de Rust le 26/12/2026 : 96 mois sur 99

// Les n prochains wipes après « depuis », en millisecondes. À Londres, le premier jeudi est à l'heure d'été d'avril à octobre
function vxWipes(depuis, n) {
  const d = new Date(depuis), l = [];
  for (let m = 0; l.length < n; m++) {
    const un = new Date(Date.UTC(d.getUTCFullYear(), d.getUTCMonth() + m, 1)), mois = un.getUTCMonth(), t = +un + ((11 - un.getUTCDay()) % 7) * 864e5 + (mois > 2 && mois < 10 ? 18 : 19) * 36e5;
    if (t > depuis) l.push(t);
  }
  return l;
}

const VX_WIPE = {
  titre: ["Prochain wipe Rust : la date, l'heure et le compte à rebours · Visxeur", "Next Rust wipe: date, time and live countdown · Visxeur"],
  resume: ["Le prochain wipe forcé de Rust est le %s. Compte à rebours à ton heure, agenda et dates des 12 prochains.", "The next Rust force wipe is on %s. Countdown in your time zone, calendar and the next 12 dates."],
  h1: ["Prochain wipe Rust", "Next Rust wipe"], intro: ["Le %s, vers 20 h à Paris. Sur tous les serveurs.", "%s, around %h in New York. On every server."],
  unites: [["jours", "heures", "minutes", "secondes"], ["days", "hours", "minutes", "seconds"]], court: [["j", "h", "min"], ["d", "h", "min"]],
  ici: ["%s, à l'heure de chez toi", "%s, your time"], neuf: ["Le wipe vient de passer : la carte est toute neuve. Le prochain est dans :", "The wipe just happened: the map is brand new. The next one is in:"],
  voir: ["Voir le wipe", "Watch the wipe"], jour: ["Jour %s du wipe", "Wipe day %s"], carte: ["Une île de Rust vue du ciel. Les bases s'y ajoutent chaque jour, jusqu'au wipe.", "A Rust island from above. Bases fill it day after day, until the wipe."],
  note: ["L'île se remplit au fil du mois. Elle n'est pas la carte d'un vrai serveur.", "The island fills up during the month. It isn't a real server's map."],
  google: ["Google Agenda", "Google Calendar"], ics: ["iPhone et Outlook", "iPhone and Outlook"], agenda: ["Ne plus jamais le rater", "Never miss it again"], agenda2: ["Un clic, et tous les wipes sont dans ton agenda.", "One click, and every wipe is in your calendar."],
  discord: ["Copier pour Discord", "Copy for Discord"], copie: ["Copié, colle-le dans ton salon", "Copied, paste it in your channel"], message: ["Prochain wipe Rust : %s", "Next Rust wipe: %s"], bot: ["Ou tape /wipe dans ton Discord", "Or type /wipe in your Discord"],
  dates: ["Les 12 prochains wipes", "The next 12 wipes"], date: ["Date", "Date"], heure: ["Heure de Paris", "New York time"], dans: ["Dans", "In"], duree: ["Durée du wipe", "Wipe length"], jours: ["%s jours", "%s days"], semaines: ["%s semaines", "%s weeks"], demain: ["moins d'un jour", "less than a day"],
  part: ["Ce qui part", "What goes"], reste: ["Ce qui reste", "What stays"],
  partent: [["La carte", "Toutes les bases", "Les coffres et ce que tu portes"], ["The map", "Every base", "Boxes and everything you carry"]],
  restent: [["Tes skins", "Tes heures de jeu", "Tes plans appris, sauf si le serveur les efface aussi"], ["Your skins", "Your hours played", "Your blueprints, unless the server wipes them too"]],
  avant: ["Le soir du wipe, on raide à quoi ?", "First raid of the wipe?"], avant2: ["Compte tes explosifs porte par porte, et envoie le plan à ton équipe.", "Count your explosives door by door, and send the plan to your team."], raid: ["Calculer un raid", "Plan a raid"],
  questions: [[
    ["Le wipe forcé, c'est quoi ?", "Une fois par mois, la grosse mise à jour de Rust oblige tous les serveurs à repartir d'une carte neuve. Tout le monde recommence en même temps."],
    ["À quelle heure exactement ?", "La mise à jour arrive vers 19 h à Londres, donc 20 h à Paris. Ensuite, chaque serveur doit l'installer et redémarrer : compte de quelques minutes à plus d'une heure selon le tien."],
    ["C'est vraiment toujours le premier jeudi du mois ?", "Presque : on a retrouvé une mise à jour ce jour-là pour 96 des 99 derniers mois, dans les annonces Steam de Rust. Si Facepunch décale, ce sera dit sur rust.facepunch.com."],
    ["Mon serveur wipe plus souvent, pourquoi ?", "Beaucoup de serveurs effacent aussi leur carte chaque semaine ou toutes les deux semaines. C'est leur choix : regarde leur nom ou leur description dans la liste des serveurs."],
  ], [
    ["What is a force wipe?", "Once a month, Rust's big update makes every server start again on a fresh map. Everyone starts over at the same time."],
    ["What time exactly?", "The update lands around 7 PM in London, usually 2 PM in New York. Then every server has to install it and restart: from a few minutes to more than an hour depending on yours."],
    ["Is it really always the first Thursday of the month?", "Almost: we found an update on that day for 96 of the last 99 months in Rust's Steam announcements. If Facepunch moves it, they'll say so on rust.facepunch.com."],
    ["My server wipes more often, why?", "Many servers also wipe their map every week or every two weeks. That's their choice: check their name or description in the server list."],
  ]],
  mention: ["Visxeur n'est pas affilié à Facepunch Studios.", "Visxeur isn't affiliated with Facepunch Studios."],
};
const VX_WIPE_LIEUX = [["fr-FR", "Europe/Paris"], ["en-US", "America/New_York"]], VX_WIPE_ADRESSES = ["/visxeur/wipe", "/visxeur/next-wipe"];
const vxWipeDit = (t, en, o) => new Date(t).toLocaleString(VX_WIPE_LIEUX[en][0], Object.assign({ timeZone: VX_WIPE_LIEUX[en][1] }, o));
const vxWipeJour = (t, en) => vxWipeDit(t, en, { weekday: "long", day: "numeric", month: "long", year: "numeric" }).replace(/ 1 (?=\D)/, " 1er ");

async function vxWipePage(env, request, url) {
  const en = url.pathname === VX_WIPE_ADRESSES[0] ? 0 : 1, x = {}, la = Date.now(), dates = vxWipes(la, 13), avant = vxWipes(la - 40 * 864e5, 2).filter(t => t <= la).pop();
  for (const k in VX_WIPE) x[k] = VX_WIPE[k][en];
  if (url.pathname === "/visxeur/wipe.ics") return vxWipeAgenda(env, url.searchParams.get("l") === "en" ? 1 : 0, dates[0]);
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "wipe");
  const adresses = VX_WIPE_ADRESSES.map(p => env.URL_BOT + p), jour = vxWipeJour(dates[0], en), heure = t => vxWipeDit(t, en, { hour: "numeric", minute: "2-digit" }), date = t => new Date(t).toISOString().replace(/[-:]|\.\d+/g, "");
  const google = "https://calendar.google.com/calendar/render?" + new URLSearchParams({ action: "TEMPLATE", text: "Wipe Rust", dates: date(dates[0]) + "/" + date(dates[0] + 36e5), ctz: "Europe/London", recur: "RRULE:FREQ=MONTHLY;BYDAY=1TH", details: adresses[en] });
  const liste = l => "<ul>" + l.map(t => "<li>" + t + "</li>").join("") + "</ul>";
  const page = Object.fromEntries(["court", "ici", "neuf", "jour", "copie", "message"].map(k => [k, x[k]]));
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + vxApercu(x.h1 + (en ? ": " : " : ") + jour, x.resume.replace("%s", jour), adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_WIPE + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["raid", "raid-calculator"][en] + '">Raid</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro.replace("%s", jour).replace("%h", heure(dates[0])) + "</p>" +
    '<section id="mois"><canvas id="ile" width="1080" height="470" role="img" aria-label="' + x.carte + '"></canvas><div class="dessus"><p id="neuf" hidden></p><div id="compte" role="timer">' + x.unites.map(u => "<span><b>–</b><small>" + u + "</small></span>").join("") + '</div><p id="ici"></p><button type="button" id="voir">' + x.voir + '</button></div><output id="jour" hidden></output></section><p class="note">' + x.note + "</p>" +
    '<section class="rappel"><div><h2>' + x.agenda + "</h2><p>" + x.agenda2 + '</p></div><div class="liens"><a href="' + vxEsc(google) + '" rel="noopener" target="_blank">' + x.google + '</a><a href="/visxeur/wipe.ics' + (en ? "?l=en" : "") + '">' + x.ics + '</a><button type="button" id="copier">' + x.discord + '</button></div></section><p class="note"><a href="/visxeur/bot">' + x.bot + "</a></p>" +
    "<h2>" + x.dates + '</h2><div class="dates"><table><thead><tr><th>' + x.date + "</th><th>" + x.heure + "</th><th>" + x.dans + "</th><th>" + x.duree + "</th></tr></thead><tbody>" +
    dates.slice(0, 12).map((t, i) => { const j = Math.floor((t - la) / 864e5); return "<tr><th><time datetime=\"" + new Date(t).toISOString() + '">' + vxWipeJour(t, en) + "</time></th><td>" + heure(t) + "</td><td>" + (j ? x.jours.replace("%s", j).replace(/^1 (jour|day)s/, "1 $1") : x.demain) + "</td><td>" + x.semaines.replace("%s", Math.round((dates[i + 1] - t) / 6048e5)) + "</td></tr>"; }).join("") + "</tbody></table></div>" +
    '<div class="part"><section><h2>' + x.part + "</h2>" + liste(x.partent) + "</section><section><h2>" + x.reste + "</h2>" + liste(x.restent) + "</section></div>" +
    '<section class="direct"><div><h2>' + x.avant + "</h2><p>" + x.avant2 + '</p></div><a href="/visxeur/' + ["raid", "raid-calculator"][en] + '">' + x.raid + "</a></section>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + '<p class="mention">' + x.mention + "</p></section>" + vxAutres(en, "wipe") + "</main>" +
    "<script>(" + vxWipeJeu + ")(" + JSON.stringify({ dates: [avant, ...dates], dit: page, langue: ["fr", "en"][en], page: adresses[en] }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

// Un seul rendez-vous qui se répète : les dates restent bonnes des années après, sans revenir sur le site
function vxWipeAgenda(env, en, premier) {
  const zone = (nom, de, vers, debut, mois) => ["BEGIN:" + nom, "TZOFFSETFROM:" + de, "TZOFFSETTO:" + vers, "DTSTART:" + debut, "RRULE:FREQ=YEARLY;BYMONTH=" + mois + ";BYDAY=-1SU", "END:" + nom];
  const jour = new Date(premier).toISOString().slice(0, 10).replace(/-/g, "");
  return new Response(["BEGIN:VCALENDAR", "VERSION:2.0", "PRODID:-//Visxeur//Wipe Rust//FR", "BEGIN:VTIMEZONE", "TZID:Europe/London", ...zone("DAYLIGHT", "+0000", "+0100", "19810329T010000", 3), ...zone("STANDARD", "+0100", "+0000", "19961027T020000", 10), "END:VTIMEZONE",
    "BEGIN:VEVENT", "UID:wipe-rust@visxeur", "DTSTAMP:" + jour + "T000000Z", "DTSTART;TZID=Europe/London:" + jour + "T190000", "DURATION:PT1H", "RRULE:FREQ=MONTHLY;BYDAY=1TH", "SUMMARY:Wipe Rust", "URL:" + env.URL_BOT + VX_WIPE_ADRESSES[en],
    "BEGIN:VALARM", "ACTION:DISPLAY", "DESCRIPTION:Wipe Rust", "TRIGGER:-PT1H", "END:VALARM", "END:VEVENT", "END:VCALENDAR", ""].join("\r\n"), { headers: { "Content-Type": "text/calendar; charset=utf-8", "Content-Disposition": 'attachment; filename="wipe-rust.ics"' } });
}

// /wipe : Discord affiche lui-même l'heure de chacun et le compte à rebours
function vxWipeMessage(env, en) {
  const l = vxWipes(Date.now(), 4).map(t => t / 1000), bouton = (label, url) => ({ type: 2, style: 5, label, url: env.URL_BOT + url });
  return { embeds: [{ color: 0xCD412B, title: VX_WIPE.h1[en], description: "## <t:" + l[0] + ":R>\n<t:" + l[0] + ":F>", thumbnail: { url: "https://files.facepunch.com/rust/item/cupboard.tool_256.png" }, fields: [{ name: ["Ensuite", "After that"][en], value: l.slice(1).map(t => "<t:" + t + ":D>").join("\n") }] }],
    allowed_mentions: { parse: [] }, components: [{ type: 1, components: [bouton(["Le mettre dans mon agenda", "Add it to my calendar"][en], VX_WIPE_ADRESSES[en]), bouton(["Avoir /wipe partout", "Get /wipe everywhere"][en], "/visxeur/bot")] }] };
}

function vxWipeJeu(R) {
  "use strict";
  const un = s => document.querySelector(s), X = R.dit, toile = un("#ile"), c = toile.getContext("2d"), L = toile.width, H = toile.height, calme = matchMedia("(prefers-reduced-motion: reduce)").matches;
  const hasard = g => () => { g = g + 0x6D2B79F5 | 0; let t = Math.imul(g ^ g >>> 15, 1 | g); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
  const melange = (a, b, k) => a.map((v, i) => v + (b[i] - v) * k), entre = (v, a, b) => Math.max(0, Math.min(1, (v - a) / (b - a)));
  let rang = 0, encours = false;

  // ---- Une île par mois : neige au nord, désert au sud, comme dans le jeu. Les bases arrivent surtout les premiers jours
  const iles = {};
  function ile(graine) {
    if (iles[graine]) return iles[graine];
    const r = hasard(graine), l = L / 2, h = H / 2, table = Float32Array.from({ length: 4096 }, r), haut = new Float32Array(l * h), lisse = t => t * t * (3 - 2 * t);
    const bruit = (x, y) => { const i = Math.floor(x), j = Math.floor(y), u = lisse(x - i), v = lisse(y - j), n = (a, b) => table[(a & 63) + (b & 63) * 64], a = n(i, j), b = n(i, j + 1); return (a + (n(i + 1, j) - a) * u) * (1 - v) + (b + (n(i + 1, j + 1) - b) * u) * v; };
    for (let y = 0; y < h; y++) for (let x = 0; x < l; x++) {
      let n = 0, f = 1 / 74, a = .5; for (let o = 0; o < 5; o++) { n += a * bruit(x * f + o * 17, y * f + o * 9); f *= 2.05; a *= .5; }
      const dx = (x / l - .655) / .33, dy = (y / h - .5) / .5;
      haut[y * l + x] = n * 1.15 + .1 - .62 * Math.pow(dx * dx + dy * dy, 1.25);
    }
    const f = document.createElement("canvas"); f.width = l; f.height = h;
    const g = f.getContext("2d"), image = g.createImageData(l, h), mer = .3;
    for (let y = 0; y < h; y++) for (let x = 0; x < l; x++) {
      const i = y * l + x, n = haut[i], pente = n - haut[Math.max(0, y - 1) * l + Math.max(0, x - 1)], ou = y / h + (n - .5) * .35;
      let k;
      if (n < mer) k = melange([14, 38, 51], [52, 116, 124], entre(n, mer - .22, mer));
      else {
        k = melange([106, 116, 66], [74, 92, 50], entre(n, .4, .55));
        k = melange(k, [188, 150, 98], entre(ou, .6, .72)); k = melange(k, [226, 232, 236], entre(ou, .36, .26));
        k = melange(k, [118, 110, 101], entre(Math.abs(pente), .013, .024)); k = melange([205, 184, 138], k, entre(n, mer + .012, mer + .03));
        k = k.map(v => v * (1 + Math.max(-.4, Math.min(.35, pente * 22))));
      }
      image.data.set([k[0], k[1], k[2], 255], i * 4);
    }
    g.putImageData(image, 0, 0);
    const bases = [];
    for (let essai = 0; essai < 6000 && bases.length < 150; essai++) {
      const x = 8 + r() * (l - 16) | 0, y = 8 + r() * (h - 16) | 0, n = haut[y * l + x];
      if (n < mer + .03 || Math.abs(n - haut[(y - 1) * l + x - 1]) > .015 || bases.some(b => Math.hypot(b.x - x * 2, b.y - y * 2) < 26)) continue;
      const cases = [[0, 0]], taille = 1 + r() * r() * 12;
      while (cases.length < taille) { const [a, b] = cases[r() * cases.length | 0], d = [[1, 0], [-1, 0], [0, 1], [0, -1]][r() * 4 | 0], s = [a + d[0], b + d[1]]; if (!cases.some(q => q[0] === s[0] && q[1] === s[1])) cases.push(s); }
      bases.push({ x: x * 2, y: y * 2, nee: Math.pow(r(), 2.4) * .92, cases });
    }
    return iles[graine] = { fond: f, bases };
  }
  function carte(graine, p) {
    const i = ile(graine); c.imageSmoothingQuality = "high"; c.drawImage(i.fond, 0, 0, L, H);
    c.strokeStyle = "#ffffff12"; c.lineWidth = 1; c.beginPath(); for (let x = L % 78 / 2; x < L; x += 78) { c.moveTo(x, 0); c.lineTo(x, H); } for (let y = 1; y < H; y += 78) { c.moveTo(0, y); c.lineTo(L, y); } c.stroke();
    for (const b of i.bases) {
      const age = p - b.nee; if (age <= 0) continue;
      const n = Math.min(b.cases.length, 1 + age * 26 | 0), t = 6, vues = b.cases.slice(0, n), pose = (couleur, m, d) => { c.fillStyle = couleur; for (const [x, y] of vues) c.fillRect(b.x + x * t - m + d, b.y + y * t - m + d, t + 2 * m, t + 2 * m); };
      pose("#0006", 1, 2.5); pose("#14110f", 1.2, 0); pose(age < .06 ? "#a9713f" : age < .28 ? "#b9b2a6" : "#a3512f", 0, 0);
    }
  }
  const graine = i => Math.round(R.dates[i] / 1e7) | 0, avance = t => (t - R.dates[rang]) / (R.dates[rang + 1] - R.dates[rang]);
  const dessiner = () => carte(graine(rang), avance(Date.now()));

  // La vague passe de gauche à droite et laisse une autre carte derrière elle
  function vague(de, vers, fini) {
    if (calme) { vers(); return fini(); }
    const debut = performance.now();
    requestAnimationFrame(function pas(t) {
      const k = Math.max(0, t - debut) / 1500, x = -120 + (L + 240) * (k < 1 ? k * k * (3 - 2 * k) : 1), bord = y => x + Math.sin(y / 34 + t / 160) * 12 + Math.sin(y / 13 - t / 110) * 5;
      de(); c.save(); c.beginPath(); c.moveTo(0, 0); for (let y = 0; y <= H; y += 6) c.lineTo(bord(y), y); c.lineTo(0, H); c.clip(); vers(); c.restore();
      for (const [large, couleur] of [[90, "#3a8d9a55"], [44, "#8fd6da77"], [12, "#ffffffdd"]]) { c.strokeStyle = couleur; c.lineWidth = large; c.beginPath(); for (let y = -10; y <= H + 10; y += 6) c.lineTo(bord(y) + large / 2 - 6, y); c.stroke(); }
      if (k < 1) requestAnimationFrame(pas); else { vers(); fini(); }
    });
  }
  function montrer() {
    if (encours) return; encours = un("#voir").disabled = true;
    const suite = graine(rang + 1), jours = Math.round((R.dates[rang + 2] - R.dates[rang + 1]) / 864e5), dit = un("#jour");
    vague(dessiner, () => carte(suite, 0), () => {
      const debut = performance.now(), duree = calme ? 1 : 6000; dit.hidden = false;
      requestAnimationFrame(function pas(t) {
        const p = Math.max(0, Math.min(1, (t - debut) / duree)); carte(suite, p); dit.textContent = X.jour.replace("%s", Math.max(1, Math.ceil(p * jours)));
        if (p < 1) return requestAnimationFrame(pas);
        setTimeout(() => vague(() => carte(suite, 1), dessiner, () => { dit.hidden = true; encours = un("#voir").disabled = false; }), 1500);
      });
    });
  }

  // ---- Le compte à rebours : arrivé à zéro sous les yeux du joueur, la vague passe pour de vrai
  function seconde() {
    const la = Date.now();
    if (la >= R.dates[rang + 1]) { if (rang + 3 >= R.dates.length) return location.reload(); const avant = graine(rang); rang++; if (!encours) { encours = true; vague(() => carte(avant, 1), dessiner, () => { encours = false; }); } }
    const s = Math.max(0, Math.ceil((R.dates[rang + 1] - la) / 1000)), v = [s / 86400 | 0, (s / 3600 | 0) % 24, (s / 60 | 0) % 60, s % 60];
    document.querySelectorAll("#compte b").forEach((b, i) => { const t = i ? String(v[i]).padStart(2, "0") : String(v[i]); if (b.textContent !== t) b.textContent = t; });
    un("#neuf").hidden = la - R.dates[rang] > 864e5; un("#neuf").textContent = X.neuf;
    document.title = (v[0] ? v[0] + " " + X.court[0] + " " + v[1] + " " + X.court[1] : v[1] + " " + X.court[1] + " " + v[2] + " " + X.court[2]) + " · Wipe Rust";
    un("#ici").textContent = X.ici.replace("%s", new Date(R.dates[rang + 1]).toLocaleString(R.langue, { weekday: "long", day: "numeric", month: "long", hour: "numeric", minute: "2-digit" }));
    setTimeout(seconde, 1000 - Date.now() % 1000);
  }
  dessiner(); seconde(); setInterval(() => { if (!encours && !document.hidden) dessiner(); }, 600000);
  un("#voir").onclick = montrer;
  un("#copier").onclick = async () => {
    const b = un("#copier"), t = R.dates[rang + 1] / 1000, texte = X.message.replace("%s", "<t:" + t + ":F> (<t:" + t + ":R>)") + "\n<" + R.page + ">", nom = b.textContent;
    try { await navigator.clipboard.writeText(texte); } catch (e) { return prompt("", texte); }
    b.textContent = X.copie; b.disabled = true; setTimeout(() => { b.textContent = nom; b.disabled = false; }, 2500);
  };
}

const VX_CSS_WIPE = [
  "#mois{position:relative;overflow:hidden;border-radius:26px;background:#0e2633}#ile{display:block;width:100%;height:470px;object-fit:cover;object-position:80% 50%}",
  ".dessus{position:absolute;inset:0;display:flex;flex-direction:column;justify-content:center;align-items:flex-start;padding:32px 40px;background:linear-gradient(90deg,#0b1a23 6%,#0b1a23d9 28%,#0b1a2300 58%);pointer-events:none}.dessus button{pointer-events:auto}.dessus p{max-width:420px;margin:0 0 14px}",
  "#compte{display:grid;grid-template-columns:auto auto auto;gap:0 26px;font-variant-numeric:tabular-nums}#compte span:first-child{grid-column:1/-1}#compte b{display:block;font-size:44px;line-height:1.05;letter-spacing:-.03em}#compte span:first-child b{font-size:clamp(96px,13vw,148px);line-height:.95;letter-spacing:-.055em}#compte small{font-size:16px;color:#c3d0d6}#compte span:first-child{display:flex;align-items:baseline;gap:14px;margin-bottom:10px}#compte span:first-child small{font-size:24px}",
  "#ici{margin:20px 0 22px!important;color:#c3d0d6}#ici::first-letter{text-transform:uppercase}#voir{height:48px;padding:0 24px;border-radius:14px;background:var(--a);color:#101114;font-weight:700}#voir:disabled{opacity:.45;cursor:default}#jour{position:absolute;right:24px;bottom:20px;padding:8px 16px;border-radius:12px;background:#0b1a23d9;font-weight:600;font-variant-numeric:tabular-nums}",
  ".note{margin:12px 4px 0;font-size:14px;color:var(--d)}.note a{color:var(--d);text-underline-offset:4px}.note a:hover{color:var(--t)}",
  ".rappel{display:flex;justify-content:space-between;align-items:center;gap:20px 32px;margin-top:44px;padding:30px 36px;border-radius:26px;background:var(--carte)}.rappel h2{margin:0 0 6px}.rappel p{margin:0;color:var(--d)}.liens{display:flex;flex:none;gap:10px}.liens a,.liens button{display:inline-flex;align-items:center;height:48px;padding:0 20px;border-radius:14px;background:var(--creux);color:var(--t);font-weight:600;text-decoration:none}.liens a:first-child{background:var(--a);color:#101114}",
  "table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}.dates{overflow-x:auto;padding:20px 24px 8px;border-radius:22px;background:var(--carte)}thead th{padding:0 12px 10px;color:var(--d);font-size:14px;font-weight:500;text-align:right}thead th:first-child,tbody th{text-align:left;padding-left:0}tbody th{padding:12px 12px 12px 0;font-weight:500}tbody th::first-letter,time::first-letter{text-transform:uppercase}time{display:inline-block}td{padding:12px;text-align:right;color:var(--d);white-space:nowrap}tbody tr{border-top:1px solid #ffffff0f}tbody tr:first-child th,tbody tr:first-child td{color:var(--a);font-weight:700}",
  ".part{display:grid;grid-template-columns:1fr 1fr;gap:20px;margin-top:44px}.part section{padding:28px 32px;border-radius:22px;background:var(--carte)}.part h2{margin:0 0 12px}.part ul{display:grid;gap:8px;margin:0;padding:0;list-style:none;color:var(--d);font-size:18px}.part section:first-child li{text-decoration:line-through;text-decoration-color:#cd412b;text-decoration-thickness:2px}.part section:last-child li{color:var(--t)}",
  ".direct{display:flex;justify-content:space-between;align-items:center;gap:32px;margin-top:20px;padding:32px 36px;border-radius:26px;background:#1d2130}.direct h2{margin:0 0 6px}.direct p{max-width:560px;margin:0;color:#b9bfcd}.direct a{flex:none;padding:14px 24px;border-radius:14px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}.questions .mention{margin-top:32px;font-size:14px}",
  "@media(max-width:900px){.rappel{flex-direction:column;align-items:flex-start}.liens{flex-wrap:wrap}}",
  "@media(max-width:620px){#mois{display:flex;flex-direction:column-reverse;background:#0b1a23}#ile{height:auto;aspect-ratio:3/2;object-position:100% 50%}.dessus{position:static;padding:26px 22px 14px;background:none}#compte b{font-size:36px}#compte{gap:0 20px}#jour{right:14px;bottom:14px}.rappel,.direct{padding:24px 22px}.direct{flex-direction:column;align-items:flex-start;gap:18px}.liens{width:100%}.liens a,.liens button{flex:1 1 100%;justify-content:center}.part{grid-template-columns:minmax(0,1fr)}.dates{padding:16px 18px 4px}.dates :is(td,th):is(:nth-child(2),:nth-child(3)){display:none}}",
].join("");
