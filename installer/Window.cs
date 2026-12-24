// SPDX-License-Identifier: GPL-3.0-or-later
// Redesigned installer UI matching Modmee's in-game F5 panel aesthetic:
// dark slate canvas (#0B0D12), left icon rail (#060709) with white pill + pink accent (#FF6B99),
// rounded cards (#141720), teal primary actions (#5CEDCC), and single-file embedded bundle support.
using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.IO;
using System.Linq;
using System.Windows.Forms;

[assembly: System.Reflection.AssemblyTitle("Modmee Character Editor Setup")]
[assembly: System.Reflection.AssemblyDescription("Single-file installer matching Modmee's in-game F5 panel UI. Source: https://github.com/Modmee/modmee-character-editor")]
[assembly: System.Reflection.AssemblyCompany("Modmee open source project")]
[assembly: System.Reflection.AssemblyCopyright("Copyright (C) Modmee contributors. License: GPL-3.0-or-later")]
[assembly: System.Reflection.AssemblyProduct("Modmee Character Editor")]
[assembly: System.Reflection.AssemblyInformationalVersion("0.42.4")]
[assembly: System.Reflection.AssemblyVersion("0.42.4.0")]
[assembly: System.Runtime.Versioning.TargetFramework(".NETFramework,Version=v4.8")]

namespace Modmee.Setup
{
    static class Theme
    {
        public static readonly Color Rail = Color.FromArgb(6, 7, 9);
        public static readonly Color Canvas = Color.FromArgb(11, 13, 18);
        public static readonly Color Card = Color.FromArgb(20, 23, 32);
        public static readonly Color CardHover = Color.FromArgb(28, 32, 44);
        public static readonly Color Border = Color.FromArgb(40, 45, 60);
        public static readonly Color Pink = Color.FromArgb(255, 107, 153);
        public static readonly Color Teal = Color.FromArgb(92, 237, 204);
        public static readonly Color Gold = Color.FromArgb(255, 204, 66);
        public static readonly Color Ink = Color.FromArgb(15, 16, 20);
        public static readonly Color White = Color.White;
        public static readonly Color Dim = Color.FromArgb(155, 162, 178);
        public static readonly Color Faint = Color.FromArgb(92, 99, 118);

        public static GraphicsPath Round(RectangleF r, float radius)
        {
            var p = new GraphicsPath();
            float d = radius * 2f;
            p.AddArc(r.X, r.Y, d, d, 180, 90);
            p.AddArc(r.Right - d, r.Y, d, d, 270, 90);
            p.AddArc(r.Right - d, r.Bottom - d, d, d, 0, 90);
            p.AddArc(r.X, r.Bottom - d, d, d, 90, 90);
            p.CloseFigure();
            return p;
        }
    }

    sealed class CardPanel : Panel
    {
        public CardPanel() { DoubleBuffered = true; BackColor = Theme.Canvas; }
        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            var r = new RectangleF(0.5f, 0.5f, Width - 1.5f, Height - 1.5f);
            using (var path = Theme.Round(r, 12))
            using (var fill = new SolidBrush(Theme.Card))
            using (var pen = new Pen(Theme.Border, 1f))
            {
                e.Graphics.FillPath(fill, path);
                e.Graphics.DrawPath(pen, path);
            }
        }
    }

    sealed class PillButton : Button
    {
        public Color FillColor = Theme.CardHover;
        public Color TextColor = Theme.White;
        public Color BorderColor = Theme.Border;
        bool hover;
        public PillButton()
        {
            SetStyle(ControlStyles.UserPaint | ControlStyles.AllPaintingInWmPaint | ControlStyles.OptimizedDoubleBuffer | ControlStyles.ResizeRedraw, true);
            Cursor = Cursors.Hand;
            Font = new Font("Segoe UI", 9.5f, FontStyle.Bold);
            FlatStyle = FlatStyle.Flat;
            FlatAppearance.BorderSize = 0;
        }
        protected override void OnMouseEnter(EventArgs e) { hover = true; Invalidate(); base.OnMouseEnter(e); }
        protected override void OnMouseLeave(EventArgs e) { hover = false; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnPaint(PaintEventArgs e)
        {
            e.Graphics.SmoothingMode = SmoothingMode.AntiAlias;
            e.Graphics.Clear(Parent != null ? Parent.BackColor : Theme.Canvas);
            var r = new RectangleF(1f, 1f, Width - 2.5f, Height - 2.5f);
            Color bg = !Enabled ? Color.FromArgb(24, 27, 36) : hover ? ControlPaint.Light(FillColor, 0.08f) : FillColor;
            Color fg = !Enabled ? Theme.Faint : TextColor;
            using (var path = Theme.Round(r, 10))
            using (var fill = new SolidBrush(bg))
            using (var pen = new Pen(Enabled ? BorderColor : Theme.Border, 1f))
            {
                e.Graphics.FillPath(fill, path);
                if (BorderColor != Color.Transparent) e.Graphics.DrawPath(pen, path);
            }
            TextRenderer.DrawText(e.Graphics, Text, Font, ClientRectangle, fg,
                TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter | TextFormatFlags.EndEllipsis);
        }
    }

    sealed class RailPanel : Panel
    {
        public int ActiveTab;
        public event Action<int> TabSelected;
        readonly string[] icons = { "\u2B07", "\uD83D\uDDBC", "\u2139" };
        readonly string[] labels = { "Install", "Pictures", "About" };
        int hover = -1;

        public RailPanel()
        {
            DoubleBuffered = true;
            BackColor = Theme.Rail;
            Width = 96;
        }
        protected override void OnMouseMove(MouseEventArgs e)
        {
            int idx = Hit(e.Y);
            if (idx != hover) { hover = idx; Cursor = idx >= 0 ? Cursors.Hand : Cursors.Default; Invalidate(); }
            base.OnMouseMove(e);
        }
        protected override void OnMouseLeave(EventArgs e) { hover = -1; Invalidate(); base.OnMouseLeave(e); }
        protected override void OnMouseClick(MouseEventArgs e)
        {
            int idx = Hit(e.Y);
            if (idx >= 0 && idx != ActiveTab) { ActiveTab = idx; Invalidate(); if (TabSelected != null) TabSelected(idx); }
            base.OnMouseClick(e);
        }
        int Hit(int y)
        {
            int top = 28;
            for (int i = 0; i < labels.Length; i++)
            {
                if (y >= top + i * 82 && y < top + (i + 1) * 82) return i;
            }
            return -1;
        }
        protected override void OnPaint(PaintEventArgs e)
        {
            var g = e.Graphics;
            g.SmoothingMode = SmoothingMode.AntiAlias;
            g.Clear(Theme.Rail);
            using (var line = new Pen(Color.FromArgb(18, 255, 255, 255), 1f))
                g.DrawLine(line, Width - 1, 0, Width - 1, Height);

            int top = 28;
            using (var iconFont = new Font("Segoe UI Emoji", 18f))
            using (var labelFont = new Font("Segoe UI", 8.5f, FontStyle.Bold))
            {
                for (int i = 0; i < labels.Length; i++)
                {
                    bool on = i == ActiveTab;
                    bool hov = i == hover && !on;
                    int y = top + i * 82;
                    if (on)
                    {
                        using (var p = Theme.Round(new RectangleF(10, y + 6, Width - 20, 68), 12))
                        using (var b = new SolidBrush(Theme.White))
                            g.FillPath(b, p);
                        using (var accent = Theme.Round(new RectangleF(0, y + 20, 4, 40), 2))
                        using (var b = new SolidBrush(Theme.Pink))
                            g.FillPath(b, accent);
                    }
                    else if (hov)
                    {
                        using (var p = Theme.Round(new RectangleF(10, y + 6, Width - 20, 68), 12))
                        using (var b = new SolidBrush(Color.FromArgb(24, 255, 255, 255)))
                            g.FillPath(b, p);
                    }
                    Color fg = on ? Theme.Ink : hov ? Theme.White : Theme.Dim;
                    TextRenderer.DrawText(g, icons[i], iconFont, new Rectangle(0, y + 12, Width, 36), fg,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
                    TextRenderer.DrawText(g, labels[i], labelFont, new Rectangle(4, y + 48, Width - 8, 20), fg,
                        TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
                }
            }
            using (var verFont = new Font("Segoe UI", 8f, FontStyle.Bold))
                TextRenderer.DrawText(g, "v0.42.4", verFont, new Rectangle(0, Height - 32, Width, 20), Theme.Faint,
                    TextFormatFlags.HorizontalCenter | TextFormatFlags.VerticalCenter);
        }
    }

    public sealed class Window : Form
    {
        readonly string packageDir;
        readonly RailPanel rail = new RailPanel();
        readonly Panel[] pages = new Panel[3];
        readonly ComboBox targets = new ComboBox();
        readonly TextBox visePath = new TextBox { ReadOnly = true, BorderStyle = BorderStyle.None, BackColor = Color.FromArgb(28, 32, 44), ForeColor = Theme.White };
        readonly Label statusLabel = new Label();
        readonly CheckBox chkVise = new CheckBox { Text = "Also update VISE to " + Installation.Upgrade, ForeColor = Theme.White, BackColor = Theme.Card, Enabled = false };
        readonly Label layoutLabel = new Label();
        readonly PillButton btnInstall = new PillButton { Text = "Install / Update", FillColor = Theme.Teal, TextColor = Theme.Ink, BorderColor = Color.Transparent };
        readonly PillButton btnUndo = new PillButton { Text = "Undo", FillColor = Theme.CardHover };
        readonly PillButton btnBrowseVise = new PillButton { Text = "Browse...", FillColor = Theme.CardHover };

        readonly TextBox gamePath = new TextBox { ReadOnly = true, BorderStyle = BorderStyle.None, BackColor = Color.FromArgb(28, 32, 44), ForeColor = Theme.White };
        readonly RadioButton modeStory = new RadioButton { Text = "Standard (~20 GB)  —  Story items only (faster, smaller)", Checked = true, ForeColor = Theme.White, BackColor = Theme.Card };
        readonly RadioButton modeNpc = new RadioButton { Text = "Extended (~40 GB)  —  Story + NPC items (more previews)", ForeColor = Theme.White, BackColor = Theme.Card };
        readonly PillButton btnBuildPics = new PillButton { Text = "Build Pictures", FillColor = Theme.Teal, TextColor = Theme.Ink, BorderColor = Color.Transparent };
        readonly PillButton btnBrowseGame = new PillButton { Text = "Browse...", FillColor = Theme.CardHover };
        readonly Label picStatus = new Label();

        readonly Label logLine = new Label();
        string lastBackup;
        bool busy;

        Installation Selected { get { return targets.SelectedItem as Installation; } }

        public Window(string initialFolder, string packageRoot)
        {
            packageDir = packageRoot;
            Text = "Modmee Character Editor  —  Setup";
            ClientSize = new Size(760, 490);
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            BackColor = Theme.Canvas;
            ForeColor = Theme.White;
            Font = new Font("Segoe UI", 9.5f);
            AllowDrop = true;

            try { Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath); } catch { }

            rail.Dock = DockStyle.Left;
            rail.TabSelected += ShowPage;
            Controls.Add(rail);

            // Top eyebrow + title bar
            var eyebrow = new Label { Text = "MODMEE CHARACTER EDITOR", ForeColor = Theme.Pink, Font = new Font("Segoe UI", 8.5f, FontStyle.Bold), Bounds = new Rectangle(122, 22, 340, 18) };
            var title = new Label { Text = "Setup & Updater", ForeColor = Theme.White, Font = new Font("Segoe UI", 21f, FontStyle.Bold), Bounds = new Rectangle(120, 38, 420, 40) };
            var badge = new Label { Text = EmbeddedBundle.HasEmbedded() ? "SINGLE-FILE" : "FOLDER PACKAGE", ForeColor = Theme.Teal, Font = new Font("Segoe UI", 8f, FontStyle.Bold), TextAlign = ContentAlignment.MiddleRight, Bounds = new Rectangle(560, 46, 172, 22) };
            Controls.AddRange(new Control[] { eyebrow, title, badge });

            // Bottom status strip (matches F5 single status line)
            var sep = new Panel { BackColor = Color.FromArgb(18, 255, 255, 255), Bounds = new Rectangle(96, 444, 664, 1) };
            logLine.Bounds = new Rectangle(122, 454, 616, 26);
            logLine.ForeColor = Theme.Dim;
            logLine.Font = new Font("Segoe UI", 9f);
            logLine.Text = "Ready. Drop a VISE folder anywhere on this window to select it.";
            Controls.AddRange(new Control[] { sep, logLine });

            pages[0] = BuildInstallPage();
            pages[1] = BuildPicturesPage();
            pages[2] = BuildAboutPage();
            for (int i = 0; i < 3; i++)
            {
                pages[i].Bounds = new Rectangle(120, 92, 616, 338);
                pages[i].BackColor = Theme.Canvas;
                pages[i].Visible = i == 0;
                Controls.Add(pages[i]);
            }

            DragEnter += (s, e) => { if (e.Data.GetDataPresent(DataFormats.FileDrop)) e.Effect = DragDropEffects.Copy; };
            DragDrop += (s, e) => { var list = e.Data.GetData(DataFormats.FileDrop) as string[]; if (list != null && list.Length > 0) Locate(list[0]); };

            if (String.IsNullOrEmpty(initialFolder))
            {
                foreach (var item in Installation.Nearby(AppDomain.CurrentDomain.BaseDirectory)) targets.Items.Add(item);
                ApplySelection(null);
            }
            else Locate(initialFolder);
        }

        Panel BuildInstallPage()
        {
            var p = new Panel();
            var card1 = new CardPanel { Bounds = new Rectangle(0, 0, 616, 152) };
            var h1 = new Label { Text = "VISE / RUNNER FOLDER", ForeColor = Theme.Dim, BackColor = Theme.Card, Font = new Font("Segoe UI", 8f, FontStyle.Bold), Bounds = new Rectangle(18, 14, 300, 18) };
            visePath.Bounds = new Rectangle(22, 42, 466, 24);
            targets.Bounds = new Rectangle(18, 38, 474, 28);
            targets.DropDownStyle = ComboBoxStyle.DropDownList;
            targets.BackColor = Color.FromArgb(28, 32, 44);
            targets.ForeColor = Theme.White;
            targets.SelectedIndexChanged += delegate { ApplySelection(null); };
            btnBrowseVise.Bounds = new Rectangle(504, 36, 94, 32);
            btnBrowseVise.Click += delegate {
                using (var d = new FolderBrowserDialog { Description = "Select your VISE or runner folder (containing vise_core.dll).", ShowNewFolderButton = false })
                    if (d.ShowDialog(this) == DialogResult.OK) Locate(d.SelectedPath);
            };
            statusLabel.Bounds = new Rectangle(18, 80, 580, 26);
            statusLabel.BackColor = Theme.Card;
            statusLabel.ForeColor = Theme.Dim;
            chkVise.Bounds = new Rectangle(20, 112, 576, 26);
            card1.Controls.AddRange(new Control[] { h1, visePath, targets, btnBrowseVise, statusLabel, chkVise });

            var card2 = new CardPanel { Bounds = new Rectangle(0, 166, 616, 108) };
            var h2 = new Label { Text = "CLEAN INSTALL LAYOUT", ForeColor = Theme.Dim, BackColor = Theme.Card, Font = new Font("Segoe UI", 8f, FontStyle.Bold), Bounds = new Rectangle(18, 14, 300, 18) };
            layoutLabel.Bounds = new Rectangle(18, 36, 580, 60);
            layoutLabel.BackColor = Theme.Card;
            layoutLabel.ForeColor = Theme.White;
            layoutLabel.Text =
                "plugins\\modmee.asi  —  hot-reloading loader (only .asi at root)\n" +
                "plugins\\Modmee\\     —  core DLLs, configs, logs, saves, sliders, pictures\n" +
                "Existing legacy files are auto-migrated safely on first launch.";
            card2.Controls.AddRange(new Control[] { h2, layoutLabel });

            btnInstall.Bounds = new Rectangle(0, 288, 220, 44);
            btnInstall.Click += delegate { RunInstall(false); };
            btnUndo.Bounds = new Rectangle(234, 288, 130, 44);
            btnUndo.Click += delegate { RunInstall(true); };

            p.Controls.AddRange(new Control[] { card1, card2, btnInstall, btnUndo });
            return p;
        }

        Panel BuildPicturesPage()
        {
            var p = new Panel();
            var card1 = new CardPanel { Bounds = new Rectangle(0, 0, 616, 112) };
            var h1 = new Label { Text = "GAME DATA FOLDER (packs.rpf + AppxManifest.xml)", ForeColor = Theme.Dim, BackColor = Theme.Card, Font = new Font("Segoe UI", 8f, FontStyle.Bold), Bounds = new Rectangle(18, 14, 420, 18) };
            gamePath.Bounds = new Rectangle(22, 44, 466, 24);
            btnBrowseGame.Bounds = new Rectangle(504, 38, 94, 32);
            btnBrowseGame.Click += delegate {
                using (var d = new FolderBrowserDialog { Description = "Choose game data folder containing packs.rpf and AppxManifest.xml", ShowNewFolderButton = false })
                    if (d.ShowDialog(this) == DialogResult.OK) gamePath.Text = d.SelectedPath;
            };
            picStatus.Bounds = new Rectangle(18, 78, 580, 22);
            picStatus.BackColor = Theme.Card;
            picStatus.ForeColor = Theme.Dim;
            picStatus.Text = "Output: plugins\\Modmee\\modmee_thumbs\\stock.msc";
            card1.Controls.AddRange(new Control[] { h1, gamePath, btnBrowseGame, picStatus });

            var card2 = new CardPanel { Bounds = new Rectangle(0, 126, 616, 132) };
            var h2 = new Label { Text = "PREVIEW PACK SIZE", ForeColor = Theme.Dim, BackColor = Theme.Card, Font = new Font("Segoe UI", 8f, FontStyle.Bold), Bounds = new Rectangle(18, 14, 300, 18) };
            modeStory.Bounds = new Rectangle(20, 44, 570, 28);
            modeNpc.Bounds = new Rectangle(20, 78, 570, 28);
            var hint = new Label { Text = "Runs locally with verified SixNG + Node + Three.js (192x192 + LRU cache). No game data is uploaded.", ForeColor = Theme.Faint, BackColor = Theme.Card, Bounds = new Rectangle(20, 106, 576, 18), Font = new Font("Segoe UI", 8.2f) };
            card2.Controls.AddRange(new Control[] { h2, modeStory, modeNpc, hint });

            btnBuildPics.Bounds = new Rectangle(0, 278, 220, 44);
            btnBuildPics.Click += delegate { RunPictures(); };
            p.Controls.AddRange(new Control[] { card1, card2, btnBuildPics });
            return p;
        }

        Panel BuildAboutPage()
        {
            var p = new Panel();
            var card = new CardPanel { Bounds = new Rectangle(0, 0, 616, 260) };
            var h = new Label { Text = "INCLUDED IN THIS BUILD (0.42.4 + CUSTOM)", ForeColor = Theme.Pink, BackColor = Theme.Card, Font = new Font("Segoe UI", 8.5f, FontStyle.Bold), Bounds = new Rectangle(18, 16, 480, 18) };
            var body = new Label
            {
                BackColor = Theme.Card,
                ForeColor = Theme.White,
                Bounds = new Rectangle(18, 44, 580, 198),
                Text =
                    "\u2022  Base: Modmee Character Editor 0.42.4 (smooth runtime, modmee_online.exe, eye retries)\n" +
                    "\u2022  Clean plugins\\Modmee\\ folder layout with automatic legacy migration\n" +
                    "\u2022  Look tab promoted under Character  |  Face & Body default copy mode\n" +
                    "\u2022  Dedicated Reset tab + Quick Undo  |  No per-tab Return to Defaults clutter\n" +
                    "\u2022  9 new working body sliders added (146 total) + additive Settings slider scanner\n" +
                    "\u2022  NPC preload queue (6-model prefetch) + live cached / remaining count\n" +
                    "\u2022  walk_motion=1 default + deduplicated Walk NPC list\n" +
                    "\u2022  Fast 192x192 LRU-cached picture renderer  |  Standard (~20 GB) or Extended (~40 GB)"
            };
            card.Controls.AddRange(new Control[] { h, body });
            p.Controls.Add(card);
            return p;
        }

        void ShowPage(int idx)
        {
            for (int i = 0; i < 3; i++) pages[i].Visible = i == idx;
            if (idx == 1 && String.IsNullOrEmpty(gamePath.Text) && Selected != null)
            {
                string found = Installation.AutoFindGame(Selected.Root);
                if (found != null)
                {
                    gamePath.Text = found;
                    picStatus.Text = "Auto-detected game folder. Output: plugins\\Modmee\\modmee_thumbs\\stock.msc";
                }
            }
        }

        void Locate(string folder)
        {
            targets.Items.Clear();
            string error = null;
            try { foreach (var item in Installation.Find(folder, out error)) targets.Items.Add(item); }
            catch (Exception e) { error = e.Message; }
            ApplySelection(error);
        }

        void ApplySelection(string error)
        {
            targets.SelectedIndex = targets.Items.Count == 1 ? 0 : -1;
            visePath.Visible = targets.Items.Count < 2;
            targets.Visible = targets.Items.Count >= 2;
            var sel = Selected;
            visePath.Text = sel == null ? "No installation selected" : sel.Root;
            btnInstall.Enabled = !busy && sel != null;
            btnBuildPics.Enabled = !busy && sel != null;
            btnUndo.Enabled = !busy && sel != null && lastBackup != null;
            if (error != null)
            {
                statusLabel.Text = error;
                statusLabel.ForeColor = Theme.Gold;
                chkVise.Enabled = false;
                chkVise.Checked = false;
                chkVise.Text = "Also update VISE to " + Installation.Upgrade;
            }
            else if (sel != null)
            {
                statusLabel.Text = sel.Kind + "  \u00B7  VISE " + sel.VersionText + "  \u00B7  " + sel.Note;
                statusLabel.ForeColor = Theme.Teal;
                chkVise.Enabled = !busy && sel.CanUpgrade;
                chkVise.Checked = sel.CanUpgrade;
                chkVise.Text = sel.CanUpgrade
                    ? "Also update VISE from " + sel.VersionText + " to " + Installation.Upgrade + " (bundled)"
                    : "VISE " + sel.VersionText + " — no runtime update needed";
                string g = Installation.AutoFindGame(sel.Root);
                if (g != null && String.IsNullOrEmpty(gamePath.Text)) gamePath.Text = g;
            }
            else
            {
                statusLabel.Text = "Select or drop your VISE / runner folder above.";
                statusLabel.ForeColor = Theme.Dim;
                chkVise.Enabled = false;
                chkVise.Checked = false;
                chkVise.Text = "Also update VISE to " + Installation.Upgrade;
            }
        }

        void RunInstall(bool restore)
        {
            var sel = Selected;
            if (sel == null || busy) return;
            try
            {
                var payload = new Payload(Path.Combine(packageDir, "payload"));
                var tx = new Transaction(payload, sel.Root);
                var config = restore ? null : LmbConfig.Inspect(new Installation(sel.Root));
                bool upgradeVise = !restore && sel.CanUpgrade && chkVise.Checked;
                string prompt = restore
                    ? "Restore the previous files from:\n\n" + lastBackup
                    : "Install Modmee Character Editor 0.42.4 into:\n\n" + sel.Root +
                      "\n\nmodmee.asi goes to plugins\\; all extra files go to plugins\\Modmee\\." +
                      (upgradeVise ? "\n\nAlso updates VISE from " + sel.VersionText + " to " + Installation.Upgrade + "." : "");
                if (config != null && !String.IsNullOrEmpty(config.Notice)) prompt += "\n\n" + config.Notice;
                if (MessageBox.Show(this, prompt, Text, MessageBoxButtons.OKCancel, MessageBoxIcon.Information) != DialogResult.OK)
                    return;

                busy = true;
                logLine.Text = restore ? "Restoring backup..." : "Installing Modmee 0.42.4...";
                Cursor = Cursors.WaitCursor;
                string result;
                if (restore)
                {
                    tx.Undo(lastBackup);
                    lastBackup = null;
                    result = "Previous installation restored.";
                }
                else
                {
                    string dir = tx.Install(upgradeVise, config);
                    if (dir != null) lastBackup = dir;
                    result = dir == null ? "Already up to date." : "Installed cleanly! Open F5 in free roam, or switch to the Pictures tab.";
                }
                logLine.Text = result;
                MessageBox.Show(this, result, Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception e)
            {
                logLine.Text = "Error: " + e.Message;
                MessageBox.Show(this, e.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
            }
            finally
            {
                busy = false;
                Cursor = Cursors.Default;
                ApplySelection(null);
            }
        }

        void RunPictures()
        {
            var sel = Selected;
            if (sel == null || busy) return;
            string folder = gamePath.Text.Trim();
            if (String.IsNullOrEmpty(folder) || !Directory.Exists(folder))
            {
                ShowPage(1);
                MessageBox.Show(this, "Choose your game data folder containing packs.rpf and AppxManifest.xml.", Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            bool includeNpc = modeNpc.Checked;
            if (MessageBox.Show(this,
                "Build " + (includeNpc ? "Extended (Story + NPC, ~40 GB)" : "Standard (Story, ~20 GB)") +
                " item pictures from:\n" + folder + "\n\nClose the game first. No game data is uploaded.",
                Text, MessageBoxButtons.OKCancel, MessageBoxIcon.Information, MessageBoxDefaultButton.Button2) != DialogResult.OK)
                return;
            using (var dialog = new Pictures(folder, sel.Root, packageDir, includeNpc))
                dialog.ShowDialog(this);
        }

        [STAThread]
        public static int Main(string[] args)
        {
            try
            {
                string pkg = EmbeddedBundle.ResolvePackageDir();
                if (args.Contains("--verify"))
                {
                    new Payload(Path.Combine(pkg, "payload")).Verify();
                    Pictures.Verify(Path.Combine(pkg, "previews"));
                    return 0;
                }
                Application.EnableVisualStyles();
                Application.SetCompatibleTextRenderingDefault(false);
                Application.Run(new Window(args.Length > 0 ? args[0] : null, pkg));
                return 0;
            }
            catch (Exception e)
            {
                if (args.Contains("--verify")) { Console.Error.WriteLine(e.Message); return 1; }
                MessageBox.Show(e.Message, "Modmee Character Editor Setup", MessageBoxButtons.OK, MessageBoxIcon.Error);
                return 1;
            }
        }
    }
}
