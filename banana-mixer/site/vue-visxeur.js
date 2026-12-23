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
function vueVisxeur() {
  var NOMS = { audio: "Visxeur Audio", optic: "VX Optic" };
  $("#vue").innerHTML = '<h2>Application</h2><div style="display:flex;gap:8px;margin-top:14px">' +
    ["audio", "optic"].map(function (a) { return '<button type="button" class="btn' + (a === vxApp ? " btn-nacre" : "") + '" data-vx-app="' + a + '">' + NOMS[a] + "</button>"; }).join("") + "</div>" +
    '<div id="vx-chiffres" class="chiffres" style="margin-top:18px"><p class="chargement">Chargement…</p></div>' +
    '<style>#vx-graphe{--vx-s1:#257de0;--vx-s2:#f47230}@media (prefers-color-scheme:dark){#vx-graphe{--vx-s1:#338ced;--vx-s2:#e76624}}</style>' +
    '<section class="bloc" style="margin-top:16px" id="vx-graphe"><div class="bloc-tete"><h3>Page de téléchargement <span style="color:var(--doux);font-weight:500;font-size:13.5px">30 derniers jours</span></h3><span id="vx-legende" style="font-size:13.5px"></span></div><div id="vx-courbe" style="padding:6px 4px 2px"></div><details style="margin:6px 4px 10px"><summary style="cursor:pointer;color:var(--doux);font-size:13px">Voir le détail par jour</summary><div id="vx-table" style="font-size:13px;max-height:220px;overflow:auto;margin-top:6px"></div></details></section>' +
    '<section class="bloc" style="margin-top:16px"><div class="bloc-tete"><h3>Comptes <span style="color:var(--doux);font-weight:500;font-size:13.5px">communs à Visxeur Audio et VX Optic</span></h3><span id="vx-lien" style="color:var(--doux);font-size:13.5px"></span></div><ul class="liste membres" id="vx-comptes"></ul></section>' +
    '<section class="bloc" style="margin-top:16px"><div class="bloc-tete"><h3>Plantages <span style="color:var(--doux);font-weight:500;font-size:13.5px">envoyés par l\'appli au lancement suivant</span></h3></div><ul class="liste" id="vx-crashs"></ul></section>';
  Array.prototype.forEach.call(document.querySelectorAll("[data-vx-app]"), function (b) {
    b.addEventListener("click", function () { vxApp = b.dataset.vxApp; vueVisxeur(); });
  });
  var LIB = { basic: "Basic", booster: "Booster", premium: "Premium", streamer: "Streamer", staff: "Staff", ceo: "Creator" }, TEINTE = { booster: "#b44cff;color:#fff", premium: "#ffc857", streamer: "#ff8a3d", staff: "#7fd0ff", ceo: "#ff4d5e" };
  function charger() {
    api("/api/visxeur").then(function (d) {
      function tuile(lib, val, sous) { return '<div class="chiffre"><div class="lib">' + lib + '</div><div class="val">' + val + '</div><div class="sous">' + sous + "</div></div>"; }
      var f = d.forum[vxApp];
      $("#vx-chiffres").innerHTML = tuile("Comptes", d.total, d.nouveaux + " cette semaine") + tuile("Premium", d.premium, d.total ? Math.round(d.premium / d.total * 100) + " % des comptes" : "—") + tuile("Boosters", d.boosters, "rôle Discord Booster") +
        tuile(vxApp === "optic" ? "Profils et clips sur le forum" : "Configs et soundboards", f.publications, f.installs + " installation" + (f.installs > 1 ? "s" : "")) +
        tuile("Actifs sur 7 jours", d.actifs, d.google ? "Google + Discord" : "Discord (Google à configurer)") + tuile("Amis invités", d.parrainages, "24 h de Premium chacun");
      $("#vx-lien").textContent = d.lien;
      var tot = function (k) { return d.visites.reduce(function (a, j) { return a + j[k]; }, 0); }, pt = function (c) { return '<span style="display:inline-block;width:10px;height:10px;border-radius:3px;background:' + c + ';margin-right:5px"></span>'; };
      $("#vx-legende").innerHTML = pt("var(--vx-s1)") + "Visites <b>" + tot("vue") + "</b> &nbsp; " + pt("var(--vx-s2)") + "Téléchargements <b>" + tot(vxApp) + "</b>";
      $("#vx-courbe").innerHTML = vxGraphe(d.visites, vxApp);
      $("#vx-table").innerHTML = '<table style="border-collapse:collapse;width:100%"><tr style="text-align:left"><th>Jour</th><th>Visites</th><th>Téléchargements</th></tr>' + d.visites.slice().reverse().map(function (j) { return "<tr><td>" + j.jour.slice(8) + "/" + j.jour.slice(5, 7) + "</td><td>" + j.vue + "</td><td>" + j[vxApp] + "</td></tr>"; }).join("") + "</table>";
      $("#vx-comptes").innerHTML = d.comptes.length ? d.comptes.map(function (c) {
        var teinte = TEINTE[c.rang] || (c.essai && TEINTE.premium);
        var badge = teinte ? '<b style="display:inline-block;padding:1px 10px;border-radius:999px;font-size:12.5px;color:#101114;background:' + teinte + '">' + (c.rang === "basic" ? "Premium offert" : LIB[c.rang]) + "</b>" : '<span style="color:var(--doux)">Gratuit</span>';
        var infos = [c.email, c.discord_lie ? "Discord : " + (c.discord || "lié") : "Discord non lié", c.google ? "Google" : null, c.vu ? "vu " + ilYa(c.vu) : "créé " + ilYa(c.cree)];
        var courant = c.manuel || c.rang;
        var opts = ["basic", "booster", "premium", "streamer", "staff", "ceo"].map(function (r) { return '<option value="' + r + '"' + (courant === r ? " selected" : "") + ">" + LIB[r] + "</option>"; }).join("");
        return '<li style="align-items:center"><div class="membre"><b>' + e(c.nom || c.email || "Compte") + "</b> " + badge + "<span>" + infos.filter(Boolean).map(e).join(" · ") + "</span></div>" +
          '<select class="vx-rang" data-id="' + c.id + '" style="background:var(--surface);color:inherit;border:1px solid var(--bord-fort);border-radius:999px;padding:7px 12px;font:inherit">' + opts + "</select></li>";
      }).join("") : '<li class="vide-court">Aucun compte pour l\'instant.</li>';
      var cr = d.crashs.filter(function (x) { return x.app === vxApp; });
      $("#vx-crashs").innerHTML = cr.length ? cr.map(function (x) {
        return '<li style="display:block"><b>' + e(x.version || "?") + "</b> <span style=\"color:var(--doux)\">" + ilYa(x.cree) + '</span><pre style="white-space:pre-wrap;font-size:12px;margin:6px 0 0;max-height:140px;overflow:auto">' + e(x.texte) + "</pre></li>";
      }).join("") : '<li class="vide-court">Aucun plantage signalé.</li>';
      Array.prototype.forEach.call(document.querySelectorAll(".vx-rang"), function (sel) {
        sel.addEventListener("change", function () {
          sel.disabled = true;
          api("/api/visxeur/rang", { methode: "POST", corps: { id: Number(sel.dataset.id), rang: sel.value } })
            .then(function (r) { toast(r.discord ? "Grade changé, sur Discord aussi." : "Grade changé dans les applis."); charger(); })
            .catch(function (err) { sel.disabled = false; toast(err.message, true); });
        });
      });
    }).catch(function (err) { toast(err.message, true); });
  }
  charger();
}
