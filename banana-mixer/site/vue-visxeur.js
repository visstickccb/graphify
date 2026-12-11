var vxApp = "audio"; // sous-onglet ouvert : "audio" (Visxeur Audio) ou "optic" (VX Optic)
function vueVisxeur() {
  var NOMS = { audio: "Visxeur Audio", optic: "VX Optic" };
  $("#vue").innerHTML = '<h2>Application</h2><div style="display:flex;gap:8px;margin-top:14px">' +
    ["audio", "optic"].map(function (a) { return '<button type="button" class="btn' + (a === vxApp ? " btn-nacre" : "") + '" data-vx-app="' + a + '">' + NOMS[a] + "</button>"; }).join("") + "</div>" +
    '<div id="vx-chiffres" class="chiffres" style="margin-top:18px"><p class="chargement">Chargement…</p></div>' +
    '<section class="bloc" style="margin-top:16px"><div class="bloc-tete"><h3>Comptes <span style="color:var(--doux);font-weight:500;font-size:13.5px">communs à Visxeur Audio et VX Optic</span></h3><span id="vx-lien" style="color:var(--doux);font-size:13.5px"></span></div><ul class="liste membres" id="vx-comptes"></ul></section>' +
    '<section class="bloc" style="margin-top:16px"><div class="bloc-tete"><h3>Plantages <span style="color:var(--doux);font-weight:500;font-size:13.5px">envoyés par l\'appli au lancement suivant</span></h3></div><ul class="liste" id="vx-crashs"></ul></section>';
  Array.prototype.forEach.call(document.querySelectorAll("[data-vx-app]"), function (b) {
    b.addEventListener("click", function () { vxApp = b.dataset.vxApp; vueVisxeur(); });
  });
  var LIB = { basic: "Basic", premium: "Premium", ceo: "CEO" };
  function charger() {
    api("/api/visxeur").then(function (d) {
      function tuile(lib, val, sous) { return '<div class="chiffre"><div class="lib">' + lib + '</div><div class="val">' + val + '</div><div class="sous">' + sous + "</div></div>"; }
      var f = d.forum[vxApp];
      $("#vx-chiffres").innerHTML = tuile("Comptes", d.total, d.nouveaux + " cette semaine") + tuile("Premium", d.premium, d.total ? Math.round(d.premium / d.total * 100) + " % des comptes" : "—") +
        tuile(vxApp === "optic" ? "Profils sur le forum" : "Configs et soundboards", f.publications, f.installs + " installation" + (f.installs > 1 ? "s" : "")) +
        tuile("Actifs sur 7 jours", d.actifs, d.google ? "Google + Discord" : "Discord (Google à configurer)");
      $("#vx-lien").textContent = d.lien;
      $("#vx-comptes").innerHTML = d.comptes.length ? d.comptes.map(function (c) {
        var badge = c.rang === "ceo" ? '<b style="color:#E0142F;font-weight:800">CEO</b>' : c.rang === "premium" ? '<b style="color:#A86A0C">★ Premium</b>' : c.essai ? '<b style="color:#A86A0C">★ Essai 12 h</b>' : '<span style="color:var(--doux)">Gratuit</span>';
        var infos = [c.email, c.discord_lie ? "Discord : " + (c.discord || "lié") : "Discord non lié", c.google ? "Google" : null, c.vu ? "vu " + ilYa(c.vu) : "créé " + ilYa(c.cree)];
        var courant = c.manuel || c.rang;
        var opts = ["basic", "premium", "ceo"].map(function (r) { return '<option value="' + r + '"' + (courant === r ? " selected" : "") + ">" + LIB[r] + "</option>"; }).join("");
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
            .then(function () { toast("Statut mis à jour."); charger(); })
            .catch(function (err) { sel.disabled = false; toast(err.message, true); });
        });
      });
    }).catch(function (err) { toast(err.message, true); });
  }
  charger();
}
