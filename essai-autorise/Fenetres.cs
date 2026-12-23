using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;
#if !ESSAI
using System.Windows.Automation;
#endif

// Lit les textes affichés dans une fenêtre, comme le fait un lecteur d'écran. Rien n'est enregistré ni envoyé.
static class Fenetres
{
    delegate bool Chaque(IntPtr h, IntPtr p);
    [DllImport("user32.dll")] static extern bool EnumWindows(Chaque f, IntPtr p);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
    [DllImport("user32.dll")] static extern bool IsIconic(IntPtr h);
    [DllImport("user32.dll")] static extern bool ShowWindow(IntPtr h, int n);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetWindowText(IntPtr h, StringBuilder s, int n);

    [DllImport("user32.dll")] static extern int GetWindowThreadProcessId(IntPtr h, out int pid);

    // Le programme qui affiche cette fenêtre : « msedge », « chrome »…
    public static string Programme(string titre)
    {
        foreach (var h in Titrees(titre)) { GetWindowThreadProcessId(h, out int pid); try { using var p = System.Diagnostics.Process.GetProcessById(pid); return p.ProcessName.ToLowerInvariant(); } catch (Exception) { } }
        return "";
    }

    static List<IntPtr> Titrees(string titre)
    {
        var l = new List<IntPtr>(); var s = new StringBuilder(300);
        EnumWindows((h, _) => { if (IsWindowVisible(h) && GetWindowText(h, s, 300) > 0 && s.ToString().IndexOf(titre, StringComparison.OrdinalIgnoreCase) >= 0) l.Add(h); return true; }, IntPtr.Zero);
        return l;
    }

#if ESSAI
    public static List<(string id, string texte)> Lire(string titre) => System.IO.File.Exists("fenetre.txt") ? System.IO.File.ReadAllLines("fenetre.txt").Select(l => (l.Split('|')[0], l.Split('|')[1])).ToList() : new List<(string, string)>();
    public static void Cliquer(string titre, params string[] textes) => System.IO.File.WriteAllText("clic.txt", titre + " " + string.Join(",", textes));
    public static bool Accepter(string titre, string site, string quoi, params string[] boutons) => System.IO.File.Exists("demande.txt");
#else
    static List<AutomationElement> Elements(IntPtr h)
    {
        var c = new CacheRequest(); c.Add(AutomationElement.NameProperty); c.Add(AutomationElement.AutomationIdProperty);
        using (c.Activate()) return AutomationElement.FromHandle(h).FindAll(TreeScope.Descendants, Condition.TrueCondition).Cast<AutomationElement>().ToList();
    }

    // Vide : aucune fenêtre avec ce titre
    public static List<(string id, string texte)> Lire(string titre)
    {
        var l = new List<(string, string)>();
        foreach (var h in Titrees(titre)) try { l.AddRange(Elements(h).Select(e => (e.Cached.AutomationId ?? "", e.Cached.Name ?? ""))); } catch (Exception) { } // fenêtre fermée pendant la lecture
        return l;
    }

    // Met la fenêtre devant et clique sur le premier de ces textes ; s'il n'est pas cliquable, l'utilisateur a au moins la fenêtre sous les yeux
    public static void Cliquer(string titre, params string[] textes)
    {
        foreach (var h in Titrees(titre)) try
        {
            if (IsIconic(h)) ShowWindow(h, 9);
            SetForegroundWindow(h);
            var e = Elements(h).FirstOrDefault(x => textes.Any(t => (x.Cached.Name ?? "").IndexOf(t, StringComparison.OrdinalIgnoreCase) >= 0));
            for (int i = 0; e != null && i < 4; i++, e = TreeWalker.ControlViewWalker.GetParent(e))
                if (e.TryGetCurrentPattern(InvokePattern.Pattern, out var p)) { ((InvokePattern)p).Invoke(); return; }
        }
        catch (Exception) { }
    }

    // Répond « Autoriser » à la demande du navigateur, seulement si elle parle bien de ce site et de cette chose (jamais la caméra ou le micro)
    public static bool Accepter(string titre, string site, string quoi, params string[] boutons)
    {
        foreach (var h in Titrees(titre)) try
        {
            GetWindowThreadProcessId(h, out int pid); var autres = new List<IntPtr> { h };
            EnumWindows((x, _) => { if (x != h && IsWindowVisible(x)) { GetWindowThreadProcessId(x, out int q); if (q == pid) autres.Add(x); } return true; }, IntPtr.Zero);
            foreach (var x in autres) foreach (var b in Elements(x).Where(e => boutons.Contains(e.Cached.Name)))
            {
                var e = b; bool bon = false;
                for (int i = 0; i < 6 && !bon; i++)
                {
                    e = TreeWalker.ControlViewWalker.GetParent(e); if (e == null || e.Current.NativeWindowHandle == h.ToInt32() && i > 0) break;
                    var t = string.Join("\n", e.FindAll(TreeScope.Subtree, Condition.TrueCondition).Cast<AutomationElement>().Select(a => a.Current.AutomationId == "RootWebArea" ? "PAGE" : a.Current.Name));
                    if (t.Contains("PAGE")) break;
                    bon = t.IndexOf(site, StringComparison.OrdinalIgnoreCase) >= 0 && t.IndexOf(quoi, StringComparison.OrdinalIgnoreCase) >= 0;
                }
                if (bon && b.TryGetCurrentPattern(InvokePattern.Pattern, out var p)) { ((InvokePattern)p).Invoke(); return true; }
            }
        }
        catch (Exception) { }
        return false;
    }
#endif
}
