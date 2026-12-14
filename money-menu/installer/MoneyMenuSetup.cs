using System;
using System.Collections;
using System.Collections.Generic;
using System.ComponentModel;
using System.Diagnostics;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Globalization;
using System.IO;
using System.Net;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;
using System.Windows.Forms;

namespace MoneyMenuSetup
{
    internal static class Program
    {
        [STAThread]
        private static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new SetupForm());
        }
    }

    internal sealed class SetupForm : Form
    {
        private const string Repository = "NaxloAi/Gta-Six-Cheat";
        private const string RequiredViceHookVersion = "0.9.0";
        private readonly bool offline;
        private readonly string bundledVersion;
        private readonly CityPanel backdrop;
        private readonly Panel card;
        private readonly Label title;
        private readonly Label subtitle;
        private readonly Label modeLabel;
        private readonly Label folderLabel;
        private readonly Label openKeyLabel;
        private readonly Label customWalletLabel;
        private readonly Label customBankLabel;
        private readonly Label settingsHintLabel;
        private readonly ComboBox openKeyBox;
        private readonly NumericUpDown customWalletAmountBox;
        private readonly NumericUpDown customBankAmountBox;
        private readonly Label statusLabel;
        private readonly Label footerLabel;
        private readonly TextBox folderBox;
        private readonly Button browseButton;
        private readonly Button installButton;
        private readonly Button removeButton;
        private readonly Button openModsButton;
        private readonly Button closeButton;
        private readonly Button englishButton;
        private readonly Button persianButton;
        private readonly Button aboutButton;
        private readonly ProgressBar progress;
        private readonly BackgroundWorker worker;
        private bool persian;
        private bool replaceRuntime;
        private string completedModsFolder;

        public SetupForm()
        {
#if OFFLINE_SETUP
            offline = true;
#else
            offline = false;
#endif
            bundledVersion = ReadEmbeddedText("MoneyMenuSetup.release-version.txt").Trim();
            if (String.IsNullOrEmpty(bundledVersion)) bundledVersion = "bundled release";

            Text = "MoneyMenu Setup";
            StartPosition = FormStartPosition.CenterScreen;
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            MinimizeBox = true;
            ClientSize = new Size(820, 610);
            BackColor = Color.FromArgb(10, 15, 28);
            Font = new Font("Segoe UI", 9.5f, FontStyle.Regular, GraphicsUnit.Point);
            Icon = SystemIcons.Application;

            backdrop = new CityPanel();
            backdrop.Dock = DockStyle.Fill;
            Controls.Add(backdrop);

            title = MakeLabel("MONEY MENU", 30f, FontStyle.Bold, Color.White);
            title.Location = new Point(34, 22);
            title.Size = new Size(520, 48);
            backdrop.Controls.Add(title);

            subtitle = MakeLabel("STORY MODE  /  VICEHOOK", 10f, FontStyle.Bold, Color.FromArgb(102, 237, 221));
            subtitle.Location = new Point(38, 68);
            subtitle.Size = new Size(560, 24);
            backdrop.Controls.Add(subtitle);

            englishButton = MakeButton("EN", Color.FromArgb(36, 54, 75), 74, 34);
            englishButton.Location = new Point(660, 28);
            englishButton.Click += delegate { SetLanguage(false); };
            backdrop.Controls.Add(englishButton);

            persianButton = MakeButton("فا", Color.FromArgb(36, 54, 75), 74, 34);
            persianButton.Location = new Point(740, 28);
            persianButton.Click += delegate { SetLanguage(true); };
            backdrop.Controls.Add(persianButton);

            card = new Panel();
            card.BackColor = Color.FromArgb(224, 17, 25, 42);
            card.Location = new Point(34, 112);
            card.Size = new Size(752, 438);
            card.BorderStyle = BorderStyle.FixedSingle;
            backdrop.Controls.Add(card);

            modeLabel = MakeLabel("", 11f, FontStyle.Bold, Color.FromArgb(123, 232, 216));
            modeLabel.Location = new Point(24, 20);
            modeLabel.Size = new Size(700, 30);
            card.Controls.Add(modeLabel);

            folderLabel = MakeLabel("VODKA folder", 10f, FontStyle.Bold, Color.WhiteSmoke);
            folderLabel.Location = new Point(26, 75);
            folderLabel.Size = new Size(680, 25);
            card.Controls.Add(folderLabel);

            folderBox = new TextBox();
            folderBox.Location = new Point(26, 106);
            folderBox.Size = new Size(520, 32);
            folderBox.Font = new Font("Segoe UI", 10f, FontStyle.Regular);
            folderBox.BackColor = Color.FromArgb(11, 18, 31);
            folderBox.ForeColor = Color.White;
            folderBox.BorderStyle = BorderStyle.FixedSingle;
            folderBox.TextChanged += delegate { RefreshStatus(); LoadSettingsForRoot(); };
            card.Controls.Add(folderBox);

            browseButton = MakeButton("Browse", Color.FromArgb(41, 65, 89), 148, 34);
            browseButton.Location = new Point(558, 105);
            browseButton.Click += BrowseFolder;
            card.Controls.Add(browseButton);

            openKeyLabel = MakeLabel("Menu open key", 9.5f, FontStyle.Bold, Color.WhiteSmoke);
            openKeyLabel.Location = new Point(26, 148);
            openKeyLabel.Size = new Size(190, 22);
            card.Controls.Add(openKeyLabel);

            customWalletLabel = MakeLabel("Custom wallet preset (max $20,000)", 9.5f, FontStyle.Bold, Color.WhiteSmoke);
            customWalletLabel.Location = new Point(240, 148);
            customWalletLabel.Size = new Size(210, 22);
            card.Controls.Add(customWalletLabel);

            customBankLabel = MakeLabel("Custom BuckMe preset (max $999,999,999)", 9.5f, FontStyle.Bold, Color.WhiteSmoke);
            customBankLabel.Location = new Point(465, 148);
            customBankLabel.Size = new Size(250, 22);
            card.Controls.Add(customBankLabel);

            openKeyBox = new ComboBox();
            openKeyBox.DropDownStyle = ComboBoxStyle.DropDownList;
            openKeyBox.Items.AddRange(new object[] {
                "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
                "INSERT", "HOME", "END", "PAGE UP", "PAGE DOWN"
            });
            openKeyBox.SelectedItem = "F1";
            openKeyBox.Location = new Point(26, 171);
            openKeyBox.Size = new Size(190, 30);
            openKeyBox.Font = new Font("Segoe UI", 10f, FontStyle.Regular);
            openKeyBox.BackColor = Color.FromArgb(11, 18, 31);
            openKeyBox.ForeColor = Color.White;
            card.Controls.Add(openKeyBox);

            customWalletAmountBox = new NumericUpDown();
            customWalletAmountBox.Minimum = 1;
            customWalletAmountBox.Maximum = 20000;
            customWalletAmountBox.Value = 7500;
            customWalletAmountBox.ThousandsSeparator = true;
            customWalletAmountBox.Location = new Point(240, 171);
            customWalletAmountBox.Size = new Size(190, 30);
            customWalletAmountBox.Font = new Font("Segoe UI", 10f, FontStyle.Regular);
            customWalletAmountBox.BackColor = Color.FromArgb(11, 18, 31);
            customWalletAmountBox.ForeColor = Color.White;
            card.Controls.Add(customWalletAmountBox);

            customBankAmountBox = new NumericUpDown();
            customBankAmountBox.Minimum = 1;
            customBankAmountBox.Maximum = 999999999;
            customBankAmountBox.Value = 2000000;
            customBankAmountBox.ThousandsSeparator = true;
            customBankAmountBox.Location = new Point(465, 171);
            customBankAmountBox.Size = new Size(250, 30);
            customBankAmountBox.Font = new Font("Segoe UI", 10f, FontStyle.Regular);
            customBankAmountBox.BackColor = Color.FromArgb(11, 18, 31);
            customBankAmountBox.ForeColor = Color.White;
            card.Controls.Add(customBankAmountBox);

            settingsHintLabel = MakeLabel("Install saves settings to MoneyMenu.ini. F1 is default; choose another key if VODKA uses it.", 8.5f, FontStyle.Regular, Color.FromArgb(142, 170, 188));
            settingsHintLabel.Location = new Point(27, 207);
            settingsHintLabel.Size = new Size(690, 22);
            card.Controls.Add(settingsHintLabel);

            statusLabel = MakeLabel("", 9.5f, FontStyle.Regular, Color.FromArgb(192, 209, 220));
            statusLabel.Location = new Point(27, 233);
            statusLabel.Size = new Size(690, 47);
            statusLabel.AutoEllipsis = true;
            card.Controls.Add(statusLabel);

            progress = new ProgressBar();
            progress.Location = new Point(26, 291);
            progress.Size = new Size(690, 13);
            progress.Style = ProgressBarStyle.Marquee;
            progress.MarqueeAnimationSpeed = 22;
            progress.Visible = false;
            card.Controls.Add(progress);

            aboutButton = MakeButton("About / licenses", Color.FromArgb(36, 54, 75), 178, 39);
            aboutButton.Location = new Point(26, 345);
            aboutButton.Click += ShowAbout;
            card.Controls.Add(aboutButton);

            removeButton = MakeButton("Remove MoneyMenu", Color.FromArgb(77, 42, 58), 190, 44);
            removeButton.Location = new Point(220, 340);
            removeButton.Click += RemovePlugin;
            card.Controls.Add(removeButton);

            installButton = MakeButton("Install", Color.FromArgb(7, 161, 150), 250, 48);
            installButton.Location = new Point(466, 337);
            installButton.Font = new Font("Segoe UI", 11f, FontStyle.Bold);
            installButton.Click += InstallPlugin;
            card.Controls.Add(installButton);

            footerLabel = MakeLabel("Installs only to VODKA\\mods. Original game files remain untouched.", 8.5f, FontStyle.Regular, Color.FromArgb(165, 180, 192));
            footerLabel.Location = new Point(38, 572);
            footerLabel.Size = new Size(520, 24);
            backdrop.Controls.Add(footerLabel);

            openModsButton = MakeButton("Open mods folder", Color.FromArgb(36, 54, 75), 170, 36);
            openModsButton.Location = new Point(588, 568);
            openModsButton.Visible = false;
            openModsButton.Click += OpenModsFolder;
            backdrop.Controls.Add(openModsButton);

            closeButton = MakeButton("Close", Color.FromArgb(36, 54, 75), 90, 36);
            closeButton.Location = new Point(700, 568);
            closeButton.Click += delegate { Close(); };
            backdrop.Controls.Add(closeButton);

            worker = new BackgroundWorker();
            worker.WorkerReportsProgress = true;
            worker.DoWork += DoInstall;
            worker.ProgressChanged += InstallProgress;
            worker.RunWorkerCompleted += InstallCompleted;

            string detected = FindVODKARoot();
            if (!String.IsNullOrEmpty(detected)) folderBox.Text = detected;
            SetLanguage(IsPersianCulture());
            RefreshStatus();
        }

        private Label MakeLabel(string text, float size, FontStyle style, Color color)
        {
            Label label = new Label();
            label.Text = text;
            label.Font = new Font("Segoe UI", size, style, GraphicsUnit.Point);
            label.ForeColor = color;
            label.BackColor = Color.Transparent;
            label.AutoSize = false;
            return label;
        }

        private Button MakeButton(string text, Color color, int width, int height)
        {
            Button button = new Button();
            button.Text = text;
            button.Size = new Size(width, height);
            button.FlatStyle = FlatStyle.Flat;
            button.FlatAppearance.BorderColor = Color.FromArgb(68, 104, 129);
            button.FlatAppearance.BorderSize = 1;
            button.FlatAppearance.MouseOverBackColor = Color.FromArgb(22, 109, 121);
            button.FlatAppearance.MouseDownBackColor = Color.FromArgb(4, 124, 120);
            button.BackColor = color;
            button.ForeColor = Color.White;
            button.Font = new Font("Segoe UI", 9f, FontStyle.Bold, GraphicsUnit.Point);
            button.Cursor = Cursors.Hand;
            return button;
        }

        private static bool IsPersianCulture()
        {
            try { return System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "fa"; }
            catch { return false; }
        }

        private string T(string english, string farsi)
        {
            return persian ? farsi : english;
        }

        private void SetLanguage(bool usePersian)
        {
            persian = usePersian;
            RightToLeft = persian ? RightToLeft.Yes : RightToLeft.No;
            RightToLeftLayout = persian;
            folderBox.RightToLeft = persian ? RightToLeft.Yes : RightToLeft.No;
            Font = new Font(persian ? "Tahoma" : "Segoe UI", 9.5f, FontStyle.Regular, GraphicsUnit.Point);
            title.Font = new Font(persian ? "Tahoma" : "Segoe UI", 28f, FontStyle.Bold, GraphicsUnit.Point);
            title.Text = "MONEY MENU";
            subtitle.Text = T("STORY MODE  /  VICEHOOK", "حالت داستانی  /  VICEHOOK");
            modeLabel.Text = offline
                ? T("OFFLINE INSTALLER  •  bundled " + bundledVersion, "نصب آفلاین  •  نسخهٔ همراه " + bundledVersion)
                : T("ONLINE INSTALLER  •  downloads the latest release", "نصب آنلاین  •  دریافت آخرین نسخهٔ انتشار");
            folderLabel.Text = T("Select the VODKA folder (the folder containing vodka.exe)", "پوشهٔ VODKA را انتخاب کنید (پوشه‌ای که vodka.exe در آن است)");
            openKeyLabel.Text = T("Menu open key", "کلید بازکردن منو");
            customWalletLabel.Text = T("Custom wallet preset (max $20,000)", "مبلغ سفارشی کیف پول (حداکثر $20,000)");
            customBankLabel.Text = T("Custom BuckMe preset (max $999,999,999)", "مبلغ سفارشی BuckMe (حداکثر $999,999,999)");
            settingsHintLabel.Text = T("Install saves settings to MoneyMenu.ini. F1 is default; choose another key if VODKA uses it.", "تنظیمات با نصب در MoneyMenu.ini ذخیره می‌شوند. کلید پیش‌فرض F1 است؛ اگر VODKA از آن استفاده می‌کند، کلید دیگری انتخاب کنید.");
            browseButton.Text = T("Browse…", "انتخاب پوشه…");
            installButton.Text = T("Install", "نصب");
            removeButton.Text = T("Remove MoneyMenu", "حذف MoneyMenu");
            aboutButton.Text = T("About / licenses", "درباره / مجوزها");
            openModsButton.Text = T("Open mods folder", "بازکردن پوشهٔ mods");
            closeButton.Text = T("Close", "بستن");
            footerLabel.Text = T("Writes only to VODKA\\mods. Game files are not changed.", "فقط در VODKA\\mods می‌نویسد؛ فایل‌های بازی تغییر نمی‌کنند.");
            englishButton.BackColor = persian ? Color.FromArgb(36, 54, 75) : Color.FromArgb(7, 115, 122);
            persianButton.BackColor = persian ? Color.FromArgb(7, 115, 122) : Color.FromArgb(36, 54, 75);
            RefreshStatus();
        }

        private void LoadSettingsForRoot()
        {
            if (openKeyBox == null || customWalletAmountBox == null || customBankAmountBox == null) return;
            string root = folderBox.Text.Trim().Trim('"');
            if (String.IsNullOrEmpty(root) || !File.Exists(Path.Combine(root, "vodka.exe"))) return;

            openKeyBox.SelectedItem = "F1";
            customWalletAmountBox.Value = 7500;
            customBankAmountBox.Value = 2000000;
            string path = Path.Combine(root, "mods", "MoneyMenu.ini");
            if (!File.Exists(path)) return;
            string[] lines;
            try { lines = File.ReadAllLines(path, Encoding.UTF8); }
            catch { return; }

            bool inSection = false;
            foreach (string rawLine in lines)
            {
                string line = rawLine.Trim();
                if (line.Length == 0 || line.StartsWith(";", StringComparison.Ordinal) || line.StartsWith("#", StringComparison.Ordinal)) continue;
                if (line.StartsWith("[", StringComparison.Ordinal) && line.EndsWith("]", StringComparison.Ordinal))
                {
                    inSection = String.Equals(line.Substring(1, line.Length - 2).Trim(), "MoneyMenu", StringComparison.OrdinalIgnoreCase);
                    continue;
                }
                if (!inSection) continue;
                int equals = line.IndexOf('=');
                if (equals <= 0) continue;
                string name = line.Substring(0, equals).Trim();
                string value = line.Substring(equals + 1).Trim();
                if (String.Equals(name, "OpenKey", StringComparison.OrdinalIgnoreCase))
                {
                    foreach (object choice in openKeyBox.Items)
                    {
                        if (String.Equals(Convert.ToString(choice), value, StringComparison.OrdinalIgnoreCase))
                        {
                            openKeyBox.SelectedItem = choice;
                            break;
                        }
                    }
                }
                else if (String.Equals(name, "CustomWalletAmount", StringComparison.OrdinalIgnoreCase))
                {
                    long amount;
                    if (Int64.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out amount) &&
                        amount >= 1 && amount <= 20000)
                        customWalletAmountBox.Value = amount;
                }
                else if (String.Equals(name, "CustomBankAmount", StringComparison.OrdinalIgnoreCase))
                {
                    long amount;
                    if (Int64.TryParse(value, NumberStyles.Integer, CultureInfo.InvariantCulture, out amount) &&
                        amount >= 1 && amount <= 999999999)
                        customBankAmountBox.Value = amount;
                }
            }
        }

        private void BrowseFolder(object sender, EventArgs e)
        {
            using (FolderBrowserDialog dialog = new FolderBrowserDialog())
            {
                dialog.Description = T("Choose the VODKA folder containing vodka.exe.", "پوشهٔ VODKA شامل vodka.exe را انتخاب کنید.");
                dialog.ShowNewFolderButton = false;
                if (Directory.Exists(folderBox.Text)) dialog.SelectedPath = folderBox.Text;
                if (dialog.ShowDialog(this) == DialogResult.OK) folderBox.Text = dialog.SelectedPath;
            }
        }

        private string FindVODKARoot()
        {
            List<string> candidates = new List<string>();
            candidates.Add(@"C:\VODKA");
            candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "VODKA"));
            candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86), "VODKA"));
            candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "VODKA"));
            candidates.Add(Path.Combine(AppDomain.CurrentDomain.BaseDirectory, "VODKA"));
            foreach (string path in candidates)
            {
                try { if (!String.IsNullOrEmpty(path) && File.Exists(Path.Combine(path, "vodka.exe"))) return path; }
                catch { }
            }
            return String.Empty;
        }

        private void RefreshStatus()
        {
            string root = folderBox.Text.Trim().Trim('"');
            string text;
            if (String.IsNullOrEmpty(root))
            {
                text = T("Choose your VODKA folder. The installer will look for an existing mods folder and create it if needed.", "پوشهٔ VODKA را انتخاب کنید؛ وجود پوشهٔ mods بررسی می‌شود و در صورت نیاز ساخته خواهد شد.");
            }
            else if (!File.Exists(Path.Combine(root, "vodka.exe")))
            {
                text = T("vodka.exe was not found here. Select the VODKA root folder, not the mods folder.", "vodka.exe در این مسیر پیدا نشد. پوشهٔ اصلی VODKA را انتخاب کنید، نه پوشهٔ mods.");
            }
            else
            {
                string mods = Path.Combine(root, "mods");
                if (!Directory.Exists(mods))
                    text = T("VODKA found. The mods folder is missing and will be created. ViceHook " + RequiredViceHookVersion + " will be installed if absent.", "VODKA پیدا شد. پوشهٔ mods در صورت نبود ساخته می‌شود؛ اگر ViceHook موجود نباشد نسخهٔ " + RequiredViceHookVersion + " نصب خواهد شد.");
                else if (!File.Exists(Path.Combine(mods, "ViceHook.dll")))
                    text = T("VODKA and mods found. ViceHook is missing; the bundled prerequisite will be installed.", "VODKA و mods پیدا شدند. ViceHook موجود نیست؛ پیش‌نیاز همراه نصب می‌شود.");
                else
                    text = T("VODKA, mods and ViceHook.dll found. Existing runtime will be preserved unless an update is needed.", "VODKA، پوشهٔ mods و ViceHook.dll پیدا شدند. runtime موجود حفظ می‌شود مگر به‌روزرسانی لازم باشد.");
            }
            statusLabel.Text = text;
            installButton.Enabled = !worker.IsBusy;
        }

        private void InstallPlugin(object sender, EventArgs e)
        {
            try
            {
                if (Process.GetProcessesByName("vodka").Length != 0)
                {
                    MessageBox.Show(this, T("Close VODKA before installing or updating files in its mods folder.", "پیش از نصب یا به‌روزرسانی فایل‌ها، VODKA را ببندید."), Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                    return;
                }
            }
            catch { }
            string root = folderBox.Text.Trim().Trim('"');
            if (String.IsNullOrEmpty(root) || !File.Exists(Path.Combine(root, "vodka.exe")))
            {
                MessageBox.Show(this, T("Select the VODKA root folder containing vodka.exe.", "پوشهٔ اصلی VODKA شامل vodka.exe را انتخاب کنید."), Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            string mods = Path.Combine(root, "mods");
            string viceHookPath = Path.Combine(mods, "ViceHook.dll");
            replaceRuntime = false;
            if (File.Exists(viceHookPath))
            {
                Version installed = GetFileVersion(viceHookPath);
                Version required = new Version(0, 9, 0);
                if (installed == null || installed < required)
                {
                    string current = installed == null ? T("unknown", "نامشخص") : installed.ToString();
                    DialogResult answer = MessageBox.Show(this,
                        T("ViceHook " + current + " is older than or cannot be verified against the required " + RequiredViceHookVersion + ". Replace it? A timestamped backup will be kept.",
                          "نسخهٔ ViceHook " + current + " قدیمی‌تر از " + RequiredViceHookVersion + " است یا قابل تشخیص نیست. جایگزین شود؟ نسخهٔ قبلی پشتیبان‌گیری می‌شود."),
                        Text, MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2);
                    if (answer != DialogResult.Yes) return;
                    replaceRuntime = true;
                }
            }
            if (File.Exists(Path.Combine(mods, "MoneyMenu.asi")))
            {
                DialogResult answer = MessageBox.Show(this,
                    T("MoneyMenu.asi already exists. Install the selected version and keep a timestamped backup?", "MoneyMenu.asi از قبل وجود دارد. نسخهٔ انتخابی نصب و نسخهٔ قبلی پشتیبان‌گیری شود؟"),
                    Text, MessageBoxButtons.YesNo, MessageBoxIcon.Question, MessageBoxDefaultButton.Button1);
                if (answer != DialogResult.Yes) return;
            }
            if (worker.IsBusy) return;
            installButton.Enabled = false;
            browseButton.Enabled = false;
            openKeyBox.Enabled = false;
            customWalletAmountBox.Enabled = false;
            customBankAmountBox.Enabled = false;
            progress.Visible = true;
            statusLabel.Text = T("Preparing installation…", "آماده‌سازی نصب…");
            worker.RunWorkerAsync(new InstallArguments(root, replaceRuntime,
                Convert.ToString(openKeyBox.SelectedItem), (long)customWalletAmountBox.Value,
                (long)customBankAmountBox.Value));
        }

        private void DoInstall(object sender, DoWorkEventArgs e)
        {
            InstallArguments args = (InstallArguments)e.Argument;
            BackgroundWorker background = (BackgroundWorker)sender;
            string mods = Path.Combine(args.Root, "mods");

            background.ReportProgress(10, T("Checking package…", "بررسی بسته…"));
            byte[] plugin;
            string pluginVersion;
            if (offline)
            {
                plugin = ReadEmbeddedBytes("MoneyMenuSetup.MoneyMenu.asi");
                string expected = ReadEmbeddedText("MoneyMenuSetup.MoneyMenu.asi.sha256");
                VerifySha256(plugin, expected);
                VerifyX64PE(plugin);
                pluginVersion = bundledVersion;
            }
            else
            {
                background.ReportProgress(25, T("Contacting GitHub for the latest stable release…", "دریافت آخرین نسخهٔ پایدار از GitHub…"));
                DownloadedRelease release = DownloadLatestRelease();
                plugin = release.Plugin;
                pluginVersion = release.Tag;
            }

            byte[] runtime = ReadEmbeddedBytes("MoneyMenuSetup.ViceHook.dll");
            string runtimeSha = ReadEmbeddedText("MoneyMenuSetup.ViceHook.dll.sha256");
            VerifySha256(runtime, runtimeSha);
            background.ReportProgress(65, T("Installing files into VODKA\\mods…", "نصب فایل‌ها در VODKA\\mods…"));
            Directory.CreateDirectory(mods);

            string runtimePath = Path.Combine(mods, "ViceHook.dll");
            if (!File.Exists(runtimePath) || args.ReplaceRuntime)
                WriteWithBackup(runtimePath, runtime);

            string settings = "[MoneyMenu]\r\n" +
                "OpenKey=" + args.OpenKey + "\r\n" +
                "CustomWalletAmount=" + args.CustomWalletAmount.ToString(CultureInfo.InvariantCulture) + "\r\n" +
                "CustomBankAmount=" + args.CustomBankAmount.ToString(CultureInfo.InvariantCulture) + "\r\n";
            WriteWithBackup(Path.Combine(mods, "MoneyMenu.ini"), Encoding.ASCII.GetBytes(settings));

            string pluginPath = Path.Combine(mods, "MoneyMenu.asi");
            WriteWithBackup(pluginPath, plugin);
            completedModsFolder = mods;
            e.Result = new InstallResult(pluginVersion, mods, args.OpenKey);
        }

        private void InstallProgress(object sender, ProgressChangedEventArgs e)
        {
            statusLabel.Text = (string)e.UserState;
            progress.Value = Math.Max(0, Math.Min(100, e.ProgressPercentage));
        }

        private void InstallCompleted(object sender, RunWorkerCompletedEventArgs e)
        {
            progress.Visible = false;
            browseButton.Enabled = true;
            openKeyBox.Enabled = true;
            customWalletAmountBox.Enabled = true;
            customBankAmountBox.Enabled = true;
            installButton.Enabled = true;
            if (e.Error != null)
            {
                statusLabel.Text = T("Installation failed. No game files were modified.", "نصب ناموفق بود. فایل‌های بازی تغییر نکردند.");
                MessageBox.Show(this, T("Installation failed:\r\n", "نصب ناموفق بود:\r\n") + e.Error.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
                return;
            }
            InstallResult result = (InstallResult)e.Result;
            statusLabel.Text = T("Installed " + result.Version + " to " + result.ModsFolder + " (open key: " + result.OpenKey + ")",
                                 "نسخهٔ " + result.Version + " در " + result.ModsFolder + " نصب شد (کلید بازکردن: " + result.OpenKey + ").");
            openModsButton.Visible = true;
            MessageBox.Show(this,
                T("MoneyMenu " + result.Version + " is installed. Open key: " + result.OpenKey + ". Your key and custom presets were saved in MoneyMenu.ini. Close and restart VODKA before launching offline Story Mode.",
                  "MoneyMenu نسخهٔ " + result.Version + " نصب شد. کلید بازکردن: " + result.OpenKey + ". کلید و presetهای سفارشی در MoneyMenu.ini ذخیره شدند. پیش از اجرای Story Mode آفلاین، VODKA را ببندید و دوباره اجرا کنید."),
                Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
        }

        private DownloadedRelease DownloadLatestRelease()
        {
            ServicePointManager.SecurityProtocol = (SecurityProtocolType)3072;
            string api = "https://api.github.com/repos/" + Repository + "/releases/latest";
            using (WebClient client = NewWebClient())
            {
                string json = client.DownloadString(api);
                JavaScriptSerializer serializer = new JavaScriptSerializer();
                Dictionary<string, object> release = serializer.DeserializeObject(json) as Dictionary<string, object>;
                if (release == null || !release.ContainsKey("tag_name") || !release.ContainsKey("assets"))
                    throw new InvalidOperationException(T("GitHub returned an invalid release response.", "پاسخ انتشار GitHub معتبر نیست."));
                string tag = Convert.ToString(release["tag_name"]);
                if (release.ContainsKey("prerelease") && Convert.ToBoolean(release["prerelease"]))
                    throw new InvalidOperationException(T("GitHub returned a prerelease instead of the latest stable release.", "GitHub به‌جای نسخهٔ پایدار، یک نسخهٔ آزمایشی برگرداند."));
                IEnumerable assets = release["assets"] as IEnumerable;
                if (assets == null) throw new InvalidOperationException("Release assets were not returned.");
                string pluginUrl = null;
                string hashUrl = null;
                foreach (object entry in assets)
                {
                    Dictionary<string, object> asset = entry as Dictionary<string, object>;
                    if (asset == null) continue;
                    string name = Convert.ToString(asset.ContainsKey("name") ? asset["name"] : "");
                    string url = Convert.ToString(asset.ContainsKey("browser_download_url") ? asset["browser_download_url"] : "");
                    if (name == "MoneyMenu.asi") pluginUrl = url;
                    if (name == "MoneyMenu.asi.sha256") hashUrl = url;
                }
                if (String.IsNullOrEmpty(pluginUrl) || String.IsNullOrEmpty(hashUrl))
                    throw new InvalidOperationException(T("The latest release is missing MoneyMenu.asi or its SHA-256 checksum.", "فایل MoneyMenu.asi یا checksum آن در آخرین انتشار نیست."));
                ValidateReleaseUrl(pluginUrl);
                ValidateReleaseUrl(hashUrl);
                byte[] bytes = client.DownloadData(pluginUrl);
                string expected = Encoding.UTF8.GetString(client.DownloadData(hashUrl));
                VerifySha256(bytes, expected);
                VerifyX64PE(bytes);
                return new DownloadedRelease(tag, bytes);
            }
        }

        private static WebClient NewWebClient()
        {
            WebClient client = new TimedWebClient();
            client.Headers[HttpRequestHeader.UserAgent] = "MoneyMenu-Setup/1.0";
            client.Headers[HttpRequestHeader.Accept] = "application/vnd.github+json";
            return client;
        }

        private static void ValidateReleaseUrl(string value)
        {
            Uri uri;
            if (!Uri.TryCreate(value, UriKind.Absolute, out uri) || uri.Scheme != Uri.UriSchemeHttps || uri.Host != "github.com")
                throw new InvalidOperationException("The release asset URL is not a trusted GitHub HTTPS URL.");
        }

        private static void VerifySha256(byte[] bytes, string expectedText)
        {
            if (bytes == null || bytes.Length == 0) throw new InvalidOperationException("The downloaded package is empty.");
            string[] checksumParts = (expectedText ?? "").Trim().Split(new char[] { ' ', '\t', '\r', '\n' }, StringSplitOptions.RemoveEmptyEntries);
            if (checksumParts.Length == 0 || checksumParts[0].Length != 64)
                throw new InvalidOperationException("The package SHA-256 checksum is missing or malformed.");
            string expected = checksumParts[0];
            string actual;
            using (SHA256 sha = SHA256.Create())
                actual = BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
            if (!String.Equals(actual, expected, StringComparison.OrdinalIgnoreCase))
                throw new InvalidOperationException("SHA-256 verification failed; nothing was installed.");
        }

        private static void VerifyX64PE(byte[] bytes)
        {
            if (bytes.Length < 64 || bytes[0] != (byte)'M' || bytes[1] != (byte)'Z')
                throw new InvalidOperationException("The plugin is not a valid Windows PE file.");
            int peOffset = BitConverter.ToInt32(bytes, 0x3c);
            if (peOffset < 0 || peOffset + 6 > bytes.Length || bytes[peOffset] != (byte)'P' || bytes[peOffset + 1] != (byte)'E' || bytes[peOffset + 2] != 0 || bytes[peOffset + 3] != 0)
                throw new InvalidOperationException("The plugin PE header is invalid.");
            ushort machine = BitConverter.ToUInt16(bytes, peOffset + 4);
            if (machine != 0x8664) throw new InvalidOperationException("The plugin is not built for Windows x64.");
        }

        private static Version GetFileVersion(string path)
        {
            try
            {
                string text = FileVersionInfo.GetVersionInfo(path).FileVersion;
                Version version;
                if (Version.TryParse(text, out version)) return version;
            }
            catch { }
            return null;
        }

        private static void WriteWithBackup(string destination, byte[] bytes)
        {
            string directory = Path.GetDirectoryName(destination);
            Directory.CreateDirectory(directory);
            string temporary = Path.Combine(directory, ".moneymenu-" + Guid.NewGuid().ToString("N") + ".tmp");
            File.WriteAllBytes(temporary, bytes);
            try
            {
                if (File.Exists(destination))
                {
                    string backup = destination + ".backup-" + DateTime.Now.ToString("yyyyMMdd-HHmmss") + "-" + Guid.NewGuid().ToString("N").Substring(0, 8);
                    File.Replace(temporary, destination, backup);
                }
                else
                {
                    File.Move(temporary, destination);
                }
            }
            finally
            {
                if (File.Exists(temporary)) File.Delete(temporary);
            }
        }

        private static byte[] ReadEmbeddedBytes(string name)
        {
            using (Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream(name))
            {
                if (stream == null) throw new InvalidOperationException("Installer resource is missing: " + name);
                using (MemoryStream memory = new MemoryStream())
                {
                    stream.CopyTo(memory);
                    return memory.ToArray();
                }
            }
        }

        private static string ReadEmbeddedText(string name)
        {
            try { return Encoding.UTF8.GetString(ReadEmbeddedBytes(name)); }
            catch { return String.Empty; }
        }

        private void RemovePlugin(object sender, EventArgs e)
        {
            string root = folderBox.Text.Trim().Trim('"');
            if (String.IsNullOrEmpty(root) || !File.Exists(Path.Combine(root, "vodka.exe")))
            {
                MessageBox.Show(this, T("Select the VODKA root folder containing vodka.exe.", "پوشهٔ اصلی VODKA شامل vodka.exe را انتخاب کنید."), Text, MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            string path = Path.Combine(root, "mods", "MoneyMenu.asi");
            if (!File.Exists(path))
            {
                MessageBox.Show(this, T("MoneyMenu.asi was not found in this VODKA mods folder.", "MoneyMenu.asi در این پوشهٔ mods پیدا نشد."), Text, MessageBoxButtons.OK, MessageBoxIcon.Information);
                return;
            }
            DialogResult answer = MessageBox.Show(this,
                T("Remove only MoneyMenu.asi? MoneyMenu.ini settings, ViceHook.dll and all other mods will be left untouched.", "فقط MoneyMenu.asi حذف شود؟ تنظیمات MoneyMenu.ini، فایل ViceHook.dll و بقیهٔ مودها دست‌نخورده می‌مانند."),
                Text, MessageBoxButtons.YesNo, MessageBoxIcon.Warning, MessageBoxDefaultButton.Button2);
            if (answer != DialogResult.Yes) return;
            try
            {
                string backup = path + ".removed-" + DateTime.Now.ToString("yyyyMMdd-HHmmss");
                File.Move(path, backup);
                statusLabel.Text = T("Removed. A backup was kept beside the plugin.", "حذف شد؛ نسخهٔ پشتیبان کنار فایل نگه داشته شد.");
            }
            catch (Exception ex)
            {
                MessageBox.Show(this, ex.Message, Text, MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void OpenModsFolder(object sender, EventArgs e)
        {
            if (Directory.Exists(completedModsFolder))
                Process.Start(new ProcessStartInfo("explorer.exe", "\"" + completedModsFolder + "\"") { UseShellExecute = true });
        }

        private void ShowAbout(object sender, EventArgs e)
        {
            string license = ReadEmbeddedText("MoneyMenuSetup.LICENSE-vicehook.txt");
            string info = T(
                "MoneyMenu is an independent offline Story Mode plugin. It has no Kerosene runtime dependency. ViceHook is included only as the required runtime when absent.\r\n\r\nThird-party license:\r\n",
                "MoneyMenu افزونه‌ای مستقل برای Story Mode آفلاین است و به Kerosene وابستگی زمان اجرا ندارد. ViceHook فقط پیش‌نیاز لازم است و در صورت نبود نصب می‌شود.\r\n\r\nمجوز شخص ثالث:\r\n") + license;
            MessageBox.Show(this, info, T("About and third-party license", "درباره و مجوز شخص ثالث"), MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
    }

    internal sealed class TimedWebClient : WebClient
    {
        protected override WebRequest GetWebRequest(Uri address)
        {
            WebRequest request = base.GetWebRequest(address);
            request.Timeout = 30000;
            HttpWebRequest http = request as HttpWebRequest;
            if (http != null) http.ReadWriteTimeout = 30000;
            return request;
        }
    }

    internal sealed class InstallArguments
    {
        public readonly string Root;
        public readonly bool ReplaceRuntime;
        public readonly string OpenKey;
        public readonly long CustomWalletAmount;
        public readonly long CustomBankAmount;
        public InstallArguments(string root, bool replaceRuntime, string openKey, long customWalletAmount, long customBankAmount)
        {
            Root = root;
            ReplaceRuntime = replaceRuntime;
            OpenKey = openKey;
            CustomWalletAmount = customWalletAmount;
            CustomBankAmount = customBankAmount;
        }
    }

    internal sealed class InstallResult
    {
        public readonly string Version;
        public readonly string ModsFolder;
        public readonly string OpenKey;
        public InstallResult(string version, string modsFolder, string openKey)
        {
            Version = version;
            ModsFolder = modsFolder;
            OpenKey = openKey;
        }
    }

    internal sealed class DownloadedRelease
    {
        public readonly string Tag;
        public readonly byte[] Plugin;
        public DownloadedRelease(string tag, byte[] plugin) { Tag = tag; Plugin = plugin; }
    }

    internal sealed class CityPanel : Panel
    {
        public CityPanel()
        {
            DoubleBuffered = true;
            ResizeRedraw = true;
        }

        protected override void OnPaintBackground(PaintEventArgs e)
        {
            base.OnPaintBackground(e);
            Graphics g = e.Graphics;
            Rectangle bounds = ClientRectangle;
            using (LinearGradientBrush brush = new LinearGradientBrush(bounds, Color.FromArgb(10, 17, 32), Color.FromArgb(35, 10, 42), 90f))
                g.FillRectangle(brush, bounds);

            int baseY = Math.Max(300, Height - 20);
            Random random = new Random(1729);
            int x = -12;
            while (x < Width + 30)
            {
                int w = random.Next(34, 78);
                int h = random.Next(62, 178);
                Rectangle building = new Rectangle(x, baseY - h, w, h + 28);
                Color shade = Color.FromArgb(210, random.Next(11, 25), random.Next(19, 38), random.Next(43, 66));
                using (SolidBrush b = new SolidBrush(shade)) g.FillRectangle(b, building);
                using (Pen edge = new Pen(Color.FromArgb(120, 31, 211, 201), 1f))
                    g.DrawLine(edge, x, baseY - h, x + w, baseY - h);
                for (int wx = x + 7; wx < x + w - 5; wx += 13)
                {
                    for (int wy = baseY - h + 12; wy < baseY - 7; wy += 17)
                    {
                        int roll = random.Next(0, 5);
                        if (roll < 2)
                        {
                            Color light = roll == 0 ? Color.FromArgb(150, 255, 91, 145) : Color.FromArgb(145, 66, 231, 218);
                            using (SolidBrush window = new SolidBrush(light)) g.FillRectangle(window, wx, wy, 4, 7);
                        }
                    }
                }
                x += w - 3;
            }
            using (Pen glow = new Pen(Color.FromArgb(90, 255, 54, 124), 2f))
                g.DrawLine(glow, 0, baseY - 2, Width, baseY - 2);
        }
    }
}
