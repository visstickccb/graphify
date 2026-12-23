// Temporary check: notifications of an installed web app, window open then closed, and what wakes us when one arrives
using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using Windows.UI.Notifications;
using Windows.UI.Notifications.Management;

static class Program
{
    static Task<T> Wait<T>(Windows.Foundation.IAsyncOperation<T> op) { var t = new TaskCompletionSource<T>(); op.Completed = (o, s) => { try { t.TrySetResult(o.GetResults()); } catch (Exception e) { t.TrySetException(e); } }; return t.Task; }
    static void Say(string s) => Console.WriteLine($"{DateTime.Now:HH:mm:ss.fff}  {s}");

    [STAThread]
    static void Main(string[] a)
    {
        var l = UserNotificationListener.Current; Say("access " + Wait(l.RequestAccessAsync()).Result);
        var dir = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"Microsoft\Windows\Notifications"); Say(dir + " " + Directory.Exists(dir));
        long wakes = 0; string who = ""; var first = DateTime.MinValue;
        using var w = new FileSystemWatcher(dir) { NotifyFilter = NotifyFilters.LastWrite | NotifyFilters.Size, IncludeSubdirectories = false, EnableRaisingEvents = true };
        w.Changed += (_, e) => { if (Interlocked.Increment(ref wakes) > 0 && first == DateTime.MinValue) { first = DateTime.Now; who = e.Name; } };
        var known = new HashSet<uint>(); var end = DateTime.Now.AddSeconds(int.Parse(a[0]));
        while (DateTime.Now < end)
        {
            foreach (var n in Wait(l.GetNotificationsAsync(NotificationKinds.Toast)).Result.Where(n => known.Add(n.Id)))
            {
                string app; try { app = n.AppInfo.DisplayInfo.DisplayName + " / " + n.AppInfo.AppUserModelId; } catch (Exception e) { app = e.Message; }
                Say($"TOAST [{app}] " + string.Join(" | ", n.Notification.Visual.Bindings.SelectMany(b => b.GetTextElements()).Select(t => t.Text)) + $"   (watcher: first wake {first:HH:mm:ss.fff} by {who}, {wakes} wakes)");
            }
            first = DateTime.MinValue; wakes = 0; Thread.Sleep(200);
        }
    }
}
