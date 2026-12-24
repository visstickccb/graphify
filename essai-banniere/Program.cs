// Temporary check: one program's notifications without banner nor sound, still readable, and removed once read
using System;
using System.Drawing;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading;
using System.Threading.Tasks;
using System.Windows.Forms;
using Microsoft.Win32;
using Windows.UI.Notifications;
using Windows.UI.Notifications.Management;

[ComImport, Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class Devices { }
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDevices { int A(); int GetDefaultAudioEndpoint(int flow, int role, out IDevice d); }
[Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IDevice { int Activate(ref Guid id, int ctx, IntPtr p, [MarshalAs(UnmanagedType.IUnknown)] out object o); }
[Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMeter { int GetPeakValue(out float p); }

static class Program
{
    static Task<T> Wait<T>(Windows.Foundation.IAsyncOperation<T> op)
    {
        var t = new TaskCompletionSource<T>();
        op.Completed = (o, s) => { try { t.TrySetResult(o.GetResults()); } catch (Exception e) { t.TrySetException(e); } };
        return t.Task;
    }
    const string Key = @"Software\Microsoft\Windows\CurrentVersion\Notifications\Settings\";
    static IMeter meter; static int shot;
    static Bitmap Corner() { var r = Screen.PrimaryScreen.Bounds; var b = new Bitmap(420, 420); using var g = Graphics.FromImage(b); g.CopyFromScreen(r.Width - 420, r.Height - 420, 0, 0, b.Size); return b; }
    static int Changed(Bitmap a, Bitmap b) { int n = 0; for (int y = 0; y < 420; y += 4) for (int x = 0; x < 420; x += 4) if (Math.Abs(a.GetPixel(x, y).R - b.GetPixel(x, y).R) > 12) n++; return n * 100 / (105 * 105); }
    static void Show(string id, string text)
    {
        var x = new Windows.Data.Xml.Dom.XmlDocument(); x.LoadXml($"<toast><visual><binding template='ToastGeneric'><text>{text}</text><text>sent a message</text></binding></visual></toast>");
        ToastNotificationManager.CreateToastNotifier(id).Show(new ToastNotification(x));
    }
    static void Try(string what, string id, bool remove = false)
    {
        var l = UserNotificationListener.Current; using var before = Corner(); float top = 0; string text = "Test " + ++shot; Show(id, text); int seen = 0, late = 0;
        for (int i = 0; i < 40; i++)
        {
            Thread.Sleep(50); float p = 0; meter?.GetPeakValue(out p); top = Math.Max(top, p);
            if (i % 8 == 7) { using var now = Corner(); int c = Changed(before, now); if (i < 20) seen = Math.Max(seen, c); else late = c; if (i == 23) now.Save($"shots\\{Environment.OSVersion.Version.Build}-{shot}.png"); }
            if (remove && i == 18) foreach (var n in Wait(l.GetNotificationsAsync(NotificationKinds.Toast)).Result.Where(n => n.Notification.Visual.Bindings.Any(b => b.GetTextElements().Any(t => t.Text == text)))) l.RemoveNotification(n.Id);
        }
        var list = Wait(l.GetNotificationsAsync(NotificationKinds.Toast)).Result.Where(n => n.Notification.Visual.Bindings.Any(b => b.GetTextElements().Any(t => t.Text == text))).ToList();
        Console.WriteLine($"{what,-46} banner {seen,3} % then {late,3} %, sound {top:0.000}, readable {list.Count}{(list.Count > 0 ? " from " + list[0].AppInfo.AppUserModelId : "")}");
        Thread.Sleep(7000); // the banner leaves
    }
    [STAThread]
    static void Main()
    {
        System.IO.Directory.CreateDirectory("shots"); Console.WriteLine(Environment.OSVersion);
        try { var e = (IDevices)new Devices(); e.GetDefaultAudioEndpoint(0, 0, out var d); var g = typeof(IMeter).GUID; d.Activate(ref g, 23, IntPtr.Zero, out var o); meter = (IMeter)o; } catch (Exception e) { Console.WriteLine("no sound card: " + e.Message); }
        foreach (var n in new[] { "Test.A", "Test.B" }) using (var k = Registry.CurrentUser.CreateSubKey(@"Software\Classes\AppUserModelId\" + n)) k.SetValue("DisplayName", n);
        Console.WriteLine("access " + Wait(UserNotificationListener.Current.RequestAccessAsync()).Result);
        try
        {
            Try("A as it is", "Test.A");
            using (var k = Registry.CurrentUser.CreateSubKey(Key + "Test.A")) { Console.WriteLine("   values: " + string.Join(", ", k.GetValueNames().Select(n => n + "=" + k.GetValue(n)))); k.SetValue("ShowBanner", 0); k.SetValue("SoundFile", ""); }
            Try("A without banner nor sound", "Test.A");
            Try("B untouched", "Test.B");
            Try("B removed after 1 s", "Test.B", true);
            using (var k = Registry.CurrentUser.CreateSubKey(Key + "Test.A")) { k.DeleteValue("ShowBanner"); k.DeleteValue("SoundFile"); }
            Try("A put back", "Test.A");
        }
        catch (Exception e) { Console.WriteLine(e); }
    }
}
