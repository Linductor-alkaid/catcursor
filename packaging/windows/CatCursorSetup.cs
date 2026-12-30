using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Security.Cryptography.X509Certificates;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

[assembly: AssemblyVersion("0.4.2.0")]

namespace CatCursorSetup
{
    [ComImport, Guid("00021401-0000-0000-C000-000000000046")]
    class ShellLink { }

    [ComImport, InterfaceType(ComInterfaceType.InterfaceIsIUnknown), Guid("000214F9-0000-0000-C000-000000000046")]
    interface IShellLinkW
    {
        void GetPath([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder pszFile, int cchMaxPath, IntPtr pfd, int fFlags);
        void GetIDList(out IntPtr ppidl);
        void SetIDList(IntPtr pidl);
        void GetDescription([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder pszName, int cchMaxName);
        void SetDescription([MarshalAs(UnmanagedType.LPWStr)] string pszName);
        void GetWorkingDirectory([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder pszDir, int cchMaxPath);
        void SetWorkingDirectory([MarshalAs(UnmanagedType.LPWStr)] string pszDir);
        void GetArguments([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder pszArgs, int cchMaxPath);
        void SetArguments([MarshalAs(UnmanagedType.LPWStr)] string pszArgs);
        void GetHotkey(out short pwHotkey);
        void SetHotkey(short wHotkey);
        void GetShowCmd(out int piShowCmd);
        void SetShowCmd(int iShowCmd);
        void GetIconLocation([Out, MarshalAs(UnmanagedType.LPWStr)] StringBuilder pszIconPath, int cchIconPath, out int piIcon);
        void SetIconLocation([MarshalAs(UnmanagedType.LPWStr)] string pszIconPath, int iIcon);
        void SetRelativePath([MarshalAs(UnmanagedType.LPWStr)] string pszPathRel, int dwReserved);
        void Resolve(IntPtr hwnd, int fFlags);
        void SetPath([MarshalAs(UnmanagedType.LPWStr)] string pszFile);
    }

    [ComImport, InterfaceType(ComInterfaceType.InterfaceIsIUnknown), Guid("0000010b-0000-0000-C000-000000000046")]
    interface IPersistFile
    {
        void GetClassID(out Guid pClassID);
        void IsDirty();
        void Load([MarshalAs(UnmanagedType.LPWStr)] string pszFileName, int dwMode);
        void Save([MarshalAs(UnmanagedType.LPWStr)] string pszFileName, [MarshalAs(UnmanagedType.Bool)] bool fRemember);
        void SaveCompleted([MarshalAs(UnmanagedType.LPWStr)] string pszFileName);
        void GetCurFile([MarshalAs(UnmanagedType.LPWStr)] out string ppszFileName);
    }

    class Installer
    {
        public const string AppName = "Cat Cursor";
        public const string Version = "0.4.2";
        public const string ResourceName = "CatCursor.payload.zip";
        public const string CertResource = "CatCursor.cert";
        public const string UninstallRegPath = @"Software\Microsoft\Windows\CurrentVersion\Uninstall\CatCursor";

        // 安装包内嵌了签名证书时，它是 UIAccess 安装包：
        // 需要管理员权限，装到 Program Files、写入 HKLM 并信任证书。
        static bool UiInstall
        {
            get { return Assembly.GetExecutingAssembly().GetManifestResourceStream(CertResource) != null; }
        }
        static RegistryKey UninstallRoot
        {
            get { return UiInstall ? Registry.LocalMachine : Registry.CurrentUser; }
        }
        public static string DefaultDir
        {
            get
            {
                string location = RegisteredDir;
                if (location != null) return location;
                if (UiInstall)
                    return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles), "CatCursor");
                return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), @"Programs\CatCursor");
            }
        }
        static string RegisteredDir
        {
            get
            {
                using (RegistryKey key = UninstallRoot.OpenSubKey(UninstallRegPath))
                    return key == null ? null : key.GetValue("InstallLocation") as string;
            }
        }
        // 旧版按用户安装（HKCU）的目录，升级到 UIAccess 版时用来停掉旧进程。
        static string LegacyDir
        {
            get
            {
                using (RegistryKey key = Registry.CurrentUser.OpenSubKey(UninstallRegPath))
                    return key == null ? null : key.GetValue("InstallLocation") as string;
            }
        }

        static string Normalize(string dir)
        {
            string full = Path.GetFullPath(dir);
            if (string.Equals(full, Path.GetPathRoot(full), StringComparison.OrdinalIgnoreCase))
                throw new IOException("请为 Cat Cursor 选择独立文件夹。");
            return full.TrimEnd('\\');
        }
        static bool Registered(string dir)
        {
            string existing = RegisteredDir;
            return !string.IsNullOrEmpty(existing) &&
                string.Equals(Normalize(existing), dir, StringComparison.OrdinalIgnoreCase);
        }
        static void CheckDirectory(string dir)
        {
            if (Directory.Exists(dir) && (File.GetAttributes(dir) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("安装位置包含链接，请选择普通文件夹。");
        }
        static string Target(string dir, string name)
        {
            string dest = Path.GetFullPath(Path.Combine(dir, name.Replace('/', '\\')));
            if (!dest.StartsWith(dir + "\\", StringComparison.OrdinalIgnoreCase))
                throw new IOException("安装包中的路径无效。");
            for (string parent = Path.GetDirectoryName(dest); !string.Equals(parent, dir, StringComparison.OrdinalIgnoreCase);
                 parent = Path.GetDirectoryName(parent))
                CheckDirectory(parent);
            if (File.Exists(dest) && (File.GetAttributes(dest) & FileAttributes.ReparsePoint) != 0)
                throw new IOException("安装位置包含文件链接。");
            return dest;
        }

        // Let the existing desktop tell its own cursor helper to restore the
        // arrow. Do not start binaries from a user-selected folder or kill a
        // different copy of the app.
        static void StopInstances(string dir)
        {
            foreach (string app in new[] { "CatCursorStudio", "CatCursor" })
            {
                string expected = Path.Combine(dir, app + ".exe");
                foreach (Process p in Process.GetProcessesByName(app))
                using (p)
                {
                    try
                    {
                        if (!string.Equals(p.MainModule.FileName, expected, StringComparison.OrdinalIgnoreCase))
                            continue;
                        if (app == "CatCursorStudio") p.CloseMainWindow();
                        else
                        {
                            EventWaitHandle exit;
                            if (EventWaitHandle.TryOpenExisting(@"Local\CatCursorXi.Controls.exit", out exit))
                                using (exit) exit.Set();
                        }
                        if (!p.WaitForExit(4500))
                            throw new IOException("请先退出运行中的 Cat Cursor 和 Studio，然后重试。");
                    }
                    catch (InvalidOperationException) { } // Already exited.
                    catch (System.ComponentModel.Win32Exception) { } // Other session.
                }
            }
        }

        static long ExtractPayload(string dir)
        {
            long bytes = 0;
            Assembly assembly = Assembly.GetExecutingAssembly();
            using (Stream stream = assembly.GetManifestResourceStream(ResourceName))
            {
                if (stream == null) throw new IOException("安装包缺少内嵌文件。");
                using (ZipArchive zip = new ZipArchive(stream, ZipArchiveMode.Read))
                {
                    foreach (string name in new[] { "CatCursor.exe", "CatCursorStudio.exe", "assets/cat.png" })
                        if (zip.GetEntry(name) == null) throw new IOException("安装包缺少 " + name);
                    foreach (ZipArchiveEntry entry in zip.Entries)
                    {
                        if (entry.FullName.EndsWith("/")) continue;
                        string dest = Target(dir, entry.FullName);
                        Directory.CreateDirectory(Path.GetDirectoryName(dest));
                        using (Stream src = entry.Open())
                        using (FileStream fs = File.Create(dest))
                            src.CopyTo(fs);
                        bytes += entry.Length;
                    }
                }
            }
            using (Stream stream = assembly.GetManifestResourceStream("CatCursor.uninstaller"))
            using (FileStream fs = File.Create(Target(dir, "Uninstall.exe")))
            {
                if (stream == null) throw new IOException("安装包缺少卸载程序。");
                stream.CopyTo(fs);
                bytes += stream.Length;
            }
            return bytes;
        }

        static void CreateShortcut(string lnkPath, string target, string workDir)
        {
            IShellLinkW link = (IShellLinkW)new ShellLink();
            link.SetPath(target);
            link.SetWorkingDirectory(workDir);
            link.SetIconLocation(target, 0);
            link.SetDescription("Cat Cursor · 桌面小猫");
            Directory.CreateDirectory(Path.GetDirectoryName(lnkPath));
            ((IPersistFile)link).Save(lnkPath, true);
        }
        static string DesktopShortcut
        {
            get
            {
                return Path.Combine(Environment.GetFolderPath(UiInstall
                    ? Environment.SpecialFolder.CommonDesktopDirectory : Environment.SpecialFolder.DesktopDirectory), AppName + ".lnk");
            }
        }
        static string StartMenuShortcut
        {
            get
            {
                return Path.Combine(Environment.GetFolderPath(UiInstall
                    ? Environment.SpecialFolder.CommonPrograms : Environment.SpecialFolder.Programs), AppName + ".lnk");
            }
        }
        static bool LooksLikeInstall(string dir)
        {
            return File.Exists(Path.Combine(dir, "CatCursor.exe")) && File.Exists(Path.Combine(dir, "CatCursorStudio.exe"));
        }
        static X509Certificate2 EmbeddedCert()
        {
            Assembly assembly = Assembly.GetExecutingAssembly();
            using (Stream stream = assembly.GetManifestResourceStream(CertResource))
            {
                if (stream == null) return null;
                byte[] raw = new byte[stream.Length];
                int offset = 0;
                while (offset < raw.Length)
                {
                    int read = stream.Read(raw, offset, raw.Length - offset);
                    if (read <= 0) break;
                    offset += read;
                }
                return new X509Certificate2(raw);
            }
        }
        // 把内嵌的签名证书装进本机受信任根，UIAccess 流程才会信任 CatCursor.exe 的签名。
        static void TrustCertificate()
        {
            using (X509Certificate2 cert = EmbeddedCert())
            {
                if (cert == null) return;
                using (X509Store store = new X509Store(StoreName.Root, StoreLocation.LocalMachine))
                {
                    store.Open(OpenFlags.ReadWrite);
                    bool found = false;
                    foreach (X509Certificate2 item in store.Certificates)
                        if (item.Thumbprint == cert.Thumbprint) { found = true; break; }
                    if (!found) store.Add(cert);
                }
            }
        }
        static void RemoveTrustedCertificate()
        {
            using (X509Certificate2 cert = EmbeddedCert())
            {
                if (cert == null) return;
                using (X509Store store = new X509Store(StoreName.Root, StoreLocation.LocalMachine))
                {
                    store.Open(OpenFlags.ReadWrite);
                    foreach (X509Certificate2 item in store.Certificates)
                        if (item.Thumbprint == cert.Thumbprint) { store.Remove(item); break; }
                }
            }
        }
        // 通过 explorer 启动，避免从提权的安装器直接启动后宠物带管理员令牌运行。
        public static void StartApp(string dir)
        {
            string exe = Path.Combine(dir, "CatCursor.exe");
            try
            {
                ProcessStartInfo psi = new ProcessStartInfo("explorer.exe", "\"" + exe + "\"");
                psi.UseShellExecute = true;
                Process.Start(psi);
            }
            catch
            {
                ProcessStartInfo psi = new ProcessStartInfo(exe);
                psi.WorkingDirectory = dir;
                psi.UseShellExecute = true;
                Process.Start(psi);
            }
        }

        static bool OwnShortcut(string path, string exe)
        {
            if (!File.Exists(path)) return false;
            try
            {
                IShellLinkW link = (IShellLinkW)new ShellLink();
                ((IPersistFile)link).Load(path, 0);
                var target = new StringBuilder(32768);
                link.GetPath(target, target.Capacity, IntPtr.Zero, 0);
                return string.Equals(target.ToString(), exe, StringComparison.OrdinalIgnoreCase);
            }
            catch (COMException) { return false; }
        }

        public static void Install(string dir)
        {
            dir = Normalize(dir);
            CheckDirectory(dir);
            if (UiInstall)
            {
                string programFiles = Normalize(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles));
                if (!dir.StartsWith(programFiles + "\\", StringComparison.OrdinalIgnoreCase))
                    throw new IOException("UIAccess 版需要安装到 Program Files 目录，才能获得置顶权限。");
            }
            if (Registered(dir) || LooksLikeInstall(dir)) StopInstances(dir);
            else if (Directory.Exists(dir) && Directory.GetFileSystemEntries(dir).Length != 0)
                throw new IOException("请选择空文件夹，或使用已注册的 Cat Cursor 安装位置进行升级。");
            if (UiInstall)
            {
                // 旧版按用户装在 LocalAppData，升级时先停掉那边的进程。
                string legacy = LegacyDir;
                if (!string.IsNullOrEmpty(legacy) && !string.Equals(Normalize(legacy), dir, StringComparison.OrdinalIgnoreCase))
                    StopInstances(Normalize(legacy));
            }
            Directory.CreateDirectory(dir);
            long bytes = ExtractPayload(dir);
            if (UiInstall) TrustCertificate();
            string exe = Path.Combine(dir, "CatCursor.exe");
            using (RegistryKey k = UninstallRoot.CreateSubKey(UninstallRegPath))
            {
                k.SetValue("DisplayName", "Cat Cursor 桌面小猫");
                k.SetValue("DisplayVersion", Version);
                k.SetValue("Publisher", "非官方复刻版 · 个人学习项目");
                k.SetValue("URLInfoAbout", "https://cat-cursor-xi.vercel.app/");
                k.SetValue("InstallLocation", dir);
                k.SetValue("DisplayIcon", exe);
                k.SetValue("UninstallString", "\"" + Path.Combine(dir, "Uninstall.exe") + "\" --uninstall");
                k.SetValue("NoModify", 1, RegistryValueKind.DWord);
                k.SetValue("NoRepair", 1, RegistryValueKind.DWord);
                k.SetValue("EstimatedSize", (int)((bytes+1023)/1024), RegistryValueKind.DWord);
            }
            foreach (string shortcut in new[] { DesktopShortcut, StartMenuShortcut })
                if (!File.Exists(shortcut) || OwnShortcut(shortcut, exe))
                    CreateShortcut(shortcut, exe, dir);
        }

        public static void Uninstall(string dir, bool silent)
        {
            dir = Normalize(dir);
            if (!Registered(dir)) throw new IOException("该位置不是当前注册的 Cat Cursor 安装目录。");
            CheckDirectory(dir);
            if (!silent && MessageBox.Show("确定要卸载 Cat Cursor 吗？\n\n将移除程序文件和快捷方式，保留个人设置。", "卸载 Cat Cursor",
                MessageBoxButtons.YesNo, MessageBoxIcon.Question, MessageBoxDefaultButton.Button2) != DialogResult.Yes) return;
            StopInstances(dir);
            // The compact uninstaller includes the exact relative files in
            // this version. Setup can also uninstall via its embedded archive.
            var assembly = Assembly.GetExecutingAssembly();
            var files = new List<string>();
            using (Stream manifest = assembly.GetManifestResourceStream("CatCursor.files"))
            {
                if (manifest != null)
                {
                    using (var reader = new StreamReader(manifest))
                        while (!reader.EndOfStream) files.Add(Target(dir, reader.ReadLine()));
                }
                else
                {
                    using (var zip = new ZipArchive(assembly.GetManifestResourceStream(ResourceName), ZipArchiveMode.Read))
                        foreach (var entry in zip.Entries) files.Add(Target(dir, entry.FullName));
                }
            }
            var dirs = new HashSet<string>();
            string exe = Path.Combine(dir, "CatCursor.exe");
            foreach (string shortcut in new[] { DesktopShortcut, StartMenuShortcut })
                if (OwnShortcut(shortcut, exe)) File.Delete(shortcut);
            foreach (string file in files)
            {
                if (File.Exists(file)) File.Delete(file);
                for (string d = Path.GetDirectoryName(file); d != dir; d = Path.GetDirectoryName(d)) dirs.Add(d);
            }
            var ordered = new List<string>(dirs);
            ordered.Sort((a,b) => b.Length.CompareTo(a.Length));
            foreach (string d in ordered) RemoveEmptyDirectory(d);
            string uninstaller = Target(dir, "Uninstall.exe");
            // Move the running executable to a temporary file before removing
            // the empty app folder. Never send directory names to a shell.
            if (string.Equals(assembly.Location, uninstaller, StringComparison.OrdinalIgnoreCase))
            {
                Environment.CurrentDirectory = Path.GetTempPath();
                string temp = Path.Combine(Path.GetTempPath(), Path.GetRandomFileName());
                try { File.Move(uninstaller, temp); }
                catch (IOException) { /* Cross-volume move of a running EXE. */ }
            }
            else if (File.Exists(uninstaller)) File.Delete(uninstaller);
            RemoveEmptyDirectory(dir);
            UninstallRoot.DeleteSubKeyTree(UninstallRegPath, false);
            if (UiInstall) RemoveTrustedCertificate();
            if (!silent) MessageBox.Show("Cat Cursor 已卸载。", "卸载 Cat Cursor", MessageBoxButtons.OK, MessageBoxIcon.Information);
        }
        static void RemoveEmptyDirectory(string dir)
        {
            if (Directory.Exists(dir) && Directory.GetFileSystemEntries(dir).Length == 0) Directory.Delete(dir);
        }
    }


    class SetupForm : Form
    {
        TextBox dirBox;
        Button installBtn;
        Button browseBtn;
        CheckBox runBox;
        Label status;

        public SetupForm()
        {
            Text = "Cat Cursor 安装程序";
            FormBorderStyle = FormBorderStyle.FixedSingle;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(520, 292);
            BackColor = Color.FromArgb(250, 249, 246);
            Font = new Font("Microsoft YaHei UI", 9F);
            Icon = Icon.ExtractAssociatedIcon(Application.ExecutablePath);

            Label title = new Label();
            title.Text = "Cat Cursor · 桌面小猫";
            title.Font = new Font("Microsoft YaHei UI", 16F, FontStyle.Bold);
            title.ForeColor = Color.FromArgb(35, 32, 28);
            title.Location = new Point(24, 20);
            title.AutoSize = true;

            Label sub = new Label();
            sub.Text = "移动鼠标，小猫会跟着跑；停下来，它会打盹。";
            sub.ForeColor = Color.FromArgb(120, 114, 104);
            sub.Location = new Point(27, 60);
            sub.AutoSize = true;

            Label ver = new Label();
            ver.Text = "版本 " + Installer.Version + " · 仅支持 64 位 Windows 10 / 11";
            ver.ForeColor = Color.FromArgb(150, 144, 134);
            ver.Font = new Font("Microsoft YaHei UI", 8F);
            ver.Location = new Point(27, 84);
            ver.AutoSize = true;

            Label dirLabel = new Label();
            dirLabel.Text = "安装位置";
            dirLabel.ForeColor = Color.FromArgb(70, 66, 60);
            dirLabel.Location = new Point(27, 122);
            dirLabel.AutoSize = true;

            dirBox = new TextBox();
            dirBox.Text = Installer.DefaultDir;
            dirBox.Location = new Point(27, 144);
            dirBox.Size = new Size(392, 26);

            browseBtn = new Button();
            browseBtn.Text = "浏览...";
            browseBtn.Location = new Point(425, 143);
            browseBtn.Size = new Size(68, 28);
            browseBtn.FlatStyle = FlatStyle.Flat;
            browseBtn.FlatAppearance.BorderColor = Color.FromArgb(205, 200, 190);
            browseBtn.BackColor = Color.White;
            browseBtn.Click += delegate
            {
                using (FolderBrowserDialog dlg = new FolderBrowserDialog())
                {
                    dlg.Description = "选择 Cat Cursor 的安装位置";
                    dlg.SelectedPath = dirBox.Text;
                    if (dlg.ShowDialog() == DialogResult.OK) dirBox.Text = dlg.SelectedPath;
                }
            };

            runBox = new CheckBox();
            runBox.Text = "安装完成后立即启动小猫";
            runBox.Checked = true;
            runBox.ForeColor = Color.FromArgb(70, 66, 60);
            runBox.Location = new Point(27, 182);
            runBox.AutoSize = true;

            installBtn = new Button();
            installBtn.Text = "一 键 安 装";
            installBtn.Font = new Font("Microsoft YaHei UI", 10.5F, FontStyle.Bold);
            installBtn.ForeColor = Color.White;
            installBtn.BackColor = Color.FromArgb(214, 122, 44);
            installBtn.FlatStyle = FlatStyle.Flat;
            installBtn.FlatAppearance.BorderSize = 0;
            installBtn.Location = new Point(27, 222);
            installBtn.Size = new Size(466, 40);
            installBtn.Cursor = Cursors.Hand;
            installBtn.Click += OnInstall;

            status = new Label();
            status.Text = "";
            status.ForeColor = Color.FromArgb(140, 134, 124);
            status.Font = new Font("Microsoft YaHei UI", 8F);
            status.Location = new Point(27, 266);
            status.AutoSize = true;

            Controls.AddRange(new Control[] { title, sub, ver, dirLabel, dirBox, browseBtn, runBox, installBtn, status });
        }

        void SetStatus(string text)
        {
            status.Text = text;
            status.Refresh();
            Application.DoEvents();
        }

        void OnInstall(object sender, EventArgs e)
        {
            string dir = dirBox.Text.Trim();
            if (dir.Length == 0)
            {
                MessageBox.Show(this, "请填写安装位置。", "Cat Cursor 安装程序", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            try { dir = Path.GetFullPath(dir); }
            catch
            {
                MessageBox.Show(this, "安装位置路径无效。", "Cat Cursor 安装程序", MessageBoxButtons.OK, MessageBoxIcon.Warning);
                return;
            }
            installBtn.Enabled = false;
            browseBtn.Enabled = false;
            dirBox.Enabled = false;
            runBox.Enabled = false;
            Cursor = Cursors.WaitCursor;
            try
            {
                SetStatus("正在安装 Cat Cursor 与 Studio...");
                Installer.Install(dir);
                SetStatus("安装完成。");
                Cursor = Cursors.Default;
                if (runBox.Checked)
                {
                    try { Installer.StartApp(dir); }
                    catch { }
                }
                MessageBox.Show(this,
                    "安装完成！\n\n" + (runBox.Checked ? "小猫已启动，移动鼠标试试看。\n" : "") +
                    "· 右键任务栏（或通知区）里的黑猫图标可打开设置\n" +
                    "· 再次运行桌面上的 Cat Cursor 图标可打开试玩页\n" +
                    "· 可在「设置 → 应用」中卸载",
                    "Cat Cursor 安装程序", MessageBoxButtons.OK, MessageBoxIcon.Information);
                Close();
            }
            catch (Exception ex)
            {
                Cursor = Cursors.Default;
                installBtn.Enabled = true;
                browseBtn.Enabled = true;
                dirBox.Enabled = true;
                runBox.Enabled = true;
                SetStatus("安装失败");
                MessageBox.Show(this, "安装失败：" + ex.Message + "\n\n请确认有写入该目录的权限，或换一个安装位置后重试。",
                    "Cat Cursor 安装程序", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }

    static class Program
    {
        [STAThread]
        static int Main(string[] args)
        {
            string exePath = Assembly.GetExecutingAssembly().Location;
            string exeName = Path.GetFileName(exePath);
            // 卸载副本放在安装目录内，默认卸载自身所在目录
            string dir = string.Equals(exeName, "Uninstall.exe", StringComparison.OrdinalIgnoreCase)
                ? Path.GetDirectoryName(exePath)
                : Installer.DefaultDir;
            bool silent = false;
            bool noRun = false;
            bool uninstall = string.Equals(exeName, "Uninstall.exe", StringComparison.OrdinalIgnoreCase);
            foreach (string a in args)
            {
                string low = a.ToLowerInvariant();
                if (low == "--silent" || low == "/s") silent = true;
                else if (low == "--no-run") noRun = true;
                else if (low == "--uninstall") uninstall = true;
                else if (low.StartsWith("--dir=")) dir = a.Substring(6).Trim('"');
            }
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            if (uninstall)
            {
                try { Installer.Uninstall(dir, silent); return 0; }
                catch (Exception ex)
                {
                    if (!silent) MessageBox.Show(ex.Message, "卸载 Cat Cursor", MessageBoxButtons.OK, MessageBoxIcon.Error);
                    return 1;
                }
            }
            if (silent)
            {
                try
                {
                    Installer.Install(dir);
                    if (!noRun) Installer.StartApp(dir);
                    return 0;
                }
                catch (Exception ex)
                {
                    try { File.WriteAllText(Path.Combine(Path.GetTempPath(), "CatCursorSetup-error.txt"), ex.ToString(), Encoding.UTF8); } catch { }
                    return 1;
                }
            }
            Application.Run(new SetupForm());
            return 0;
        }
    }
}
