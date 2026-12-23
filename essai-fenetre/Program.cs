using System;
using System.Diagnostics;
using System.Linq;
using System.Threading;
static class P
{
    static void Main(string[] a)
    {
        Console.OutputEncoding = System.Text.Encoding.UTF8;
        for (int i = 0; i < 4; i++)
        {
            var c = Stopwatch.StartNew(); var l = Fenetres.Lire("Essai liste"); long ms = c.ElapsedMilliseconds;
            Console.WriteLine($"[{a[0]}] lecture {i} : {l.Count} elements en {ms} ms, ids title- : {l.Count(x => x.id.StartsWith("title-"))}");
            if (i == 3) foreach (var (id, t) in l.Where(x => x.id != "" || x.texte != "").Take(60)) Console.WriteLine($"    {id} | {t}");
            Thread.Sleep(1200);
        }
        if (a.Length > 1) { Fenetres.Cliquer("Essai liste", "Activer les notifications"); Thread.Sleep(1500); Console.WriteLine("apres clic : " + string.Join(" ; ", Fenetres.Lire("Essai liste").Select(x => x.texte).Where(t => t.Contains("resultat") || t.Contains("utoris") || t.Contains("llow") || t.Contains("lock")))); }
    }
}
