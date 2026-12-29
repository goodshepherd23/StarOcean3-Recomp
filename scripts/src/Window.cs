#if WINDOW
// The setup window: choose the two discs, watch the build, play.
using System;
using System.Drawing;
using System.IO;
using System.Threading;
using System.Windows.Forms;

class Window : Form {
    const string Name1 = "Star Ocean 3 Recomp";
    readonly Options options;
    readonly TextBox[] discs = { new TextBox(), new TextBox() };
    readonly Button[] choose = { new Button(), new Button() };
    readonly Label intro = new Label(), status = new Label();
    readonly ProgressBar bar = new ProgressBar();
    readonly TextBox details = new TextBox();
    readonly Button go = new Button();
    readonly LinkLabel textures = new LinkLabel(), logs = new LinkLabel();
    bool working, ready;

    public static int Run(string[] args) {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        Options o;
        try { o = Options.Read(args, Program.Root); }
        catch (Stop e) { Tell(e.Message); return e.Code; }
        if (!o.Prepare) {
            try { return Ended(Game.Play(o), o); }
            catch (Stop e) {
                // With arguments a launcher or shortcut started this: it gets the exit code, and the player the reason.
                if (args.Length > 0 || e.Code == 123) { Tell(e.Code == 120 || e.Code == 122 ? e.Message + "\n\nOr start StarOcean3.exe without anything behind it." : e.Message); return e.Code; }
                var w = new Window(o, e.Code);
                Application.Run(w);
                return 0;
            }
        }
        var setup = new Window(o, 120);
        if (setup.go.Enabled && o.Disc1 != "" && o.Disc2 != "") setup.Shown += (s, e) => setup.Build();
        Application.Run(setup);
        return setup.ready ? 0 : 1;
    }

    static int Ended(int code, Options o) {
        if (code != 0) Tell("The game ended with an error (code " + code + "). What it wrote is in\n" + Path.Combine(o.Data, @"logs\game.log"));
        return code;
    }

    static void Tell(string text) { MessageBox.Show(text, Name1, MessageBoxButtons.OK, MessageBoxIcon.Information); }

    Window(Options o, int why) {
        options = o;
        SuspendLayout();
        AutoScaleDimensions = new SizeF(96, 96);
        AutoScaleMode = AutoScaleMode.Dpi;
        Font = SystemFonts.MessageBoxFont;
        Text = Name1;
        ClientSize = new Size(640, 430);
        MinimumSize = new Size(560, 420);
        StartPosition = FormStartPosition.CenterScreen;

        intro.SetBounds(16, 14, 608, 54);
        intro.Text = why == 122 ? "This package was updated, so the game has to be built again. Your saves and settings are kept."
                   : why == 121 ? "One of your disc images is no longer where it was. Choose both again."
                   : "The game is built on your PC from your own two discs: USA versions, as .iso files. This takes about 15 minutes, needs an internet connection and about 5 GB of free space.";
        intro.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        Controls.Add(intro);
        for (int i = 0; i < 2; i++) {
            int n = i, y = 76 + 34 * i;
            var l = new Label { Text = "Disc " + (i + 1) };
            l.SetBounds(16, y + 4, 50, 20);
            discs[i].SetBounds(70, y, 444, 24);
            discs[i].ReadOnly = true;
            discs[i].AccessibleName = "Disc " + (i + 1);
            discs[i].Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
            choose[i].SetBounds(524, y - 1, 100, 27);
            choose[i].Text = "Choose...";
            choose[i].AccessibleName = "Choose disc " + (i + 1);
            choose[i].Anchor = AnchorStyles.Top | AnchorStyles.Right;
            choose[i].Click += (s, e) => Choose(n);
            Controls.Add(l); Controls.Add(choose[i]); Controls.Add(discs[i]);
        }
        go.SetBounds(16, 150, 140, 32);
        go.Click += (s, e) => { if (ready) Start(); else Build(); };
        status.SetBounds(168, 157, 456, 20);
        status.AutoEllipsis = true;
        status.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        bar.SetBounds(16, 192, 608, 18);
        bar.Maximum = 100;
        bar.Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right;
        details.SetBounds(16, 222, 608, 168);
        details.Multiline = true; details.ReadOnly = true; details.ScrollBars = ScrollBars.Vertical;
        details.AccessibleName = "Details";
        details.Anchor = AnchorStyles.Top | AnchorStyles.Bottom | AnchorStyles.Left | AnchorStyles.Right;
        textures.Text = "HD textures folder"; logs.Text = "Logs folder";
        textures.SetBounds(16, 400, 140, 20); logs.SetBounds(164, 400, 140, 20);
        textures.Anchor = logs.Anchor = AnchorStyles.Bottom | AnchorStyles.Left;
        textures.LinkClicked += (s, e) => Open("textures"); logs.LinkClicked += (s, e) => Open("logs");
        Controls.AddRange(new Control[] { go, status, bar, details, textures, logs });
        AcceptButton = go;

        var saved = Json.Read(Path.Combine(o.Data, "built.json"));
        string a = o.Disc1 != "" ? o.Disc1 : Json.Text(saved, "disc1"), b = o.Disc2 != "" ? o.Disc2 : Json.Text(saved, "disc2");
        if (File.Exists(a)) discs[0].Text = a;
        if (File.Exists(b)) discs[1].Text = b;
        ResumeLayout(false);
        PerformLayout();
        Refresh(why == 121 ? "" : null);
    }

    void Refresh(string text) {
        bool both = discs[0].Text != "" && discs[1].Text != "";
        go.Text = ready ? "Play" : "Set up";
        go.Enabled = !working && (ready || both);
        foreach (Button b in choose) b.Enabled = !working;
        if (text != null) status.Text = text;
        else status.Text = both ? "Ready to set up." : "Choose both discs.";
    }

    void Choose(int n) {
        using (var d = new OpenFileDialog { Title = "Disc " + (n + 1) + " of Star Ocean: Till the End of Time (USA)", Filter = "Disc images (*.iso)|*.iso", CheckFileExists = true }) {
            if (d.ShowDialog(this) != DialogResult.OK) return;
            int number = Number(d.FileName);
            if (number == 0) {
                Tell(d.FileName + "\n\nThis is not a disc of the USA version (SLUS-20488 and SLUS-20891) as a plain .iso file.");
                return;
            }
            ready = false;
            discs[number - 1].Text = d.FileName;   // the other disc of the two was meant: it goes where it belongs
            int other = 2 - number;
            if (discs[other].Text == "") {
                try {   // the other one is often in the same folder
                    foreach (string f in Directory.GetFiles(Path.GetDirectoryName(d.FileName), "*.iso"))
                        if (Number(f) == other + 1) { discs[other].Text = f; break; }
                } catch (Exception) { }
            }
            Refresh(null);
        }
    }

    static int Number(string file) { try { return Setup.DiscNumber(file); } catch (Exception) { return 0; } }

    void Build() {
        working = true;
        options.Disc1 = discs[0].Text; options.Disc2 = discs[1].Text;
        details.Clear();
        Refresh("Starting");
        var t = new Thread(() => {
            string error = null;
            try { new Setup(options, line => Post(() => Line(line))).Run(); } catch (Exception e) { error = e.Message; }
            Post(() => Finished(error));
        });
        t.IsBackground = true;
        t.Start();
    }

    void Post(Action what) { try { BeginInvoke(what); } catch (InvalidOperationException) { } }   // the window is closed already

    void Line(string line) {
        if (line.StartsWith("progress ") && line.Length > 14) {
            double at;
            if (double.TryParse(line.Substring(9, 4), System.Globalization.NumberStyles.Float, System.Globalization.CultureInfo.InvariantCulture, out at)) bar.Value = Math.Max(0, Math.Min(100, (int)(at * 100)));
            status.Text = line.Substring(14);
            return;
        }
        if (details.TextLength > 200000) details.Text = details.Text.Substring(100000);
        details.AppendText(line.Replace("\n", "\r\n") + "\r\n");
    }

    void Finished(string error) {
        working = false;
        ready = error == null;
        if (error != null) {
            Line("Setup failed: " + error);
            Refresh("Setup stopped. You can try again.");
            MessageBox.Show(this, error, Name1, MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
        else Refresh("Done. Have fun!");
        go.Focus();
    }

    void Start() {
        Hide();
        var t = new Thread(() => {   // the hidden window goes on answering Windows meanwhile
            int code = 0;
            string error = null;
            try { code = Game.Play(options); } catch (Stop e) { error = e.Message; }
            Post(() => {
                if (error != null) { Show(); Tell(error); }
                else { Ended(code, options); Close(); }
            });
        });
        t.IsBackground = true;
        t.Start();
    }

    void Open(string folder) {
        try {
            string path = Path.Combine(options.Data, folder);
            Directory.CreateDirectory(path);
            System.Diagnostics.Process.Start("explorer.exe", "\"" + path + "\"");
        } catch (Exception e) { Tell(e.Message); }
    }

    protected override void OnFormClosing(FormClosingEventArgs e) {
        if (working && e.CloseReason == CloseReason.UserClosing &&
            MessageBox.Show(this, "Setup is not finished. Stop it? Next time it goes on with what is there.", Name1, MessageBoxButtons.YesNo, MessageBoxIcon.Question) != DialogResult.Yes) e.Cancel = true;
        base.OnFormClosing(e);
    }
}
#endif
