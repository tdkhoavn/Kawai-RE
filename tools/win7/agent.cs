// C# 2 only; see agent.ps1.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Imaging;
using System.IO;
using System.Runtime.InteropServices;
using System.Text;
using System.Text.RegularExpressions;
using System.Threading;

public static class Agent
{
    [StructLayout(LayoutKind.Sequential)] struct Rect { public int Left, Top, Right, Bottom; }
    [StructLayout(LayoutKind.Sequential)] struct Pt { public int X, Y; }
    [StructLayout(LayoutKind.Sequential)]
    struct KeyInput { public ushort Vk, Scan; public uint Flags, Time; public IntPtr Extra; public uint Pad1, Pad2; }
    [StructLayout(LayoutKind.Sequential)] struct Input { public uint Type; public KeyInput Key; }
    delegate bool EnumProc(IntPtr window, IntPtr param);

    [DllImport("user32.dll")] static extern bool EnumWindows(EnumProc proc, IntPtr param);
    [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumProc proc, IntPtr param);
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window, out uint process);
    [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
    [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window, out Rect rect);
    [DllImport("user32.dll")] static extern bool GetClientRect(IntPtr window, out Rect rect);
    [DllImport("user32.dll")] static extern bool ClientToScreen(IntPtr window, ref Pt point);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)] static extern int GetClassName(IntPtr window, StringBuilder text, int size);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern IntPtr SendMessageTimeout(IntPtr window, uint message, IntPtr w, StringBuilder l, uint flags, uint ms, out IntPtr result);
    [DllImport("user32.dll")] static extern bool PostMessage(IntPtr window, uint message, IntPtr w, IntPtr l);
    [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr window, IntPtr after, int x, int y, int w, int h, uint flags);
    [DllImport("user32.dll")] static extern bool IsHungAppWindow(IntPtr window);
    [DllImport("user32.dll")] static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(Pt point);
    [DllImport("user32.dll")] static extern void mouse_event(uint flags, int x, int y, uint data, IntPtr extra);
    [DllImport("user32.dll")] static extern uint SendInput(uint count, Input[] inputs, int size);
    [DllImport("user32.dll")] static extern uint MapVirtualKey(uint code, uint type);
    [DllImport("user32.dll")] static extern IntPtr GetMenu(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr GetSubMenu(IntPtr menu, int position);
    [DllImport("user32.dll")] static extern uint GetMenuItemID(IntPtr menu, int position);
    [DllImport("kernel32.dll")] static extern uint GetACP();
    [DllImport("kernel32.dll")] static extern uint SetThreadExecutionState(uint flags);

    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window, IntPtr dc, uint flags);
    [DllImport("user32.dll")] static extern bool AttachThreadInput(uint from, uint to, bool attach);
    [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr window);
    [DllImport("user32.dll")] static extern IntPtr OpenInputDesktop(uint flags, bool inherit, uint access);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr desktop);
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern bool GetUserObjectInformation(IntPtr handle, int index, StringBuilder text, int size, out int needed);
    [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
    [DllImport("kernel32.dll")] static extern IntPtr GetStdHandle(int which);
    [DllImport("kernel32.dll")] static extern bool SetConsoleMode(IntPtr handle, uint mode);

    [DllImport("user32.dll")] static extern IntPtr RealChildWindowFromPoint(IntPtr parent, Pt point);
    [DllImport("user32.dll")] static extern bool ScreenToClient(IntPtr window, ref Pt point);

    static string shared, local;
    static List<string> shots = new List<string>();
    static Process game;
    static StringBuilder log;

    public static void Run(string sharedFolder, string localFolder)
    {
        shared = sharedFolder;
        local = localFolder;
        string commands = Path.Combine(shared, "cmd"), output = Path.Combine(shared, "out");
        Directory.CreateDirectory(commands);
        Directory.CreateDirectory(output);
        // Without QuickEdit, so that a click in this window cannot pause us.
        SetConsoleMode(GetStdHandle(-10), 0x87);
        CloseLeftovers();
        Console.WriteLine("Copying the games to " + local);
        CopyTree(Path.Combine(shared, "goc"), Path.Combine(local, "goc"));
        CopyTree(Path.Combine(shared, "moi"), Path.Combine(local, "moi"));
        SetThreadExecutionState(0x80000003);  // keep the screen on and unlocked
        File.WriteAllText(Path.Combine(output, "ready.txt"), DateTime.Now.ToString("s"));
        Console.WriteLine("Ready. Waiting for commands. Close this window to stop.");
        string previous = null;
        while (true)
        {
            string name = null;
            string[] lines = null;
            Shared(delegate
            {
                string[] files = Directory.GetFiles(commands, "*.txt");
                Array.Sort(files, StringComparer.Ordinal);
                if (files.Length == 0) return;
                lines = File.ReadAllLines(files[0], Encoding.UTF8);
                File.Delete(files[0]);
                name = Path.GetFileNameWithoutExtension(files[0]);
            });
            if (name == null || name == previous) { Thread.Sleep(500); continue; }
            previous = name;
            log = new StringBuilder();
            foreach (string raw in lines)
            {
                string line = raw.Trim();
                if (line.Length == 0) continue;
                Print("> " + line);
                try { Execute(line, output); }
                catch (Exception e) { Print("ERROR " + e.Message); break; }  // the rest depends on it
            }
            // Copied last, because the shared drive is slow while a game redraws.
            foreach (string shot in shots)
            {
                string source = shot;
                Shared(delegate { File.Copy(source, Path.Combine(output, Path.GetFileName(source)), true); });
            }
            shots.Clear();
            log.AppendLine("END");  // tells the reader that the file is complete
            Shared(delegate { File.WriteAllText(Path.Combine(output, name + ".log"), log.ToString(), Encoding.UTF8); });
        }
    }

    delegate void Work();

    // The shared drive goes away while Remote Desktop reconnects.
    static void Shared(Work work)
    {
        while (true)
            try { work(); return; }
            catch (Exception e)
            {
                Console.WriteLine("shared folder: " + e.Message);
                Thread.Sleep(2000);
            }
    }

    // Games that an earlier run of this script left open.
    static void CloseLeftovers()
    {
        foreach (string name in new string[] { "D4s", "kawai" })
            foreach (Process process in Process.GetProcessesByName(name))
                try
                {
                    if (!process.MainModule.FileName.StartsWith(local, StringComparison.OrdinalIgnoreCase)) continue;
                    process.Kill();
                    process.WaitForExit();
                    Console.WriteLine("Closed " + name + " of an earlier run");
                }
                catch (Exception e) { Console.WriteLine(name + ": " + e.Message); }
    }

    // "Default" in normal use; something else, or an error, when locked.
    static string InputDesktop()
    {
        IntPtr desktop = OpenInputDesktop(0, false, 1);
        if (desktop == IntPtr.Zero) return "not accessible (locked?)";
        StringBuilder name = new StringBuilder(256);
        int needed;
        GetUserObjectInformation(desktop, 2, name, name.Capacity * 2, out needed);
        CloseDesktop(desktop);
        return name.ToString();
    }

    static void Execute(string line, string output)
    {
        string verb = line.Split(' ')[0], rest = line.Substring(verb.Length).Trim();
        string[] args = rest.Split(new char[] { ' ' }, StringSplitOptions.RemoveEmptyEntries);
        switch (verb)
        {
            case "info": Info(); break;
            case "desktop":
                Print("input desktop " + InputDesktop() + ", screen " + System.Windows.Forms.SystemInformation.VirtualScreen +
                      ", in front " + ClassOf(GetForegroundWindow()));
                break;
            case "launch": Launch(args[0], rest.Substring(args[0].Length).Trim(), output); break;
            case "close": CloseGame(); break;
            case "windows": ListWindows(); break;
            case "shot": Shot(SafeName(args[0])); break;
            case "post": Post(int.Parse(args[0]), int.Parse(args[1]), args.Length > 2 ? args[2] : "left"); break;
            case "pair": Pair(int.Parse(args[0]), int.Parse(args[1]), int.Parse(args[2]), int.Parse(args[3])); break;
            case "ok": PushButton(); break;
            case "chars": TypeIntoTextBox(rest); break;
            case "move": Move(int.Parse(args[0]), int.Parse(args[1])); break;
            case "click": Click(int.Parse(args[0]), int.Parse(args[1]), args.Length > 2 && args[2] == "right"); break;
            case "key": foreach (string key in args) PressKey(key); break;
            case "text": TypeText(rest); break;
            case "menu": Menu(int.Parse(args[0]), int.Parse(args[1])); break;
            case "wait": Thread.Sleep(int.Parse(args[0])); break;
            case "waitdialog": WaitDialog(int.Parse(args[0])); break;
            case "records": CopyRecords(output, args[0]); break;
            default: throw new Exception("unknown command");
        }
    }

    static void Print(string text)
    {
        string line = DateTime.Now.ToString("HH:mm:ss.fff") + " " + text;
        Console.WriteLine(line);
        log.AppendLine(line);
    }

    static string SafeName(string name)
    {
        if (!Regex.IsMatch(name, @"^[\w-]+$")) throw new Exception("bad name");
        return name;
    }

    static void CopyTree(string from, string to)
    {
        Directory.CreateDirectory(to);
        foreach (string file in Directory.GetFiles(from))
        {
            FileInfo source = new FileInfo(file), target = new FileInfo(Path.Combine(to, Path.GetFileName(file)));
            if (!target.Exists || target.Length != source.Length || target.LastWriteTimeUtc < source.LastWriteTimeUtc)
                source.CopyTo(target.FullName, true);
        }
        foreach (string folder in Directory.GetDirectories(from)) CopyTree(folder, Path.Combine(to, Path.GetFileName(folder)));
    }

    static void Info()
    {
        string windows = Environment.GetEnvironmentVariable("SystemRoot");
        Print("os " + Environment.OSVersion + ", " + (IntPtr.Size * 8) + "-bit, code page " + GetACP());
        using (Graphics g = Graphics.FromHwnd(IntPtr.Zero)) Print("dpi " + g.DpiX);
        Print("culture " + System.Globalization.CultureInfo.CurrentCulture.Name);
        foreach (string folder in new string[] { "SysWOW64", "System32" })
            Print(folder + " msvbvm50.dll " + File.Exists(Path.Combine(Path.Combine(windows, folder), "msvbvm50.dll")));
        foreach (string file in RecordFiles()) Print(file + " " + (File.Exists(file) ? new FileInfo(file).Length + " bytes" : "missing"));
    }

    static string[] RecordFiles()
    {
        string windows = Environment.GetEnvironmentVariable("SystemRoot");
        return new string[] {
            Environment.GetEnvironmentVariable("LOCALAPPDATA") + "\\VirtualStore" + windows.Substring(2) + "\\d4s.hst",
            windows + "\\d4s.hst",
            Path.Combine(local, "moi\\record.txt") };
    }

    static void CopyRecords(string output, string label)
    {
        string[] names = new string[] { "virtualstore.hst", "windows.hst", "record.txt" };
        string[] files = RecordFiles();
        for (int i = 0; i < files.Length; ++i)
        {
            Print(files[i] + " " + (File.Exists(files[i]) ? "copied" : "missing"));
            if (File.Exists(files[i])) File.Copy(files[i], Path.Combine(output, SafeName(label) + "_" + names[i]), true);
        }
    }

    // The Original writes over an older Record of this computer, so keep a copy.
    static void BackUpRecords()
    {
        string folder = Path.Combine(local, "backup");
        if (Directory.Exists(folder)) return;
        Directory.CreateDirectory(folder);
        string[] files = RecordFiles();
        for (int i = 0; i < 2; ++i)
            if (File.Exists(files[i])) File.Copy(files[i], Path.Combine(folder, i + "_d4s.hst"));
        Print("older Record backed up in " + folder);
    }

    static void Launch(string which, string arguments, string output)
    {
        if (game != null && !game.HasExited) throw new Exception("a game is already running");
        if (!Regex.IsMatch(arguments, @"^[\w -]*$")) throw new Exception("bad arguments");
        string exe;
        if (which == "goc") exe = "goc\\D4s.exe";
        else if (which == "moi") exe = "moi\\kawai.exe";
        else throw new Exception("goc or moi");
        BackUpRecords();
        ProcessStartInfo start = new ProcessStartInfo(Path.Combine(local, exe), arguments);
        start.WorkingDirectory = Path.GetDirectoryName(start.FileName);
        start.UseShellExecute = false;
        DateTime begin = DateTime.Now;
        game = Process.Start(start);
        for (int i = 0; i < 100 && !game.HasExited && Windows().Count == 0; ++i) Thread.Sleep(100);
        if (game.HasExited) throw new Exception("exited with code " + game.ExitCode);
        if (Windows().Count == 0) throw new Exception("no window after 10 s");
        Print("window after " + Milliseconds(begin) + " ms");
        while (!Responds(MainWindow()) && Milliseconds(begin) < 30000) Thread.Sleep(50);
        Print("responding after " + Milliseconds(begin) + " ms");
        Thread.Sleep(300);
        ListWindows();
    }

    static int Milliseconds(DateTime since) { return (int)(DateTime.Now - since).TotalMilliseconds; }

    static bool Responds(IntPtr window)
    {
        IntPtr ignored;
        return SendMessageTimeout(window, 0, IntPtr.Zero, null, 2, 1000, out ignored) != IntPtr.Zero;
    }

    static void CloseGame()
    {
        if (game == null || game.HasExited) { Print("not running"); return; }
        IntPtr main = MainWindow();
        Print("responds: " + Responds(main) + ", hung: " + IsHungAppWindow(main));
        PostMessage(main, 0x10, IntPtr.Zero, IntPtr.Zero);
        if (game.WaitForExit(5000)) Print("exit code " + game.ExitCode);
        else { Print("responds: " + Responds(main)); game.Kill(); Print("had to be killed"); }
    }

    static bool Owned(IntPtr window)
    {
        uint process;
        GetWindowThreadProcessId(window, out process);
        return game != null && process == game.Id;
    }

    static List<IntPtr> Windows()
    {
        List<IntPtr> result = new List<IntPtr>();
        EnumWindows(delegate(IntPtr window, IntPtr param)
        {
            Rect r;
            if (IsWindowVisible(window) && Owned(window) && GetWindowRect(window, out r) && r.Right > r.Left && r.Bottom > r.Top)
                result.Add(window);
            return true;
        }, IntPtr.Zero);
        return result;
    }

    // The game window is the largest one.
    static IntPtr MainWindow()
    {
        IntPtr best = IntPtr.Zero;
        int area = 0;
        foreach (IntPtr window in Windows())
        {
            Rect r;
            GetWindowRect(window, out r);
            int size = (r.Right - r.Left) * (r.Bottom - r.Top);
            if (size > area) { area = size; best = window; }
        }
        if (best == IntPtr.Zero) throw new Exception("the game has no window");
        return best;
    }

    static string ClassOf(IntPtr window)
    {
        StringBuilder text = new StringBuilder(256);
        GetClassName(window, text, text.Capacity);
        return text.ToString();
    }

    static string Describe(IntPtr window)
    {
        Rect r;
        IntPtr ignored;
        StringBuilder text = new StringBuilder(1024);
        GetWindowRect(window, out r);
        SendMessageTimeout(window, 0x0D, new IntPtr(text.Capacity), text, 2, 1000, out ignored);
        return ClassOf(window) + " (" + r.Left + "," + r.Top + ")-(" + r.Right + "," + r.Bottom + ") \"" +
               text.ToString().Replace("\r", "").Replace("\n", "\\n") + "\"";
    }

    static void ListWindows()
    {
        IntPtr main = MainWindow();
        foreach (IntPtr window in Windows())
        {
            Print("window " + Describe(window));
            if (window == main)
            {
                Rect client;
                Pt origin = new Pt();
                GetClientRect(window, out client);
                ClientToScreen(window, ref origin);
                Print("  main, client " + client.Right + "x" + client.Bottom + " at (" + origin.X + "," + origin.Y + ")");
            }
            EnumChildWindows(window, delegate(IntPtr child, IntPtr param)
            {
                if (IsWindowVisible(child)) Print("  child " + Describe(child));
                return true;
            }, IntPtr.Zero);
        }
    }

    static IntPtr Front()
    {
        IntPtr main = MainWindow();
        if (!Owned(GetForegroundWindow()))
        {
            SetWindowPos(main, new IntPtr(-1), 0, 0, 0, 0, 0x13);  // topmost, not moved, not activated
            uint ignored, self = GetCurrentThreadId(), other = GetWindowThreadProcessId(GetForegroundWindow(), out ignored);
            AttachThreadInput(self, other, true);
            BringWindowToTop(main);
            SetForegroundWindow(main);
            AttachThreadInput(self, other, false);
            Thread.Sleep(150);
        }
        return main;
    }

    // Captures only the windows of the game, even when the screen is hidden.
    static void Shot(string name)
    {
        string folder = Path.Combine(local, "shots");
        Directory.CreateDirectory(folder);
        string path = Path.Combine(folder, name + ".png");
        List<IntPtr> windows = Windows();
        windows.Reverse();  // from back to front
        Rectangle area = Rectangle.Empty;
        foreach (IntPtr window in windows)
            area = area.IsEmpty ? Bounds(window) : Rectangle.Union(area, Bounds(window));
        using (Bitmap bitmap = new Bitmap(area.Width, area.Height, PixelFormat.Format24bppRgb))
        {
            using (Graphics g = Graphics.FromImage(bitmap))
            {
                bool done = false;
                if (InputDesktop() == "Default")
                    try
                    {
                        Front();
                        g.CopyFromScreen(area.Location, Point.Empty, area.Size);
                        done = true;
                    }
                    catch (Exception) { }
                if (!done)
                {
                    Print("screen hidden; the windows draw themselves");
                    foreach (IntPtr window in windows) Paint(g, window, area.Location);
                }
            }
            bitmap.Save(path, ImageFormat.Png);
        }
        shots.Add(path);
        Print("area " + area);
    }

    static Rectangle Bounds(IntPtr window)
    {
        Rect r;
        GetWindowRect(window, out r);
        return Rectangle.FromLTRB(r.Left, r.Top, r.Right, r.Bottom);
    }

    // Sends mouse messages straight to the window, without the real pointer.
    static void Post(int x, int y, string button)
    {
        IntPtr main = MainWindow();
        Pt point = new Pt();
        point.X = x;
        point.Y = y;
        IntPtr target = RealChildWindowFromPoint(main, point);
        if (target == IntPtr.Zero) target = main;
        ClientToScreen(main, ref point);
        ScreenToClient(target, ref point);
        IntPtr position = new IntPtr(point.Y << 16 | point.X);
        if (button == "move") { PostMessage(target, 0x200, IntPtr.Zero, position); return; }
        bool right = button == "right";
        PostMessage(target, right ? 0x204u : 0x201u, new IntPtr(right ? 2 : 1), position);
        PostMessage(target, right ? 0x205u : 0x202u, IntPtr.Zero, position);
    }

    // What a part of the client area looks like, as a number.
    static int Look(Rectangle part)
    {
        IntPtr main = MainWindow();
        Rectangle bounds = Bounds(main);
        Pt origin = new Pt();
        ClientToScreen(main, ref origin);
        part.Offset(origin.X, origin.Y);
        using (Bitmap bitmap = new Bitmap(part.Width, part.Height, PixelFormat.Format24bppRgb))
        {
            using (Graphics g = Graphics.FromImage(bitmap)) Paint(g, main, part.Location);
            int hash = 17;
            for (int y = 0; y < part.Height; y += 2)
                for (int x = 0; x < part.Width; x += 2) hash = unchecked(hash * 31 + bitmap.GetPixel(x, y).ToArgb());
            return hash;
        }
    }

    static bool Changes(Rectangle part, int before, int milliseconds)
    {
        DateTime begin = DateTime.Now;
        while (Milliseconds(begin) < milliseconds)
        {
            if (Look(part) != before) return true;
            Thread.Sleep(15);
        }
        return false;
    }

    // Matches two tiles and waits until the score shows it.
    static void Pair(int x1, int y1, int x2, int y2)
    {
        Rectangle score = new Rectangle(680, 10, 85, 25), tile = new Rectangle(x1 - 18, y1 - 22, 36, 44);
        for (int attempt = 1; attempt <= 3; ++attempt)
        {
            int scoreBefore = Look(score), tileBefore = Look(tile);
            Post(x1, y1, "left");
            if (Changes(tile, tileBefore, 1500))
            {
                Post(x2, y2, "left");
                if (Changes(score, scoreBefore, 2500)) { Thread.Sleep(60); return; }
            }
            Print("attempt " + attempt + " had no effect");
            Post(x1, y1, "right");
            Thread.Sleep(300);
        }
        throw new Exception("the pair does not match");
    }

    // Presses the only button of the dialog, or of the Record window.
    static void PushButton()
    {
        IntPtr main = MainWindow(), button = IntPtr.Zero;
        foreach (IntPtr window in Windows())
            if (window != main && button == IntPtr.Zero) button = Child(window, "Button");
        if (button == IntPtr.Zero) throw new Exception("no button");
        PostMessage(button, 0xF5, IntPtr.Zero, IntPtr.Zero);
        Thread.Sleep(400);
    }

    static IntPtr Child(IntPtr parent, string classEnd)
    {
        IntPtr found = IntPtr.Zero;
        EnumChildWindows(parent, delegate(IntPtr child, IntPtr param)
        {
            if (IsWindowVisible(child) && ClassOf(child).EndsWith(classEnd)) found = child;
            return found == IntPtr.Zero;
        }, IntPtr.Zero);
        return found;
    }

    // "<" stands for Backspace.
    static void TypeIntoTextBox(string text)
    {
        IntPtr main = MainWindow(), box = IntPtr.Zero;
        foreach (IntPtr window in Windows())
            if (window != main && box == IntPtr.Zero) box = Child(window, "TextBox");
        if (box == IntPtr.Zero) throw new Exception("no text box");
        foreach (char c in text)
        {
            PostMessage(box, 0x102, new IntPtr(c == '<' ? 8 : c), new IntPtr(1));
            Thread.Sleep(50);
        }
        Print("text box " + Describe(box));
    }

    static bool Paint(Graphics target, IntPtr window, Point origin)
    {
        Rect r;
        GetWindowRect(window, out r);
        using (Bitmap bitmap = new Bitmap(r.Right - r.Left, r.Bottom - r.Top, PixelFormat.Format24bppRgb))
        {
            bool done;
            using (Graphics g = Graphics.FromImage(bitmap))
            {
                IntPtr dc = g.GetHdc();
                done = PrintWindow(window, dc, 0);
                g.ReleaseHdc(dc);
            }
            target.DrawImageUnscaled(bitmap, r.Left - origin.X, r.Top - origin.Y);
            return done;
        }
    }

    static Pt Move(int x, int y)
    {
        Pt point = new Pt();
        point.X = x;
        point.Y = y;
        ClientToScreen(Front(), ref point);
        if (!Owned(WindowFromPoint(point))) throw new Exception("another window covers this point");
        SetCursorPos(point.X, point.Y);
        mouse_event(1, 0, 0, 0, IntPtr.Zero);
        return point;
    }

    static void Click(int x, int y, bool right)
    {
        Move(x, y);
        Thread.Sleep(20);
        mouse_event(right ? 8u : 2u, 0, 0, 0, IntPtr.Zero);
        Thread.Sleep(20);
        mouse_event(right ? 16u : 4u, 0, 0, 0, IntPtr.Zero);
    }

    static void Send(ushort vk, ushort scan, uint flags)
    {
        Front();
        if (!Owned(GetForegroundWindow())) throw new Exception("the game is not in front");
        Input[] inputs = new Input[2];
        for (int i = 0; i < 2; ++i)
        {
            inputs[i].Type = 1;
            inputs[i].Key.Vk = vk;
            inputs[i].Key.Scan = scan;
            inputs[i].Key.Flags = flags | (i == 1 ? 2u : 0u);
        }
        if (SendInput(2, inputs, Marshal.SizeOf(typeof(Input))) != 2) throw new Exception("SendInput failed");
        Thread.Sleep(60);
    }

    static void PressKey(string key)
    {
        ushort vk;
        switch (key)
        {
            case "enter": vk = 0x0D; break;
            case "esc": vk = 0x1B; break;
            case "back": vk = 0x08; break;
            case "end": vk = 0x23; break;
            case "f11": vk = 0x7A; break;
            default:
                if (!Regex.IsMatch(key, "^[A-Z0-9]$")) throw new Exception("unknown key");
                vk = key[0];
                break;
        }
        Send(vk, (ushort)MapVirtualKey(vk, 0), 0);
    }

    static void TypeText(string text)
    {
        foreach (char c in text) Send(0, c, 4);  // KEYEVENTF_UNICODE
    }

    // Choose a menu item by position, counted from 0.
    static void Menu(int menu, int item)
    {
        IntPtr main = MainWindow();
        uint id = GetMenuItemID(GetSubMenu(GetMenu(main), menu), item);
        if (id == 0 || id == 0xFFFFFFFF) throw new Exception("no such menu item");
        PostMessage(main, 0x111, new IntPtr(id), IntPtr.Zero);
        Thread.Sleep(300);
    }

    static void WaitDialog(int milliseconds)
    {
        DateTime end = DateTime.Now.AddMilliseconds(milliseconds);
        while (DateTime.Now < end)
        {
            if (game.HasExited) throw new Exception("the game exited");
            foreach (IntPtr window in Windows())
                if (ClassOf(window) == "#32770") { Print("dialog " + Describe(window)); return; }
            Thread.Sleep(50);
        }
        throw new Exception("no dialog");
    }
}
