// Star Ocean 3 Recomp: builds the game from the player's two discs, and starts it.
// StarOcean3.cmd compiles these files with the C# compiler that is part of Windows (C# 5), twice: scripts\bin\so3.exe for launchers and the
// command line, and StarOcean3.exe with a window.
//   --prepare --disc1=<iso> --disc2=<iso>   build the game (Setup.cs)
//   --play, or nothing                      start the built game; without one, StarOcean3.exe shows the setup window
//   --data=<folder>                         build, saves, logs and HD textures (default: .\data)
// Exit codes: 0 fine, 1 setup failed, 2 wrong use, 120 not built yet, 121 a disc image is missing, 122 built by an older version of this
// package, 123 the game could not be started (see logs\launch.log), others: the game's own.
using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Runtime.Versioning;
using System.Text;
using System.Text.RegularExpressions;

[assembly: AssemblyTitle("Star Ocean 3 Recomp")]
[assembly: AssemblyDescription("Builds the game from your own two discs and starts it")]
[assembly: AssemblyCompany("goodshepherd23")]
[assembly: TargetFramework(".NETFramework,Version=v4.6.2")]   // long paths and today's TLS as on that version

// What stops a step and is told to the player as it is.
class Stop : Exception {
    public readonly int Code;
    public Stop(string text, int code = 1) : base(text) { Code = code; }
}

class Options {
    public bool Prepare;
    public string Disc1 = "", Disc2 = "", Data = "";
    public readonly List<string> Extra = new List<string>();

    public static Options Read(string[] args, string root) {
        var o = new Options();
        for (int i = 0; i < args.Length; i++) {
            Match m = Regex.Match(args[i], "^--(disc1|disc2|data)(=(.*))?$", RegexOptions.IgnoreCase | RegexOptions.Singleline);
            if (m.Success) {
                string value = m.Groups[2].Success ? m.Groups[3].Value : (++i < args.Length ? args[i] : "");
                value = value.Trim('"');
                switch (m.Groups[1].Value.ToLowerInvariant()) {
                    case "disc1": o.Disc1 = value; break;
                    case "disc2": o.Disc2 = value; break;
                    default: o.Data = value; break;
                }
            }
            else if (args[i] == "--prepare") o.Prepare = true;
            else if (args[i] != "--play") o.Extra.Add(args[i]);
        }
        if (o.Data == "") o.Data = Path.Combine(root, "data");
        foreach (string v in new[] { o.Data, o.Disc1, o.Disc2 })
            if (v.Contains("\"")) throw new Stop("A quoted folder or file name must not end with a backslash.", 2);
        try { o.Data = Path.GetFullPath(o.Data); } catch (Exception) { throw new Stop("Not a usable folder: " + o.Data, 2); }
        // The build tools read these characters as separators.
        if (o.Data.IndexOfAny(new[] { ';', '%', '[', ']' }) >= 0 || o.Data.StartsWith(@"\\"))
            throw new Stop("Cannot use the folder " + o.Data + " : it must be on a local drive and have none of ; % [ ] in its path.", 2);
        return o;
    }
}

static class Program {
    // The folder of StarOcean3.cmd.
    public static string Root;

    [STAThread]
    static int Main(string[] args) {
        string here = Path.GetDirectoryName(Assembly.GetExecutingAssembly().Location);
#if WINDOW
        Root = here;
        int code;
        if (Outdated(args, out code)) return code;
        return Window.Run(args);
#else
        Root = Path.GetDirectoryName(Path.GetDirectoryName(here));   // from scripts\bin
        if (Console.IsOutputRedirected)   // launchers read UTF-8
            Console.SetOut(new StreamWriter(Console.OpenStandardOutput(), new UTF8Encoding(false)) { AutoFlush = true });
        try {
            Options o = Options.Read(args, Root);
            if (!o.Prepare) return Game.Play(o);
            if (o.Disc1 == "" || o.Disc2 == "") throw new Stop("Usage: StarOcean3.cmd --prepare --disc1=\"<disc 1 .iso>\" --disc2=\"<disc 2 .iso>\"", 2);
            try { new Setup(o, Console.WriteLine).Run(); return 0; }
            catch (Exception e) { Console.WriteLine("Setup failed: " + e.Message); return 1; }
        }
        catch (Stop e) { Console.WriteLine(e.Message); return e.Code; }
#endif
    }

#if WINDOW
    // An update of the package brings new source files: StarOcean3.cmd then makes this program anew, which goes on with the same arguments.
    static bool Outdated(string[] args, out int code) {
        code = 0;
        try {
            string scripts = Path.Combine(Root, "scripts"), cmd = Path.Combine(Root, "StarOcean3.cmd");
            if (Environment.GetEnvironmentVariable("SO3_FRESH") != null || !File.Exists(cmd)) return false;
            if (Directory.GetFiles(Path.Combine(scripts, "src")).All(f => {
                string made = Path.Combine(scripts, @"bin\window.src", Path.GetFileName(f));   // copies of what it was made from
                return File.Exists(made) && File.ReadAllBytes(made).SequenceEqual(File.ReadAllBytes(f));
            })) return false;
            Environment.SetEnvironmentVariable("SO3_FRESH", "1");   // once is enough, however it ends
            Environment.SetEnvironmentVariable("SO3_MAKE", "1");
            var make = new ProcessStartInfo(Path.Combine(Environment.SystemDirectory, "cmd.exe"), "/d /s /c \"\"" + cmd + "\"\"") { WorkingDirectory = Root, UseShellExecute = false, CreateNoWindow = true };
            using (Process p = Process.Start(make)) { p.WaitForExit(); code = p.ExitCode; }
            Environment.SetEnvironmentVariable("SO3_MAKE", null);
            if (code != 0) return false;
            var again = new ProcessStartInfo(Path.Combine(Root, "StarOcean3.exe"), string.Join(" ", args.Select(Child.Quote))) { UseShellExecute = false };
            using (Process p = Process.Start(again)) {
                if (args.Length > 0) { p.WaitForExit(); code = p.ExitCode; }
            }
            return true;
        } catch (Exception) { return false; }   // this version still works
    }
#endif
}

static class Game {
    public static string Exe(string data) { return Path.Combine(data, @"engine\build\native-so3\ps2run.exe"); }

    // 0: ready to play, otherwise the exit code that says why not. discs: the ones given, or else those it was built from.
    public static int State(string data, ref string disc1, ref string disc2, out string why) {
        string builtFile = Path.Combine(data, "built.json"), stampFile = Path.Combine(data, @"engine\so3-stamp.txt");
        why = "";
        if (!File.Exists(builtFile) || !File.Exists(Exe(data))) { why = "The game is not built yet."; return 120; }
        if (!File.Exists(stampFile) || File.ReadAllText(stampFile).Trim() != Paths.Stamp(Program.Root)) {
            why = "This package was updated after the game was built. Run setup again (saves are kept).";
            return 122;
        }
        Dictionary<string, object> saved = Json.Read(builtFile);
        if (disc1 == "") disc1 = Json.Text(saved, "disc1");
        if (disc2 == "") disc2 = Json.Text(saved, "disc2");
        foreach (string d in new[] { disc1, disc2 })
            if (!File.Exists(d)) { why = "Disc image not found: " + d + "\nSet the game up again with both images."; return 121; }
        disc1 = Path.GetFullPath(disc1);   // the game starts in another folder
        disc2 = Path.GetFullPath(disc2);
        return 0;
    }

    public static int Play(Options o) {
        string data = o.Data;
        try { if (Directory.Exists(data)) data = Paths.Short(data); } catch (Exception) { }   // no short way: a built game starts from its own folder
        string why;
        int state = State(data, ref o.Disc1, ref o.Disc2, out why);
        if (state != 0) {
            if (state != 121) why += "\nStarOcean3.cmd --prepare --disc1=\"<disc 1 .iso>\" --disc2=\"<disc 2 .iso>\"";
            throw new Stop(why, state);
        }
        string engine = Path.Combine(data, "engine"), saves = Path.Combine(data, "saves"), logs = Path.Combine(data, "logs"), textures = Path.Combine(data, "textures");
        try {
            Directory.CreateDirectory(saves);
            Directory.CreateDirectory(logs);
            // HD textures made for PCSX2: whatever the player unpacks into this folder, subfolders included. PS2_TEX_PACK set by hand goes first.
            // The game must also start when the folder cannot be made or read.
            try {
                Directory.CreateDirectory(textures);
                if (string.IsNullOrEmpty(Environment.GetEnvironmentVariable("PS2_TEX_PACK")) && Directory.EnumerateFileSystemEntries(textures).Any())
                    Environment.SetEnvironmentVariable("PS2_TEX_PACK", textures);
            } catch (Exception) { }
            // keys.ini holds the controls and picture settings (F1 in the game changes them). The first line lets the engine add its commented
            // defaults; the second picks PCSX2's renderer.
            string keys = Path.Combine(saves, "keys.ini");
            try { if (!File.Exists(keys)) File.WriteAllText(keys, "# written by the app before the first start\r\nrenderer = pcsx2\r\n"); }
            catch (IOException) { if (!File.Exists(keys)) throw; }   // a second start at the same moment writes it
            var list = new List<string> { "--disc", o.Disc1, "--disc2", o.Disc2, "--window", "--game-dir", Path.Combine(engine, @"games\so3"),
                                          "--memcard", Path.Combine(saves, "StarOcean3.ps2"), "--no-record" };
            list.AddRange(o.Extra);
            using (var game = new Child(Exe(data), list, engine, Path.Combine(logs, "game-out.log"), Path.Combine(logs, "game.log"))) {
                game.Wait(-1);
                return game.ExitCode;
            }
        }
        catch (Exception e) {
            try { File.WriteAllText(Path.Combine(logs, "launch.log"), e.ToString()); } catch (Exception) { }
            throw new Stop("The game could not be started: " + e.Message, 123);
        }
    }
}
