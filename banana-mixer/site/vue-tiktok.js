// ---------- TikTok (sous les annonces) ----------
function blocTiktok() {
  var bloc = $("#bloc-tiktok");
  bloc.innerHTML = '<div class="bloc-tete"><h3>TikTok</h3></div><p id="tt-etat" style="margin:0 0 12px;color:var(--doux);font-size:14px">Chargement…</p>' +
    '<p style="margin:0 0 16px"><a class="btn btn-nacre" href="/visxeur/defi?video" target="_blank" rel="noopener">Vidéo « Trouve le joueur »</a> <a class="btn btn-nacre" href="/visxeur/base?film" target="_blank" rel="noopener">Vidéo « Trouve l\'armoire »</a></p><form id="form-tiktok" novalidate><div class="champ"><label for="tt-lien">Envoyer un TikTok toi-même</label><input id="tt-lien" type="url" inputmode="url" maxlength="300" placeholder="Colle le lien de la vidéo"></div>' +
    '<div class="pied-form" style="margin-top:12px"><button class="btn" type="submit" id="tt-envoyer">Envoyer dans #content-média</button></div></form>';
  api("/api/tiktok").then(function (d) {
    if (!$("#tt-etat")) return;
    $("#tt-etat").textContent = d.etat === "ok" ? "✅ Chaque nouveau TikTok de @" + d.compte + " part tout seul dans #content-média, en 5 minutes environ." + (d.derniere ? " Dernière vidéo vue : " + new Date(d.derniere).toLocaleString("fr-FR", { day: "numeric", month: "long", hour: "2-digit", minute: "2-digit" }) + "." : "")
      : d.etat ? "⚠️ TikTok ne donne pas la liste des vidéos de @" + d.compte + " au bot pour l'instant (" + d.etat + "). Colle le lien de ta vidéo ici." : "Première vérification dans quelques minutes.";
  }).catch(function (err) { toast(err.message, true); });
  $("#form-tiktok").addEventListener("submit", function (ev) {
    ev.preventDefault();
    var b = $("#tt-envoyer"); b.disabled = true;
    api("/api/tiktok", { methode: "POST", corps: { lien: $("#tt-lien").value } })
      .then(function () { toast("TikTok envoyé dans #content-média"); $("#tt-lien").value = ""; })
      .catch(function (err) { toast(err.message, true); })
      .then(function () { b.disabled = false; });
  });
}
