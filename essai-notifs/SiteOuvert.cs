using System;
using System.Drawing;
using System.IO;
using System.Reflection;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Web.WebView2.Core;

// Un site gardé ouvert dans l'appli, avec le moteur d'Edge déjà présent dans Windows. Rien n'est lu ni écrit dans la page :
// l'appli reçoit seulement les notifications que le site envoie. Fenêtre cachée = plus aucun dessin et mémoire réduite.
sealed class SiteOuvert : Form
{
    readonly string adresse, dossier;
    CoreWebView2Controller vue;
    public event Action<string, string> Recue; // titre, texte
    public event Action Change;                // autre page, autre titre, moteur prêt ou arrêté
    public string Erreur = "";
    public Uri Page => vue != null && Uri.TryCreate(vue.CoreWebView2.Source, UriKind.Absolute, out var u) ? u : null;
    public CoreWebView2 Moteur => vue?.CoreWebView2;
    public bool Ouvert => vue != null;

    public SiteOuvert(string adresse, string dossier, string titre)
    {
        this.adresse = adresse; this.dossier = dossier; Text = titre; BackColor = Color.FromArgb(14, 15, 18);
        AutoScaleDimensions = new SizeF(96, 96); AutoScaleMode = AutoScaleMode.Dpi; ClientSize = new Size(1080, 720); StartPosition = FormStartPosition.CenterScreen;
    }

    // Les deux fichiers du moteur sont rangés dans l'exe : rien à installer à côté
    public static void Preparer(string dossier)
    {
        AppDomain.CurrentDomain.AssemblyResolve += (_, e) =>
        {
            if (!e.Name.StartsWith("Microsoft.Web.WebView2.Core,")) return null;
            using var m = new MemoryStream(); using (var f = Assembly.GetExecutingAssembly().GetManifestResourceStream("moteur.dll")) f.CopyTo(m);
            return Assembly.Load(m.ToArray());
        };
        Directory.CreateDirectory(dossier); var charge = Path.Combine(dossier, "WebView2Loader.dll");
        using var de = Assembly.GetExecutingAssembly().GetManifestResourceStream("chargeur.dll");
        if (File.Exists(charge) && new FileInfo(charge).Length == de.Length) return;
        using var vers = File.Create(charge); de.CopyTo(vers);
    }

    public async Task Lancer()
    {
        if (vue != null) return;
        Erreur = "";
        try
        {
            CoreWebView2Environment.SetLoaderDllFolderPath(dossier);
            var moteur = await CoreWebView2Environment.CreateAsync(null, Path.Combine(dossier, "session"));
            var v = await moteur.CreateCoreWebView2ControllerAsync(Handle);
            v.DefaultBackgroundColor = BackColor; v.Bounds = ClientRectangle;
            var c = v.CoreWebView2; var racine = Racine(new Uri(adresse).Host);
            c.Settings.AreDevToolsEnabled = false; c.Settings.IsStatusBarEnabled = false;
            c.PermissionRequested += (_, e) => { if (e.PermissionKind == CoreWebView2PermissionKind.Notifications && Uri.TryCreate(e.Uri, UriKind.Absolute, out var u) && Racine(u.Host) == racine) e.State = CoreWebView2PermissionState.Allow; };
            c.NotificationReceived += (_, e) => { e.Handled = true; var n = e.Notification; n.ReportShown(); Recue?.Invoke(n.Title ?? "", n.Body ?? ""); };
            c.SourceChanged += (_, _) => Change?.Invoke(); c.DocumentTitleChanged += (_, _) => Change?.Invoke();
            c.ProcessFailed += (_, e) => { if (e.ProcessFailedKind == CoreWebView2ProcessFailedKind.BrowserProcessExited) Arreter("Le moteur s'est arrêté"); else if (e.ProcessFailedKind == CoreWebView2ProcessFailedKind.RenderProcessExited) c.Reload(); };
            vue = v; Economiser(); c.Navigate(adresse);
        }
        catch (Exception e) { Erreur = e is WebView2RuntimeNotFoundException ? "Il manque « Microsoft Edge WebView2 »" : e.Message; }
        Change?.Invoke();
    }

    public void Arreter(string pourquoi = "") { var v = vue; vue = null; Erreur = pourquoi; try { v?.Close(); } catch (Exception) { } Change?.Invoke(); }

    static string Racine(string hote) { var p = hote.Split('.'); return p.Length < 2 ? hote : p[p.Length - 2] + "." + p[p.Length - 1]; }

    void Economiser()
    {
        if (vue == null) return;
        bool vu = Visible && WindowState != FormWindowState.Minimized;
        vue.IsVisible = vu;
        vue.CoreWebView2.MemoryUsageTargetLevel = vu ? CoreWebView2MemoryUsageTargetLevel.Normal : CoreWebView2MemoryUsageTargetLevel.Low;
    }

    public void Montrer() { Show(); if (WindowState == FormWindowState.Minimized) WindowState = FormWindowState.Normal; Activate(); vue?.MoveFocus(CoreWebView2MoveFocusReason.Programmatic); }
    protected override void OnVisibleChanged(EventArgs e) { base.OnVisibleChanged(e); Economiser(); }
    protected override void OnResize(EventArgs e) { base.OnResize(e); if (vue != null && WindowState != FormWindowState.Minimized) vue.Bounds = ClientRectangle; Economiser(); }
    protected override void OnMove(EventArgs e) { base.OnMove(e); vue?.NotifyParentWindowPositionChanged(); }
    protected override void OnFormClosing(FormClosingEventArgs e) { if (e.CloseReason == CloseReason.UserClosing) { e.Cancel = true; Hide(); } base.OnFormClosing(e); }
}
