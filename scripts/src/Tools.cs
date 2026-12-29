// The compiler and tools, each one official file with a pinned SHA-256: the same ones as in the engine's scripts\portable.ps1.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Linq;
using System.Net;
using System.Text;
using System.Threading;
using Microsoft.Win32;

class Tool {
    public string Name, Title, Url, Sha256, Top, Probe, Check;
    public long Size;
    public string[] Applets;   // one program, not a zip: each name becomes a copy of it (BusyBox works out what to do from its own name)
    public string File { get { return Url.Substring(Url.LastIndexOf('/') + 1); } }
    public string Mark { get { return Applets == null ? Sha256 : Sha256 + " " + string.Join(",", Applets); } }
}

class Tools {
    static readonly List<Tool> all = new List<Tool> {
        new Tool { Name = "llvm-mingw", Title = "llvm-mingw 20260908 (clang)", Size = 190677197,
            Url = "https://github.com/mstorsjo/llvm-mingw/releases/download/20260908/llvm-mingw-20260908-ucrt-x86_64.zip",
            Sha256 = "1bcf74d06b724aeecaa6412ca85f5b26fb1da770e7cdcefa9263c9c5c3ad34b6",
            Top = "llvm-mingw-20260908-ucrt-x86_64", Probe = @"bin\clang++.exe", Check = "--version" },
        new Tool { Name = "cmake", Title = "CMake 4.4.4", Size = 54400562,
            Url = "https://github.com/Kitware/CMake/releases/download/v4.4.4/cmake-4.4.4-windows-x86_64.zip",
            Sha256 = "bace36e94b31c68ab6fa295f26dfa11219e0701cf7c94b0284a7d1cb13dac536",
            Top = "cmake-4.4.4-windows-x86_64", Probe = @"bin\cmake.exe", Check = "--version" },
        new Tool { Name = "ninja", Title = "Ninja 1.13.2", Size = 291570,
            Url = "https://github.com/ninja-build/ninja/releases/download/v1.13.2/ninja-win.zip",
            Sha256 = "07fc8261b42b20e71d1720b39068c2e14ffcee6396b76fb7a795fb460b78dc65", Top = "", Probe = "ninja.exe", Check = "--version" },
        new Tool { Name = "python", Title = "Python 3.13.16", Size = 11439094,
            Url = "https://www.python.org/ftp/python/3.13.16/python-3.13.16-embed-amd64.zip",
            Sha256 = "97dae5274cc54867065e8d5a3226e48c35017ed332a0fdb0e27d5b5821961297", Top = "", Probe = "python.exe", Check = "-I --version" },
        new Tool { Name = "mingit", Title = "MinGit 2.56.0.2", Size = 39806486,
            Url = "https://github.com/git-for-windows/git/releases/download/v2.56.0.windows.2/MinGit-2.56.0.2-64-bit.zip",
            Sha256 = "da35e72aa21c005a5a0d298cfbae110bc1609a815730ea0dde84b01a1b3cd3be", Top = "", Probe = @"usr\bin\sh.exe", Check = "--version" },
        BusyBox()
    };

    // The Unicode build takes any file name but does not start on a Windows before 10 version 1903 (build 18362).
    static Tool BusyBox() {
        int build = 0;
        try { int.TryParse((string)Registry.GetValue(@"HKEY_LOCAL_MACHINE\SOFTWARE\Microsoft\Windows NT\CurrentVersion", "CurrentBuildNumber", "0"), out build); } catch (Exception) { }
        bool unicode = build >= 18362;
        return new Tool { Name = "busybox", Title = "BusyBox FRP-6075", Size = unicode ? 675840 : 719360,
            Url = "https://frippery.org/files/busybox/" + (unicode ? "busybox-w64u-FRP-6075-g169694ebd.exe" : "busybox-w64-FRP-6075-g169694ebd.exe"),
            Sha256 = unicode ? "6e263d154d8548d1eb936f65d1d8312c80df31c45974e48d6335e4dcc0f4f34c" : "07bb1e5b095b00d68a695481f9240879f33c5724b40aa2308f999d54ed78f075",
            Top = "", Probe = "busybox.exe", Check = "--help",
            Applets = new[] { "ln", "realpath", "sha256sum", "sha1sum", "md5sum", "cksum", "sleep", "tee", "stat", "seq", "nproc" } };
    }

    readonly string dir;
    readonly Action<string> say;
    readonly Action<double, string> step;   // 0 to 1 of this part
    readonly string byHand;                 // files the player saved by hand
    long done, total;

    public Tools(string dir, string byHand, Action<string> say, Action<double, string> step) { this.dir = dir; this.byHand = byHand; this.say = say; this.step = step; }

    string Marker(Tool t) { return Path.Combine(dir, t.Name, ".installed"); }
    bool Installed(Tool t) {
        return File.Exists(Marker(t)) && File.ReadAllText(Marker(t)).Trim() == t.Mark && File.Exists(Path.Combine(dir, t.Name, t.Probe));
    }

    public void Install() {
        List<Tool> todo = all.Where(t => !Installed(t)).ToList();
        total = Math.Max(1, todo.Sum(t => t.Size));
        string archives = Path.Combine(dir, "downloads");
        Directory.CreateDirectory(archives);
        foreach (Tool t in todo) {
            say(t.Title + ": " + (t.Size + 500000) / 1000000 + " MB");
            string file = Path.Combine(archives, t.File), target = Path.Combine(dir, t.Name), scratch = Path.Combine(dir, ".unpack");
            Fetch(t, file);
            done += t.Size;
            Paths.DeleteTree(scratch);
            Directory.CreateDirectory(scratch);
            string made = scratch;
            if (t.Applets != null) {
                foreach (string name in new[] { "busybox" }.Concat(t.Applets)) File.Copy(file, Path.Combine(scratch, name + ".exe"));
            }
            else {
                Show("unpacking " + t.Title);
                Unpack(file, scratch, 0);
                made = Path.Combine(scratch, t.Top);
            }
            if (!File.Exists(Path.Combine(made, t.Probe))) throw new Stop(t.File + " was unpacked, but " + t.Probe + " is not in it. A virus scanner may have taken it away.");
            // MinGit has bash as sh.exe only; the same program behaves as bash when it is called bash.
            if (t.Name == "mingit") File.Copy(Path.Combine(made, @"usr\bin\sh.exe"), Path.Combine(made, @"usr\bin\bash.exe"), true);
            Paths.DeleteTree(target);
            Paths.MoveTree(made, target);
            Paths.DeleteTree(scratch);
            Starts(t);
            File.WriteAllText(Marker(t), t.Mark);
            Paths.Retry(() => File.Delete(file));
        }
        if (!Directory.EnumerateFileSystemEntries(archives).Any()) Directory.Delete(archives);
    }

    void Starts(Tool t) {
        string exe = Path.Combine(dir, t.Name, t.Probe), what = "";
        try {
            var p = new ProcessStartInfo(exe, t.Check) { UseShellExecute = false, CreateNoWindow = true, RedirectStandardOutput = true, RedirectStandardError = true, RedirectStandardInput = true };
            using (Process run = Process.Start(p)) {
                run.StandardInput.Close();
                run.ErrorDataReceived += (s, e) => { };
                run.BeginErrorReadLine();
                run.StandardOutput.ReadToEnd();
                run.WaitForExit();
                if (run.ExitCode == 0) return;
                what = "exit code " + run.ExitCode;
            }
        } catch (System.ComponentModel.Win32Exception e) { what = e.Message; }
        throw new Stop(t.Title + " was unpacked but does not start (" + what + "): " + exe + "\nA virus scanner may be blocking it.");
    }

    void Show(string text) { step((double)done / total, text); }

    void Fetch(Tool t, string file) {
        for (int attempt = 1; ; attempt++) {
            string hand = Path.Combine(byHand, t.File);
            if (!File.Exists(file)) {
                if (attempt == 1 && File.Exists(hand)) { say("  using the file you saved by hand: " + hand); File.Copy(hand, file); }
                else {
                    try { Download(t.Url, file, t.Size, n => step((double)(done + n) / total, "downloading " + t.Title), say); }
                    catch (Stop e) {
                        throw new Stop(e.Message + "\nCheck the internet connection and run setup again; it goes on where it stopped." +
                            "\nTo get the file by hand: open " + t.Url + " in a browser, save it as " + t.File + " in the folder " + byHand + " and run setup again.");
                    }
                }
            }
            if (Paths.Hash(file).Equals(t.Sha256, StringComparison.OrdinalIgnoreCase)) return;
            File.Delete(file);
            if (attempt == 2) throw new Stop(t.File + " is not the file it should be (wrong SHA-256), so it was deleted and not used. A damaged download or a proxy that changes files can cause this. Run setup again.");
            say("  checksum does not match: downloading it once more");
        }
    }

    // Downloads to a file: five tries, each going on with what is there already. size 0: not known before.
    public static void Download(string url, string file, long size, Action<long> at, Action<string> say) {
        ServicePointManager.SecurityProtocol |= SecurityProtocolType.Tls12;
        for (int attempt = 1; ; attempt++) {
            try { Once(url, file, size, at); return; }
            catch (Exception e) {
                if (!(e is WebException || e is IOException)) throw;
                if (attempt == 5) throw new Stop("Could not download " + url + "\n" + e.Message);
                say("  " + e.Message);
                say("  trying again in 5 seconds (try " + (attempt + 1) + " of 5)");
                Thread.Sleep(5000);
            }
        }
    }

    static void Once(string url, string file, long size, Action<long> at) {
        string part = file + ".part";
        long have = File.Exists(part) ? new FileInfo(part).Length : 0;
        if (size == 0 || have > size) { File.Delete(part); have = 0; }
        if (size == 0 || have < size) {
            var request = (HttpWebRequest)WebRequest.Create(url);
            request.UserAgent = "star-ocean-3-recomp-setup";
            request.Proxy = WebRequest.GetSystemWebProxy();
            request.Proxy.Credentials = CredentialCache.DefaultCredentials;
            request.Timeout = request.ReadWriteTimeout = 60000;
            if (have > 0) request.AddRange(have);
            using (var response = (HttpWebResponse)request.GetResponse()) {
                bool goOn = have > 0 && response.StatusCode == HttpStatusCode.PartialContent;
                if (!goOn) have = 0;
                long want = size > 0 ? size : response.ContentLength;   // -1 when the server does not say
                using (Stream from = response.GetResponseStream())
                using (var to = new FileStream(part, goOn ? FileMode.Append : FileMode.Create, FileAccess.Write)) {
                    var b = new byte[1 << 17];
                    int n;
                    while ((n = from.Read(b, 0, b.Length)) > 0) { to.Write(b, 0, n); have += n; at(have); }
                }
                if (want > 0 && have < want) throw new IOException("The connection ended early (" + have + " of " + want + " bytes).");
            }
        }
        Paths.Retry(() => { File.Delete(file); File.Move(part, file); });
    }

    // Every file of a zip, without the first strip folders of its names. File times are not set: some drives refuse them.
    public static void Unpack(string zip, string into, int strip) {
        string root = Path.GetFullPath(into).TrimEnd('\\') + "\\";
        var made = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        using (ZipArchive archive = ZipFile.OpenRead(zip))
            foreach (ZipArchiveEntry entry in archive.Entries) {
                string name = string.Join("\\", entry.FullName.Split('/', '\\').Skip(strip));
                if (name == "" || name.EndsWith("\\")) continue;
                string path = Path.GetFullPath(root + name);
                if (!path.StartsWith(root, StringComparison.OrdinalIgnoreCase)) throw new Stop(zip + " holds a file outside its folder (" + entry.FullName + "); not unpacked.");
                string folder = Path.GetDirectoryName(path);
                if (made.Add(folder)) Directory.CreateDirectory(folder);
                using (Stream from = entry.Open())
                using (var to = new FileStream(path, FileMode.Create, FileAccess.Write, FileShare.None, 1 << 16)) from.CopyTo(to, 1 << 16);
            }
    }
}
