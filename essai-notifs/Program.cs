// Temporary check: a site kept open inside a program, and the notifications it sends while hidden
using System;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;
using Windows.UI.Notifications;
using Windows.UI.Notifications.Management;

static class Program
{
    static readonly Stopwatch T = Stopwatch.StartNew();
    static void Say(string s) => Console.WriteLine($"{T.Elapsed.TotalSeconds,5:0.0}  {s}");
    static string Dir => Path.Combine(Path.GetTempPath(), "site-open");

    [STAThread]
    static void Main(string[] a) { SiteOuvert.Preparer(Dir); Start(a); }
    static void Start(string[] a) { var c = new ApplicationContext(); SynchronizationContextInit(); _ = Run(a, c); Application.Run(c); }
    static void SynchronizationContextInit() => System.Threading.SynchronizationContext.SetSynchronizationContext(new WindowsFormsSynchronizationContext());

    static void Memory(string when) => Say($"memory {when}: " + string.Join(" + ", Process.GetProcessesByName("msedgewebview2").Select(p => p.PrivateMemorySize64 >> 20)) + " MB private, cpu total " + Process.GetProcessesByName("msedgewebview2").Sum(p => p.TotalProcessorTime.TotalSeconds).ToString("0.00") + " s");
    static void Toasts()
    {
        var op = UserNotificationListener.Current.GetNotificationsAsync(NotificationKinds.Toast); var t = new TaskCompletionSource<int>();
        op.Completed = (o, s) => { try { foreach (var n in o.GetResults()) { string app = ""; try { app = n.AppInfo.DisplayInfo.DisplayName + " / " + n.AppInfo.AppUserModelId; } catch (Exception e) { app = e.Message; } Say("   toast from [" + app + "] " + string.Join(" | ", n.Notification.Visual.Bindings.SelectMany(b => b.GetTextElements()).Select(x => x.Text))); } } catch (Exception e) { Say("toasts " + e.Message); } t.TrySetResult(0); };
        t.Task.Wait(3000);
    }

    static async Task Run(string[] a, ApplicationContext c)
    {
        try
        {
            using var s = new SiteOuvert(a[0], Dir, "Test");
            s.Recue += (t, b) => Say($"EVENT  {t} | {b}");
            string last = ""; s.Change += () => { var n = s.Page + " \"" + s.Moteur?.DocumentTitle + "\" " + s.Erreur; if (n != last) Say("page   " + n); last = n; };
            await s.Lancer(); Say("open " + s.Ouvert + " " + s.Erreur); if (!s.Ouvert) return;
            s.Moteur.WebMessageReceived += (_, e) => Say("said   " + e.TryGetWebMessageAsString());
            if (a.Length > 1) s.Moteur.WebResourceResponseReceived += async (_, e) =>
            {
                if (!e.Request.Uri.Split('?')[0].EndsWith(".js")) return;
                try { using var r = new StreamReader(await e.Response.GetContentAsync()); var x = r.ReadToEnd(); var w = new[] { "showNotification", "new Notification(", "pushManager", "serviceWorker.register" }.Where(k => x.Contains(k)).ToArray(); if (w.Length > 0) { Say($"script {e.Request.Uri.Split('/').Last().Split('?')[0]} ({x.Length >> 10} kB)"); foreach (var k in w) for (int i = x.IndexOf(k), z = 0; i >= 0 && z < 4; i = x.IndexOf(k, i + 1), z++) Say("  @" + k + " ... " + x.Substring(Math.Max(0, i - 700), Math.Min(1500, x.Length - Math.Max(0, i - 700))).Replace("\n", " ").Replace("\r", "")); } } catch (Exception) { }
            };
            s.Montrer(); await Task.Delay(9000); Memory("window shown");
            Say("agent  " + await s.Moteur.ExecuteScriptAsync("navigator.userAgent"));
            if (a.Length > 1) { Say("text   " + await s.Moteur.ExecuteScriptAsync("document.body.innerText.slice(0,700)")); using var f = File.Create("site.png"); await s.Moteur.CapturePreviewAsync(Microsoft.Web.WebView2.Core.CoreWebView2CapturePreviewImageFormat.Png, f); }
            s.Hide(); Say("-- hidden"); await Task.Delay(a.Length > 1 ? 1000 : 6000); Memory("window hidden"); await Task.Run(new Action(Toasts));
            s.Arreter("stopped"); await Task.Delay(1500); Say("left running: " + Process.GetProcessesByName("msedgewebview2").Length);
        }
        catch (Exception e) { Say(e.ToString()); }
        finally { c.ExitThread(); }
    }
}
