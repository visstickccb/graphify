// ---------- Giveaways ----------
var giveaways = [], gwEdite = null;
function quandGw(t) { return new Date(t).toLocaleString("fr-FR", { day: "numeric", month: "short", hour: "2-digit", minute: "2-digit" }); }
// De retour sur le panel (après Discord, par exemple) : la liste se met à jour
document.addEventListener("visibilitychange", function () { if (!document.hidden && $("#liste-gw")) chargerGiveaways(); });
function vueGiveaways() {
  gwEdite = null;
  $("#vue").innerHTML = '<h2>Giveaways</h2><p style="color:var(--doux);margin:6px 0 18px">Le bot les publie dans #gw avec un ping @Client. À la date de fin, il tire au sort tout seul et donne le Premium au gagnant.</p>' +
    '<div class="grille-fiche">' + // les inscrits d'abord : sur téléphone, le formulaire les cachait
    '<div class="colonne" id="liste-gw"><section class="bloc"><p class="chargement">Chargement…</p></section></div>' +
    '<form class="bloc" id="form-gw" novalidate><div class="bloc-tete"><h3 id="titre-form-gw">Nouveau giveaway</h3></div><div class="champs">' +
    '<div class="champ large"><label for="g-titre">Ce qu\'on gagne</label><input id="g-titre" maxlength="200" placeholder="Ex. 3 jours de Premium"></div>' +
    '<div class="champ"><label for="g-jours">Jours de Premium donnés</label><input id="g-jours" type="number" inputmode="numeric" min="0" max="365"><span class="aide">0 si le lot est autre chose</span></div>' +
    '<div class="champ"><label for="g-gagnants">Gagnants</label><input id="g-gagnants" type="number" inputmode="numeric" min="1" max="20"></div>' +
    '<div class="champ"><label for="g-invitations">Invitations demandées</label><input id="g-invitations" type="number" inputmode="numeric" min="0" max="100"><span class="aide">0 pour ouvrir à tous</span></div>' +
    '<div class="champ"><label for="g-fin">Fin et tirage au sort</label><input id="g-fin" type="datetime-local"></div>' +
    '<div class="champ large"><label for="g-texte">Texte en plus (facultatif)</label><textarea id="g-texte" maxlength="1500" placeholder="Les étapes pour participer s\'écrivent toutes seules."></textarea></div>' +
    '</div><div class="pied-form"><button class="btn btn-nacre" type="submit" id="g-envoyer">Publier</button><button class="btn btn-discret" type="button" id="g-annuler" hidden>Annuler la modification</button></div></form></div>';
  $("#g-annuler").addEventListener("click", function () { remplirGiveaway(null); });
  $("#form-gw").addEventListener("submit", function (ev) {
    ev.preventDefault();
    var bouton = $("#g-envoyer"), corps = { titre: $("#g-titre").value, texte: $("#g-texte").value, jours: $("#g-jours").value, gagnants: $("#g-gagnants").value, invitations: $("#g-invitations").value, fin: new Date($("#g-fin").value).getTime() };
    bouton.disabled = true;
    api("/api/giveaways" + (gwEdite ? "/" + gwEdite.id : ""), { methode: gwEdite ? "PUT" : "POST", corps: corps })
      .then(function () { toast(gwEdite ? "Giveaway modifié" : "Giveaway publié dans #gw"); remplirGiveaway(null); return chargerGiveaways(); })
      .catch(function (err) { toast(err.message, true); })
      .then(function () { bouton.disabled = false; });
  });
  remplirGiveaway(null);
  chargerGiveaways();
}
function remplirGiveaway(g) {
  gwEdite = g;
  $("#titre-form-gw").textContent = g ? "Modifier le giveaway" : "Nouveau giveaway";
  $("#g-envoyer").textContent = g ? "Enregistrer" : "Publier";
  $("#g-annuler").hidden = !g;
  var demain = new Date(); demain.setDate(demain.getDate() + 2); demain.setHours(0, 0, 0, 0);
  var v = g || { titre: "", texte: "", jours: 3, gagnants: 1, invitations: 5, fin: demain.getTime() };
  ["titre", "texte", "jours", "gagnants", "invitations"].forEach(function (k) { $("#g-" + k).value = v[k] == null ? "" : v[k]; });
  $("#g-fin").value = new Date(v.fin - new Date(v.fin).getTimezoneOffset() * 60000).toISOString().slice(0, 16);
  if (g) $("#form-gw").scrollIntoView({ behavior: "smooth", block: "start" });
}
function chargerGiveaways() {
  return api("/api/giveaways").then(function (l) {
    if (!$("#liste-gw")) return;
    giveaways = l;
    $("#liste-gw").innerHTML = l.length ? l.map(function (g) {
      var ouvert = g.statut === "ouvert", p = g.participants, prets = p.filter(function (x) { return x.invitations >= g.invitations; }).length;
      return '<section class="bloc"><div class="bloc-tete"><h3>' + e(g.titre) + '</h3><span class="pastille ' + (ouvert ? "s-actif" : "s-perso") + '">' + (ouvert ? "En cours" : "Terminé") + "</span></div>" +
        '<div class="compteurs"><div class="compteur"><b>' + p.length + "</b><span>inscrit" + (p.length > 1 ? "s" : "") + '</span></div><div class="compteur"><b>' + (ouvert ? prets : p.filter(function (x) { return x.gagne; }).length + " / " + g.gagnants) + "</b><span>" + (ouvert ? "avec " + g.invitations + " invitation" + (g.invitations > 1 ? "s" : "") : "gagnant" + (g.gagnants > 1 ? "s" : "")) +
        '</span></div><div class="compteur"><b style="font-size:17px;line-height:1.7">' + quandGw(g.fin) + "</b><span>" + (ouvert ? "tirage au sort" : "terminé") + "</span></div></div>" +
        '<h3 style="margin:18px 0 0;font-size:15px">Participants</h3><ul class="liste" style="margin-top:4px;max-height:360px;overflow:auto">' + (p.length ? p.map(function (x) {
          return "<li><b>" + (x.gagne ? "🏆 " : "") + '<a href="https://discord.com/users/' + e(x.membre) + '" target="_blank" rel="noopener" style="color:inherit">' + e(x.nom) + "</a></b><span>" + [x.gagne ? (!g.jours ? "Lot à donner toi-même" : x.donne ? "Premium donné" : "Attend qu'il relie son Discord au site") : ouvert && g.invitations ? (x.invitations == null ? "?" : x.invitations) + " / " + g.invitations + " invitation" + (g.invitations > 1 ? "s" : "") + (x.invitations >= g.invitations ? " ✅" : "") : "",
            "inscrit le " + quandGw(x.date)].filter(Boolean).join("<br>") + "</span></li>";
        }).join("") : '<li class="vide-court">Personne pour l\'instant. Dès que quelqu\'un clique sur Participer, son nom s\'affiche ici.</li>') + "</ul>" +
        '<div class="pied-form" style="margin-top:12px;gap:4px">' + (ouvert ? '<button class="btn btn-discret" type="button" data-gw-modifier="' + g.id + '">Modifier</button><button class="btn btn-discret" type="button" data-gw-tirer="' + g.id + '">Tirer maintenant</button>' : "") + '<button class="btn btn-discret" type="button" data-gw-retirer="' + g.id + '">Retirer</button></div></section>';
    }).join("") : '<section class="bloc"><p class="vide-court">Aucun giveaway pour l\'instant.</p></section>';
    document.querySelectorAll("[data-gw-modifier]").forEach(function (b) { b.addEventListener("click", function () { remplirGiveaway(giveaways.filter(function (g) { return g.id === Number(b.getAttribute("data-gw-modifier")); })[0]); }); });
    [["data-gw-tirer", "/tirer", "POST", "Tirage fait : résultat publié dans #gw"], ["data-gw-retirer", "", "DELETE", "Giveaway retiré de Discord"]].forEach(function (t) {
      document.querySelectorAll("[" + t[0] + "]").forEach(function (b) {
        b.addEventListener("click", function () {
          if (b.getAttribute("data-sur") !== "1") { b.setAttribute("data-sur", "1"); b.textContent = "Confirmer ?"; b.classList.add("btn-danger"); return; }
          b.disabled = true;
          api("/api/giveaways/" + b.getAttribute(t[0]) + t[1], { methode: t[2] }).then(function () { toast(t[3]); remplirGiveaway(null); return chargerGiveaways(); }).catch(function (err) { b.disabled = false; toast(err.message, true); });
        });
      });
    });
  }).catch(function (err) { toast(err.message, true); });
}
