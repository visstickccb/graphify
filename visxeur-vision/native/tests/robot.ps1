# Build machine, trial builds only: clicks, drags, scrolls and types anywhere in an app (VX Optic or Visxeur Audio), then says if it died, froze or grew
# robot.ps1 -Exe <path> -App <settings folder> [-Seconds 150] [-Seed n] : the same seed plays the same moves
param([string]$Exe, [string]$App, [int]$Seconds = 150, [int]$Seed = (Get-Random -Maximum 100000))
Add-Type -ReferencedAssemblies System.Diagnostics.Process, System.Collections, System.Collections.NonGeneric, System.Linq, System.Threading, System.Threading.Thread, System.ComponentModel.Primitives, System.Console, System.Runtime.InteropServices, System.Text.Encoding.Extensions @"
using System; using System.Collections.Generic; using System.Diagnostics; using System.IO; using System.Linq; using System.Runtime.InteropServices; using System.Text; using System.Threading;
public static class Robot {
  [StructLayout(LayoutKind.Sequential)] public struct R { public int l, t, r, b; }
  [StructLayout(LayoutKind.Sequential)] public struct P { public int x, y; }
  delegate bool Each(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(Each e, IntPtr l);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(P p);
  [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr h, uint how);
  [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
  [DllImport("user32.dll")] static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] static extern IntPtr SendMessageTimeoutW(IntPtr h, uint m, IntPtr w, IntPtr l, uint f, uint t, out IntPtr r);
  [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr h, IntPtr a, int x, int y, int w, int hh, uint f);
  [DllImport("user32.dll")] static extern void mouse_event(uint f, int x, int y, int d, UIntPtr e);
  [DllImport("user32.dll")] static extern void keybd_event(byte v, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] static extern uint MapVirtualKeyW(uint v, uint how);
  [DllImport("user32.dll")] static extern uint GetGuiResources(IntPtr p, uint what);
  [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassNameW(IntPtr h, StringBuilder s, int n);
  [DllImport("kernel32.dll")] static extern IntPtr OpenThread(uint a, bool i, uint id);
  [DllImport("kernel32.dll")] static extern uint SuspendThread(IntPtr t);
  [DllImport("kernel32.dll")] static extern uint ResumeThread(IntPtr t);
  [DllImport("kernel32.dll")] static extern bool GetThreadContext(IntPtr t, IntPtr c);
  [DllImport("kernel32.dll")] static extern bool CloseHandle(IntPtr h);
  [DllImport("kernel32.dll")] static extern bool ReadProcessMemory(IntPtr p, IntPtr at, byte[] to, IntPtr n, out IntPtr got);
  static Process app; static volatile IntPtr main; static volatile int step;
  static readonly Dictionary<int, long> frozen = new Dictionary<int, long>();
  static int Owner(IntPtr h) { uint p; GetWindowThreadProcessId(h, out p); return (int) p; }
  static List<IntPtr> Windows() {
    var l = new List<IntPtr>(); int id = app.Id;
    EnumWindows((h, x) => { R r; if (IsWindowVisible(h) && Owner(h) == id && GetWindowRect(h, out r) && r.r - r.l > 40 && r.b - r.t > 20) l.Add(h); return true; }, IntPtr.Zero);
    return l;
  }
  static void Key(params byte[] keys) {
    foreach (var k in keys) { keybd_event(k, (byte) MapVirtualKeyW(k, 0), 0, UIntPtr.Zero); Thread.Sleep(15); }
    foreach (var k in keys.Reverse()) keybd_event(k, (byte) MapVirtualKeyW(k, 0), 2, UIntPtr.Zero);
  }
  static readonly Dictionary<int, string> where = new Dictionary<int, string>();
  // What the window's thread is doing, then our own threads: one of them may be what it waits for
  static string Stacks(IntPtr h) {
    uint pid, mine = GetWindowThreadProcessId(h, out pid); var said = new StringBuilder(Stack(mine)); var exe = Path.GetFileName(app.MainModule.FileName) + "+"; app.Refresh();
    foreach (ProcessThread t in app.Threads) { if ((uint) t.Id == mine) continue; var s = Stack((uint) t.Id); if (s.Contains(exe)) said.AppendLine("      -- another thread").Append(string.Join("", s.Split('\n').Take(16).Select(l => l + "\n"))); }
    return said.ToString();
  }
  // The return addresses found on a thread's stack, as "file+0x..." (tests/crash.py gives them names)
  static string Stack(uint id) {
    var t = OpenThread(0x4A, false, id); if (t == IntPtr.Zero) return "";
    var raw = Marshal.AllocHGlobal(1232 + 16); var c = new IntPtr((raw.ToInt64() + 15) & ~15L); for (int i = 0; i < 1232; i += 4) Marshal.WriteInt32(c, i, 0); Marshal.WriteInt32(c, 0x30, 0x100003);
    SuspendThread(t); bool ok = GetThreadContext(t, c); long at = Marshal.ReadInt64(c, 0x98), now = Marshal.ReadInt64(c, 0xF8); var stack = new byte[32768]; IntPtr got;
    if (ok) for (int i = 0; i < stack.Length; i += 256) { var part = new byte[256]; if (!ReadProcessMemory(app.Handle, new IntPtr(at + i), part, new IntPtr(256), out got)) break; part.CopyTo(stack, i); }
    ResumeThread(t); CloseHandle(t); Marshal.FreeHGlobal(raw); if (!ok) return "";
    var files = app.Modules.Cast<ProcessModule>().Select(m => new { m.ModuleName, from = m.BaseAddress.ToInt64(), to = m.BaseAddress.ToInt64() + m.ModuleMemorySize }).ToList(); var said = new StringBuilder(); int shown = 0;
    for (int i = -8; i < stack.Length && shown < 70; i += 8) {
      long a = i < 0 ? now : BitConverter.ToInt64(stack, i); var f = files.FirstOrDefault(m => a >= m.from && a < m.to); if (f == null) continue;
      if (i >= 0) { var b = new byte[7]; if (!ReadProcessMemory(app.Handle, new IntPtr(a - 7), b, new IntPtr(7), out got) || !(b[2] == 0xE8 || b[5] == 0xFF || b[4] == 0xFF || b[1] == 0xFF || b[0] == 0xFF)) continue; }  // only what follows a call
      said.AppendLine("      " + f.ModuleName + "+0x" + (a - f.from).ToString("x")); shown++;
    }
    return said.ToString();
  }
  static void Watch() {  // the window's thread answers an empty message: how long it takes
    while (true) {
      var h = main; int at = step; IntPtr r; var t = Stopwatch.StartNew();
      if (h != IntPtr.Zero && SendMessageTimeoutW(h, 0, IntPtr.Zero, IntPtr.Zero, 0, 300, out r) == IntPtr.Zero && !app.HasExited) {
        try { var s = Stacks(h); lock (frozen) where[at] = s; } catch (Exception e) { lock (frozen) where[at] = e.Message; }
        SendMessageTimeoutW(h, 0, IntPtr.Zero, IntPtr.Zero, 0, 15000, out r);
      }
      if (t.ElapsedMilliseconds > 250) lock (frozen) frozen[at] = t.ElapsedMilliseconds;
      Thread.Sleep(20);
    }
  }
  static readonly StringBuilder said = new StringBuilder();
  static void Say(string s, params object[] with) { said.AppendLine(with.Length == 0 ? s : string.Format(s, with)); }
  public static string Run(string exe, string crash, int seconds, int seed) {
    SetProcessDPIAware(); var R0 = new Random(seed); var log = new List<string>(); int crashes = 0, starts = 0, dialogs = 0; double looked = 0; var name = Path.GetFileNameWithoutExtension(exe);
    var before = new HashSet<int>(Process.GetProcesses().Select(p => p.Id)); Func<Process> go = () => { starts++; var p = Process.Start(new ProcessStartInfo(exe) { UseShellExecute = false, WorkingDirectory = Path.GetTempPath() }); Thread.Sleep(4000); return p; };
    File.Delete(crash); app = go(); new Thread(Watch) { IsBackground = true }.Start();
    var clock = Stopwatch.StartNew();
    while (clock.Elapsed.TotalSeconds < seconds) {
      if (app.HasExited) {
        bool bad = app.ExitCode != 0 || File.Exists(crash);
        log.Add(step + " EXIT 0x" + app.ExitCode.ToString("X"));
        if (bad) { crashes++; Say("DIED after {0} moves, code 0x{1:X}:", step, app.ExitCode); foreach (var s in log.Skip(Math.Max(0, log.Count - 14))) Say("    " + s);
          if (File.Exists(crash)) { Say(File.ReadAllText(crash)); File.Delete(crash); } }
        if (crashes > 4) break;
        app = go(); continue;
      }
      var all = Windows(); R r; main = IntPtr.Zero; int wide = 700;
      foreach (var h in all) if (GetWindowRect(h, out r) && r.r - r.l > wide) { wide = r.r - r.l; main = h; }
      if (main == IntPtr.Zero) { log.Add(step + " shown again"); Process.Start(new ProcessStartInfo(exe) { UseShellExecute = false }).WaitForExit(6000); Thread.Sleep(400); if (all.Count == 0) continue; }
      if (clock.Elapsed.TotalSeconds >= looked) { looked += seconds / 10.0; app.Refresh(); Say("move {0}: {1} MB, {2} drawing objects, {3} windows, {4} handles, {5} threads, {6} dialogs of Windows seen", step, app.PrivateMemorySize64 >> 20, GetGuiResources(app.Handle, 0), GetGuiResources(app.Handle, 1), app.HandleCount, app.Threads.Count, dialogs); }
      var front = GetForegroundWindow(); var w = R0.Next(10) < 3 ? all[R0.Next(all.Count)] : main != IntPtr.Zero ? main : all[0]; GetWindowRect(w, out r); step++;
      int x = r.l + R0.Next(Math.Max(1, r.r - r.l)), y = r.t + R0.Next(Math.Max(1, r.b - r.t)), what = R0.Next(1000); string act;
      if (what < 120 && w == main) { x = r.l + 10 + R0.Next(80); y = r.t + 60 + R0.Next(Math.Max(1, r.b - r.t - 60)); act = "nav"; }
      else act = what < 600 ? "click" : what < 700 ? "drag" : what < 800 ? "wheel" : what < 950 ? "key" : what < 970 ? "right" : what < 985 ? "size" : "double";
      if (act == "click" && y < r.t + 45 && x > r.r - 60 && R0.Next(5) > 0) continue;  // the closing cross, but not every time
      if (act != "size" && Owner(front) != app.Id) {  // something else came in front: a browser, a folder, a message from Windows
        int o = Owner(front); if (o != 0 && !before.Contains(o)) { PostMessageW(front, 0x10, IntPtr.Zero, IntPtr.Zero); Thread.Sleep(200); }
        keybd_event(0x12, 0, 0, UIntPtr.Zero); SetForegroundWindow(w); keybd_event(0x12, 0, 2, UIntPtr.Zero); Thread.Sleep(50); if (act == "key") continue;
      }
      if (act == "key") {
        byte[] keys = { 9, 9, 9, 9, 13, 32, 27, 27, 27, 38, 40, 37, 39, 8, 46, 36, 35, 34, 0x78, 0x79, 65, 69, 82, 49, 53, 57, 77, 188, 189 }, letters = { 75, 90, 65, 67, 86, 88 };
        int k = R0.Next(4); if (k < 2) { var v = keys[R0.Next(keys.Length)]; log.Add(step + " key " + v); Key(v); } else if (k == 2) { var v = letters[R0.Next(letters.Length)]; log.Add(step + " key Ctrl+" + (char) v); Key(0x11, v); } else { log.Add(step + " key Shift+Tab"); Key(0x10, 9); }
      } else if (act == "size") {
        int[] ws = { 1000, 1200, 900 }, hs = { 600, 700, 560 }; int k = R0.Next(3); log.Add(step + " size " + ws[k]); if (main != IntPtr.Zero) SetWindowPos(main, IntPtr.Zero, 0, 0, ws[k], hs[k], 0x14); Thread.Sleep(200);
      } else {
        var under = WindowFromPoint(new P { x = x, y = y }); if (Owner(under) != app.Id) { SetForegroundWindow(w); Thread.Sleep(20); continue; }
        var c = new StringBuilder(60); GetClassNameW(GetAncestor(under, 2), c, 60); log.Add(step + " " + act + " " + (x - r.l) + "," + (y - r.t) + " of " + (r.r - r.l) + "x" + (r.b - r.t) + (c.ToString().StartsWith("JUCE") ? "" : " in " + c));
        if (c.ToString() == "#32770") { dialogs++; if (R0.Next(2) == 0) { Key(27); continue; } }
        SetCursorPos(x, y); Thread.Sleep(30);
        if (act == "wheel") for (int i = R0.Next(1, 8), way = R0.Next(2) * 240 - 120; i-- > 0;) mouse_event(0x800, 0, 0, way, UIntPtr.Zero);
        else if (act == "drag") { mouse_event(2, 0, 0, 0, UIntPtr.Zero); for (int i = 0; i < 6; i++) { x += R0.Next(-60, 61); y += R0.Next(-40, 41); SetCursorPos(x, y); Thread.Sleep(20); } mouse_event(4, 0, 0, 0, UIntPtr.Zero); }
        else for (int i = act == "double" ? 2 : 1; i-- > 0;) { mouse_event(act == "right" ? 8u : 2u, 0, 0, 0, UIntPtr.Zero); Thread.Sleep(15); mouse_event(act == "right" ? 16u : 4u, 0, 0, 0, UIntPtr.Zero); }
      }
      Thread.Sleep(new[] { 20, 50, 50, 100, 200 }[R0.Next(5)]);
    }
    lock (frozen) foreach (var f in frozen.OrderByDescending(f => f.Value).Take(8)) { Say("no answer for {0} ms around:", f.Value); foreach (var s in log.Where(s => { int n = int.Parse(s.Split(' ')[0]); return n > f.Key - 3 && n <= f.Key + 1; })) Say("    " + s); if (where.ContainsKey(f.Key)) Say(where[f.Key]); }
    Say("robot {0}, seed {1}: {2} moves, {3} starts, {4} crashes, {5}", name, seed, step, starts, crashes, crashes == 0 ? "ok" : "WRONG");
    if (!app.HasExited) app.Kill();
    return said.ToString();
  }
}
"@
$dir = "$env:APPDATA\$App"; New-Item -ItemType Directory -Force $dir | Out-Null
$title = if ($App -eq "VisxeurVision") { "VX Optic" } else { "Visxeur Audio" }
'<?xml version="1.0" encoding="UTF-8"?><PROPERTIES><VALUE name="vxToken" val="build"/><VALUE name="vxName" val="Essai"/><VALUE name="vxCeo" val="1"/><VALUE name="vxPremium" val="1"/></PROPERTIES>' | Set-Content -Encoding utf8 "$dir\$App.settings"
[Robot]::Run((Resolve-Path $Exe).Path, "$env:TEMP\$title crash.txt", $Seconds, $Seed)
