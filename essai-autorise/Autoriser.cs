using System;
using System.Diagnostics;
using System.Linq;
using System.Threading;
using Microsoft.Win32;

// Les autorisations que Windows et le navigateur demandent, faites depuis l'appli. Tout se retire.
static class Autoriser
{
    const string Lecture = @"Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\userNotificationListener", Notifs = @"Software\Microsoft\Windows\CurrentVersion\PushNotifications";

    // Le même réglage que Paramètres > Confidentialité > Notifications, et les notifications de Windows si elles sont coupées
    public static void Windows()
    {
        foreach (var c in new[] { Lecture, Lecture + @"\NonPackaged" }) using (var k = Registry.CurrentUser.CreateSubKey(c)) k.SetValue("Value", "Allow");
        using (var k = Registry.CurrentUser.CreateSubKey(Notifs)) if (k.GetValue("ToastEnabled") is int n && n == 0) k.SetValue("ToastEnabled", 1);
    }

    // Le réglage officiel d'Edge et de Chrome pour qu'un site ait toujours le droit de prévenir ; écrit pour tout le PC, donc Windows demande l'accord
    static string Cle(string navigateur) => @"Software\Policies\" + (navigateur == "chrome" ? @"Google\Chrome" : @"Microsoft\Edge") + @"\NotificationsAllowedForUrls";
    public static bool Force(string site) => new[] { "msedge", "chrome" }.Any(b => { using var k = Registry.LocalMachine.OpenSubKey(Cle(b)); return k != null && k.GetValueNames().Any(n => site.Equals(k.GetValue(n))); });

    // À lancer en administrateur
    public static void Forcer(string site, string navigateur)
    {
        using (var k = Registry.LocalMachine.CreateSubKey(Cle(navigateur)))
            if (!k.GetValueNames().Any(n => site.Equals(k.GetValue(n)))) k.SetValue(Enumerable.Range(1, 1000).First(i => k.GetValue(i.ToString()) == null).ToString(), site);
        using (var k = Registry.LocalMachine.OpenSubKey(Lecture, true)) if ("Deny".Equals(k?.GetValue("Value"))) k.SetValue("Value", "Allow");
    }
    public static void Retirer(string site)
    {
        foreach (var b in new[] { "msedge", "chrome" })
        {
            bool vide; using (var k = Registry.LocalMachine.OpenSubKey(Cle(b), true)) { if (k == null) continue; foreach (var n in k.GetValueNames().Where(n => site.Equals(k.GetValue(n)))) k.DeleteValue(n); vide = k.ValueCount == 0 && k.SubKeyCount == 0; }
            if (vide) Registry.LocalMachine.DeleteSubKey(Cle(b), false);
        }
    }

    // Le navigateur ne lit ce réglage qu'en démarrant : on le ferme comme avec la croix, puis ce qui reste en arrière-plan
    public static void Fermer(string navigateur)
    {
        void Tuer(string options) { using var p = Process.Start(new ProcessStartInfo("taskkill.exe", options + " /IM " + navigateur + ".exe") { UseShellExecute = false, CreateNoWindow = true }); p.WaitForExit(5000); }
        Tuer(""); for (int i = 0; i < 10 && Process.GetProcessesByName(navigateur).Any(p => p.MainWindowHandle != IntPtr.Zero); i++) Thread.Sleep(500);
        Tuer("/F"); Thread.Sleep(1000);
    }

    // Relance l'appli en administrateur, juste le temps du réglage. Faux si la personne a refusé.
    public static bool EnAdmin(string arguments)
    {
        try { using var p = Process.Start(new ProcessStartInfo(Process.GetCurrentProcess().MainModule.FileName, arguments) { Verb = "runas", UseShellExecute = true }); return p.WaitForExit(20000) && p.ExitCode == 0; }
        catch (System.ComponentModel.Win32Exception) { return false; }
    }
}
