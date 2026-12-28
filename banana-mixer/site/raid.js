// ---------- Raid : /visxeur/raid, /visxeur/raid-calculator en anglais (public, sans compte ni cookie) ----------
// Ce qu'il faut pour casser chaque porte et chaque mur de Rust. Les chiffres viennent de rust-companion/app/data (test-visxeur.mjs vérifie qu'ils sont les mêmes).
const VX_RAID_DATE = "2026-12-21";

// Le texte de cette fonction est recopié dans la page.
function vxRaid() {
  // Image officielle, puis pour une unité : soufre, charbon, fragments de métal, carburant, tuyaux, pièces électroniques, corde, tissu
  const EXPLOSIFS = [
    ["explosive.timed", [2200, 3000, 200, 60, 0, 2, 0, 5]], ["ammo.rocket.basic", [1400, 1950, 100, 30, 2, 0, 0, 0]], ["ammo.rocket.hv", [200, 300, 0, 0, 1, 0, 0, 0]], ["explosive.satchel", [480, 720, 80, 0, 0, 0, 1, 10]],
    ["ammo.rifle.explosive", [25, 30, 5, 0, 0, 0, 0, 0]], ["grenade.beancan", [120, 180, 20, 0, 0, 0, 0, 0]], ["ammo.rocket.fire", [300, 450, 0, 75, 2, 0, 0, 0]],
  ];
  const BALLES = 4;  // fabriquées par deux
  // Code dans l'adresse, image officielle ou matière du mur, points de vie, puis combien il en faut de chaque (0 : aucune source fiable)
  const CIBLES = [
    ["pt", "door.hinged.metal", 250, [1, 2, 11, 4, 63, 18, 0]], ["pg", "wall.frame.garagedoor", 600, [2, 3, 25, 9, 150, 42, 0]], ["pb", "door.hinged.toptier", 1000, [3, 5, 42, 15, 250, 69, 0]], ["po", "door.hinged.wood", 200, [1, 1, 4, 2, 19, 6, 1]],
    ["mp", "pierre", 500, [2, 4, 32, 10, 185, 46, 0]], ["mm", "metal", 1000, [4, 8, 67, 23, 400, 112, 0]], ["mb", "blinde", 2000, [8, 15, 134, 46, 799, 223, 0]], ["mo", "bois", 250, [1, 2, 9, 3, 49, 0, 1]],
    ["ep", "wall.external.high.stone", 500, [2, 4, 0, 10, 185, 46, 0]], ["eo", "wall.external.high", 500, [2, 3, 18, 6, 98, 26, 1]], ["tr", "floor.ladder.hatch", 250, [1, 2, 11, 4, 63, 18, 0]], ["tb", "floor.ladder.hatch.toptier", 1000, [3, 5, 0, 15, 250, 0, 0]],
    ["ba", "wall.window.bars.metal", 500, [2, 4, 0, 12, 200, 56, 0]], ["vt", "wall.window.glass.reinforced", 350, [2, 3, 0, 0, 140, 0, 0]], ["vr", "wall.window.bars.toptier", 500, [2, 4, 0, 12, 0, 0, 0]], ["co", "wall.frame.shopfront.metal", 750, [3, 6, 0, 18, 300, 84, 0]],
    ["ar", "cupboard.tool", 100, [1, 1, 2, 1, 10, 0, 0]],
  ];
  const PLUSIEURS = 99, PAS = 40;  // PAS : le calcul se fait au quarantième de point de vie
  // Dégâts d'une unité. Connus pour les murs ; ailleurs, points de vie / nombre, qui ne sous-estime jamais
  function degats(t, e) {
    const [, matiere, pv, n] = CIBLES[t];
    if (/^(pierre|metal|blinde)$/.test(matiere) && e < 2) return [275, 137.575][e];
    return matiere === "metal" && e === BALLES ? 2.5 : n[e] ? pv / n[e] : 0;
  }
  const soufre = n => n.reduce((s, k, e) => s + (e === BALLES ? Math.ceil(k / 2) * 2 : k) * EXPLOSIFS[e][1][0], 0);

  // Une structure : ce qu'on prend dans les coffres (presque gratuit), puis ce qu'on fabrique, au moins de soufre possible. null : on ne peut pas
  function casser(t, stock, permis) {
    const pv = CIBLES[t][2], haut = pv * PAS, cout = new Float64Array(haut + 1).fill(Infinity), choix = new Int8Array(haut + 1), couches = [];
    const d = EXPLOSIFS.map((_, e) => Math.floor(degats(t, e) * PAS + 1e-9)), prix = e => EXPLOSIFS[e][1][0], faits = EXPLOSIFS.map((_, e) => e).filter(e => permis[e] && d[e]);
    cout[0] = 0;
    for (let h = 1; h <= haut; h++) for (const e of faits) { const c = prix(e) + cout[Math.max(0, h - d[e])]; if (c < cout[h] - 1e-9) { cout[h] = c; choix[h] = e; } }
    EXPLOSIFS.forEach((_, e) => {
      let n = d[e] ? Math.min(stock[e], Math.ceil(haut / d[e])) : 0;
      for (let k = 1; n > 0; n -= k, k *= 2) {  // par paquets de 1, 2, 4… : peu de couches, tous les nombres possibles
        const p = Math.min(k, n), pris = new Uint8Array(haut + 1);
        for (let h = haut; h > 0; h--) { const c = p * prix(e) / 1000 + cout[Math.max(0, h - p * d[e])]; if (c < cout[h] - 1e-9) { cout[h] = c; pris[h] = 1; } }
        couches.push([e, p, pris]); k = p;
      }
    });
    if (cout[haut] === Infinity) return null;
    const pris = EXPLOSIFS.map(() => 0), faire = EXPLOSIFS.map(() => 0);
    let h = haut;
    for (const [e, p, l] of couches.reverse()) if (l[h]) { pris[e] += p; h = Math.max(0, h - p * d[e]); }
    while (h > 0) { faire[choix[h]]++; h = Math.max(0, h - d[choix[h]]); }
    // L'arrondi peut compter une petite unité de trop : on la retire, la plus chère d'abord
    const vrai = () => pris.reduce((s, n, e) => s + (n + faire[e]) * degats(t, e), 0);
    for (const l of [faire, pris]) for (const e of EXPLOSIFS.map((_, i) => i).sort((a, b) => prix(b) - prix(a))) while (l[e] && vrai() - degats(t, e) >= pv - 1e-6) l[e]--;
    // À prix égal ou moindre, un seul explosif est plus simple
    if (!pris.some(n => n)) for (const e of faits) { const seul = EXPLOSIFS.map((_, i) => i === e ? CIBLES[t][3][e] : 0); if (seul[e] && soufre(seul) <= soufre(faire)) return { pris, faire: seul }; }
    return { pris, faire };
  }
  // Tout le chemin : { type: combien }. Le plus solide d'abord, avec ce qui reste dans les coffres
  function plan(chemin, stock, permis) {
    const reste = EXPLOSIFS.map((_, e) => stock[e] || 0), pris = reste.map(() => 0), faire = reste.map(() => 0);
    for (const [t, n] of Object.entries(chemin).sort((a, b) => CIBLES[b[0]][2] - CIBLES[a[0]][2])) {
      for (let k = 0; k < n; k++) {
        const vide = !reste.some((s, e) => s && degats(t, e)), r = casser(t, reste, permis), fois = vide ? n - k : 1;
        if (!r) return null;
        r.pris.forEach((q, e) => { pris[e] += q; reste[e] -= q; faire[e] += r.faire[e] * fois; });
        if (vide) break;
      }
    }
    return { pris, faire, soufre: soufre(faire) };
  }
  // Tout le chemin avec un seul explosif, sans les coffres
  const seul = (chemin, e) => Object.entries(chemin).reduce((s, [t, n]) => CIBLES[t][3][e] ? s + n * CIBLES[t][3][e] : Infinity, 0);

  // « pt-pg2-mp » : l'adresse qu'on envoie à son équipe
  const ecrire = chemin => Object.entries(chemin).map(([t, n]) => [+t, n]).map(([t, n]) => CIBLES[t][0] + (n > 1 ? n : "")).join("-");
  function lire(texte) {
    const r = {};
    for (const mot of String(texte || "").slice(0, 200).split("-")) { const m = /^([a-z]{2})(\d{0,2})$/.exec(mot), t = m ? CIBLES.findIndex(c => c[0] === m[1]) : -1; if (t >= 0) r[t] = Math.min(PLUSIEURS, (r[t] || 0) + (+m[2] || 1)); }
    return r;
  }
  return { EXPLOSIFS, CIBLES, BALLES, PLUSIEURS, degats, soufre, plan, seul, ecrire, lire };
}
const VX_R = vxRaid(), VX_RAID_DEBUT = "pt-pg-pb";  // la page s'ouvre sur un vrai chemin, déjà compté
// Le moins cher pour chacune, écrit une fois pour toutes : le chercher à chaque visite dépasserait le temps de calcul gratuit de Cloudflare
const VX_RAID_MOINS = { pt: [0, 0, 0, 0, 63, 0, 0], pg: [0, 0, 0, 0, 150, 0, 0], pb: [0, 0, 0, 0, 250, 0, 0], po: [0, 0, 0, 0, 0, 0, 1], mp: [1, 0, 0, 0, 84, 0, 0], mm: [3, 0, 0, 0, 70, 0, 0], mb: [7, 0, 0, 0, 30, 0, 0], mo: [0, 0, 0, 0, 0, 0, 1], ep: [2, 0, 0, 0, 0, 0, 0], eo: [0, 0, 0, 0, 0, 0, 1], tr: [0, 0, 0, 0, 63, 0, 0], tb: [0, 0, 0, 0, 250, 0, 0], ba: [2, 0, 0, 0, 0, 0, 0], vt: [0, 0, 0, 0, 140, 0, 0], vr: [2, 0, 0, 0, 0, 0, 0], co: [3, 0, 0, 0, 0, 0, 0], ar: [0, 0, 0, 0, 10, 0, 0] };

// Un mur vu de face : sa matière, puis ses joints
const VX_MURS = {
  bois: ["#8a5f38", "M10 4v24M16 4v24M22 4v24M4 9h24M4 23h24"], pierre: ["#8d887c", "M4 10h24M4 16h24M4 22h24M12 4v6M20 4v6M8 10v6M16 10v6M24 10v6M12 16v6M20 16v6M8 22v6M16 22v6M24 22v6"],
  metal: ["#7d5f4b", "M7 4v24M10 4v24M13 4v24M16 4v24M19 4v24M22 4v24M25 4v24"], blinde: ["#59636b", "M4 4l24 24M28 4 4 28M16 4v24M4 16h24"],
};
const vxRaidImage = c => VX_MURS[c[1]] ? '<svg viewBox="4 4 24 24" aria-hidden="true"><path d="M4 4h24v24H4z" fill="' + VX_MURS[c[1]][0] + '"/><path d="' + VX_MURS[c[1]][1] + '" fill="none" stroke="#0006" stroke-width="1"/></svg>' : '<img src="https://files.facepunch.com/rust/item/' + c[1] + '_256.png" alt="" width="256" height="256" loading="lazy">';

// Chaque texte en français puis en anglais
const VX_RAID = {
  titre: ["Calculateur de raid Rust : combien de C4, de roquettes et de sacs explosifs · Visxeur", "Rust raid calculator: how many C4, rockets and satchels · Visxeur"],
  apercu: ["Combien coûte ton raid ?", "What does your raid cost?"], apercu2: ["Ce raid coûte %s soufre", "This raid costs %s sulfur"],
  resume: ["Touche chaque porte et chaque mur : tu vois combien d'explosifs il faut, et ce qui te manque. Gratuit, sans compte.", "Tap every door and wall: see how many explosives it takes, and what you're missing. Free, no account."],
  langue: ["English", "Français"], defi: ["Défi", "Challenge"], sensi: ["Sensi", "Sens"], telecharger: ["Télécharger", "Download"],
  h1: ["Combien coûte ton raid ?", "What does your raid cost?"], intro: ["Touche chaque porte et chaque mur entre toi et leur coffre.", "Tap every door and wall between you and their loot."],
  cibles: [
    { pt: "Porte en tôle", pg: "Porte de garage", pb: "Porte blindée", po: "Porte en bois", mp: "Mur en pierre", mm: "Mur en métal", mb: "Mur blindé", mo: "Mur en bois", ep: "Mur extérieur en pierre", eo: "Mur extérieur en bois", tr: "Trappe", tb: "Trappe blindée", ba: "Barreaux en métal", vt: "Verre trempé", vr: "Verre renforcé", co: "Comptoir en métal", ar: "Armoire à outils" },
    { pt: "Sheet metal door", pg: "Garage door", pb: "Armored door", po: "Wooden door", mp: "Stone wall", mm: "Metal wall", mb: "Armored wall", mo: "Wooden wall", ep: "High stone wall", eo: "High wooden wall", tr: "Ladder hatch", tb: "Armored hatch", ba: "Metal window bars", vt: "Strengthened glass", vr: "Reinforced glass", co: "Metal shop front", ar: "Tool cupboard" },
  ],
  explosifs: [["C4", "Roquettes", "Roquettes HV", "Sacs explosifs", "Balles explosives", "Grenades artisanales", "Roquettes incendiaires"], ["C4", "Rockets", "HV rockets", "Satchels", "Explosive ammo", "Beancan grenades", "Incendiary rockets"]],
  un: [["C4", "Roquette", "Roquette HV", "Sac explosif", "Balle explosive", "Grenade artisanale", "Roquette incendiaire"], ["C4", "Rocket", "HV rocket", "Satchel", "Explosive round", "Beancan grenade", "Incendiary rocket"]],
  matieres: [["soufre", "charbon", "fragments de métal", "carburant", "tuyaux en métal", "pièces électroniques", "corde", "tissu"], ["sulfur", "charcoal", "metal fragments", "low grade fuel", "metal pipes", "tech trash", "rope", "cloth"]],
  toi: ["Toi", "You"], enlever: ["Enlever : %s", "Remove: %s"], ajouter: ["Ajouter : %s", "Add: %s"], autres: ["Tout ce qui se casse", "Everything you can break"],
  raider: ["Lancer le raid", "Run the raid"], vider: ["Vider", "Clear"], vide: ["Touche une porte ou un mur pour commencer.", "Tap a door or a wall to start."],
  soufre: ["soufre", "sulfur"], rochers: ["Soit %s rochers de soufre à miner.", "That's %s sulfur nodes to mine."], rocher: ["Soit 1 rocher de soufre à miner.", "That's 1 sulfur node to mine."],
  faire: ["À fabriquer", "To craft"], prendre: ["Dans tes coffres", "From your boxes"], avec: ["Il faut aussi %s.", "You also need %s."],
  passe: ["Ça passe.", "You can do it."], passe2: ["Il te restera %s soufre.", "You'll have %s sulfur left."], deja: ["Tu as déjà tout ce qu'il faut.", "You already have everything."], manque: ["Il te manque %s soufre.", "You're missing %s sulfur."],
  impossible: ["Impossible avec ces explosifs : coche-en un autre.", "Not possible with these explosives: tick another one."],
  coffres: ["Et avec ce que tu as ?", "What about what you already have?"], coffres2: ["Décoche ce que tu ne sais pas fabriquer.", "Untick what you can't craft."],
  explosif: ["Explosif", "Explosive"], que: ["Rien que ça", "Only this"], ai: ["J'en ai", "I have"], sais: ["Je sais le fabriquer", "I can craft it"], soufre2: ["Soufre", "Sulfur"],
  envoyer: ["Envoyer à mon équipe", "Send to my team"], copie: ["Lien copié", "Link copied"], message: ["Notre raid : %s soufre", "Our raid: %s sulfur"],
  tableau: ["Combien d'explosifs pour chaque porte et chaque mur ?", "How many explosives for every door and wall?"], structure: ["Structure", "Structure"], moins: ["Le moins cher", "Cheapest"],
  legende: ["Les sols, les toits et les murs à fenêtre coûtent autant que le mur de la même matière. Une double porte coûte autant qu'une simple.", "Floors, roofs and window walls cost the same as a wall of the same material. A double door costs the same as a single one."],
  direct: ["Raider de nuit, et y voir clair", "Raid at night, and still see"], appli: ["VX Optic éclaire la nuit de Rust, garde tes clips et règle ton réticule. La version gratuite suffit, pour Windows.", "VX Optic brightens Rust nights, keeps your clips and sets your crosshair. The free version is enough, for Windows."], voir: ["Voir VX Optic", "See VX Optic"],
  wipe: ["C'est quand, le prochain wipe ?", "When is the next wipe?"], base: ["Dessiner une base en 3D et simuler son raid : VX Roam", ""], discord: ["Compter un raid à plusieurs dans Discord, avec /raid", "Plan a raid together in Discord, with /raid"],
  questions: [[
    ["Combien de soufre pour un C4, une roquette, un sac explosif ?", "Un C4 demande %0 soufre, une roquette %1, un sac explosif %3 et une balle explosive %4. Un rocher de soufre entier en donne 300 : un C4, c'est donc plus de sept rochers."],
    ["Pourquoi la page me donne des balles explosives ?", "Parce qu'elles coûtent le moins de soufre par dégât sur les portes. Mais elles sont lentes et bruyantes : décoche-les si tu veux aller vite, et compare."],
    ["Une roquette touche plusieurs murs à la fois ?", "Oui, elle abîme tout ce qui est autour. La page compte chaque mur séparément : en visant entre deux murs, il t'en faudra parfois moins."],
    ["Ces chiffres sont à jour ?", "Ils ont été vérifiés le %d et recoupés entre rustly.com, beancan.gg et rustpotato.com, pour le côté dur des murs. Facepunch ne publie pas de tableau complet, et un serveur moddé peut avoir ses propres réglages."],
  ], [
    ["How much sulfur is a C4, a rocket, a satchel?", "A C4 takes %0 sulfur, a rocket %1, a satchel %3 and an explosive round %4. A full sulfur node gives 300, so one C4 is more than seven nodes."],
    ["Why does the page suggest explosive ammo?", "Because it costs the least sulfur per damage on doors. It's slow and loud though: untick it if you want to be fast, and compare."],
    ["Does a rocket hit several walls at once?", "Yes, it damages everything around it. This page counts every wall separately: aim between two walls and you may need fewer."],
    ["Are these numbers up to date?", "They were checked on %d against rustly.com, beancan.gg and rustpotato.com, for the hard side of walls. Facepunch doesn't publish a full table, and a modded server can have its own settings."],
  ]],
  mention: ["Images : Facepunch Studios. Visxeur n'est pas affilié à Facepunch.", "Images: Facepunch Studios. Visxeur isn't affiliated with Facepunch."],
};

async function vxRaidPage(env, request, url) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "raid");
  const en = url.pathname === "/visxeur/raid" ? 0 : 1, x = {}, adresses = ["/visxeur/raid", "/visxeur/raid-calculator"].map(p => env.URL_BOT + p), nb = n => n.toLocaleString(["fr", "en"][en]);
  for (const k in VX_RAID) x[k] = VX_RAID[k][en];
  const recu = VX_R.lire(url.searchParams.get("r")), partage = Object.keys(recu).length ? VX_R.soufre(VX_R.EXPLOSIFS.map((_, e) => Object.entries(recu).reduce((s, [t, n]) => s + n * VX_RAID_MOINS[VX_R.CIBLES[t][0]][e], 0))) : 0, tous = VX_R.EXPLOSIFS.map((_, e) => e), nom = c => x.cibles[c[0]];
  const apercu = partage ? vxApercu(x.apercu2.replace("%s", nb(partage)), Object.entries(recu).map(([t, n]) => (n > 1 ? n + " × " : "") + nom(VX_R.CIBLES[t])).join(", "), adresses[en] + "?r=" + VX_R.ecrire(recu)) : vxApercu(x.apercu, x.resume, adresses[en]);
  const icone = e => '<img src="https://files.facepunch.com/rust/item/' + VX_R.EXPLOSIFS[e][0] + '_64.png" alt="" width="64" height="64" loading="lazy">';
  const tuile = (c, t) => '<button type="button" class="tuile" data-t="' + t + '" aria-label="' + x.ajouter.replace("%s", nom(c)) + '">' + vxRaidImage(c) + "<span>" + nom(c) + "</span></button>";
  const moins = c => "<b>" + nb(VX_R.soufre(VX_RAID_MOINS[c[0]])) + "</b><small>" + VX_RAID_MOINS[c[0]].map((n, e) => n ? n + " " + (n > 1 ? x.explosifs : x.un)[e].replace(/^(?!C4|HV)./, l => l.toLowerCase()) : "").filter(Boolean).join(" + ") + "</small>";
  const date = new Date(VX_RAID_DATE).toLocaleDateString(["fr-FR", "en-US"][en], { day: "numeric", month: "long", year: "numeric", timeZone: "UTC" });
  const page = Object.fromEntries(["cibles", "explosifs", "un", "matieres", "enlever", "rochers", "rocher", "faire", "prendre", "avec", "passe", "passe2", "deja", "manque", "impossible", "copie", "message", "vide"].map(k => [k, x[k]]));
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">' +
    "<title>" + x.titre + "</title>" + apercu +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_RAID + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + x.langue + "</a>" + '<a href="/visxeur/' + ["defi", "challenge"][en] + '">' + x.defi + "</a>" + '<a href="/visxeur/' + ["sensi", "sens"][en] + '">' + x.sensi + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + x.telecharger + "</a></nav></header>" +
    "<main><h1>" + x.h1 + '</h1><p class="intro">' + x.intro + "</p>" +
    '<div id="chemin"><div class="rue"><span class="toi">' + x.toi + '</span><div id="murs"></div><img class="loot" src="https://files.facepunch.com/rust/item/box.wooden.large_256.png" alt="" width="256" height="256"></div>' +
    '<div class="barre"><button type="button" id="raider">' + x.raider + '</button><button type="button" id="vider">' + x.vider + '</button><output id="compteur" aria-hidden="true"></output></div></div>' +
    '<div class="deux"><section class="choix"><div class="tuiles">' + VX_R.CIBLES.slice(0, 8).map(tuile).join("") + "</div><details><summary>" + x.autres + '</summary><div class="tuiles">' + VX_R.CIBLES.slice(8).map((c, i) => tuile(c, i + 8)).join("") + "</div></details></section>" +
    '<section class="prix" aria-live="polite"><p id="total"></p><p id="reste"></p><div id="listes"></div><p id="aussi"></p><button type="button" id="envoyer">' + x.envoyer + "</button></section></div>" +
    "<h2>" + x.coffres + '</h2><p class="sous">' + x.coffres2 + '</p><div class="coffres"><table><thead><tr><th>' + x.explosif + "</th><th>" + x.que + "</th><th>" + x.ai + '</th><th><span class="lu">' + x.sais + "</span></th></tr></thead><tbody>" +
    tous.map(e => "<tr><th><span>" + icone(e) + x.explosifs[e] + '</span></th><td data-seul="' + e + '"></td><td><input inputmode="numeric" maxlength="4" placeholder="0" data-ai="' + e + '" aria-label="' + x.ai + " : " + x.explosifs[e] + '"></td><td><input type="checkbox" checked data-sais="' + e + '" aria-label="' + x.sais + " : " + x.explosifs[e] + '"></td></tr>').join("") +
    '<tr><th><span><img src="https://files.facepunch.com/rust/item/sulfur_64.png" alt="" width="64" height="64" loading="lazy">' + x.soufre2 + '</span></th><td></td><td><input inputmode="numeric" maxlength="6" placeholder="0" id="ai-soufre" aria-label="' + x.ai + " : " + x.soufre2 + '"></td><td></td></tr></tbody></table></div>' +
    "<h2>" + x.tableau + '</h2><p class="sous">' + x.legende + '</p><div class="tout"><table><thead><tr><th>' + x.structure + "</th>" + tous.map(e => "<th>" + x.explosifs[e] + "</th>").join("") + "<th>" + x.moins + "</th></tr></thead><tbody>" +
    VX_R.CIBLES.map(c => "<tr><th>" + nom(c) + "</th>" + c[3].map(n => "<td>" + (n || "–") + "</td>").join("") + "<td>" + moins(c) + "</td></tr>").join("") + "</tbody></table></div>" +
    '<section class="direct"><div><h2>' + x.direct + "</h2><p>" + x.appli + '</p></div><a href="/visxeur/' + ["telecharger", "download"][en] + '#optic">' + x.voir + "</a></section>" +
    (x.base ? '<p class="roam"><a href="https://vx-roam.visstickcb.workers.dev">' + x.base + "</a></p>" : "") + '<p class="roam"><a href="/visxeur/' + ["wipe", "next-wipe"][en] + '">' + x.wipe + '</a></p><p class="roam"><a href="/visxeur/bot">' + x.discord + "</a></p>" +
    '<section class="questions">' + x.questions.map(q => "<h3>" + q[0] + "</h3><p>" + q[1].replace(/%(\d)/g, (_, e) => nb(VX_R.EXPLOSIFS[e][1][0])).replace("%d", date) + "</p>").join("") + '<p class="mention">' + x.mention + "</p></section>" + vxAutres(en, "raid") + "</main>" +
    "<script>(" + vxRaidJeu + ")((" + vxRaid + ")()," + JSON.stringify({ debut: VX_RAID_DEBUT, images: VX_R.CIBLES.map(vxRaidImage), dit: page, langue: ["fr", "en"][en] }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: Object.assign({}, VX_ENTETES_DL, { "Content-Security-Policy": VX_ENTETES_DL["Content-Security-Policy"].replace("img-src", "img-src https://files.facepunch.com") }) });
}

function vxRaidJeu(M, R) {
  "use strict";
  const un = s => document.querySelector(s), tous = s => [...document.querySelectorAll(s)], X = R.dit, nb = n => n.toLocaleString(R.langue), image = (e, t) => "https://files.facepunch.com/rust/item/" + M.EXPLOSIFS[e][0] + "_" + t + ".png";
  let chemin = M.lire(new URLSearchParams(location.search).get("r") || R.debut), total = 0, ordre = [], c = null, encours = false;
  const nombre = i => Math.max(0, parseInt(i.value.replace(/\D/g, ""), 10) || 0), nom = t => X.cibles[M.CIBLES[t][0]];
  const boite = (tag, classe, texte) => { const b = document.createElement(tag); if (classe) b.className = classe; if (texte != null) b.textContent = texte; return b; };

  function ajouter(t, k) {
    if (encours) return;
    const n = Math.min(M.PLUSIEURS, (chemin[t] || 0) + k), autre = { ...chemin };
    if (n > 0) autre[t] = n; else delete autre[t];
    chemin = autre; dessiner();
  }
  function pile(titre, n) {
    const d = boite("div"), l = boite("ul"); d.append(boite("h3", "", titre), l);
    n.forEach((k, e) => { if (!k) return; const li = boite("li"), i = new Image(64, 64); i.src = image(e, 64); i.alt = ""; li.append(i, boite("b", "", nb(k)), boite("span", "", (k > 1 ? X.explosifs : X.un)[e])); l.append(li); });
    return d;
  }
  function dessiner() {
    const murs = Object.entries(chemin), rien = !murs.length, stock = tous("[data-ai]").map(nombre), sais = tous("[data-sais]").map(i => i.checked), r = rien ? null : M.plan(chemin, stock, sais), aSoufre = nombre(un("#ai-soufre"));
    un("#murs").replaceChildren(...murs.map(([t, n]) => {
      const b = boite("button", "mur"); b.type = "button"; b.dataset.t = t; b.setAttribute("aria-label", X.enlever.replace("%s", nom(t))); b.title = nom(t); b.innerHTML = R.images[t];
      if (n > 1) b.append(boite("b", "", "×" + n)); b.append(boite("i", "", "−")); b.onclick = () => ajouter(t, -1); return b;
    }), ...(rien ? [boite("p", "", X.vide)] : []));
    tous(".tuile").forEach(b => { const n = chemin[b.dataset.t] || 0; b.classList.toggle("on", !!n); let q = b.querySelector("b"); if (!q) b.append(q = boite("b")); q.textContent = n || ""; });
    un("#raider").disabled = un("#envoyer").disabled = !r; un("#vider").hidden = rien; un("#listes").replaceChildren(); un("#reste").textContent = un("#aussi").textContent = ""; un("#total").replaceChildren();
    tous("[data-seul]").forEach(k => { const e = +k.dataset.seul, n = M.seul(chemin, e), s = M.EXPLOSIFS.map((_, i) => i === e ? n : 0); k.replaceChildren(...(rien || n === Infinity ? ["–"] : [boite("b", "", nb(n)), boite("small", "", nb(M.soufre(s)) + " " + X.matieres[0])])); });
    history.replaceState(null, "", location.pathname + (rien ? "" : "?r=" + M.ecrire(chemin)));
    if (rien) return un("#total").append(boite("small", "", X.vide));
    if (!r) return un("#total").append(boite("small", "", X.impossible));
    total = r.soufre; ordre = r.pris.map((n, e) => [e, n + r.faire[e]]).filter(k => k[1]);
    const manque = Math.max(0, total - aSoufre), rochers = Math.ceil(manque / 300);
    un("#total").append(boite("b", "", nb(total)), " " + X.matieres[0]);
    un("#reste").textContent = !total ? X.deja : aSoufre >= total ? X.passe + " " + X.passe2.replace("%s", nb(aSoufre - total)) : (aSoufre ? X.manque.replace("%s", nb(manque)) + " " : "") + (rochers > 1 ? X.rochers.replace("%s", nb(rochers)) : X.rocher);
    un("#listes").append(...[[X.faire, r.faire], [X.prendre, r.pris]].filter(l => l[1].some(n => n)).map(l => pile(...l)));
    const avec = X.matieres.map((m, i) => [m, r.faire.reduce((s, n, e) => s + (e === M.BALLES ? Math.ceil(n / 2) * 2 : n) * M.EXPLOSIFS[e][1][i], 0)]).slice(1).filter(m => m[1]).map(m => nb(m[1]) + " " + m[0]);
    if (avec.length) un("#aussi").textContent = X.avec.replace("%s", new Intl.ListFormat(R.langue).format(avec));
  }

  // ---- Le raid : un explosif vole vers chaque obstacle, qui vole en éclats
  function boum(quand, fort) {
    if (!c) return;
    const n = c.sampleRate * 1.1, b = c.createBuffer(1, n, c.sampleRate), d = b.getChannelData(0), s = c.createBufferSource(), f = c.createBiquadFilter(), g = c.createGain();
    for (let i = 0; i < n; i++) d[i] = (Math.random() * 2 - 1) * Math.exp(-i / c.sampleRate * 6);
    f.type = "lowpass"; f.frequency.setValueAtTime(2600, quand); f.frequency.exponentialRampToValueAtTime(120, quand + 0.7); g.gain.value = fort; s.buffer = b; s.connect(f); f.connect(g); g.connect(c.destination); s.start(quand);
  }
  const attendre = ms => new Promise(r => setTimeout(r, ms));
  async function raider() {
    if (encours) return;
    encours = true; un("#raider").disabled = un("#vider").disabled = true;
    try { c = c || new (window.AudioContext || window.webkitAudioContext)(); c.resume(); } catch (e) { c = null; }
    const calme = matchMedia("(prefers-reduced-motion:reduce)").matches, rue = un(".rue"), murs = tous(".mur"), compteur = un("#compteur"), pas = Math.max(260, Math.min(700, 6000 / murs.length));
    let i = 0; rue.scrollLeft = 0; compteur.textContent = "0";
    for (const mur of murs) {
      mur.scrollIntoView({ behavior: "smooth", block: "nearest", inline: "center" });
      const a = un(".toi").getBoundingClientRect(), m = mur.getBoundingClientRect(), vol = new Image(64, 64); vol.className = "vol"; vol.alt = ""; vol.src = image(ordre[i % ordre.length][0], 64); un("#chemin").append(vol);
      const z = un("#chemin").getBoundingClientRect(), y = m.top - z.top + m.height / 2 - 24, x0 = Math.max(0, a.left - z.left), x1 = m.left - z.left + m.width / 2 - 24;
      if (!calme) await vol.animate([{ transform: "translate(" + x0 + "px," + y + "px) rotate(0)" }, { transform: "translate(" + (x0 + x1) / 2 + "px," + (y - 70) + "px) rotate(200deg)", easing: "ease-in" }, { transform: "translate(" + x1 + "px," + y + "px) rotate(420deg)" }], { duration: pas * 0.6 }).finished;
      vol.remove(); boum(c ? c.currentTime : 0, 0.5);
      if (!calme) for (let k = 0; k < 9; k++) {
        const e = mur.firstElementChild.cloneNode(true), gx = k % 3, gy = Math.floor(k / 3); e.removeAttribute("loading"); e.setAttribute("class", "eclat"); e.style.clipPath = "inset(" + gy * 33.4 + "% " + (66.6 - gx * 33.3) + "% " + (66.6 - gy * 33.3) + "% " + gx * 33.3 + "%)"; mur.append(e);
        e.animate([{ transform: "none", opacity: 1 }, { transform: "translate(" + ((gx - 0.6) * 90 + Math.random() * 40) + "px," + ((gy - 1.6) * 60 + 90 * Math.random()) + "px) rotate(" + (Math.random() - 0.5) * 320 + "deg)", opacity: 0 }], { duration: 900, easing: "cubic-bezier(.1,.7,.3,1)", fill: "forwards" });
      }
      mur.classList.add("casse"); i++; compteur.textContent = nb(Math.round(total * i / murs.length)) + " " + X.matieres[0];
      await attendre(pas * 0.4);
    }
    un(".loot").classList.add("ouvert"); await attendre(1900); un(".loot").classList.remove("ouvert"); compteur.textContent = ""; encours = false; un("#vider").disabled = false; dessiner();
  }

  tous(".tuile").forEach(b => { b.onclick = () => ajouter(+b.dataset.t, 1); });
  tous(".coffres input").forEach(i => { i.oninput = () => { if (!encours) dessiner(); }; });
  un("#vider").onclick = () => { chemin = {}; dessiner(); };
  un("#raider").onclick = raider;
  un("#envoyer").onclick = async () => {
    const d = { text: X.message.replace("%s", nb(total)), url: location.href };
    if (navigator.share && matchMedia("(pointer:coarse)").matches) return navigator.share(d).catch(() => {});
    try { await navigator.clipboard.writeText(d.url); } catch (e) { return prompt("", d.url); }
    const b = un("#envoyer"), t = b.textContent; b.textContent = X.copie; setTimeout(() => { b.textContent = t; }, 1600);
  };
  dessiner();
}

// ---------- /raid et /duel sur Discord, dans tous les serveurs et en privé (commandes globales : visxeur-discord/12-partout.json) ----------
// Le chemin et la langue sont dans l'identifiant du menu : rien n'est gardé. shortcut: deux clics au même instant, le dernier gagne ; garder le chemin en base si ça gêne
const VX_RAID_BOT = {
  vide: ["Qu'est-ce qu'il y a entre vous et leur coffre ?", "What's between you and their loot?"], choisir: ["Ajoute une porte ou un mur", "Add a door or a wall"], enlever: ["Enlève", "Remove"],
  soufre: ["%s soufre", "%s sulfur"], faire: ["Le moins cher", "Cheapest"], ou: ["Ou un seul explosif", "Or only one explosive"], pied: ["%s rochers de soufre à miner · tout le salon peut ajouter une porte", "%s sulfur nodes to mine · anyone here can add a door"],
  voir: ["Voir le raid", "See the raid"], partout: ["Avoir /raid partout", "Get /raid everywhere"],
};
// /visxeur/bot : l'adresse courte qui ajoute /raid et /duel à son compte Discord
async function vxBotPage(env, request) {
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "bot");
  return Response.redirect("https://discord.com/oauth2/authorize?client_id=" + env.BOT_ID + "&integration_type=1&scope=applications.commands", 302);
}
function vxRaidMessage(env, en, chemin) {
  const x = k => VX_RAID_BOT[k][en], nb = n => n.toLocaleString(["fr", "en"][en]), noms = VX_RAID.cibles[en], liste = Object.entries(chemin).map(([t, n]) => [VX_R.CIBLES[t][0], n]), id = en + ":" + VX_R.ecrire(chemin), page = env.URL_BOT + "/visxeur/" + ["raid", "raid-calculator"][en];
  const menu = (action, texte, options) => ({ type: 1, components: [{ type: 3, custom_id: action + ":" + id, placeholder: texte, options }] });
  const embed = { color: 0xFFC857, title: x("vide") };
  if (liste.length) {
    const n = VX_R.EXPLOSIFS.map((_, e) => liste.reduce((s, [c, k]) => s + k * VX_RAID_MOINS[c][e], 0)), total = VX_R.soufre(n), nom = (k, e) => "**" + nb(k) + "** " + VX_RAID[k > 1 ? "explosifs" : "un"][en][e];
    const premier = n.map((k, e) => [k * VX_R.EXPLOSIFS[e][1][0], e]).sort((a, b) => b[0] - a[0])[0][1];
    Object.assign(embed, {
      title: x("soufre").replace("%s", nb(total)), description: liste.map(([c, k]) => (k > 1 ? k + " × " : "") + noms[c]).join("\n"), thumbnail: { url: "https://files.facepunch.com/rust/item/" + VX_R.EXPLOSIFS[premier][0] + "_256.png" },
      fields: [{ name: x("faire"), value: n.map((k, e) => k ? nom(k, e) : "").filter(Boolean).join("\n"), inline: true },
        { name: x("ou"), value: [0, 1, 3, 4].map(e => [VX_R.seul(chemin, e), e]).filter(k => k[0] < Infinity).map(k => nom(...k)).join("\n"), inline: true }],
      footer: { text: x("pied").replace("%s", nb(Math.ceil(total / 300))) },
    });
  }
  return { embeds: [embed], allowed_mentions: { parse: [] }, components: [
    menu("raid+", x("choisir"), VX_R.CIBLES.map(c => ({ value: c[0], label: noms[c[0]] }))),
    ...(liste.length ? [menu("raid-", x("enlever"), liste.map(([c]) => ({ value: c, label: noms[c] })))] : []),
    { type: 1, components: [{ type: 2, style: 5, label: x("voir"), url: page + (liste.length ? "?r=" + VX_R.ecrire(chemin) : "") }, { type: 2, style: 5, label: x("partout"), url: env.URL_BOT + "/visxeur/bot" }] },
  ] };
}
// Ce qui marche hors du serveur Visxeur, où « member » manque en message privé. Rend une réponse ou sa promesse, null : au reste du bot de répondre
function vxPartout(env, it, ctx) {
  const d = it.data || {}, m = it.type === 3 && /^raid([+-]):([01]):([a-z\d-]*)$/.exec(d.custom_id);
  if (m) {
    const chemin = VX_R.lire(m[3]), t = VX_R.CIBLES.findIndex(c => c[0] === (d.values || [])[0]);
    if (t >= 0) { chemin[t] = Math.min(VX_R.PLUSIEURS, (chemin[t] || 0) + (m[1] === "+" ? 1 : -1)); if (chemin[t] < 1) delete chemin[t]; }
    return Response.json({ type: 7, data: vxRaidMessage(env, Number(m[2]), chemin) });
  }
  const b = it.type === 3 && /^base:([01]):(\d{1,5}):([A-Z2-9]{8})$/.exec(d.custom_id);
  if (b) return vxBaseMessage(env, Number(b[1]), Number(b[2]), b[3]).then(data => Response.json({ type: 7, data }));
  if (it.type === 3 && /^duo(:[0-3]{1,7})?$/.test(d.custom_id)) return vxDuoCmd(env, it, ctx);
  if (it.type === 3 && /^gen:[01](:s)?$/.test(d.custom_id)) return vxGeneriqueCmd(env, it);
  if (it.type !== 2 || !/^(raid|duel|wipe|base|duo|credits)$/.test(d.name)) return null;
  const en = /^fr/.test(it.locale || "fr") ? 0 : 1;
  ctx.waitUntil(vxCompter(env, "bot-" + d.name));
  if (d.name === "duel") { ctx.waitUntil(vxDuelCmd(env, it).catch(() => repondre(env, it, "Ça n'a pas marché, réessaie.", false))); return Response.json({ type: 5 }); }
  if (d.name === "base") return vxTables(env).then(() => vxBaseSalon(it.channel_id)).then(g => vxBaseMessage(env, en, vxBaseJour(), g)).then(data => Response.json({ type: 4, data }));
  if (d.name === "duo") return vxDuoCmd(env, it, ctx);
  if (d.name === "credits") return vxGeneriqueCmd(env, it);
  if (d.name === "wipe") return Response.json({ type: 4, data: vxWipeMessage(env, en) });
  const o = Object.fromEntries((d.options || []).map(k => [k.name, k.value]));
  return Response.json({ type: 4, data: vxRaidMessage(env, en, VX_R.lire(o.quoi ? o.quoi + (o.combien || 1) : "")) });
}

const VX_CSS_RAID = [
  "#chemin{position:relative;overflow:hidden;border-radius:26px;background:linear-gradient(#1c2230,#2b2a2c 62%,#3a3129 62%,#241f1b)}.rue{display:flex;align-items:flex-end;gap:18px;height:340px;padding:0 32px 44px;overflow-x:auto;scrollbar-width:none}.rue::-webkit-scrollbar{display:none}",
  ".toi{flex:none;padding:7px 14px;margin-bottom:62px;border-radius:12px;background:var(--a);color:#101114;font-weight:700}#murs{display:flex;flex:1;gap:8px;justify-content:center;align-items:flex-end;min-width:min-content}#murs p{margin:0 0 34px;color:#c9ccd4}",
  ".mur{position:relative;flex:none;width:clamp(110px,16vw,186px);aspect-ratio:1;padding:0;background:none}.mur>img,.mur>svg{display:block;width:100%;height:100%;filter:drop-shadow(0 14px 10px #0007)}.mur>svg{padding:9%;border-radius:4px}.mur>b{position:absolute;left:4px;top:-4px;padding:2px 9px;border-radius:10px;background:var(--t);color:#101114;font-size:15px}",
  ".mur>i{position:absolute;right:4px;top:-4px;display:grid;place-items:center;width:26px;height:26px;border-radius:50%;background:#0e0f12cc;font-style:normal;font-weight:700;opacity:0}.mur:hover>i,.mur:focus-visible>i{opacity:1}@media(hover:none){.mur>i{opacity:1}}",
  ".mur.casse>:not(.eclat){visibility:hidden}.mur>.eclat{position:absolute;inset:0}.vol{position:absolute;left:0;top:0;width:48px;height:48px;z-index:2;pointer-events:none}",
  ".loot{flex:none;width:140px;height:140px;margin-bottom:-12px;transition:transform .5s cubic-bezier(.2,1.6,.4,1)}.loot.ouvert{transform:scale(1.35) translateY(-10px)}",
  ".barre{position:absolute;left:24px;right:24px;top:20px;display:flex;gap:10px;align-items:center}.barre button{height:44px;padding:0 20px;border-radius:14px;background:#0e0f12b3;font-weight:600}#raider{background:var(--a);color:#101114;font-weight:700}button:disabled{opacity:.45;cursor:default}#compteur{margin-left:auto;font-size:26px;font-weight:700;letter-spacing:-.02em;font-variant-numeric:tabular-nums}",
  ".deux{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(0,1fr);gap:20px;margin-top:20px;align-items:start}.tuiles{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:10px}",
  ".tuile{position:relative;display:grid;justify-items:center;align-content:start;gap:8px;padding:16px 8px 12px;border-radius:18px;background:var(--carte);font-size:14px;line-height:1.3;font-weight:500}.tuile img,.tuile svg{width:72px;height:72px}.tuile svg{padding:4px;border-radius:8px}.tuile.on{background:#272c3e}.tuile b{position:absolute;right:8px;top:8px;min-width:26px;padding:1px 7px;border-radius:9px;background:var(--a);color:#101114}.tuile b:empty{display:none}",
  "details{margin-top:12px}summary{padding:12px 4px;color:var(--d);font-weight:600;cursor:pointer}summary:hover{color:var(--t)}",
  ".prix{display:grid;gap:14px;padding:28px;border-radius:22px;background:var(--carte)}.prix p{margin:0}#total{font-size:22px;color:var(--d)}#total b{color:var(--t);font-size:clamp(44px,6vw,64px);line-height:1;letter-spacing:-.04em;font-variant-numeric:tabular-nums}#total small{font-size:17px}#reste{font-weight:500}#aussi{color:var(--d);font-size:15px}#reste:empty,#aussi:empty,#listes:empty{display:none}",
  "#listes{display:grid;gap:14px}#listes h3{margin:0 0 6px;font-size:14px;color:var(--d);font-weight:500}#listes ul{display:grid;gap:4px;margin:0;padding:0;list-style:none}#listes li{display:flex;align-items:center;gap:12px}#listes img{width:44px;height:44px}#listes b{min-width:2.2em;font-size:22px;font-variant-numeric:tabular-nums}#envoyer{height:50px;border-radius:14px;background:var(--creux);font-weight:600}",
  ".sous{max-width:680px;margin:-6px 0 16px;color:var(--d)}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}thead th{padding:0 12px 10px;color:var(--d);font-size:14px;font-weight:500;text-align:right;vertical-align:bottom}thead th:first-child,tbody th{padding-left:0;text-align:left}tbody th{padding:8px 12px 8px 0;font-weight:500}td{padding:8px 12px;text-align:right}tbody tr{border-top:1px solid #ffffff0f}td small{display:block;white-space:nowrap;color:var(--d);font-size:13px;line-height:1.3}",
  ".coffres{padding:20px 24px 10px;border-radius:22px;background:var(--carte)}.coffres{overflow-x:auto}.coffres tbody th span{display:flex;align-items:center;gap:12px}.coffres tbody th img{flex:none;width:36px;height:36px}.coffres input[inputmode]{width:92px;height:40px;padding:0 12px;border:0;border-radius:11px;background:var(--creux);text-align:right}.coffres input[type=checkbox]{width:22px;height:22px;accent-color:var(--a);vertical-align:middle;cursor:pointer}.coffres input::placeholder{color:var(--d)}",
  ".tout{overflow-x:auto;padding:20px 12px 8px 24px;border-radius:22px;background:var(--carte)}.tout table{min-width:860px}.tout td:last-child{min-width:190px}.tout tbody th{white-space:nowrap}",
  ".direct{display:flex;justify-content:space-between;align-items:center;gap:32px;margin-top:56px;padding:32px 36px;border-radius:26px;background:#1d2130}.direct h2{margin:0 0 6px}.direct p{max-width:560px;margin:0;color:#b9bfcd}.direct a{flex:none;padding:14px 24px;border-radius:14px;background:var(--a);color:#101114;font-weight:700;text-decoration:none}.roam a{color:var(--d);text-underline-offset:4px}.roam a:hover{color:var(--t)}.questions .mention{margin-top:32px;font-size:14px}",
  "@media(max-width:900px){.deux{grid-template-columns:minmax(0,1fr)}}",
  "@media(max-width:620px){.rue{height:280px;gap:10px;padding:0 18px 40px}.barre{left:16px;right:16px}.barre button{padding:0 16px}#compteur{font-size:19px}.loot{width:104px;height:104px}.tuiles{gap:8px}.tuile{padding:12px 4px 10px;font-size:13px}.tuile img,.tuile svg{width:56px;height:56px}.prix{padding:22px 20px}.coffres{padding:16px 14px 6px}.coffres td,.coffres thead th{padding-left:4px;padding-right:4px}.coffres tbody th{padding-right:4px;font-size:15px;line-height:1.3}.coffres tbody th span{gap:8px}.coffres tbody th img{width:30px;height:30px}.coffres input[inputmode]{width:64px}.lu{display:none}.direct{display:grid;gap:20px;padding:24px 22px}.direct a{text-align:center}}",
  "@media(max-width:360px){.tuiles{grid-template-columns:repeat(3,minmax(0,1fr))}.coffres tbody th img{display:none}.coffres tbody th{font-size:14px}.coffres input[inputmode]{width:50px;padding:0 8px}.coffres td small{font-size:11px}}",
].join("");
