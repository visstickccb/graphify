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

    static List<IntPtr> Titrees(string titre)
    {
        var l = new List<IntPtr>(); var s = new StringBuilder(300);
        EnumWindows((h, _) => { if (IsWindowVisible(h) && GetWindowText(h, s, 300) > 0 && s.ToString().IndexOf(titre, StringComparison.OrdinalIgnoreCase) >= 0) l.Add(h); return true; }, IntPtr.Zero);
        return l;
    }

#if ESSAI
    public static List<(string id, string texte)> Lire(string titre) => System.IO.File.Exists("fenetre.txt") ? System.IO.File.ReadAllLines("fenetre.txt").Select(l => (l.Split('|')[0], l.Split('|')[1])).ToList() : new List<(string, string)>();
    public static void Cliquer(string titre, params string[] textes) => System.IO.File.WriteAllText("clic.txt", titre + " " + string.Join(",", textes));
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
#endif
}
