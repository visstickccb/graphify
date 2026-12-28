// ---------- Menu : les mêmes pages à gauche sur ordinateur, en bas sur téléphone ----------
var SECTIONS = [
  { nom: "Accueil", ic: "i-accueil", pages: [["", "Accueil"]] },
  { nom: "Publier", ic: "i-annonce", pages: [["patch-notes", "Patch-notes"], ["annonces", "Annonces"], ["giveaways", "Giveaways"]] },
  { nom: "Discord", ic: "i-com", pages: [["tickets", "Tickets"], ["communaute", "Membres"], ["bot", "Le bot"]] },
  { nom: "Applis", ic: "i-visxeur", pages: [["visxeur", "Joueurs"], ["forum", "Forum"], ["avis", "Avis et bugs"]] },
  { nom: "Plus", ic: "i-reglages", pages: [["bots", "Bots vendus"], ["reglages", "Réglages"]] }
];
var attente = {}; // pastilles du menu : page -> nombre
function dessinerMenu(page) {
  function badge(n) { return n ? '<span class="badge">' + n + "</span>" : ""; }
  function lien(p) { return '<a class="lien' + (p[0] === page ? ' actif" aria-current="page' : "") + '" href="#' + p[0] + '">' + p[1] + badge(attente[p[0]]) + "</a>"; }
  var ici = SECTIONS.filter(function (s) { return s.pages.some(function (p) { return p[0] === page; }); })[0];
  $("#menu").innerHTML = SECTIONS.map(function (s) { return (s.pages.length > 1 ? "<h2>" + s.nom + "</h2>" : "") + s.pages.map(lien).join(""); }).join("");
  $("#menu-bas").innerHTML = SECTIONS.map(function (s) {
    return '<a href="#' + s.pages[0][0] + '"' + (s === ici ? ' class="actif"' : "") + '><svg class="ic"><use href="#' + s.ic + '"/></svg>' + s.nom + badge(s.pages.reduce(function (t, p) { return t + (attente[p[0]] || 0); }, 0)) + "</a>";
  }).join("");
  $("#sous-onglets").innerHTML = ici && ici.pages.length > 1 ? ici.pages.map(lien).join("") : "";
  $("#sous-onglets").hidden = !$("#sous-onglets").innerHTML;
}
// Un deuxième clic confirme ce qui ne se rattrape pas
function confirmer(b, faire, question) {
  b.addEventListener("click", function () {
    if (b.getAttribute("data-sur") !== "1") {
      var avant = b.textContent; b.setAttribute("data-sur", "1"); b.textContent = question || "Confirmer ?";
      setTimeout(function () { if (b.isConnected && !b.disabled) { b.removeAttribute("data-sur"); b.textContent = avant; } }, 4000);
      return;
    }
    b.disabled = true;
    faire().catch(function (err) { toast(err.message, true); b.disabled = false; });
  });
}
function chacun(sel, f) { Array.prototype.forEach.call(document.querySelectorAll(sel), f); }
function pluriel(n, mot) { return n + " " + mot + (n > 1 ? "s" : ""); }
function heureLocale(t) { return new Date(t - new Date(t).getTimezoneOffset() * 60000).toISOString().slice(0, 16); }
function quand(t) { return new Date(t).toLocaleString("fr-FR", { weekday: "short", day: "numeric", month: "short", hour: "2-digit", minute: "2-digit" }); }
function tuile(lib, val, sous, alerte) { return '<div class="chiffre"><div class="lib">' + lib + '</div><div class="val">' + val + '</div><div class="sous' + (alerte ? " alerte" : "") + '">' + sous + "</div></div>"; }
function mdDiscord(t) {
  return e(t).split("\n").map(function (l) { return /^-# /.test(l) ? "<small>" + l.slice(3) + "</small>" : /^#{1,3} /.test(l) ? "<h4>" + l.replace(/^#+ /, "") + "</h4>" : l.replace(/^- /, "• ") + "<br>"; }).join("")
    .replace(/&lt;#\d+&gt;/g, '<span style="color:#c9cdfb">#salon</span>').replace(/&lt;a?:\w+:\d+&gt;/g, "").replace(/\*\*(.+?)\*\*/g, "<b>$1</b>").replace(/__(.+?)__/g, "<u>$1</u>").replace(/\*(.+?)\*/g, "<i>$1</i>");
}

// ---------- Accueil : ce qui t'attend, puis les chiffres ----------
var NOMS_APPLIS = { audio: "Visxeur Audio", optic: "VX Optic" };
var accueil = null;
function chargerAccueil(pret) { // pret : le chargement des bots, dont dépend une pastille
  return Promise.all([api("/api/accueil"), pret]).then(function (r) {
    var d = accueil = r[0];
    attente = { "patch-notes": d.notes.filter(function (n) { return !n.publier_a; }).length, tickets: d.tickets.length, avis: d.crashs.length + (d.avis.bas ? 1 : 0), annonces: d.annonces.filter(function (a) { return a.publie < 0; }).length, bots: botsEnRetard().length };
    var n = Object.keys(attente).reduce(function (t, k) { return t + attente[k]; }, 0);
    try { if (navigator.setAppBadge) { if (n) navigator.setAppBadge(n); else navigator.clearAppBadge(); } } catch (err) {}
  });
}
function botsEnRetard() { return etat.bots.filter(function (b) { return ["actif", "impaye", "essai"].indexOf(b.statut) >= 0 && b.echeance && b.echeance < Date.now(); }); }
function nomNote(id) { var m = id.match(/^(\w+)-(.+)$/); return m ? (NOMS_APPLIS[m[1]] || m[1]) + " " + m[2] : id; }
function vueAccueil() {
  var d = accueil, c = etat.communaute, t = [], b = [];
  function tache(grave, titre, detail, lien, libelle) { t.push('<li><i class="' + grave + '"></i><div><b>' + titre + "</b><span>" + detail + '</span></div><div class="rangee"><a class="btn" href="#' + lien + '">' + libelle + "</a></div></li>"); }
  d.tickets.forEach(function (x) { tache("grave", "Ticket ouvert : " + e({ optic: "VX Optic", audio: "Visxeur Audio", premium: "Premium", bot: "Bot sur mesure" }[x.sujet] || x.sujet), "Ouvert " + ilYa(x.cree), "tickets", "Répondre"); });
  d.notes.forEach(function (n) { if (!n.publier_a) tache("", "Patch-notes prêt : " + e(nomNote(n.id)), "Relis-le, puis publie-le ou choisis une heure", "patch-notes", "Ouvrir"); });
  d.annonces.forEach(function (a) { if (a.publie < 0) tache("grave", "Annonce pas partie : " + e(a.titre), e(a.erreur || ""), "annonces", "Voir"); });
  d.crashs.forEach(function (x) { tache("grave", pluriel(x.n, "plantage") + " de " + e(NOMS_APPLIS[x.app] || x.app), "Le dernier " + ilYa(x.cree), "avis", "Voir"); });
  if (d.avis.n) tache(d.avis.bas ? "" : "calme", (d.avis.n > 1 ? "Nouveaux avis : " : "Nouvel avis : ") + d.avis.n, d.avis.bas ? "Dont " + d.avis.bas + " à 3 étoiles ou moins" : "Que des bonnes notes", "avis", "Lire");
  botsEnRetard().forEach(function (x) { tache("", "Paiement en retard : " + e(x.nom), e(texteEcheance(x)), "bot-" + x.id, "Ouvrir"); });
  d.soucis.forEach(function (x) { tache("grave", "Le bot a eu un souci " + ilYa(x.date), e(x.texte || x.cle), "bot", "Voir le bot"); });
  d.notes.forEach(function (n) { if (n.publier_a) b.push([n.publier_a, "Patch-notes " + e(nomNote(n.id)), "patch-notes"]); });
  d.annonces.forEach(function (a) { if (!a.publie && a.programme) b.push([a.programme, "Annonce : " + e(a.titre), "annonces"]); });
  d.giveaways.forEach(function (g) { b.push([g.fin, "Tirage : " + e(g.titre) + " (" + pluriel(g.inscrits, "inscrit") + ")", "giveaways"]); });
  b.sort(function (x, y) { return x[0] - y[0]; });
  var dl = d.visites.map(function (j) { return j.audio + j.optic; }), somme = function (l) { return l.reduce(function (x, y) { return x + y; }, 0); }, cette = somme(dl.slice(7)), avant = somme(dl.slice(0, 7));
  $("#vue").innerHTML = bandeauAppli() + '<div class="accueil"><svg class="logo"><use href="#' + (t.length ? "logo" : "logo-zen") + '"/></svg><div><h2>' + (t.length ? (t.length > 1 ? t.length + " choses t'attendent" : "Une chose t'attend") : "Tout est réglé") + "</h2><p>" +
    (t.length ? "Le reste tourne tout seul." : "Rien ne t'attend. Le bot s'occupe du reste.") + "</p></div></div>" + (t.length ? '<ul class="taches">' + t.join("") + "</ul>" : "") +
    '<div class="chiffres" style="margin-top:16px">' + tuile("Joueurs", d.comptes.total, d.comptes.nouveaux + " cette semaine") + tuile("Actifs sur 7 jours", d.comptes.actifs, d.comptes.total ? Math.round(d.comptes.actifs / d.comptes.total * 100) + " % des joueurs" : "—") +
    tuile("Téléchargements", cette, "sur 7 jours, " + avant + " la semaine d'avant") + tuile("Note des joueurs", d.moyenne.n ? String(d.moyenne.note).replace(".", ",") : "—", pluriel(d.moyenne.n, "avis").replace("aviss", "avis")) + tuile("Discord", c ? c.membres : "—", c ? c.en_ligne + " en ligne" : "Discord injoignable", !c) + "</div>" +
    '<div class="grille-fiche" style="margin-top:16px"><div class="colonne"><section class="bloc"><h3>Prévu</h3>' + (b.length ? '<ul class="liste">' + b.map(function (x) { return '<li><b><a href="#' + x[2] + '">' + x[1] + "</a></b><span>" + quand(x[0]) + "</span></li>"; }).join("") + "</ul>" : '<p class="vide-court">Rien de programmé.</p>') + "</section>" +
    '<section class="bloc"><h3>Téléchargements sur 14 jours</h3>' + barres(dl, d.visites.map(function (j) { return j.jour.slice(8) + "/" + j.jour.slice(5, 7); }), function (v) { return pluriel(v, "téléchargement"); }) + "</section></div>" +
    '<section class="bloc"><h3>Ce que tu as fait</h3>' + (etat.journal.length ? '<ul class="liste journal">' + etat.journal.slice(0, 12).map(function (j) { return "<li><b>" + e(j.action) + "</b><span>" + ilYa(j.date) + "</span></li>"; }).join("") + "</ul>" : '<p class="vide-court">Rien pour l\'instant.</p>') + "</section></div>";
  brancherBandeau();
}

// ---------- Patch-notes : relire, corriger, publier ou programmer ----------
var noteEditee = null;
function vuePatchNotes() {
  noteEditee = null;
  $("#vue").innerHTML = '<h2>Patch-notes</h2><p class="intro">Chaque nouvelle version arrive ici et dans tes messages privés. Rien ne part sans toi.</p><div class="colonne" id="notes"><p class="chargement">Chargement…</p></div>';
  chargerNotes();
}
function chargerNotes() {
  return api("/api/patch-notes").then(function (l) {
    if (!$("#notes")) return;
    var demain = new Date(); demain.setDate(demain.getDate() + 1); demain.setHours(18, 0, 0, 0);
    $("#notes").innerHTML = l.map(function (n) {
      var brouillon = n.statut === "brouillon", id = e(n.id);
      if (!brouillon) return "";
      return '<section class="bloc"><div class="bloc-tete"><h3>' + e(nomNote(n.id)) + '</h3><span class="pastille ' + (n.publier_a ? "s-actif" : "s-impaye") + '">' + (n.publier_a ? "Part " + quand(n.publier_a) : "À publier") + "</span></div>" +
        (noteEditee === n.id ? '<div class="champ"><label for="note-texte">Texte. Une ligne --- sépare deux parties.</label><textarea id="note-texte" maxlength="3900" style="min-height:320px">' + e(n.textes.join("\n---\n")) + '</textarea></div><div class="pied-form"><button class="btn btn-nacre" type="button" data-note-garder="' + id + '">Enregistrer</button><button class="btn btn-discret" type="button" data-note-fermer>Annuler</button></div>'
          : '<div class="discord"><span class="d-mention" style="margin-left:0">@Client</span><div class="d-embed" style="margin-left:0">' + n.textes.map(function (t) { return "<div>" + mdDiscord(t) + "</div>"; }).join("<hr>") + "</div></div>" +
          '<div class="pied-form"><button class="btn btn-nacre" type="button" data-note-publier="' + id + '">Publier maintenant</button><input class="choix" type="datetime-local" aria-label="Jour, date et heure de publication" value="' + heureLocale(n.publier_a || demain.getTime()) + '" data-note-heure="' + id + '"><button class="btn" type="button" data-note-programmer="' + id + '">' + (n.publier_a ? "Changer l'heure" : "Programmer") + "</button>" +
          (n.publier_a ? '<button class="btn btn-discret" type="button" data-note-annuler="' + id + '">Annuler la programmation</button>' : "") + '<button class="btn btn-discret" type="button" data-note-modifier="' + id + '">Modifier</button><button class="btn btn-discret" type="button" data-note-ecarter="' + id + '">Écarter</button></div>') + "</section>";
    }).join("") || '<div class="vide">Aucun patch-notes en attente. Le prochain arrive avec la prochaine version.</div>';
    var publies = l.filter(function (n) { return n.statut !== "brouillon"; });
    if (publies.length) $("#notes").insertAdjacentHTML("beforeend", '<section class="bloc"><h3>Déjà passés</h3><ul class="liste">' + publies.map(function (n) { return "<li><b>" + e(nomNote(n.id)) + "</b><span>" + ({ publie: "Publié", reuni: "Ajouté au suivant" }[n.statut] || "Écarté") + "</span></li>"; }).join("") + "</ul></section>");
    function fait(message) { return function () { toast(message); noteEditee = null; return chargerNotes().then(majMenu); }; }
    function envoyer(id, methode, corps, message) { return api("/api/patch-notes/" + id, { methode: methode, corps: corps }).then(fait(message)); }
    function montrer(err) { toast(err.message, true); }
    chacun("[data-note-publier]", function (b) { confirmer(b, function () { return envoyer(b.getAttribute("data-note-publier"), "POST", {}, "Publié, avec le ping Client"); }, "Publier avec le ping ?"); });
    chacun("[data-note-ecarter]", function (b) { confirmer(b, function () { return envoyer(b.getAttribute("data-note-ecarter"), "DELETE", undefined, "Écarté"); }); });
    chacun("[data-note-programmer]", function (b) { b.addEventListener("click", function () { var id = b.getAttribute("data-note-programmer"); envoyer(id, "POST", { quand: new Date($('[data-note-heure="' + id + '"]').value).getTime() }, "Publication programmée").catch(montrer); }); });
    chacun("[data-note-annuler]", function (b) { b.addEventListener("click", function () { envoyer(b.getAttribute("data-note-annuler"), "POST", { quand: null }, "Programmation annulée").catch(montrer); }); });
    chacun("[data-note-modifier]", function (b) { b.addEventListener("click", function () { noteEditee = b.getAttribute("data-note-modifier"); chargerNotes(); }); });
    chacun("[data-note-fermer]", function (b) { b.addEventListener("click", function () { noteEditee = null; chargerNotes(); }); });
    chacun("[data-note-garder]", function (b) { b.addEventListener("click", function () { envoyer(b.getAttribute("data-note-garder"), "PUT", { textes: $("#note-texte").value.split(/\n-{3,}\n/) }, "Texte enregistré").catch(montrer); }); });
  }).catch(function (err) { toast(err.message, true); });
}

// ---------- Tickets : lire et répondre sans ouvrir Discord ----------
var ticketOuvert = null;
function vueTickets() {
  ticketOuvert = null;
  $("#vue").innerHTML = '<h2>Tickets</h2><p class="intro">Réponds d\'ici : le bot envoie ton message dans le ticket et prévient la personne.</p><div class="grille-fiche deux" id="tickets"><section class="bloc" id="liste-tickets"><p class="chargement">Chargement…</p></section><section class="bloc" id="ticket" hidden></section></div>';
  chargerTickets().then(function (l) { if (l && l[0] && l[0].ouvert) ouvrirTicket(l[0]); });
}
function chargerTickets() {
  return api("/api/tickets").then(function (l) {
    if (!$("#liste-tickets")) return;
    var ouverts = l.filter(function (t) { return t.ouvert; }), fermes = l.filter(function (t) { return !t.ouvert; });
    $("#liste-tickets").innerHTML = "<h3>Ouverts</h3>" + (ouverts.map(function (t) { return '<button type="button" class="ligne-ticket" data-ticket="' + t.id + '" aria-pressed="' + (ticketOuvert === t.id) + '"><b>' + e(t.nom) + "</b><span>" + e(t.sujet) + " · " + ilYa(t.cree) + "</span></button>"; }).join("") || '<p class="vide-court">Aucun ticket ouvert.</p>') +
      (fermes.length ? '<h3 style="margin:22px 0 4px">Fermés</h3><ul class="liste">' + fermes.slice(0, 8).map(function (t) { return "<li><b>" + e(t.nom) + "</b><span>" + e(t.sujet) + " · " + ilYa(t.cree) + "</span></li>"; }).join("") + '</ul><p class="vide-court">Leur copie est dans #logs-tickets.</p>' : "");
    chacun("[data-ticket]", function (b) { b.addEventListener("click", function () { ouvrirTicket(ouverts.filter(function (t) { return t.id === Number(b.getAttribute("data-ticket")); })[0]); }); });
    return l;
  }).catch(function (err) { toast(err.message, true); });
}
function ouvrirTicket(t) {
  ticketOuvert = t.id;
  chacun("[data-ticket]", function (b) { b.setAttribute("aria-pressed", String(Number(b.getAttribute("data-ticket")) === t.id)); });
  $("#ticket").hidden = false;
  $("#ticket").innerHTML = '<div class="bloc-tete"><h3>' + e(t.nom) + " · " + e(t.sujet) + '</h3><div class="actions"><a class="btn btn-discret" href="https://discord.com/channels/__GUILD_ID__/' + e(t.salon) + '" target="_blank" rel="noopener">Discord ↗</a><button class="btn btn-danger" type="button" id="t-fermer">Fermer</button></div></div>' +
    '<div class="fil" id="fil"><p class="chargement">Chargement…</p></div><form id="t-form"><div class="champ"><label for="t-texte">Ta réponse</label><textarea id="t-texte" maxlength="1800"></textarea></div><div class="pied-form"><button class="btn btn-nacre" type="submit">Répondre</button></div></form>';
  confirmer($("#t-fermer"), function () { return api("/api/tickets/" + t.id, { methode: "DELETE" }).then(function () { toast("Ticket fermé, copie gardée dans #logs-tickets"); ticketOuvert = null; vueTickets(); majMenu(); }); }, "Fermer pour de bon ?");
  $("#t-form").addEventListener("submit", function (ev) {
    ev.preventDefault();
    var b = ev.target.querySelector("button"); b.disabled = true;
    api("/api/tickets/" + t.id, { methode: "POST", corps: { texte: $("#t-texte").value } }).then(function () { $("#t-texte").value = ""; return lireFil(); }).catch(function (err) { toast(err.message, true); }).then(function () { b.disabled = false; });
  });
  lireFil();
}
var filLu = "";
function lireFil() {
  var id = ticketOuvert;
  if (!id || !$("#fil") || document.hidden) return Promise.resolve();
  return api("/api/tickets/" + id).then(function (l) {
    var z = $("#fil"), html = l.map(function (m) {
      return '<div class="bulle' + (m.moi ? " moi" : "") + '"><small>' + e(m.nom) + " · " + quand(m.date) + "</small>" + e(m.texte) + m.fichiers.map(function (f) { return f.image ? '<a href="' + e(f.url) + '" target="_blank" rel="noopener"><img src="' + e(f.url) + '" alt="' + e(f.nom) + '"></a>' : '<br><a href="' + e(f.url) + '" target="_blank" rel="noopener">' + e(f.nom) + "</a>"; }).join("") + "</div>";
    }).join("") || '<p class="vide-court">La personne n\'a encore rien écrit.</p>';
    if (!z || ticketOuvert !== id || (html === filLu && z.children.length && !z.querySelector(".chargement"))) return;
    filLu = z.innerHTML = html; z.scrollTop = z.scrollHeight; filLu = html;
  }).catch(function (err) { if ($("#fil")) $("#fil").innerHTML = '<p class="vide-court">' + e(err.message) + "</p>"; });
}
setInterval(function () { if ($("#fil")) lireFil(); }, 12000);

// ---------- Le bot : écrire à sa place, couper ce qu'il fait tout seul ----------
function vueBotVx() {
  $("#vue").innerHTML = '<h2>Le bot</h2><p class="intro">Écris à sa place dans n\'importe quel salon, et choisis ce qu\'il fait tout seul.</p><div class="grille-fiche"><form class="bloc" id="form-dire"><h3>Écrire avec le bot</h3>' +
    '<div class="champ"><label for="d-salon">Salon</label><select id="d-salon"><option value="">Chargement…</option></select></div><div class="champ" style="margin-top:14px"><label for="d-texte">Message</label><textarea id="d-texte" maxlength="2000" style="min-height:150px" placeholder="**gras**, # titre, liens… comme sur Discord"></textarea><span class="aide">Aucun rôle n\'est mentionné d\'ici. Pour prévenir @Client, passe par Annonces.</span></div>' +
    '<div class="pied-form"><button class="btn btn-nacre" type="submit">Envoyer</button></div></form>' +
    '<section class="bloc"><h3>Ce qu\'il fait tout seul</h3><div id="autos"><p class="chargement">Chargement…</p></div></section></div>';
  api("/api/salons").then(function (l) { if ($("#d-salon")) $("#d-salon").innerHTML = '<option value="">Choisis un salon</option>' + l.map(function (s) { return '<option value="' + e(s.id) + '">' + e(s.nom) + "</option>"; }).join(""); }).catch(function (err) { toast(err.message, true); });
  $("#form-dire").addEventListener("submit", function (ev) {
    ev.preventDefault();
    var b = ev.target.querySelector("[type=submit]"); b.disabled = true;
    api("/api/message", { methode: "POST", corps: { salon: $("#d-salon").value, texte: $("#d-texte").value } }).then(function () { toast("Envoyé dans #" + $("#d-salon").selectedOptions[0].textContent); $("#d-texte").value = ""; }).catch(function (err) { toast(err.message, true); }).then(function () { b.disabled = false; });
  });
  function montrer(l) {
    if (!$("#autos")) return;
    $("#autos").innerHTML = l.map(function (a) { return '<label class="interrupteur"><span><b style="color:var(--texte)">' + e(a.nom) + "</b>" + e(a.detail) + '</span><input type="checkbox" role="switch" data-auto="' + e(a.cle) + '"' + (a.actif ? " checked" : "") + "></label>"; }).join("");
    chacun("[data-auto]", function (c) { c.addEventListener("change", function () { api("/api/automatismes", { methode: "POST", corps: { cle: c.getAttribute("data-auto"), actif: c.checked } }).then(function (r) { toast(c.checked ? "Activé" : "Coupé"); montrer(r); }).catch(function (err) { c.checked = !c.checked; toast(err.message, true); }); }); });
  }
  api("/api/automatismes").then(montrer).catch(function (err) { toast(err.message, true); });
}

// ---------- Bannis (sous les membres) ----------
function blocBannis() {
  api("/api/bans").then(function (l) {
    if (!$("#bannis")) return;
    $("#bannis").innerHTML = l.length ? '<ul class="liste" style="max-height:340px;overflow:auto">' + l.map(function (b) { return '<li class="ligne-annonce"><div><b>' + e(b.nom) + "</b><span>" + e(b.raison || "Sans raison") + '</span></div><button class="btn btn-discret" type="button" data-deban="' + e(b.id) + '">Débannir</button></li>'; }).join("") + "</ul>" : '<p class="vide-court">Personne n\'est banni.</p>';
    chacun("[data-deban]", function (b) { confirmer(b, function () { return api("/api/membres/" + b.getAttribute("data-deban"), { methode: "POST", corps: { action: "debannir" } }).then(function () { toast("Membre débanni"); blocBannis(); }); }); });
  }).catch(function (err) { if ($("#bannis")) $("#bannis").innerHTML = '<p class="vide-court">' + e(err.message) + "</p>"; });
}

// ---------- Forum : tout ce que les joueurs ont publié ----------
var forumType = "";
var TYPES_FORUM = { vision: "Profil VX Optic", clip: "Clip", config: "Réglages micro", soundboard: "Soundboard", cross: "Réticule", core: "VX Core" };
function vueForum() {
  $("#vue").innerHTML = '<h2>Forum</h2><p class="intro">Ce que les joueurs partagent dans les applis. Retirer un clip l\'enlève aussi de Discord.</p><div class="segments" id="types"></div><section class="bloc" style="margin-top:14px"><ul class="liste" id="publications"><li class="chargement">Chargement…</li></ul></section>';
  api("/api/forum").then(function (l) {
    function montrer() {
      if (!$("#publications")) return;
      var types = l.reduce(function (t, f) { t[f.type] = (t[f.type] || 0) + 1; return t; }, {});
      $("#types").innerHTML = [["", "Tout " + l.length]].concat(Object.keys(types).map(function (k) { return [k, (TYPES_FORUM[k] || k) + " " + types[k]]; })).map(function (t) { return '<button type="button" data-type="' + e(t[0]) + '" aria-pressed="' + (forumType === t[0]) + '">' + e(t[1]) + "</button>"; }).join("");
      $("#publications").innerHTML = l.filter(function (f) { return !forumType || f.type === forumType; }).map(function (f) {
        return '<li class="ligne-annonce"><div><b>' + e(f.titre) + "</b><span>" + e(TYPES_FORUM[f.type] || f.type) + " de " + e(f.nom || "?") + " · " + pluriel(f.likes, "like") + " · " + (f.type === "clip" ? pluriel(f.installs, "vue") : pluriel(f.installs, "installation")) + " · " + ilYa(f.cree) + '</span></div><button class="btn btn-discret" type="button" data-publication="' + f.id + '">Retirer</button></li>';
      }).join("") || '<li class="vide-court">Rien ici pour l\'instant.</li>';
      chacun("[data-type]", function (b) { b.addEventListener("click", function () { forumType = b.getAttribute("data-type"); montrer(); }); });
      chacun("[data-publication]", function (b) { confirmer(b, function () { var id = Number(b.getAttribute("data-publication")); return api("/api/forum/" + id, { methode: "DELETE" }).then(function () { toast("Retiré du forum"); l = l.filter(function (f) { return f.id !== id; }); montrer(); }); }); });
    }
    if (forumType && !l.some(function (f) { return f.type === forumType; })) forumType = "";
    montrer();
  }).catch(function (err) { toast(err.message, true); });
}

// ---------- Avis et bugs ----------
function vueAvis() {
  $("#vue").innerHTML = '<h2>Avis et bugs</h2><p class="intro">Les notes laissées dans VX Optic, et les plantages envoyés par les deux applis au lancement suivant.</p><div class="grille-fiche"><section class="bloc"><h3>Avis</h3><div id="avis"><p class="chargement">Chargement…</p></div></section><section class="bloc"><h3>Plantages</h3><ul class="liste" id="vx-crashs"><li class="chargement">Chargement…</li></ul></section></div>';
  api("/api/avis").then(function (l) {
    if (!$("#avis")) return;
    var max = 1, n = [5, 4, 3, 2, 1].map(function (k) { var x = l.filter(function (a) { return a.note === k; }).length; max = Math.max(max, x); return [k, x]; });
    $("#avis").innerHTML = l.length ? '<div style="display:grid;grid-template-columns:auto 1fr;gap:22px;align-items:center;margin-bottom:12px"><div class="chiffre"><div class="val" style="font-size:52px">' + (l.reduce(function (t, a) { return t + a.note; }, 0) / l.length).toFixed(1).replace(".", ",") + '</div><div class="sous">' + l.length + " avis</div></div><div>" +
      n.map(function (x) { return '<div style="display:grid;grid-template-columns:28px 1fr 28px;gap:8px;align-items:center;font-size:13.5px"><span>' + x[0] + ' ★</span><span style="height:8px;border-radius:4px;background:var(--surface-forte)"><i style="display:block;height:8px;border-radius:4px;background:var(--attention);width:' + x[1] / max * 100 + '%"></i></span><span>' + x[1] + "</span></div>"; }).join("") + "</div></div>" +
      '<ul class="liste">' + l.map(function (a) { return '<li style="display:block"><b>' + "★".repeat(a.note) + '<span style="color:var(--bord-fort);font-size:inherit">' + "★".repeat(5 - a.note) + "</span> " + e(a.nom || "") + '</b> <span>' + e(a.version || "") + " · " + ilYa(a.cree) + "</span>" + (a.texte ? '<p style="margin:4px 0 0;overflow-wrap:anywhere">' + e(a.texte) + "</p>" : "") + "</li>"; }).join("") + "</ul>" : '<p class="vide-court">Aucun avis pour l\'instant.</p>';
  }).catch(function (err) { toast(err.message, true); });
  api("/api/visxeur").then(function (d) {
    if (!$("#vx-crashs")) return;
    $("#vx-crashs").innerHTML = d.crashs.map(function (x) {
      return '<li style="display:block"><b>' + e(NOMS_APPLIS[x.app] || x.app) + " " + e(x.version || "?") + "</b> <span>" + ilYa(x.cree) + '</span><details><summary style="cursor:pointer;color:var(--doux);font-size:14px">Détail technique</summary><pre style="white-space:pre-wrap;font-size:12.5px;margin:6px 0 0;max-height:220px;overflow:auto">' + e(x.texte) + "</pre></details></li>";
    }).join("") || '<li class="vide-court">Aucun plantage signalé.</li>';
  }).catch(function (err) { toast(err.message, true); });
  ["crashs", "avis"].forEach(function (q) { api("/api/vu", { methode: "POST", corps: { quoi: q } }).then(majMenu).catch(function () {}); });
}
function majMenu() { return chargerAccueil().then(function () { dessinerMenu(pageCourante()); }).catch(function () {}); }
