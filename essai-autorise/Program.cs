using System;
using System.Linq;
using System.Threading;
using Microsoft.Win32;
using Windows.UI.Notifications;
using Windows.UI.Notifications.Management;
static class P
{
    const string T = "Essai liste", C = @"Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\userNotificationListener";
    static string Page() => string.Join(" ; ", Fenetres.Lire(T).Select(x => x.texte).Where(t => t.StartsWith("etat")));
    static R Att<R>(Windows.Foundation.IAsyncOperation<R> o) { for (int i = 0; i < 100 && o.Status == Windows.Foundation.AsyncStatus.Started; i++) Thread.Sleep(50); return o.GetResults(); }
    static string Vues() { try { var l = Att(UserNotificationListener.Current.GetNotificationsAsync(NotificationKinds.Toast)); return UserNotificationListener.Current.GetAccessStatus() + " " + l.Count + " [" + string.Join(" / ", l.Select(n => { try { return n.AppInfo.DisplayInfo.DisplayName; } catch (Exception) { return "?"; } })) + "]"; } catch (Exception e) { return e.Message; } }
    static void Main(string[] a)
    {
        Console.OutputEncoding = System.Text.Encoding.UTF8;
        if (a[0] == "demande")
        {
            Fenetres.Lire(T); Thread.Sleep(1000); Console.WriteLine(a[1] + " | programme " + Fenetres.Programme(T) + " | avant : " + Page());
            Fenetres.Cliquer(T, "Activer les notifications"); bool ok = false; int n = 0;
            for (; n < 12 && !ok; n++) { Thread.Sleep(500); ok = Fenetres.Accepter(T, "localhost", "notif", "Autoriser", "Allow"); }
            Console.WriteLine($"accepte : {ok} apres {n} essais"); Thread.Sleep(1500); Console.WriteLine("apres : " + Page());
            if (!Page().Contains("granted")) foreach (var x in Fenetres.Lire(T).Where(x => x.texte != "").Take(60)) Console.WriteLine("    " + x.id + " | " + x.texte);
        }
        if (a[0] == "camera")
        {
            Fenetres.Lire(T); Thread.Sleep(1000); Fenetres.Cliquer(T, "Demander la position"); Thread.Sleep(2500);
            Console.WriteLine("autre demande, doit rester False : " + Fenetres.Accepter(T, "localhost", "notif", "Autoriser", "Allow") + " | " + Page()); foreach (var x in Fenetres.Lire(T).Where(x => x.texte.Contains("llow") || x.texte.Contains("ants"))) Console.WriteLine("    " + x.id + " | " + x.texte);
        }
        if (a[0] == "acces")
        {
            Console.WriteLine("depart : " + Att(UserNotificationListener.Current.RequestAccessAsync()) + " / " + Vues());
            foreach (var c in new[] { C, C + @"\NonPackaged" }) using (var k = Registry.CurrentUser.CreateSubKey(c)) { Console.WriteLine("  " + c.Substring(c.Length - 12) + " = " + k.GetValue("Value")); k.SetValue("Value", "Deny"); }
            Thread.Sleep(800); Console.WriteLine("refuse : " + Att(UserNotificationListener.Current.RequestAccessAsync()) + " / " + Vues());
            Autoriser.Windows(); Thread.Sleep(800); Console.WriteLine("apres Autoriser.Windows : " + Att(UserNotificationListener.Current.RequestAccessAsync()) + " / " + Vues());
        }
        if (a[0] == "notif") { int v = 0; Console.WriteLine(a[1] + " avant : " + Vues()); Fenetres.Lire(T); Thread.Sleep(800); Fenetres.Cliquer(T, "Envoyer un essai"); Thread.Sleep(4000); Console.WriteLine("   apres : " + Vues() + " | " + Page() + v); }
        if (a[0] == "forcer") { Autoriser.Forcer("http://localhost:8000", a[1]); Autoriser.Forcer("http://localhost:8000", a[1]); Console.WriteLine("force : " + Autoriser.Force("http://localhost:8000")); }
        if (a[0] == "admin") Console.WriteLine("en admin : " + Autoriser.EnAdmin("forcer msedge") + ", force : " + Autoriser.Force("http://localhost:8000"));
        if (a[0] == "fermer") { var w = System.Diagnostics.Stopwatch.StartNew(); Autoriser.Fermer(a[1]); Console.WriteLine("ferme en " + w.ElapsedMilliseconds + " ms"); }
        if (a[0] == "retirer") { Autoriser.Retirer("http://localhost:8000"); Console.WriteLine("force apres retrait : " + Autoriser.Force("http://localhost:8000")); }
        if (a[0] == "page") { Fenetres.Lire(T); Thread.Sleep(1000); Console.WriteLine(a[1] + " : " + Page()); }
    }
}
