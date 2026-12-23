// Temporary check: layered window faded without sending its picture again, sound file conversion, Windows voice
using System;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Threading.Tasks;
using System.Windows.Forms;
using Windows.Storage;

sealed class Layer : Form
{
    public Layer() { FormBorderStyle = FormBorderStyle.None; ShowInTaskbar = false; StartPosition = FormStartPosition.Manual; }
    protected override CreateParams CreateParams { get { var p = base.CreateParams; p.ExStyle |= 0x80000 | 0x8000000 | 0x80 | 0x8 | 0x20; return p; } }
    public void Paint1(Bitmap b, Point at, byte a) { IntPtr s = GetDC(IntPtr.Zero), m = CreateCompatibleDC(s), h = b.GetHbitmap(Color.FromArgb(0)), o = SelectObject(m, h); var z = b.Size; var p0 = Point.Empty; var f = new Blend { A = a, F = 1 }; Console.WriteLine("full   " + UpdateLayeredWindow(Handle, s, ref at, ref z, m, ref p0, 0, ref f, 2)); SelectObject(m, o); DeleteObject(h); DeleteDC(m); ReleaseDC(IntPtr.Zero, s); }
    public void Fade(byte a) { var f = new Blend { A = a, F = 1 }; bool ok = UpdateLayeredWindow(Handle, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, IntPtr.Zero, 0, ref f, 2); if (!ok) Console.WriteLine("fade failed " + Marshal.GetLastWin32Error()); }
    [StructLayout(LayoutKind.Sequential, Pack = 1)] struct Blend { public byte Op, Fl, A, F; }
    [DllImport("user32.dll")] static extern bool UpdateLayeredWindow(IntPtr h, IntPtr d, ref Point p, ref Size s, IntPtr c, ref Point o, int k, ref Blend f, int fl);
    [DllImport("user32.dll", SetLastError = true)] static extern bool UpdateLayeredWindow(IntPtr h, IntPtr d, IntPtr p, IntPtr s, IntPtr c, IntPtr o, int k, ref Blend f, int fl);
    [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h); [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr d);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr d); [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr d); [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr d, IntPtr o); [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr o);
}

static class Program
{
    static Task<T> Wait<T>(Windows.Foundation.IAsyncOperation<T> op) { var t = new TaskCompletionSource<T>(); op.Completed = (o, s) => { try { t.TrySetResult(o.GetResults()); } catch (Exception e) { t.TrySetException(e); } }; return t.Task; }
    static Task Wait(Windows.Foundation.IAsyncActionWithProgress<double> op) { var t = new TaskCompletionSource<bool>(); op.Completed = (o, s) => { try { o.GetResults(); t.TrySetResult(true); } catch (Exception e) { t.TrySetException(e); } }; return t.Task; }
    static void Pump(int ms) { var w = Stopwatch.StartNew(); while (w.ElapsedMilliseconds < ms) { Application.DoEvents(); System.Threading.Thread.Sleep(5); } }
    [DllImport("gdi32.dll")] static extern bool BitBlt(IntPtr d, int x, int y, int w, int h, IntPtr s, int sx, int sy, int op); [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr h); [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr h, IntPtr d);
    static Color Seen(int x, int y) { using var b = new Bitmap(1, 1); using (var g = Graphics.FromImage(b)) { IntPtr d = g.GetHdc(), s = GetDC(IntPtr.Zero); BitBlt(d, 0, 0, 1, 1, s, x, y, 0x40CC0020); ReleaseDC(IntPtr.Zero, s); g.ReleaseHdc(d); } return b.GetPixel(0, 0); }
    static string Head(byte[] o) => $"{o.Length} bytes, {new string(o.Take(44).Select(b => b > 31 && b < 127 ? (char)b : '.').ToArray())}, channels {BitConverter.ToInt16(o, 22)}, rate {BitConverter.ToInt32(o, 24)}, bits {BitConverter.ToInt16(o, 34)}";

    [STAThread]
    static void Main(string[] a)
    {
        var back = new Form { FormBorderStyle = FormBorderStyle.None, BackColor = Color.White, StartPosition = FormStartPosition.Manual, Bounds = new Rectangle(0, 0, 600, 400), TopMost = true }; back.Show(); Pump(300);
        using (var b = new Bitmap(600, 400, PixelFormat.Format32bppPArgb)) { using (var g = Graphics.FromImage(b)) g.Clear(Color.FromArgb(200, 255, 0, 0)); var l = new Layer(); l.Paint1(b, Point.Empty, 0); l.Show(); foreach (var v in new[] { 0, 64, 128, 255, 100, 0 }) { l.Fade((byte)v); Pump(250); Console.WriteLine($"fade {v,3} -> {Seen(300, 200)}"); }
            var w = Stopwatch.StartNew(); var c = Process.GetCurrentProcess().TotalProcessorTime; for (int i = 0; i < 170; i++) l.Fade((byte)i); Console.WriteLine($"170 fades in {w.ElapsedMilliseconds} ms, cpu {(Process.GetCurrentProcess().TotalProcessorTime - c).TotalMilliseconds} ms"); l.Dispose(); }
        back.Dispose();
        try
        {
            using var v = new System.Speech.Synthesis.SpeechSynthesizer(); Console.WriteLine("voices: " + string.Join(", ", v.GetInstalledVoices().Select(x => x.VoiceInfo.Name + " " + x.VoiceInfo.Culture)));
            using var m = new MemoryStream(); v.SetOutputToWaveStream(m); v.Speak("Message de Test"); v.SetOutputToNull(); Console.WriteLine("voice: " + Head(m.ToArray()));
        }
        catch (Exception e) { Console.WriteLine("voice " + e.Message); }
        foreach (var f in a) Task.Run(async () =>
        {
            try
            {
                var src = await Wait(StorageFile.GetFileFromPathAsync(Path.GetFullPath(f))); var dir = await Wait(StorageFolder.GetFolderFromPathAsync(Path.GetTempPath().TrimEnd('\\')));
                var dst = await Wait(dir.CreateFileAsync("import.wav", CreationCollisionOption.ReplaceExisting));
                var tr = new Windows.Media.Transcoding.MediaTranscoder { TrimStopTime = TimeSpan.FromSeconds(8) };
                var ready = await Wait(tr.PrepareFileTranscodeAsync(src, dst, Windows.Media.MediaProperties.MediaEncodingProfile.CreateWav(Windows.Media.MediaProperties.AudioEncodingQuality.High)));
                Console.WriteLine($"{f}: can convert {ready.CanTranscode} {ready.FailureReason}"); if (!ready.CanTranscode) return; await Wait(ready.TranscodeAsync()); Console.WriteLine("   " + Head(File.ReadAllBytes(dst.Path)));
            }
            catch (Exception e) { Console.WriteLine(f + ": " + e.GetType().Name + " " + e.Message); }
        }).Wait();
    }
}
