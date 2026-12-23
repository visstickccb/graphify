// Temporary check: can a plain Windows program (no Store package) read the notifications of the other programs?
using System;
using System.Diagnostics;
using System.Linq;
using System.Threading;
using System.Threading.Tasks;
using Windows.UI.Notifications;
using Windows.UI.Notifications.Management;

static class Program
{
    static Task<T> Wait<T>(Windows.Foundation.IAsyncOperation<T> op)
    {
        var t = new TaskCompletionSource<T>();
        op.Completed = (o, s) => { try { t.TrySetResult(o.GetResults()); } catch (Exception e) { t.TrySetException(e); } };
        return t.Task;
    }

    [STAThread]
    static void Main()
    {
        try
        {
            Console.WriteLine(Environment.OSVersion);
            var l = UserNotificationListener.Current;
            Console.WriteLine("status before: " + l.GetAccessStatus());
            Console.WriteLine("request      : " + Wait(l.RequestAccessAsync()).Result);
            for (int i = 0; i < 8; i++)
            {
                var w = Stopwatch.StartNew(); var list = Wait(l.GetNotificationsAsync(NotificationKinds.Toast)).Result;
                Console.WriteLine($"-- {list.Count} toast(s) in {w.ElapsedMilliseconds} ms, listener {l.GetAccessStatus()}");
                foreach (var n in list)
                {
                    string app; try { app = n.AppInfo.DisplayInfo.DisplayName; } catch (Exception e) { app = "no name: " + e.Message; }
                    Console.WriteLine($"   id {n.Id} at {n.CreationTime:HH:mm:ss} from [{app}] : " + string.Join(" | ", n.Notification.Visual.Bindings.SelectMany(b => b.GetTextElements()).Select(t => t.Text)));
                }
                Thread.Sleep(1000);
            }
            try { l.NotificationChanged += (s, e) => Console.WriteLine("event " + e.ChangeKind); Console.WriteLine("event: accepted"); } catch (Exception e) { Console.WriteLine("event: refused, " + e.Message); }
        }
        catch (Exception e) { Console.WriteLine(e); }
    }
}
