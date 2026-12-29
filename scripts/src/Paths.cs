using System;
using System.Collections;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using System.Security.Cryptography;
using System.Text;
using System.Threading;
using System.Web.Script.Serialization;
using Microsoft.Win32;

static class Paths {
    public static string Hash(string file) {
        using (var sha = SHA256.Create())
        using (var f = new FileStream(file, FileMode.Open, FileAccess.Read, FileShare.Read, 1 << 20))
            return BitConverter.ToString(sha.ComputeHash(f)).Replace("-", "");
    }

    public static string[] Patches(string root) {
        return Directory.GetFiles(Path.Combine(root, "patches"), "*.patch").OrderBy(p => p, StringComparer.OrdinalIgnoreCase).ToArray();
    }

    public static string Commit(string root) { return File.ReadAllText(Path.Combine(root, @"scripts\engine.txt")).Trim(); }

    // The engine commit and the hashes of .\patches: what a build was made from.
    public static string Stamp(string root) { return string.Join(" ", new[] { Commit(root) }.Concat(Patches(root).Select(Hash))); }

    static bool LongPaths() {
        try { return 1 == (int)Registry.GetValue(@"HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Control\FileSystem", "LongPathsEnabled", 0); }
        catch (Exception) { return false; }
    }

    // Does the link lead to the folder? A file made on one side must be seen on the other.
    static bool Leads(string link, string data) {
        string probe = "link-" + Process.GetCurrentProcess().Id + ".tmp";
        File.WriteAllText(Path.Combine(data, probe), "");
        try { return File.Exists(Path.Combine(link, probe)); } finally { File.Delete(Path.Combine(data, probe)); }
    }

    // The build tools stop at paths of 250 characters (CMake's objects, 126 below engine\) and Windows at 260 (unpacking the tools needs 144).
    // A launcher's folder can be too deep for that (Quiver's own is, with a user name of eight letters). Such a data folder is then used
    // through a link with a short name: the files stay where they are, only the way to them is shorter. Setup and start must get the same
    // answer. Returns the folder itself when it is short enough. Stops when no short way can be made and Windows still has its old limit.
    public static string Short(string data) {
        data = data.TrimEnd('\\');
        if (data.EndsWith(":")) return data + "\\";   // the top of a drive
        if (data.Length <= 70) return data;
        string id;
        using (var sha = SHA256.Create())
            id = BitConverter.ToString(sha.ComputeHash(Encoding.Unicode.GetBytes(data.ToLowerInvariant())), 0, 4).Replace("-", "").ToLowerInvariant();
        string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);   // empty when the folder cannot be reached
        // beside the user's other program data; at the top of the data folder's drive when that is too deep as well
        foreach (string folder in new[] { local == "" ? "" : Path.Combine(local, "SO3Recomp"), Path.Combine(Path.GetPathRoot(data), "SO3Recomp") }) {
            if (data.Length > 150) break;   // the compiler finds its own folder behind the link, and its headers need 106 more
            // an apostrophe (a user named O'Brien): Git's bash then goes back to the real folder
            if (folder == "" || folder.Length > 61 || folder.IndexOfAny(new[] { ';', '%', '[', ']', '\'' }) >= 0 || folder.StartsWith(@"\\")) continue;
            string link = Path.Combine(folder, id);
            try {
                Directory.CreateDirectory(data);
                Directory.CreateDirectory(folder);
                if (IsLink(link)) {
                    if (Leads(link, data)) return link;
                    Directory.Delete(link);   // only the link
                }
                if (Directory.Exists(link)) continue;   // someone's own folder
                var p = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, "cmd.exe"), "/d /s /c \"mklink /J \"" + link + "\" \"" + data + "\"\"") {
                    UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true };
                using (Process mk = Process.Start(p)) { mk.StandardOutput.ReadToEnd(); mk.WaitForExit(); }
                if (Leads(link, data)) return link;
            } catch (Exception) { }
        }
        if (data.Length <= 90 || LongPaths()) return data;
        throw new Stop("The game's folder is too deep for the build tools (Windows stops at 260 characters): " + data +
                       "\nPlease choose a shorter games folder in your launcher's settings, for example C:\\Games, and install the game again.");
    }

    public static bool IsLink(string path) {
        try { return (File.GetAttributes(path) & FileAttributes.ReparsePoint) != 0; } catch (IOException) { return false; }
    }

    // A virus scanner can hold a file just written for a moment.
    public static void Retry(Action what) {
        for (int i = 0; ; i++) {
            try { what(); return; }
            catch (Exception e) {
                if (i >= 20 || !(e is IOException || e is UnauthorizedAccessException) || e is DirectoryNotFoundException || e is FileNotFoundException) throw;
                Thread.Sleep(250);
            }
        }
    }

    // The build gives the player's disc image a second name (a hard link). Taking that away must also work when the image is write-protected,
    // and leave the image as it was: both names share that mark.
    public static void DeleteSecondName(string file, params string[] images) {
        if (!File.Exists(file)) return;
        FileAttributes was = File.GetAttributes(file);
        if ((was & FileAttributes.ReadOnly) == 0) { Retry(() => File.Delete(file)); return; }
        string[] marked = images.Where(i => i != "" && File.Exists(i) && (File.GetAttributes(i) & FileAttributes.ReadOnly) != 0).ToArray();
        File.SetAttributes(file, was & ~FileAttributes.ReadOnly);
        try { Retry(() => File.Delete(file)); }
        finally { foreach (string i in marked) File.SetAttributes(i, File.GetAttributes(i) | FileAttributes.ReadOnly); }
    }

    // A folder with all in it. Links in it are taken away, never followed.
    public static void DeleteTree(string path) {
        if (!Directory.Exists(path)) return;
        if (!IsLink(path)) {
            foreach (string f in Directory.GetFiles(path)) {
                string file = f;
                Retry(() => { if ((File.GetAttributes(file) & FileAttributes.ReadOnly) != 0) File.SetAttributes(file, FileAttributes.Normal); File.Delete(file); });
            }
            foreach (string d in Directory.GetDirectories(path)) DeleteTree(d);
        }
        Retry(() => Directory.Delete(path));
    }

    public static void MoveTree(string from, string to) { Retry(() => Directory.Move(from, to)); }   // all of it or nothing
}

static class Json {
    public static Dictionary<string, object> Read(string file) {
        try { return new JavaScriptSerializer().Deserialize<Dictionary<string, object>>(File.ReadAllText(file)) ?? new Dictionary<string, object>(); }
        catch (Exception) { return new Dictionary<string, object>(); }
    }
    public static string Text(Dictionary<string, object> d, string key) { object v; return d.TryGetValue(key, out v) && v is string ? (string)v : ""; }
    public static void Write(string file, Dictionary<string, object> d) { File.WriteAllText(file, new JavaScriptSerializer().Serialize(d)); }
}

// A program without a window of its own whose output goes straight into two files, so it goes on whatever happens here.
class Child : IDisposable {
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct StartupInfo {
        public int cb; public string r1, desktop, title; public int x, y, w, h, cw, ch, fill, flags; public short show, r2; public IntPtr r3, input, output, error;
    }
    [StructLayout(LayoutKind.Sequential)] struct ProcessInfo { public IntPtr process, thread; public int pid, tid; }
    [DllImport("kernel32", CharSet = CharSet.Unicode, SetLastError = true)]
    static extern bool CreateProcessW(string app, StringBuilder line, IntPtr pa, IntPtr ta, bool inherit, int flags, IntPtr env, string dir, ref StartupInfo si, out ProcessInfo pi);
    [DllImport("kernel32")] static extern bool CloseHandle(IntPtr h);
    [DllImport("kernel32")] static extern int WaitForSingleObject(IntPtr h, int ms);
    [DllImport("kernel32")] static extern bool GetExitCodeProcess(IntPtr h, out int code);
    [DllImport("kernel32")] static extern bool TerminateProcess(IntPtr h, int code);

    IntPtr process;

    public Child(string exe, IEnumerable<string> args, string dir, string outFile, string errFile) {
        const FileShare share = FileShare.ReadWrite | FileShare.Delete | FileShare.Inheritable;
        using (var none = new FileStream(Path.GetTempFileName(), FileMode.Open, FileAccess.Read, share, 1, FileOptions.DeleteOnClose))   // an empty input
        using (var o = new FileStream(outFile, FileMode.Create, FileAccess.Write, share))
        using (var e = new FileStream(errFile, FileMode.Create, FileAccess.Write, share)) {
            var si = new StartupInfo { flags = 0x100, input = none.SafeFileHandle.DangerousGetHandle(), output = o.SafeFileHandle.DangerousGetHandle(), error = e.SafeFileHandle.DangerousGetHandle() };
            si.cb = Marshal.SizeOf(si);
            ProcessInfo pi;
            var line = new StringBuilder(Quote(exe) + " " + string.Join(" ", args.Select(Quote)));
            const int noWindow = 0x08000000;
            if (!CreateProcessW(exe, line, IntPtr.Zero, IntPtr.Zero, true, noWindow, IntPtr.Zero, dir, ref si, out pi)) throw new Win32Exception();
            CloseHandle(pi.thread);
            process = pi.process;
        }
    }
    public bool Wait(int ms) { return WaitForSingleObject(process, ms) == 0; }
    public int ExitCode { get { int c; GetExitCodeProcess(process, out c); return c; } }
    public void Kill() { TerminateProcess(process, 1); Wait(10000); }
    public void Dispose() { if (process != IntPtr.Zero) CloseHandle(process); process = IntPtr.Zero; }

    // One argument as Windows programs take it apart again.
    public static string Quote(string a) {
        var s = new StringBuilder("\"");
        int slashes = 0;
        foreach (char c in a) {
            if (c == '\\') { slashes++; continue; }
            s.Append('\\', c == '"' ? slashes * 2 + 1 : slashes).Append(c);
            slashes = 0;
        }
        return s.Append('\\', slashes * 2).Append('"').ToString();
    }

    // From here on, all programs this one starts end with it: closing the setup window must not leave a compiler behind.
    [DllImport("kernel32")] static extern IntPtr CreateJobObjectW(IntPtr a, IntPtr name);
    [DllImport("kernel32")] static extern bool SetInformationJobObject(IntPtr job, int kind, byte[] info, int size);
    [DllImport("kernel32")] static extern bool AssignProcessToJobObject(IntPtr job, IntPtr process);
    static IntPtr job;
    public static void EndWithMe() {
        if (job != IntPtr.Zero) return;
        job = CreateJobObjectW(IntPtr.Zero, IntPtr.Zero);
        var info = new byte[IntPtr.Size == 8 ? 144 : 112];   // JOBOBJECT_EXTENDED_LIMIT_INFORMATION
        BitConverter.GetBytes(0x2000).CopyTo(info, 16);      // JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE
        SetInformationJobObject(job, 9, info, info.Length);
        AssignProcessToJobObject(job, Process.GetCurrentProcess().Handle);
    }
}
