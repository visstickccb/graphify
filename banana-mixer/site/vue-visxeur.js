var vxApp = "audio"; // sous-onglet ouvert : "audio" (Visxeur Audio) ou "optic" (VX Optic)
// Graphique des 30 derniers jours : visites de la page de téléchargement et clics sur « Télécharger » du logiciel ouvert (une seule échelle)
function vxGraphe(jours, app) {
  var W = 720, H = 210, G = 36, B = 26, T = 10, D = 6, pw = W - G - D, ph = H - T - B, n = jours.length, cw = pw / n, bw = Math.max(3, Math.round(cw * 0.34));
  var max = 4; jours.forEach(function (j) { max = Math.max(max, j.vue, j[app]); });
  var top = Math.ceil(max / 4) * 4, s = '<svg viewBox="0 0 ' + W + " " + H + '" width="100%" role="img" aria-label="Visites et téléchargements des 30 derniers jours" style="display:block">';
  for (var g = 0; g <= 4; g++) {
    var y = T + ph - ph * g / 4;
    s += '<line x1="' + G + '" x2="' + (W - D) + '" y1="' + y + '" y2="' + y + '" stroke="currentColor" stroke-opacity="' + (g ? ".12" : ".35") + '"/><text x="' + (G - 6) + '" y="' + (y + 4) + '" text-anchor="end" font-size="11" fill="currentColor" fill-opacity=".6">' + (top * g / 4) + "</text>";
  }
  jours.forEach(function (j, i) {
    var x = G + i * cw + (cw - 2 * bw - 2) / 2;
    [["vue", "var(--vx-s1)", 0], [app, "var(--vx-s2)", bw + 2]].forEach(function (m) {
      var v = j[m[0]], h = ph * v / top;
      if (v) s += '<rect x="' + (x + m[2]).toFixed(1) + '" y="' + (T + ph - h).toFixed(1) + '" width="' + bw + '" height="' + h.toFixed(1) + '" rx="2" fill="' + m[1] + '"/>';
    });
    if (i % 7 === 0 && i < n - 3) s += '<text x="' + (G + i * cw + cw / 2).toFixed(1) + '" y="' + (H - 7) + '" text-anchor="middle" font-size="11" fill="currentColor" fill-opacity=".6">' + j.jour.slice(8) + "/" + j.jour.slice(5, 7) + "</text>";
    s += '<rect x="' + (G + i * cw).toFixed(1) + '" y="' + T + '" width="' + cw.toFixed(1) + '" height="' + ph + '" fill="transparent"><title>' + j.jour.slice(8) + "/" + j.jour.slice(5, 7) + " : " + j.vue + " visite" + (j.vue > 1 ? "s" : "") + ", " + j[app] + " téléchargement" + (j[app] > 1 ? "s" : "") + "</title></rect>";
  });
  return s + "</svg>";
}
// ---------- Joueurs : comptes, grades, Premium offert, téléchargements ----------
var vxFiltre = "", vxCherche = "";
var VX_GRADES = { basic: "Basic", booster: "Booster", premium: "Premium", streamer: "Streamer", investor: "Investisseur", staff: "Staff", cocreator: "Co-Creator", ceo: "Creator" }, VX_TEINTES = { booster: "#b44cff;color:#fff", premium: "#ffc857", streamer: "#ff8a3d", investor: "#2bff5b", staff: "#7fd0ff", cocreator: "#6f7dff", ceo: "#ff4d5e" };
function vueVisxeur() {
  $("#vue").innerHTML = '<h2>Joueurs</h2><p class="intro">Un seul compte pour Visxeur Audio et VX Optic. Un grade changé ici change aussi sur Discord.</p><div id="vx-chiffres" class="chiffres"><p class="chargement">Chargement…</p></div>' +
    '<section class="bloc" style="margin-top:16px"><h3>Essai Premium des nouveaux comptes</h3><p style="margin:4px 0 10px;color:var(--doux);font-size:14px">Premium offert automatiquement à chaque nouveau compte, en heures. 0 = aucun essai.</p><div class="rangee"><input id="vx-essai" type="number" min="0" max="720" step="1" style="width:90px" aria-label="Heures d\'essai"> <span style="color:var(--doux)">heures</span> <button type="button" id="vx-essai-ok" class="btn btn-nacre">Enregistrer</button></div></section>' +
    '<section class="bloc" style="margin-top:16px"><div class="cherche"><input id="vx-cherche" type="search" placeholder="Pseudo, e-mail ou Discord" aria-label="Chercher un joueur" value="' + e(vxCherche) + '"></div><div class="segments" id="vx-filtres" style="background:var(--fond)"></div><div id="vx-comptes" style="margin-top:8px"><p class="chargement">Chargement…</p></div></section>' +
    '<section class="bloc" style="margin-top:16px" id="vx-graphe"><div class="bloc-tete"><h3>Page de téléchargement, 30 derniers jours</h3><div class="segments" style="background:var(--fond)">' + ["audio", "optic"].map(function (a) { return '<button type="button" data-vx-app="' + a + '" aria-pressed="' + (a === vxApp) + '">' + NOMS_APPLIS[a] + "</button>"; }).join("") + "</div></div>" +
    '<p id="vx-legende" style="margin:0 0 8px;font-size:14px"></p><div id="vx-courbe"></div><details style="margin-top:8px"><summary style="cursor:pointer;color:var(--doux);font-size:14px">Voir le détail par jour</summary><div id="vx-table" style="font-size:14px;max-height:220px;overflow:auto;margin-top:6px"></div></details></section>';
  var d = null;
  function graphe() {
    var tot = function (k) { return d.visites.reduce(function (a, j) { return a + j[k]; }, 0); }, pt = function (c) { return '<span style="display:inline-block;width:10px;height:10px;border-radius:3px;background:' + c + ';margin-right:6px"></span>'; };
    $("#vx-legende").innerHTML = pt("var(--vx-s1)") + "Visites <b>" + tot("vue") + "</b> &nbsp; " + pt("var(--vx-s2)") + "Téléchargements <b>" + tot(vxApp) + "</b>";
    $("#vx-courbe").innerHTML = vxGraphe(d.visites, vxApp);
    $("#vx-table").innerHTML = '<table style="border-collapse:collapse;width:100%"><tr style="text-align:left"><th>Jour</th><th>Visites</th><th>Téléchargements</th></tr>' + d.visites.slice().reverse().map(function (j) { return "<tr><td>" + j.jour.slice(8) + "/" + j.jour.slice(5, 7) + "</td><td>" + j.vue + "</td><td>" + j[vxApp] + "</td></tr>"; }).join("") + "</table>";
  }
  function liste() {
    var q = vxCherche.toLowerCase(), l = d.comptes.filter(function (c) { return (!vxFiltre || (vxFiltre === "sans" ? !c.discord_lie : c.rang === vxFiltre)) && (!q || [c.nom, c.email, c.discord].join(" ").toLowerCase().indexOf(q) >= 0); });
    var n = { sans: d.comptes.filter(function (c) { return !c.discord_lie; }).length }; d.comptes.forEach(function (c) { n[c.rang] = (n[c.rang] || 0) + 1; });
    $("#vx-filtres").innerHTML = [["", "Tous " + d.comptes.length]].concat(Object.keys(VX_GRADES).concat("sans").filter(function (k) { return n[k]; }).map(function (k) { return [k, (VX_GRADES[k] || "Sans Discord") + " " + n[k]]; })).map(function (f) { return '<button type="button" data-filtre="' + f[0] + '" aria-pressed="' + (vxFiltre === f[0]) + '">' + f[1] + "</button>"; }).join("");
    chacun("[data-filtre]", function (b) { b.addEventListener("click", function () { vxFiltre = b.getAttribute("data-filtre"); liste(); }); });
    $("#vx-comptes").innerHTML = l.map(function (c) {
      var teinte = VX_TEINTES[c.rang] || (c.essai && VX_TEINTES.premium), courant = c.manuel || c.rang;
      var infos = [c.email, c.discord_lie ? "Discord : " + (c.discord || "lié") : "Discord non lié", c.essai ? "Premium offert jusqu'au " + dateCourte(c.fin) : null, c.vu ? "vu " + ilYa(c.vu) : "créé " + ilYa(c.cree)];
      return '<div class="compte"><div><b>' + e(c.nom || c.email || "Compte") + "</b>" + (teinte ? '<span class="grade" style="background:' + teinte + '">' + (c.rang === "basic" ? "Premium offert" : VX_GRADES[c.rang]) + "</span>" : "") + "<p>" + infos.filter(Boolean).map(e).join(" · ") + '</p></div><div class="rangee">' +
        (c.rang === "basic" ? '<select class="choix" data-offrir="' + c.id + '" aria-label="Offrir du Premium"><option value="">Offrir…</option><option value="1">1 jour</option><option value="3">3 jours</option><option value="7">7 jours</option><option value="30">30 jours</option></select>' : "") +
        '<select class="choix" data-rang="' + c.id + '" aria-label="Grade">' + Object.keys(VX_GRADES).map(function (r) { return '<option value="' + r + '"' + (courant === r ? " selected" : "") + ">" + VX_GRADES[r] + "</option>"; }).join("") + "</select></div></div>";
    }).join("") || '<p class="vide-court">Personne ne correspond.</p>';
    function changer(sel, chemin, corps, message) { sel.disabled = true; api(chemin, { methode: "POST", corps: corps }).then(function (r) { toast(message(r)); return charger(); }).catch(function (err) { toast(err.message, true); return charger(); }); }
    chacun("[data-rang]", function (s) { s.addEventListener("change", function () { changer(s, "/api/visxeur/rang", { id: Number(s.getAttribute("data-rang")), rang: s.value }, function (r) { return r.discord ? "Grade changé, sur Discord aussi" : "Grade changé dans les applis"; }); }); });
    chacun("[data-offrir]", function (s) { s.addEventListener("change", function () { if (s.value) changer(s, "/api/visxeur/offrir", { id: Number(s.getAttribute("data-offrir")), jours: Number(s.value) }, function (r) { return "Premium offert jusqu'au " + dateCourte(r.fin); }); }); });
  }
  function charger() {
    return api("/api/visxeur").then(function (r) {
      if (!$("#vx-comptes")) return;
      d = r;
      $("#vx-chiffres").innerHTML = tuile("Comptes", d.total, d.nouveaux + " cette semaine") + tuile("Actifs sur 7 jours", d.actifs, d.discord + " reliés à Discord") + tuile("Premium", d.premium, d.total ? Math.round(d.premium / d.total * 100) + " % des comptes" : "—") + tuile("Connexions réussies", d.visites.reduce(function (a, j) { return a + j["cx-ok"]; }, 0), "sur " + d.visites.reduce(function (a, j) { return a + j.cx; }, 0) + " commencées dans les applis en 30 jours") + tuile("Boosters", d.boosters, "rôle Discord Booster") + tuile("Amis invités", d.parrainages, "venus par le lien d'un ami") + tuile("Créateur de réticule", d.visites[29].reticule, d.visites.reduce(function (a, j) { return a + j.reticule; }, 0) + " visites en 30 jours") + tuile("Sensi", d.visites[29].sensi, d.visites.reduce(function (a, j) { return a + j.sensi; }, 0) + " visites en 30 jours") + tuile("Voix", d.visites[29].voix, d.visites.reduce(function (a, j) { return a + j.voix; }, 0) + " visites en 30 jours") + tuile("Tube", d.visites[29].tube, d.visites.reduce(function (a, j) { return a + j.tube; }, 0) + " visites en 30 jours") + tuile("Discord", d.visites[29]["bot-raid"] + d.visites[29]["bot-duel"] + d.visites[29]["bot-wipe"] + d.visites[29]["bot-base"] + d.visites[29]["bot-duo"], d.visites.reduce(function (a, j) { return a + j["bot-raid"]; }, 0) + " /raid, " + d.visites.reduce(function (a, j) { return a + j["bot-base"]; }, 0) + " /base, " + d.visites.reduce(function (a, j) { return a + j["bot-duo"]; }, 0) + " /duo, " + d.visites.reduce(function (a, j) { return a + j["bot-wipe"]; }, 0) + " /wipe et " + d.visites.reduce(function (a, j) { return a + j["bot-duel"]; }, 0) + " /duel en 30 jours, " + d.visites.reduce(function (a, j) { return a + j.bot; }, 0) + " clics pour l'ajouter") + tuile("Soundboard", d.visites[29].sons, d.visites.reduce(function (a, j) { return a + j.sons; }, 0) + " visites en 30 jours") + tuile("Sous-titres", d.visites[29].soustitres, d.visites.reduce(function (a, j) { return a + j.soustitres; }, 0) + " visites en 30 jours, " + d.visites.reduce(function (a, j) { return a + j["st-ok"]; }, 0) + " clips écoutés, " + d.visites.reduce(function (a, j) { return a + j["st-reseau"] + j["st-rate"]; }, 0) + " ratés, " + d.visites.reduce(function (a, j) { return a + j["st-video"]; }, 0) + " vidéos") + tuile("Raid du jour", d.visites[29].base, d.visites.reduce(function (a, j) { return a + j.base; }, 0) + " visites en 30 jours") + tuile("Gènes Rust", d.visites[29].genes, d.visites.reduce(function (a, j) { return a + j.genes; }, 0) + " visites en 30 jours") + tuile("Réticules à voler", d.visites[29].reticules, d.visites.reduce(function (a, j) { return a + j.reticules; }, 0) + " visites en 30 jours") + tuile("Duo", d.visites[29].duo, d.visites.reduce(function (a, j) { return a + j.duo; }, 0) + " visites en 30 jours") + tuile("Coupable", d.visites[29].coupable, d.visites.reduce(function (a, j) { return a + j.coupable; }, 0) + " visites en 30 jours") + tuile("Générique", d.visites[29].generique, d.visites.reduce(function (a, j) { return a + j.generique; }, 0) + " visites en 30 jours") + tuile("Heures", d.visites[29].heures, d.visites.reduce(function (a, j) { return a + j.heures; }, 0) + " visites en 30 jours") + tuile("Setup", d.visites[29].setup, d.visites.reduce(function (a, j) { return a + j.setup; }, 0) + " visites en 30 jours") + tuile("Wipe", d.visites[29].wipe, d.visites.reduce(function (a, j) { return a + j.wipe; }, 0) + " visites en 30 jours") + tuile("Raid", d.visites[29].raid, d.visites.reduce(function (a, j) { return a + j.raid; }, 0) + " visites en 30 jours") + tuile("Test micro", d.visites[29].micro, d.visites.reduce(function (a, j) { return a + j.micro; }, 0) + " visites en 30 jours") + tuile("Best-of", d.visites[29].bestof, d.visites.reduce(function (a, j) { return a + j.bestof; }, 0) + " visites en 30 jours") + tuile("Défi du jour", d.visites[29].defi, d.visites.reduce(function (a, j) { return a + j.defi; }, 0) + " visites en 30 jours, " + d.visites.reduce(function (a, j) { return a + j.envoi; }, 0) + " liens envoyés vers un PC");
      liste(); graphe();
    }).catch(function (err) { toast(err.message, true); });
  }
  $("#vx-cherche").addEventListener("input", function () { vxCherche = this.value.trim(); if (d) liste(); });
  chacun("[data-vx-app]", function (b) { b.addEventListener("click", function () { vxApp = b.getAttribute("data-vx-app"); chacun("[data-vx-app]", function (x) { x.setAttribute("aria-pressed", String(x === b)); }); if (d) graphe(); }); });
  api("/api/visxeur/essai").then(function (r) { if ($("#vx-essai")) $("#vx-essai").value = r.heures; }).catch(function () {});
  $("#vx-essai-ok").addEventListener("click", function () {
    var h = Number($("#vx-essai").value);
    api("/api/visxeur/essai", { methode: "POST", corps: { heures: h } }).then(function (r) { toast(r.heures ? "Essai réglé sur " + r.heures + " h" : "Plus d'essai pour les nouveaux comptes"); }).catch(function (err) { toast(err.message, true); });
  });
  charger();
}
