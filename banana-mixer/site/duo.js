// Page « Teste ton duo » : /visxeur/duo et /visxeur/duo-test. Sept questions, un joueur parmi huit, et un lien à envoyer : les réponses tiennent dans le lien

// Les calculs, sans page : testés dans Node, utilisés dans le navigateur. Quatre traits : bruyant, fonceur, radin, farceur
function vxDuo() {
  const REPONSES = [
    [[-2, -1, 0, -1], [1, 2, 0, 0], [2, 0, 0, 2], [0, -2, 2, 0]], [[0, 2, -2, 0], [0, 1, 0, -2], [-1, 0, 2, 1], [2, 0, 0, 2]], [[0, 0, -2, -1], [0, 1, 1, -2], [-1, 0, 2, 1], [1, 0, -1, 2]], [[-1, 1, 0, 0], [-1, -1, 0, -2], [2, 0, 1, 0], [0, 0, -1, 2]],
    [[0, 2, 0, 1], [-1, -2, 0, -2], [-2, -1, 0, 1], [0, -1, 2, -1]], [[-1, 0, -1, -2], [2, 1, 0, 0], [1, 0, 0, 2], [-2, -1, 1, 0]], [[0, 1, 0, -2], [1, 1, 0, 1], [-1, -2, 1, 0], [0, 0, -2, 0]],
  ];
  // Le Rat, le Bélier, le Cerveau, l'Ange, le Clown, le Fantôme, le Volcan, le Héros
  const TYPES = [[-.2, -.3, 1, .2], [.4, 1, 0, .2], [-.3, 0, -.1, -1], [-.3, -.2, -1, .1], [.5, 0, 0, 1], [-1, -.6, .2, .2], [1, .1, .3, -.4], [.1, .8, -.7, -.4]];
  const code = r => r.reduce((n, x) => n * 4 + x, 0).toString(36), lire = s => { const n = /^[0-9a-z]{1,3}$/.test(s || "") ? parseInt(s, 36) : NaN; return n < 4 ** 7 ? [6, 5, 4, 3, 2, 1, 0].map(i => Math.floor(n / 4 ** i) % 4) : null; };
  const traits = r => r.reduce((s, x, i) => s.map((v, k) => v + REPONSES[i][x][k] / 7), [0, 0, 0, 0]), cote = (a, b) => a.reduce((s, x, k) => s + x * b[k], 0) / Math.hypot(...b);
  const type = v => TYPES.reduce((m, x, i) => cote(v, x) > cote(v, TYPES[m]) ? i : m, 0), pos = x => Math.max(0, x);
  // Deux bruyants se coupent la parole, deux radins se volent, un fonceur attend mal un prudent ; à deux calmes, deux généreux ou deux farceurs, tout va mieux
  const accord = (a, b) => Math.max(4, Math.min(99, Math.round(64 - 58 * pos(a[0]) * pos(b[0]) + 44 * pos(-a[0] * b[0]) + 68 * a[1] * b[1] - 88 * pos(a[2]) * pos(b[2]) + 58 * pos(-a[2]) * pos(-b[2]) + 65 * a[3] * b[3] - 18 * Math.abs(a[1] - b[1]) + 10 * pos(-a[2] * b[2]))));
  const amis = i => { const l = TYPES.map((x, j) => j).filter(j => j !== i).sort((p, q) => accord(TYPES[i], TYPES[q]) - accord(TYPES[i], TYPES[p]) || p - q); return [l[0], l[6]]; };
  // Qui des deux l'emporte sur chaque ligne du résultat : 0, 1, ou 2 si c'est les deux
  const bande = p => [30, 45, 60, 80].filter(s => p >= s).length, qui = (x, y) => Math.abs(x - y) < .04 ? 2 : x > y ? 0 : 1, roles = (a, b) => [qui(a[1], b[1]), qui(a[2], b[2]), qui(a[0], b[0]), qui(-a[3], -b[3])];
  return { code, lire, traits, type, accord, amis, bande, roles };
}

const VX_DUO = {
  titre: ["Teste ton duo · Duo de rêve ou catastrophe ?", "Test your duo · Dream team or disaster?"],
  resume: ["7 questions, ton joueur parmi 8, et un lien pour ton pote. Le site dit si vous tenez ensemble. Gratuit, sans compte.", "7 questions, your player out of 8, and a link for your friend. See if you two hold up. Free, no account."],
  h1: ["Duo de rêve ou catastrophe ?", "Dream team or disaster?"],
  intro: ["Réponds à 7 questions, envoie le lien à ton pote. S'il répond aussi, vous saurez.", "Answer 7 questions, send the link to your friend. Once they answer too, you’ll know."],
  attend: ["%s a répondu. À toi : vous tenez ensemble ?", "%s has answered. Your turn: do you two hold up?"], pote: ["Ton pote", "Your friend"], toi: ["Toi", "You"], un: ["Joueur 1", "Player 1"], deux: ["Joueur 2", "Player 2"],
  pseudo: ["Ton pseudo", "Your name"], commencer: ["Commencer", "Start"], voir: ["Voir le résultat", "See the result"], retour: ["Question d'avant", "Previous question"],
  questions: [
    [["Des pas derrière la porte.", "Je retiens ma respiration", "J'ouvre et je tire", "Je crie « ami, ami ! »", "J'envoie mon pote voir"], ["Footsteps behind the door.", "I hold my breath", "I open it and shoot", "I shout “friendly!”", "I send my friend to look"]],
    [["Ton pote est au sol.", "Je le relève sous les balles", "Je gagne le combat d'abord", "Je prends son stuff, au cas où", "Je rigole dans le micro"], ["Your friend is down.", "I pick them up under fire", "I win the fight first", "I take their loot, just in case", "I laugh into my mic"]],
    [["Un coffre pour deux.", "Moitié-moitié", "Au meilleur tireur", "J'ai rien trouvé, promis", "Pierre-feuille-ciseaux"], ["One chest, two players.", "Half each", "Best shot takes it", "I found nothing, I swear", "Rock, paper, scissors"]],
    [["Vous venez de perdre.", "« On relance. »", "« On a raté où ? »", "« C'est le lag. »", "« GG », et je danse"], ["You just lost.", "“Again.”", "“Where did we mess up?”", "“That was lag.”", "“GG”, and I dance"]],
    [["Il est 3 h du matin.", "Une dernière", "Je dors depuis 23 h", "Je dors, mais en vocal", "Je farme pendant que tu dors"], ["It’s 3 in the morning.", "One last game", "Asleep since 11", "Asleep, still in voice chat", "I farm while you sleep"]],
    [["Ton micro, c'est plutôt…", "Court et utile", "Une radio, sans pause", "Des bruits bizarres", "Coupé. Toujours."], ["Your mic is mostly…", "Short and useful", "A radio, nonstop", "Weird noises", "Muted. Always."]],
    [["Il reste une balle.", "Dans la tête", "Dans le décor", "Je me tais et je recule", "Je te la donne"], ["One bullet left.", "Straight to the head", "Straight to the wall", "I say nothing and back off", "I give it to you"]],
  ],
  types: [
    [["Le Rat", "Il a trois coffres. Tu en connais un."], ["The Rat", "They own three chests. You know about one."]],
    [["Le Bélier", "La porte était fermée. Était."], ["The Ram", "The door was closed. Was."]],
    [["Le Cerveau", "Il a un plan. Personne n'écoute."], ["The Brain", "They have a plan. Nobody listens."]],
    [["L'Ange", "Il te relève, même quand tu l'as mérité."], ["The Angel", "They pick you up, even when you deserved it."]],
    [["Le Clown", "Il a perdu la partie. Exprès."], ["The Clown", "They lost the game. On purpose."]],
    [["Le Fantôme", "En vocal depuis deux heures. Personne ne savait."], ["The Ghost", "In voice chat for two hours. Nobody knew."]],
    [["Le Volcan", "C'est le lag. C'est toujours le lag."], ["The Volcano", "It’s lag. It’s always lag."]],
    [["Le Héros", "Il revient te chercher. Vous mourez à deux."], ["The Hero", "They come back for you. You both die."]],
  ],
  bandes: [ // du pire au meilleur
    [["Catastrophe", "Vos ennemis vous disent merci."], ["Disaster", "Your enemies say thank you."]],
    [["Ça va crier", "Un de vous deux finit en muet."], ["Expect shouting", "One of you ends up muted."]],
    [["Ça passe", "Tant que personne ne parle du loot."], ["It works", "As long as nobody mentions the loot."]],
    [["Duo solide", "Vous perdez, mais ensemble."], ["Solid duo", "You lose, but together."]],
    [["Duo de rêve", "Séparez-les, par pitié pour les autres."], ["Dream team", "Split them up, for everyone’s sake."]],
  ],
  roles: [["Meurt en premier", "Garde tout le loot", "Crie dans le micro", "Porte l'équipe"], ["Dies first", "Keeps all the loot", "Yells into the mic", "Carries the team"]], lesdeux: ["Les deux", "Both"],
  es: ["Tu es", "You are"], ideal: ["Ton duo de rêve", "Your dream partner"], evite: ["À éviter", "Stay away from"], quel: ["Et toi ?", "And you?"],
  envoyer: ["Envoyer à mon pote", "Send to my friend"], rendre: ["Lui envoyer le résultat", "Send them the result"], image: ["Garder l'image", "Save the picture"], autre: ["Tester un autre pote", "Test another friend"], refaire: ["Refaire le test", "Take it again"], faire: ["Faire le test", "Take the test"], copie: ["Copié, colle-le à ton pote", "Copied, paste it to your friend"],
  message: ["J'ai fait le test. Duo de rêve ou catastrophe ?", "I took the test. Dream team or disaster?"], resultat: ["%s % : %s.", "%s%: %s."],
  huit: ["Les 8 joueurs", "The 8 players"],
  aides: [[
    ["On peut le faire à plus de deux ?", 'Oui, sur Discord : <a href="/visxeur/bot">ajoute la commande /duo</a>. Tout le salon répond, et on voit le meilleur duo et celui à ne jamais réunir. Les pseudos et les réponses y sont gardés 90 jours, pour le classement du salon.'],
    ["Comment vous calculez le pourcentage ?", "Chaque réponse compte pour quatre traits : bruyant ou calme, fonceur ou prudent, radin ou généreux, farceur ou sérieux. Deux radins ensemble, ça descend. Un bruyant avec un calme, ça monte. C'est un jeu, pas de la science."],
    ["Mes réponses sont envoyées quelque part ?", "Non. Elles tiennent dans le lien que tu envoies, avec ton pseudo. Rien n'est gardé sur le site."],
  ], [
    ["Can more than two of us do it?", 'Yes, on Discord: <a href="/visxeur/bot">add the /duo command</a>. The whole channel answers, and you see the best duo and the one to never put together. Names and answers are kept there for 90 days, for the channel ranking.'],
    ["How do you work out the percentage?", "Every answer counts towards four traits: loud or calm, rushing or careful, greedy or generous, joker or serious. Two greedy players together: it drops. One loud and one calm: it climbs. It’s a game, not science."],
    ["Are my answers sent anywhere?", "No. They sit in the link you send, with your name. The site keeps nothing."],
  ]],
};
const VX_DUO_ADRESSES = ["/visxeur/duo", "/visxeur/duo-test"];
const vxPseudo = s => Array.from(String(s || "").normalize("NFKC").replace(/[^\p{L}\p{N} ._-]/gu, "").trim()).slice(0, 12).join(""); // les lettres fantaisie redeviennent lisibles

async function vxDuoPage(env, request, url) {
  const en = url.pathname === VX_DUO_ADRESSES[0] ? 0 : 1, x = {}, M = vxDuo(), lit = k => M.lire(url.searchParams.get(k)) && url.searchParams.get(k);
  for (const k in VX_DUO) x[k] = VX_DUO[k][en];
  for (const k of ["h1", "attend"]) x[k] = x[k].replace(/ (?=[?!:])/g, "\u00a0");
  for (const k of ["questions", "types", "bandes"]) x[k] = VX_DUO[k].map(q => q[en]);
  if (!VX_ROBOTS.test(request.headers.get("User-Agent") || "")) await vxCompter(env, "duo");
  const a = lit("a"), b = a && lit("b"), n = vxPseudo(url.searchParams.get("n")), m = vxPseudo(url.searchParams.get("m")), adresses = VX_DUO_ADRESSES.map(p => env.URL_BOT + p), dit = Object.assign({}, x);
  for (const k of ["titre", "resume", "aides", "h1", "intro", "huit"]) delete dit[k];
  const p = b ? M.accord(M.traits(M.lire(a)), M.traits(M.lire(b))) : 0, accroche = b ? (n || x.un) + " + " + (m || x.deux) + ["\u00a0: ", ": "][en] + p + ["\u00a0%", "%"][en] : a ? x.attend.replace("%s", n || x.pote) : x.h1;
  return new Response('<!doctype html>\n<html lang="' + ["fr", "en"][en] + '"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">' +
    "<title>" + x.titre + "</title>" + vxApercu(accroche, x.resume, adresses[en]) +
    '<link rel="canonical" href="' + adresses[en] + '"><link rel="alternate" hreflang="fr" href="' + adresses[0] + '"><link rel="alternate" hreflang="en" href="' + adresses[1] + '">' +
    '<link rel="preconnect" href="https://fonts.googleapis.com"><link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;500;600;700;900&display=swap" rel="stylesheet">' +
    "<style>" + VX_CSS_RETICULE + VX_CSS_DUO + "</style></head><body>" +
    '<header><b>Visxeur</b><nav><a href="' + adresses[1 - en] + '" hreflang="' + ["en", "fr"][en] + '">' + VX_RAID.langue[en] + '</a><a href="/visxeur/' + ["telecharger", "download"][en] + '">' + VX_RAID.telecharger[en] + "</a></nav></header>" +
    '<main><div class="duo" id="duo"><canvas id="scene" width="1080" height="1080" role="img"></canvas><div class="cote">' +
    '<form id="debut"><h1>' + (a && !b ? accroche : x.h1) + '</h1><p class="intro"' + (a ? " hidden" : "") + ">" + x.intro + '</p><label for="nom">' + x.pseudo + '</label><div class="saisie"><input id="nom" maxlength="12" autocomplete="nickname" spellcheck="false"><button type="submit">' + x.commencer + "</button></div></form>" +
    '<div id="question" hidden><div class="pas" id="pas" aria-hidden="true">' + "<i></i>".repeat(7) + '</div><h2 id="demande" tabindex="-1"></h2><div id="choix"></div><button type="button" id="retour">' + x.retour + "</button></div>" +
    '<div id="fin" hidden><div id="lu" role="status"></div><button type="button" class="fort" id="envoyer"></button><button type="button" id="image">' + x.image + '</button><button type="button" id="autre"></button><p id="dit" role="status"></p></div></div></div>' +
    '<section class="huit"><h2>' + x.huit + '</h2><ul id="huit">' + x.types.map(t => '<li><canvas width="320" height="320" aria-hidden="true"></canvas><b>' + t[0] + "</b><span>" + t[1] + "</span></li>").join("") + "</ul></section>" +
    '<section class="questions">' + x.aides.map(q => "<h3>" + q[0] + "</h3><p>" + q[1] + "</p>").join("") + "</section>" + vxAutres(en, "duo") + "</main>" +
    "<script>(" + vxDuoJeu + ")((" + vxDuo + ")()," + JSON.stringify({ dit, en, page: adresses[en], court: VX_COURT + ["duo", "duo-test"][en], a, b, n, m }).replace(/</g, "\\u003c") + ")</script></body></html>",
  { headers: VX_ENTETES_DL });
}

// ---------- /duo sur Discord, dans tous les serveurs et en privé : les questions en privé, le résultat dans le salon ----------
// Gardé : le salon et le joueur sous forme d'empreintes, son pseudo et ses 7 réponses, 90 jours
const VX_DUO_BOT = {
  vide: ["7 questions chacun. Dès que deux joueurs du salon ont répondu, on sait s'ils tiennent ensemble.", "7 questions each. As soon as two players here have answered, you know if they hold up."], seul: ["Il manque un deuxième joueur.", "One more player needed."], est: ["%s est ", "%s is "],
  defie: ["<@%a> veut savoir si vous tenez ensemble, <@%b>.", "<@%a> wants to know if you two hold up, <@%b>."], evite: ["À éviter pour %s", "%s should avoid"], haut: ["Meilleur duo du salon", "Best duo here"], bas: ["À ne jamais réunir", "Never put together"], moins: ["Le moins bon duo du salon", "Weakest duo here"],
  repondre: ["Répondre", "Answer"], affiche: ["Voir l'affiche", "See the poster"], partout: ["Avoir /duo partout", "Get /duo everywhere"], compte: ["%s joueurs ont répondu ici", "%s players answered here"], fait: ["C'est envoyé dans le salon.", "Sent to the channel."],
};
const vxDuoNom = s => s.replace(/([_.-])/g, "\\$1"), vxDuoImage = s => ({ url: VX_IMAGES + "duo/" + s + ".webp" });
async function vxDuoSalon(env, en, salon, moi, autre) {
  const x = k => VX_DUO_BOT[k][en], M = vxDuo(), joueurs = (await env.DB.prepare("SELECT qui, nom, code FROM vx_duos WHERE salon = ? ORDER BY cree DESC LIMIT 40").bind(salon).all()).results.map(j => { const v = M.traits(M.lire(j.code)); return { qui: j.qui, nom: j.nom || VX_DUO.un[en], code: j.code, v, type: M.type(v) }; });
  const paires = []; joueurs.forEach((a, i) => joueurs.slice(i + 1).forEach(b => paires.push([M.accord(a.v, b.v), a, b]))); paires.sort((a, b) => b[0] - a[0]);
  const de = (p, q) => p.slice(1).some(j => j.qui === q), dire = p => vxDuoNom(p[1].nom) + " + " + vxDuoNom(p[2].nom) + " · **" + p[0] + ["\u00a0%**", "%**"][en], miennes = paires.filter(p => de(p, moi)), p = miennes.find(p => de(p, autre)) || miennes[0] || paires[0], page = env.URL_BOT + VX_DUO_ADRESSES[en];
  const embed = { color: 0xFFCF3F, title: VX_DUO.h1[en], description: x("vide"), image: { url: VX_IMAGES + "lien-duo-" + ["fr", "en"][en] + ".jpg" } }; let lien = page;
  if (p) {
    const [a, b] = p[1].type <= p[2].type ? [p[1], p[2]] : [p[2], p[1]], bande = M.bande(p[0]), [titre, mot] = VX_DUO.bandes[bande][en], roles = M.roles(a.v, b.v), pire = miennes[miennes.length - 1], bas = paires[paires.length - 1];
    lien = page + "?" + new URLSearchParams({ a: a.code, b: b.code, n: a.nom, m: b.nom });
    Object.assign(embed, { color: [0xFF7A6B, 0xFF7A6B, 0xFFCF3F, 0x5EE6A8, 0x5EE6A8][bande], title: a.nom + " + " + b.nom + ["\u00a0: ", ": "][en] + p[0] + ["\u00a0%", "%"][en], image: vxDuoImage(a.type + "" + b.type + (bande > 2 ? "h" : bande < 2 ? "f" : "n")),
      description: "**" + titre + ".** " + mot + "\n\n" + roles.map((r, i) => VX_DUO.roles[en][i] + ["\u00a0: ", ": "][en] + "**" + (r === 2 ? VX_DUO.lesdeux[en] : vxDuoNom([a, b][r].nom)) + "**").join("\n"),
      fields: paires.length < 2 ? [] : [...(pire && pire !== p && pire !== bas ? [{ name: x("evite").replace("%s", joueurs.find(j => j.qui === moi).nom), value: dire(pire), inline: true }] : []), ...(paires[0] !== p ? [{ name: x("haut"), value: dire(paires[0]), inline: true }] : []), ...(bas !== p ? [{ name: x(bas[0] < 45 ? "bas" : "moins"), value: dire(bas), inline: true }] : [])],
      footer: { text: x("compte").replace("%s", joueurs.length) } });
  } else if (joueurs.length) { const j = joueurs[0], t = VX_DUO.types[j.type][en]; Object.assign(embed, { title: x("est").replace("%s", j.nom) + t[0][0].toLowerCase() + t[0].slice(1), description: t[1] + "\n\n" + x("seul"), image: undefined, thumbnail: vxDuoImage(j.type) }); }
  return { allowed_mentions: { parse: [] }, embeds: [embed], components: [{ type: 1, components: [{ type: 2, style: 1, label: x("repondre"), custom_id: "duo" }, { type: 2, style: 5, label: x("affiche"), url: lien }, { type: 2, style: 5, label: x("partout"), url: env.URL_BOT + "/visxeur/bot" }] }] };
}
// Rend la réponse à /duo ou à un de ses boutons. Les réponses déjà données voyagent dans l'identifiant des boutons
async function vxDuoCmd(env, it, ctx) {
  const en = /^fr/.test(it.locale || "fr") ? 0 : 1, u = it.user || it.member.user, dites = it.type === 3 ? (it.data.custom_id.split(":")[1] || "") : null, n = dites && dites.length;
  if (dites !== null && !(n > 6)) {
    const q = VX_DUO.questions[n || 0][en];
    return Response.json({ type: n ? 7 : 4, data: { flags: 64, embeds: [{ color: 0xFFCF3F, title: q[0], image: vxDuoImage("q" + (n || 0) + (n === 3 && en ? "en" : "")), footer: { text: (n || 0) + 1 + " / 7" } }], components: q.slice(1).map((label, i) => ({ type: 1, components: [{ type: 2, style: 2, label, custom_id: "duo:" + dites + i }] })) } });
  }
  await vxTables(env);
  const empreinte = async s => Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256", new TextEncoder().encode("duo " + it.channel_id + " " + s))).slice(0, 12), b => b.toString(16).padStart(2, "0")).join(""), salon = await empreinte(""), moi = await empreinte(u.id);
  if (dites === null) {
    const pote = ((it.data.options || []).find(o => o.name === "pote") || {}).value, data = await vxDuoSalon(env, en, salon, moi, pote && await empreinte(pote));
    if (pote && pote !== u.id) Object.assign(data, { content: VX_DUO_BOT.defie[en].replace("%a", u.id).replace("%b", pote), allowed_mentions: { users: [pote] } });
    return Response.json({ type: 4, data });
  }
  const M = vxDuo(), r = [...dites].map(Number), t = VX_DUO.types[M.type(M.traits(r))][en], maintenant = Date.now();
  await env.DB.batch([
    env.DB.prepare("DELETE FROM vx_duos WHERE cree < ?").bind(maintenant - 90 * VX_JOUR_MS),
    env.DB.prepare("INSERT INTO vx_duos (salon, qui, nom, code, cree) SELECT ?, ?, ?, ?, ? WHERE (SELECT COUNT(*) FROM vx_duos) < 20000 ON CONFLICT(salon, qui) DO UPDATE SET nom = excluded.nom, code = excluded.code, cree = excluded.cree").bind(salon, moi, vxPseudo((it.member && it.member.nick) || u.global_name || u.username), M.code(r), maintenant),
  ]);
  ctx.waitUntil(vxDuoSalon(env, en, salon, moi).then(data => discord(env, "POST", "/webhooks/" + it.application_id + "/" + it.token, data)));
  return Response.json({ type: 7, data: { embeds: [{ color: 0x5EE6A8, title: VX_DUO.es[en] + " " + t[0][0].toLowerCase() + t[0].slice(1) + ".", description: t[1] + "\n\n" + VX_DUO_BOT.fait[en], thumbnail: vxDuoImage(M.type(M.traits(r))) }], components: [] } });
}

function vxDuoJeu(M, R) {
  const un = s => document.querySelector(s), X = R.dit, c = un("#scene"), calme = matchMedia("(prefers-reduced-motion: reduce)").matches, NOIR = "#0f1220", TAU = 2 * Math.PI, W = 1080;
  let G = c.getContext("2d");
  const FONDS = ["#12b76a", "#ffcf3f", "#c4f042", "#38b6ff", "#ff5468", "#232852", "#f0d3a4", "#25d9ac"], ENCRE = i => i === 5 ? "#fff" : NOIR, seuil = (v, a, b) => Math.max(0, Math.min(1, (v - a) / (b - a))), sort = x => 1 - (1 - x) ** 3, rebond = x => x <= 0 ? 0 : x >= 1 ? 1 : 1 + 2.7 * (x - 1) ** 3 + 1.7 * (x - 1) ** 2;
  const rond = (x, y, r, f) => { G.fillStyle = f; G.beginPath(); G.arc(x, y, r, 0, TAU); G.fill(); }, rect = (x, y, l, k, r, f) => { G.fillStyle = f; G.beginPath(); G.roundRect(x, y, l, k, r); G.fill(); }, fond = (f, h) => { G.fillStyle = f; G.fillRect(0, 0, W, h || 1080); };
  const trait = (pts, e, f) => { G.strokeStyle = f; G.lineWidth = e; G.lineCap = G.lineJoin = "round"; G.beginPath(); pts.forEach((p, i) => i ? G.lineTo(p[0], p[1]) : G.moveTo(p[0], p[1])); G.stroke(); }, arc = (x, y, r, a, b, e, f) => { G.strokeStyle = f; G.lineWidth = e; G.lineCap = "round"; G.beginPath(); G.arc(x, y, r, a, b); G.stroke(); };
  function texte(s, x, y, t, f, max, gras, al) { G.textAlign = al || "center"; G.textBaseline = "alphabetic"; G.fillStyle = f; const p = v => { G.font = (gras || 900) + " " + v + "px Inter,system-ui,sans-serif"; G.letterSpacing = -.03 * v + "px"; }; p(t); const l = G.measureText(s).width; if (l > max) p(t * max / l); G.fillText(s, x, y); G.letterSpacing = "0px"; }
  function phrase(s, x, y, t, f, max, gras) { G.font = (gras || 600) + " " + t + "px Inter,system-ui,sans-serif"; const l = [""]; s.split(" ").forEach(m => { const e = l[l.length - 1], v = e ? e + " " + m : m; if (G.measureText(v).width > max) l.push(m); else l[l.length - 1] = v; }); l.forEach((v, i) => texte(v, x, y + i * t * 1.24, t, f, max, gras || 600)); }

  // ---- Les joueurs : un corps, deux grands yeux, et ce qui les trahit. Pieds en (x, y), k de haut ; i = -1 : pas encore de type
  const CORPS = ["#a9b0c2", "#ff4d33", "#3f6dff", "#ffffff", "#ffd23f", "#d6cdff", "#7c2a30", "#8b4dff"];
  function perso(x, y, k, i, o) {
    o = o || {}; const t = o.t || 0, f = i < 0 ? o.couleur || "#fff" : CORPS[i], w = .6 * k, saute = (o.saut || 0) * k, respire = Math.sin(t * 2.6 + x) * .012, [rx, ry] = o.regard || [Math.sin(t * .7 + x) * .5, 0], cligne = (t * .9 + x * .013) % 3 < .12 ? .12 : 1;
    G.save(); G.translate(x, y); rect(-.3 * k, -.012 * k, .6 * k, .035 * k, .02 * k, "rgba(0,0,0,.16)"); G.translate(0, -saute); G.rotate(o.angle || 0); G.scale(1 - respire, 1 + respire);
    const yb = -.93 * k, ch = .8 * k;
    if (i === 7) { G.fillStyle = "#ff4d8d"; G.beginPath(); G.moveTo(-.2 * k, -.74 * k); G.quadraticCurveTo(-.62 * k, -.4 * k, (-.56 + .05 * Math.sin(t * 5)) * k, -.03 * k); G.lineTo((-.2 + .03 * Math.sin(t * 5 + 1)) * k, -.08 * k); G.lineTo(.1 * k, -.6 * k); G.fill(); }
    if (i === 3) for (const s of [-1, 1]) { G.save(); G.translate(s * .28 * k, -.52 * k); G.rotate(s * (.35 + .14 * Math.sin(t * 6))); G.fillStyle = "#e4ecff"; for (const [a, l] of [[-.5, .3], [0, .36], [.45, .26]]) { G.beginPath(); G.ellipse(s * l * k * .62, a * .2 * k, l * k * .62, .062 * k, s * a * .7, 0, TAU); G.fill(); } G.restore(); }
    if (i === 0) { for (const s of [-1, 1]) { rond(s * .23 * k, -.89 * k, .135 * k, f); rond(s * .23 * k, -.89 * k, .078 * k, "#ff9fb6"); } trait([[.2 * k, -.12 * k], [.42 * k, -.1 * k], [.5 * k, (-.24 + .03 * Math.sin(t * 4)) * k]], .035 * k, "#ff9fb6"); rect(-.47 * k, -.62 * k, .3 * k, .46 * k, .08 * k, "#6b4a2b"); rect(-.45 * k, -.72 * k, .09 * k, .16 * k, .02 * k, "#ffd23f"); rect(-.34 * k, -.7 * k, .08 * k, .14 * k, .02 * k, "#38b6ff"); }
    if (i === 1) for (const s of [-1, 1]) { G.save(); G.scale(s, 1); arc(.35 * k, -.74 * k, .125 * k, -2.7, 1.7, .085 * k, "#fff1da"); arc(.35 * k, -.74 * k, .05 * k, -.6, 2.6, .05 * k, "#e8cfa6"); G.restore(); }
    if (i === 6) for (let j = 0; j < 4; j++) { const q = (t * .45 + j / 4) % 1; G.globalAlpha = .5 * (1 - q); rond(Math.sin(j * 2.1 + q * 3) * .12 * k, (-.98 - q * .42) * k, (.05 + q * .09) * k, "#fff"); G.globalAlpha = 1; }
    if (i !== 5) for (const s of [-1, 1]) rect(s * .15 * k - .075 * k, -.19 * k, .15 * k, .19 * k, .05 * k, f);
    if (i === 5) { G.globalAlpha = .93; G.fillStyle = f; G.beginPath(); G.moveTo(-w / 2, -.12 * k); G.lineTo(-w / 2, yb + w / 2); G.arc(0, yb + w / 2, w / 2, Math.PI, 0); G.lineTo(w / 2, -.12 * k); for (let j = 0; j < 4; j++) G.quadraticCurveTo(w / 2 - (j + .5) * w / 4, (j % 2 ? -.2 : .02) * k + .02 * k * Math.sin(t * 4 + j), w / 2 - (j + 1) * w / 4, -.12 * k); G.fill(); G.globalAlpha = 1; }
    else rect(-w / 2, yb, w, ch, .25 * k, f);
    G.save(); G.beginPath(); G.roundRect(-w / 2, yb, w, ch, .25 * k); G.clip(); G.fillStyle = "rgba(15,18,32,.1)"; G.fillRect(.17 * k, yb, k, ch);
    if (i === 6) { G.fillStyle = "#ff7a2f"; G.beginPath(); G.moveTo(-w, yb - k); G.lineTo(w, yb - k); [[.3, .17], [.2, .3], [.11, .16], [0, .25], [-.1, .14], [-.2, .27], [-.3, .15]].forEach(([a, b], j) => G.lineTo(a * k, yb + (b + .02 * Math.sin(t * 3 + j)) * k * .8)); G.fill(); }
    G.restore();
    const bras = o.bras || [.35 + .08 * Math.sin(t * 2.6), .35 + .08 * Math.sin(t * 2.6)]; if (i !== 5) [-1, 1].forEach((s, j) => trait([[s * .27 * k, -.42 * k], [s * (.27 + .19 * Math.sin(bras[j])) * k, (-.42 + .19 * Math.cos(bras[j])) * k]], .095 * k, f));
    const ye = -.64 * k;
    if (i === 7) rect(-w / 2 - .01 * k, ye - .1 * k, w + .02 * k, .2 * k, .06 * k, "#3a1478");
    for (const s of [-1, 1]) {
      const ex = (s * .125 + rx * .03) * k, dodo = cligne; G.fillStyle = i < 0 && !o.couleur ? NOIR : "#fff"; if (i === 3 || (i < 0 && f === "#fff") || i === 5) G.fillStyle = "#26304f"; if (o.dort) { arc(ex, ye - .02 * k, .07 * k, .3, Math.PI - .3, .026 * k, NOIR); continue; } G.beginPath(); G.ellipse(ex, ye, .083 * k, .1 * k * dodo, 0, 0, TAU); G.fill();
      if (dodo > .5) rond(ex + rx * .032 * k, ye + ry * .035 * k, .042 * k, i === 3 || i === 5 || (i < 0 && f === "#fff") ? "#fff" : NOIR);
      if (o.fache || i === 6 || i === 1) { G.save(); G.translate(ex, ye - .085 * k); G.rotate(-s * .38); rect(-.11 * k, -.05 * k, .22 * k, .065 * k, .01 * k, i === 6 ? "#5a1a20" : f); G.restore(); }
    }
    if (i === 2) { for (const s of [-1, 1]) arc((s * .125 + rx * .03) * k, ye, .115 * k, 0, TAU, .028 * k, NOIR); trait([[(-.02 + rx * .03) * k, ye], [(.02 + rx * .03) * k, ye]], .028 * k, NOIR); arc(0, -.68 * k, .33 * k, Math.PI * 1.08, -.08 * Math.PI, .05 * k, NOIR); for (const s of [-1, 1]) rect(s * .315 * k - .05 * k, -.72 * k, .1 * k, .19 * k, .045 * k, NOIR); }
    if (i === 3) { G.strokeStyle = "#ffcf3f"; G.lineWidth = .045 * k; G.beginPath(); G.ellipse(0, (-1.05 + .012 * Math.sin(t * 3)) * k, .19 * k, .055 * k, 0, 0, TAU); G.stroke(); rect(-.03 * k, -.36 * k, .06 * k, .2 * k, .015 * k, "#ff5468"); rect(-.1 * k, -.29 * k, .2 * k, .06 * k, .015 * k, "#ff5468"); }
    if (i === 4) { for (const s of [-1, 1]) for (const [a, b, r] of [[.27, -.84, .1], [.36, -.73, .09], [.31, -.95, .07]]) rond(s * a * k, b * k, r * k, "#ff7ac0"); rond((rx * .03) * k, ye + .11 * k, .065 * k, "#ff3344"); }
    if (i === 7) { G.fillStyle = "#ffd23f"; G.beginPath(); for (let j = 0; j < 10; j++) G.lineTo(Math.sin(j * TAU / 10) * (j % 2 ? .045 : .1) * k, (-.28 - Math.cos(j * TAU / 10) * (j % 2 ? .045 : .1)) * k); G.fill(); }
    const h = o.humeur === undefined ? [1, 0, 0, 1, 1, 0, -1, 1][i] || 0 : o.humeur, ym = (i === 4 ? -.44 : -.49) * k, encre = i === 6 ? "#ffb27a" : i === 2 || i === 7 ? "#0f1220" : "#0f1220"; if (o.crie) { G.fillStyle = encre; G.beginPath(); G.ellipse(rx * .03 * k, ym + .02 * k, .07 * k, .085 * k * (.7 + .3 * Math.abs(Math.sin(t * 13))), 0, 0, TAU); G.fill(); } else if (h > 0) arc(rx * .03 * k, ym - .035 * k, .07 * k, .35, Math.PI - .35, .026 * k, encre); else if (h < 0) arc(rx * .03 * k, ym + .07 * k, .07 * k, Math.PI + .4, -.4, .026 * k, encre); else trait([[(rx * .03 - .045) * k, ym], [(rx * .03 + .045) * k, ym]], .026 * k, encre);
    if (i === 0) rect((rx * .03 - .032) * k, ym + .012 * k, .064 * k, .055 * k, .012 * k, "#fff");
    G.restore();
  }
  const MOI = { couleur: "#fff" }, LUI = { couleur: "#ffcf3f" }, p1 = (x, y, k, o) => perso(x, y, k, -1, Object.assign({}, MOI, o)), p2 = (x, y, k, o) => perso(x, y, k, -1, Object.assign({}, LUI, o));

  // ---- Un petit tableau par question
  const TABLEAUX = [
    t => { // la porte : une ombre passe dessous
      fond("#2a2f73"); rect(0, 860, W, 220, 0, "#1c2054"); rect(560, 200, 380, 665, 14, "#141736"); rect(590, 230, 320, 635, 6, "#8a5a36"); for (const y of [270, 560]) rect(630, y, 240, 240, 10, "#74492a"); rond(640, 560, 20, "#ffcf3f"); rect(590, 846, 320, 20, 0, "#ffe28a"); const x = 750 + Math.sin(t * 1.4) * 110; for (const s of [-34, 34]) rect(x + s - 22, 846, 44, 20, 0, "#5a3a1c");
      G.globalAlpha = .3; G.fillStyle = "#ffe28a"; G.beginPath(); G.moveTo(590, 866); G.lineTo(910, 866); G.lineTo(1010, 1000); G.lineTo(490, 1000); G.fill(); G.globalAlpha = 1; const toc = t % 1.2 < .25 ? 1 : 0; for (let j = 0; j < 3; j++) if (toc) arc(750, 520, 230 + j * 46 + t % 1.2 * 90, -2.4, -.7, 10, "rgba(255,226,138," + (.7 - j * .2) + ")");
      p2(190, 900, 330, { t, regard: [1, 0], humeur: -1 }); p1(400, 940, 380, { t: t + .4, regard: [1, -.2], humeur: 0, angle: .03 * Math.sin(t * 22) * toc });
    },
    t => { // le pote au sol, les balles passent
      fond("#ff6a57"); rect(0, 800, W, 280, 0, "#d9493a"); for (let j = 0; j < 5; j++) { const x = ((t * (900 + j * 160) + j * 420) % 1700) - 300, y = 250 + j * 105; trait([[x, y], [x + 150, y + 6]], 12, "#ffe28a"); }
      p2(600, 880, 400, { t, angle: 1.52, dort: 1, humeur: -1, bras: [.2, 2.4] }); for (let j = 0; j < 3; j++) { const a = t * 2.4 + j * TAU / 3; rond(985 + Math.cos(a) * 60, 660 + Math.sin(a) * 20, 14, "#fff"); }
      p1(270, 900, 470, { t, regard: [1, .5], humeur: -1, crie: t % 3 < .8, bras: [.4, 1.5 + .1 * Math.sin(t * 6)] });
    },
    t => { // un coffre pour deux
      fond("#0f9d5a"); rect(0, 820, W, 260, 0, "#0b7d47"); G.save(); G.translate(540, 640); for (let j = 0; j < 12; j++) { G.rotate(TAU / 12); G.fillStyle = "rgba(255,226,138," + (.16 + .08 * Math.sin(t * 3 + j)) + ")"; G.beginPath(); G.moveTo(0, 0); G.lineTo(-60, -640); G.lineTo(60, -640); G.fill(); } G.restore();
      p1(215, 880, 430, { t, regard: [1, .4], bras: [.3, 1.4], humeur: 1 }); p2(865, 880, 430, { t: t + 1, regard: [-1, .4], bras: [1.4, .3], humeur: 1 });
      rect(370, 600, 340, 70, 20, "#5d3a1e"); for (const [x, y, f] of [[420, 610, "#ffcf3f"], [500, 580, "#ff5468"], [580, 600, "#38b6ff"], [650, 585, "#ffcf3f"]]) rect(x - 34, y - 40 + 8 * Math.sin(t * 3 + x), 68, 90, 16, f); rect(350, 660, 380, 240, 20, "#8a5a36"); rect(350, 740, 380, 30, 0, "#5d3a1e"); rect(500, 715, 80, 80, 16, "#ffcf3f"); rond(540, 750, 13, "#5d3a1e");
    },
    t => { // l'écran de la défaite
      fond("#4a2a8c"); rect(0, 840, W, 240, 0, "#371d6c"); rect(120, 130, 840, 480, 36, "#140b2b"); rect(490, 610, 100, 90, 0, "#140b2b"); rect(340, 690, 400, 30, 15, "#140b2b"); rect(150, 160, 780, 420, 16, "#ff4d5e"); texte(["PERDU", "DEFEAT"][R.en], 540, 420 + 6 * Math.sin(t * 2), 190, "#fff", 700);
      p1(300, 960, 420, { t, regard: [.6, -1], humeur: -1, angle: -.04 }); p2(770, 960, 420, { t: t + 1, regard: [-.4, -1], humeur: -1, fache: 1, crie: t % 2.6 < 1 });
    },
    t => { // 3 h du matin
      fond("#141a44"); for (let j = 0; j < 40; j++) { G.globalAlpha = .3 + .5 * Math.abs(Math.sin(t + j)); rond((j * 271) % W, (j * 173) % 640, 3 + j % 3, "#fff"); } G.globalAlpha = 1; rond(880, 190, 96, "#ffe9b0"); rond(842, 168, 84, "#141a44"); rect(0, 860, W, 220, 0, "#0d1130");
      rond(430, 350, 232, "#0d1130"); rond(430, 350, 206, "#fff"); for (let j = 0; j < 12; j++) { const a = j * TAU / 12; trait([[430 + Math.sin(a) * 176, 350 - Math.cos(a) * 176], [430 + Math.sin(a) * (j % 3 ? 162 : 146), 350 - Math.cos(a) * (j % 3 ? 162 : 146)]], 12, NOIR); } trait([[430, 350], [540, 350]], 24, NOIR); trait([[430, 350], [430, 205]], 16, NOIR); const s = Math.floor(t * 2) / 2 * TAU / 30; trait([[430, 350], [430 + Math.sin(s) * 160, 350 - Math.cos(s) * 160]], 7, "#ff4d5e"); rond(430, 350, 18, "#ff4d5e");
      p1(280, 960, 400, { t, regard: [.3, .6], humeur: 0 }); p2(760, 960, 400, { t, dort: 1, humeur: 0, angle: .07 + .03 * Math.sin(t) }); for (let j = 0; j < 3; j++) { const q = (t * .4 + j / 3) % 1; G.globalAlpha = 1 - q; texte("Z", 890 + q * 60, 640 - q * 190, 50 + q * 50, "#8ea6ff", 200); } G.globalAlpha = 1;
    },
    t => { // le micro
      fond("#ff8fc4"); for (let j = 0; j < 4; j++) { const q = (t * .6 + j / 4) % 1; G.globalAlpha = .55 * (1 - q); for (const s of [0, Math.PI]) arc(540, 420, 210 + q * 330, s - .7, s + .7, 26, "#fff"); } G.globalAlpha = 1; rect(0, 880, W, 200, 0, "#e56da6");
      arc(540, 440, 178, .1, Math.PI - .1, 34, NOIR); rect(523, 610, 34, 250, 0, NOIR); rect(400, 840, 280, 46, 23, NOIR); rect(420, 160, 240, 420, 120, "#3b4058"); for (let j = 0; j < 5; j++) rect(450, 235 + j * 56, 180, 20, 10, "#8d94b0"); rect(420, 520, 240, 24, 0, "#ff4d5e");
      p1(200, 960, 380, { t, regard: [1, -.4], crie: 1 }); p2(885, 960, 380, { t: t + 1, regard: [-1, -.4], humeur: -1, bras: [2.7, 2.7] });
    },
    t => { // une seule balle
      fond("#19c3a0"); rect(0, 860, W, 220, 0, "#12a488"); G.save(); G.translate(540, 470); G.rotate(-.12); rect(-150, -330, 300, 690, 40, NOIR); rect(-112, -290, 224, 610, 20, "#2d3350"); for (let j = 1; j < 5; j++) { G.globalAlpha = .25; rect(-84, -262 + j * 116, 168, 76, 38, "#8d94b0"); G.globalAlpha = 1; } const y = -262 + 5 * Math.sin(t * 5); rect(-84, y, 120, 76, 12, "#ffcf3f"); G.fillStyle = "#ff7a2f"; G.beginPath(); G.moveTo(40, y); G.quadraticCurveTo(110, y + 8, 112, y + 38); G.quadraticCurveTo(110, y + 68, 40, y + 76); G.fill(); G.restore();
      p1(200, 960, 390, { t, regard: [1, -.8], humeur: -1 }); p2(890, 960, 390, { t: t + 1, regard: [-1, -.8], humeur: -1 }); const q = t % 1.6 / 1.6; G.globalAlpha = 1 - q; G.fillStyle = "#5fd0ff"; G.beginPath(); G.ellipse(330, 610 + q * 120, 15, 23, 0, 0, TAU); G.fill(); G.globalAlpha = 1;
    },
  ];

  // ---- Les deux affiches : ton joueur, puis votre duo. La même image à l'écran et dans le fichier
  let etat = "debut", rang = 0, moi = [], t0 = performance.now(), res = null;
  const adresse = (y, f) => texte(R.court, 540, y, 42, f, 900, 700);
  function solo(t) {
    const i = res.type, e = ENCRE(i), a = seuil(t, 0, .45); fond(FONDS[i], 1920); G.save(); G.translate(540, 720); for (let j = 0; j < 14; j++) { G.rotate(TAU / 14); G.fillStyle = "rgba(255,255,255,.12)"; G.beginPath(); G.moveTo(0, 0); G.lineTo(-110, -1500); G.lineTo(110, -1500); G.fill(); } G.restore();
    texte(res.nom ? res.nom : X.es, 540, 190, 76, e, 860, 700); const k = 780 * (.6 + .4 * rebond(a)); perso(540, 1130, k, i, { t, saut: .16 * Math.abs(Math.sin(Math.min(t, 1.35) * 4.65)) * (t < 1.35 ? 1 : 0) });
    G.globalAlpha = seuil(t, .35, .6); texte(X.types[i][0], 540, 1345, 190, e, 940); phrase(X.types[i][1], 540, 1430, 50, e, 860); const [b, m] = M.amis(i); G.globalAlpha = seuil(t, .8, 1.05);
    [[b, X.ideal, 70], [m, X.evite, 555]].forEach(([j, s, x]) => { rect(x, 1560, 455, 200, 40, i === 5 ? "#ffffff1f" : "#0f122017"); perso(x + 100, 1738, 146, j, { t: 1.5, regard: [0, 0] }); texte(s, x + 202, 1642, 33, e, 235, 600, "left"); texte(X.types[j][0], x + 202, 1700, 50, e, 235, 900, "left"); }); adresse(1850, e); G.globalAlpha = 1;
  }
  const NOMS = () => [res.noms[0], res.noms[1]];
  function duo(t) {
    const [a, b] = res.types, p = res.accord, bien = p >= 60, mal = p < 45, vu = Math.round(p * sort(seuil(t, .75, 2.3))), choc = t > .7 && t < 1.05 && !calme ? 16 * (1 - (t - .7) / .35) : 0; fond(FONDS[a], 1920); G.fillStyle = a === b ? "rgba(15,18,32,.16)" : FONDS[b]; G.beginPath(); G.moveTo(620, 0); G.lineTo(W, 0); G.lineTo(W, 1112); G.lineTo(460, 1112); G.fill();
    G.save(); G.translate(Math.sin(t * 90) * choc, Math.cos(t * 80) * choc); const va = sort(seuil(t, 0, .7)), fin = t > 2.3, saut = fin && bien ? .13 * Math.abs(Math.sin((t - 2.3) * 5)) * Math.max(.25, 1 - (t - 2.3) / 5) : 0, dos = fin && mal ? -1 : 1;
    perso(-250 + 520 * va, 985, 560, a, { t, saut, regard: [dos, 0], humeur: fin ? bien ? 1 : mal ? -1 : 0 : 0, bras: fin && bien ? [.5, 2.5] : undefined, crie: fin && mal && t % 2.4 < 1 }); perso(1330 - 520 * va, 985, 560, b, { t: t + 1, saut, regard: [-dos, 0], humeur: fin ? bien ? 1 : mal ? -1 : 0 : 0, bras: fin && bien ? [2.5, .5] : undefined, crie: fin && mal && t % 2.4 > 1.3 });
    if (fin && bien) for (let j = 0; j < 16; j++) { const q = ((t - 2.3) * .35 + j * .137) % 1, x = 90 + (j * 397) % 900, y = 980 - q * 900; G.globalAlpha = 1 - q; G.save(); G.translate(x, y); G.scale(1.5, 1.5); G.fillStyle = j % 2 ? "#ff3d6e" : "#fff"; G.beginPath(); G.moveTo(0, 14); G.bezierCurveTo(-34, -10, -14, -34, 0, -14); G.bezierCurveTo(14, -34, 34, -10, 0, 14); G.fill(); G.restore(); G.globalAlpha = 1; }
    if (fin && mal) { G.globalAlpha = calme || t % .9 > .12 ? 1 : .3; G.fillStyle = "#fff"; G.beginPath(); [[575, 430], [470, 690], [545, 690], [490, 930], [625, 630], [545, 630], [625, 430]].forEach(v => G.lineTo(v[0], v[1])); G.fill(); G.globalAlpha = 1; }
    G.restore(); const z = 1 + .12 * Math.sin(Math.PI * seuil(t, 2.2, 2.5)); G.save(); G.translate(540, 240); G.scale(z, z); rect(-255, -140, 510, 250, 70, NOIR); texte(vu + ["\u00a0%", "%"][R.en], 0, 62, 190, "#fff", 440); G.restore();
    const [n, m] = NOMS(); [[n, 265], [m, 815]].forEach(([s, x]) => { G.font = "900 46px Inter,system-ui,sans-serif"; const l = Math.min(420, G.measureText(s).width) + 56; rect(x - l / 2, 1012, l, 76, 38, "#fff"); texte(s, x, 1066, 46, NOIR, 420); });
    rect(0, 1050 + 60, W, 900, 0, NOIR); const q = seuil(t, 2.3, 2.55); if (!q) return; G.globalAlpha = q; texte(X.bandes[res.bande][0], 540, 1245, 118, bien ? "#5ee6a8" : mal ? "#ff7a6b" : "#ffcf3f", 940); texte(X.bandes[res.bande][1], 540, 1318, 44, "#c9cede", 940, 600); G.globalAlpha = 1;
    res.roles.forEach((r, j) => { const s = seuil(t, 2.8 + j * .4, 3.05 + j * .4); if (!s) return; G.globalAlpha = s; const y = 1366 + j * 106 + 40 * (1 - sort(s)); rect(60, y, 960, 94, 28, "#ffffff14"); texte(X.roles[j], 100, y + 61, 42, "#fff", 480, 700, "left"); (r === 2 ? [0, 1] : [r]).forEach((v, u, l) => perso(l.length > 1 ? 855 + u * 95 : 950, y + 88, 78, res.types[v], { t: 1.5, regard: [0, 0] })); texte(r === 2 ? X.lesdeux : [n, m][r], r === 2 ? 800 : 895, y + 61, 42, "#ffcf3f", 290, 900, "right"); G.globalAlpha = 1; }); adresse(1862, "#8d94b0");
  }
  const debut = t => { // les huit défilent ; un pote attend : le sien reste caché
    fond("#5b3dff"); G.save(); G.translate(540, 560); for (let j = 0; j < 14; j++) { G.rotate(TAU / 14); G.fillStyle = "rgba(255,255,255,.07)"; G.beginPath(); G.moveTo(0, 0); G.lineTo(-90, -1100); G.lineTo(90, -1100); G.fill(); } G.restore(); rect(0, 900, W, 180, 0, "#4529d6");
    const i = Math.floor(t / 1.1), u = t % 1.1, q = calme ? 1 : rebond(seuil(u, 0, .3)); if (R.a) { perso(300, 970, 600, res0(), { t, humeur: 1, regard: [1, 0] }); } else perso(300, 970, 600 * (.8 + .2 * q), i % 8, { t, regard: [1, 0], saut: .1 * Math.sin(Math.PI * seuil(u, 0, .4)) });
    if (R.a) { perso(790, 970, 600, -1, { couleur: "#2a1a8f", t, regard: [-1, 0] }); texte("?", 790, 420 + 10 * Math.sin(t * 3), 260, "#fff", 300); } else perso(790, 970, 600 * (.8 + .2 * q), (i * 3 + 4) % 8, { t: t + 1, regard: [-1, 0], saut: .1 * Math.sin(Math.PI * seuil(u, .1, .5)) });
  }, res0 = () => M.type(M.traits(M.lire(R.a)));

  // ---- La page
  const range = (k, v) => { try { if (v === undefined) return JSON.parse(localStorage.getItem("vx-duo-" + k)); localStorage.setItem("vx-duo-" + k, JSON.stringify(v)); } catch { return null; } };
  const dessiner = t => { G.setTransform(1, 0, 0, 1, 0, 0); G.globalAlpha = 1; ({ debut, question: v => TABLEAUX[rang](v), solo, duo })[etat](t); };
  let vu = true; new IntersectionObserver(l => { vu = l[l.length - 1].isIntersecting; }).observe(c);
  (function battre() { requestAnimationFrame(battre); if (vu && !document.hidden) dessiner(calme ? 8.6 : (performance.now() - t0) / 1000); })();
  function montrer(e) { etat = e; t0 = performance.now(); const h = e === "solo" || e === "duo" ? 1920 : 1080; if (c.height !== h) c.height = h; un("#duo").classList.toggle("affiche", h > 1080); un("#debut").hidden = e !== "debut"; un("#question").hidden = e !== "question"; un("#fin").hidden = e !== "solo" && e !== "duo"; un("#dit").textContent = ""; dessiner(calme ? 8.6 : 0); }
  function poser(n) {
    rang = n; montrer("question"); const q = X.questions[n]; un("#demande").textContent = q[0]; c.setAttribute("aria-label", q[0]); [...un("#pas").children].forEach((b, i) => { b.className = i < n ? "fait" : i === n ? "la" : ""; });
    un("#choix").replaceChildren(...q.slice(1).map((s, i) => { const b = document.createElement("button"); b.type = "button"; b.textContent = s; b.onclick = () => repondre(b, i); return b; })); un("#retour").hidden = !n; un("#demande").focus({ preventScroll: true });
  }
  let bloque = 0;
  function repondre(b, i) { if (bloque) return; b.classList.add("pris"); if (navigator.vibrate) navigator.vibrate(12); moi[rang] = i; moi.length = rang + 1; bloque = setTimeout(() => { bloque = 0; if (rang < 6) poser(rang + 1); else { range("moi", M.code(moi)); finir(); } }, calme ? 0 : 260); }
  const nom = () => un("#nom").value.trim();
  function finir() { const v = M.traits(moi); if (R.a && !R.b) return ensemble(R.a, M.code(moi), R.n || X.pote, nom() || X.toi, true); res = { type: M.type(v), nom: nom() }; montrer("solo"); const t = X.types[res.type]; lire([X.es + " " + t[0][0].toLowerCase() + t[0].slice(1) + ".", t[1]]); boutons(X.envoyer, X.refaire); }
  function ensemble(a, b, n, m, neuf) {
    const v = [a, b].map(s => M.traits(M.lire(s))), p = M.accord(v[0], v[1]); res = { duo: [a, b], types: v.map(M.type), noms: [n, m], accord: p, bande: M.bande(p), roles: M.roles(v[0], v[1]) };
    montrer("duo"); lire([p + ["\u00a0% : ", "%: "][R.en] + X.bandes[res.bande][0], X.bandes[res.bande][1]].concat(res.roles.map((r, j) => X.roles[j] + ["\u00a0: ", ": "][R.en] + (r === 2 ? X.lesdeux : res.noms[r])))); boutons(neuf ? X.rendre : X.faire, neuf ? X.autre : ""); }
  function lire(l) { c.setAttribute("aria-label", l.join(" ")); un("#lu").replaceChildren(...l.map((s, i) => { const e = document.createElement(i ? "p" : "h2"); e.textContent = s; return e; })); }
  function boutons(a, b) { un("#envoyer").textContent = a; un("#autre").textContent = b; un("#autre").hidden = !b; }
  const lien = o => R.page + "?" + new URLSearchParams(o);
  async function envoyer(text, url) { if (matchMedia("(pointer: coarse)").matches && navigator.share) return navigator.share({ text, url }).catch(() => 0); try { await navigator.clipboard.writeText(text + "\n" + url); un("#dit").textContent = X.copie; } catch { prompt(X.copie, url); } }
  const perso1 = () => envoyer(X.message, lien(Object.assign({ a: range("moi") || M.code(moi) }, nom() ? { n: nom() } : {})));
  un("#debut").onsubmit = e => { e.preventDefault(); range("nom", nom()); moi = []; poser(0); };
  un("#retour").onclick = () => { if (!bloque && rang) poser(rang - 1); };
  un("#envoyer").onclick = () => { if (etat === "solo") return perso1(); if (R.b) return location.assign(R.page); const [a, b] = res.duo; envoyer(res.accord + ["\u00a0% : ", "%: "][R.en] + X.bandes[res.bande][0] + ".", lien(Object.assign({ a, b }, R.n ? { n: R.n } : {}, nom() ? { m: nom() } : {}))); };
  un("#autre").onclick = () => { if (etat === "duo") return perso1(); moi = []; poser(0); };
  un("#image").onclick = () => {
    const k = document.createElement("canvas"), g = G; k.width = 1080; k.height = 1920; G = k.getContext("2d"); try { (etat === "duo" ? duo : solo)(8.6); } finally { G = g; }
    k.toBlob(async b => { const f = new File([b], "visxeur-duo.png", { type: "image/png" }); if (matchMedia("(pointer: coarse)").matches && navigator.canShare && navigator.canShare({ files: [f] })) return navigator.share({ files: [f] }).catch(() => 0); const l = document.createElement("a"); l.href = URL.createObjectURL(b); l.download = f.name; l.click(); setTimeout(() => URL.revokeObjectURL(l.href), 6e4); }, "image/png");
  };
  un("#nom").value = range("nom") || "";
  const huit = () => { const g = G; document.querySelectorAll("#huit canvas").forEach((k, i) => { G = k.getContext("2d"); fond(FONDS[i]); perso(160, 286, 225, i, { t: 1, regard: [0, 0] }); }); G = g; }; huit();
  if (R.b) ensemble(R.a, R.b, R.n || X.un, R.m || X.deux, false); else montrer("debut");
  window.vxDuoEssai = { etat: () => etat, res: () => res, poser, aller: s => { t0 = performance.now() - s * 1000; } };
}

const VX_CSS_DUO = [
  "main{max-width:1160px}.duo{display:grid;grid-template-columns:minmax(0,1fr) minmax(0,1fr);gap:48px;align-items:center;margin-top:12px}#scene{display:block;width:100%;border-radius:32px;background:#5b3dff}.affiche{grid-template-columns:auto minmax(0,1fr)}.affiche #scene{width:auto;height:min(80vh,860px);aspect-ratio:9/16}",
  "h1{margin:0 0 14px;font-weight:900;letter-spacing:-.045em;line-height:1}.intro{margin:0 0 30px}label{display:block;margin:0 0 8px;font-weight:600}.saisie{display:flex;gap:10px}.saisie input{flex:1;min-width:0;height:64px;padding:0 22px;border:0;border-radius:18px;background:var(--creux);font-size:20px;font-weight:600}.saisie button,.fort{height:64px;padding:0 32px;border-radius:18px;background:#ffcf3f;color:#0f1220;font-size:19px;font-weight:700}",
  ".pas{display:flex;gap:6px;margin-bottom:26px}.pas i{flex:1;height:6px;border-radius:3px;background:var(--creux)}.pas .fait{background:var(--t)}.pas .la{background:#ffcf3f}#demande{margin:0 0 22px;font-size:clamp(28px,4vw,44px);font-weight:900;letter-spacing:-.04em;line-height:1.05;outline:0}",
  "#choix{display:grid;gap:10px}#choix button{min-height:64px;padding:12px 24px;border-radius:18px;background:var(--creux);font-size:19px;font-weight:600;text-align:left;transition:transform .12s}#choix button:active{transform:scale(.98)}#choix .pris{background:#ffcf3f;color:#0f1220}#retour{margin-top:16px;padding:10px 0;background:none;color:var(--d)}",
  ".questions a{color:var(--t)}#fin{display:grid;gap:10px;max-width:460px}#lu h2{margin:0 0 6px;font-size:34px;font-weight:900;letter-spacing:-.035em;line-height:1.1}#lu p{margin:0 0 4px;color:var(--d);font-size:18px}#lu{margin-bottom:18px}#fin button:not(.fort){height:54px;border-radius:16px;background:var(--creux);font-weight:600}#dit{min-height:24px;margin:0;color:#ffcf3f}",
  ".huit h2{margin-top:90px;font-size:32px;font-weight:900;letter-spacing:-.035em}#huit{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:28px 20px;margin:0;padding:0;list-style:none}#huit canvas{display:block;width:100%;border-radius:24px;margin-bottom:12px}#huit b,#huit span{display:block}#huit b{font-size:19px}#huit span{color:var(--d);line-height:1.35}",
  "@media(max-width:800px){.duo,.affiche{grid-template-columns:minmax(0,1fr);gap:20px;margin-top:0}main{padding:0 16px}header{height:60px;padding:0 16px}#scene{border-radius:24px;height:min(100vw - 32px,33vh);object-fit:cover;object-position:50% 78%}.affiche #scene{width:100%;height:auto;object-fit:fill}#choix{gap:8px}#choix button{min-height:54px;padding:10px 20px;font-size:18px}.pas{margin-bottom:18px}#demande{margin-bottom:16px}#retour{margin-top:8px}h1{font-size:36px}.intro{margin-bottom:22px;font-size:17px}.affiche #lu{position:absolute;width:1px;height:1px;overflow:hidden;clip-path:inset(50%)}#fin{max-width:none}#huit{grid-template-columns:repeat(2,minmax(0,1fr))}}",
].join("");
