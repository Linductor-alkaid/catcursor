using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Text;
using System.Threading;
using System.Windows.Forms;
using Microsoft.Win32;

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
        public const string Version = "0.3.1";
        public const string ResourceName = "CatCursor.payload.zip";

        public static string DefaultDir
        {
            get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "Programs\\CatCursor"); }
        }

        [DllImport("user32.dll", CharSet = CharSet.Unicode)]
        static extern IntPtr SendMessageTimeout(IntPtr hWnd, uint Msg, UIntPtr wParam, IntPtr lParam, uint fuFlags, uint uTimeout, out UIntPtr lpdwResult);

        static readonly IntPtr HwndBroadcast = new IntPtr(0xffff);

        static void BroadcastEnvironmentChange()
        {
            try
            {
                UIntPtr result;
                SendMessageTimeout(HwndBroadcast, 0x1A /* WM_SETTINGCHANGE */, UIntPtr.Zero, Marshal.StringToHGlobalUni("Environment"), 2, 3000, out result);
            }
            catch { }
        }

        public static bool IsWebView2Installed()
        {
            string id = "{F3017226-FE2A-4295-8BDF-00C3A9A7E4C5}";
            RegistryHive[] hives = new RegistryHive[] { RegistryHive.LocalMachine, RegistryHive.CurrentUser };
            RegistryView[] views = new RegistryView[] { RegistryView.Registry64, RegistryView.Registry32 };
            foreach (RegistryHive hive in hives)
            {
                foreach (RegistryView view in views)
                {
                    try
                    {
                        using (RegistryKey baseKey = RegistryKey.OpenBaseKey(hive, view))
                        using (RegistryKey key = baseKey.OpenSubKey("SOFTWARE\\Microsoft\\EdgeUpdate\\Clients\\" + id))
                        {
                            if (key == null) continue;
                            object pv = key.GetValue("pv");
                            string s = pv == null ? "" : pv.ToString();
                            if (!string.IsNullOrEmpty(s) && s != "0.0.0.0") return true;
                        }
                    }
                    catch { }
                }
            }
            return false;
        }

        public static void ExtractPayload(string dir)
        {
            Directory.CreateDirectory(dir);
            using (Stream stream = Assembly.GetExecutingAssembly().GetManifestResourceStream(ResourceName))
            {
                if (stream == null) throw new Exception("安装包损坏：缺少内嵌文件。");
                using (ZipArchive zip = new ZipArchive(stream, ZipArchiveMode.Read))
                {
                    string root = Path.GetFullPath(dir).TrimEnd('\\') + "\\";
                    foreach (ZipArchiveEntry entry in zip.Entries)
                    {
                        if (entry.FullName.EndsWith("/")) continue;
                        string dest = Path.GetFullPath(Path.Combine(dir, entry.FullName.Replace('/', '\\')));
                        if (!dest.StartsWith(root, StringComparison.OrdinalIgnoreCase)) continue;
                        string parent = Path.GetDirectoryName(dest);
                        if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);
                        using (Stream src = entry.Open())
                        using (FileStream fs = new FileStream(dest, FileMode.Create, FileAccess.Write))
                        {
                            byte[] buf = new byte[81920];
                            int n;
                            while ((n = src.Read(buf, 0, buf.Length)) > 0) fs.Write(buf, 0, n);
                        }
                    }
                }
            }
        }

        public static void StopInstances(string dir)
        {
            try
            {
                string exe = Path.Combine(dir, "CatCursor.exe");
                if (File.Exists(exe))
                {
                    ProcessStartInfo psi = new ProcessStartInfo(exe, "--exit");
                    psi.UseShellExecute = false;
                    psi.CreateNoWindow = true;
                    psi.WorkingDirectory = dir;
                    using (Process p = Process.Start(psi))
                    {
                        if (p != null) p.WaitForExit(3000);
                    }
                    Thread.Sleep(900);
                }
            }
            catch { }
            foreach (Process p in Process.GetProcessesByName("CatCursor"))
            {
                try
                {
                    string path = p.MainModule.FileName;
                    if (path != null && path.StartsWith(dir, StringComparison.OrdinalIgnoreCase))
                    {
                        p.Kill();
                        p.WaitForExit(2000);
                    }
                }
                catch { }
            }
            Thread.Sleep(300);
        }

        public static void DeleteDirectoryWithRetry(string dir)
        {
            for (int i = 0; i < 5; i++)
            {
                try
                {
                    if (Directory.Exists(dir)) Directory.Delete(dir, true);
                    return;
                }
                catch (IOException) { Thread.Sleep(400); }
                catch (UnauthorizedAccessException) { Thread.Sleep(400); }
            }
            try { if (Directory.Exists(dir)) Directory.Delete(dir, true); } catch { }
        }

        public static void CreateShortcut(string lnkPath, string target, string workDir, string description)
        {
            try
            {
                IShellLinkW link = (IShellLinkW)new ShellLink();
                link.SetPath(target);
                link.SetWorkingDirectory(workDir);
                link.SetIconLocation(target, 0);
                link.SetDescription(description);
                IPersistFile file = (IPersistFile)link;
                string parent = Path.GetDirectoryName(lnkPath);
                if (!string.IsNullOrEmpty(parent)) Directory.CreateDirectory(parent);
                file.Save(lnkPath, true);
            }
            catch { }
        }

        public static string DesktopShortcut { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory), AppName + ".lnk"); } }
        public static string StartMenuShortcut { get { return Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.Programs), AppName + ".lnk"); } }
        public const string UninstallRegPath = "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\CatCursor";

        public static void Install(string dir)
        {
            dir = Path.GetFullPath(dir).TrimEnd('\\');
            StopInstances(dir);
            DeleteDirectoryWithRetry(dir);
            Directory.CreateDirectory(dir);
            ExtractPayload(dir);
            try
            {
                string self = Assembly.GetExecutingAssembly().Location;
                if (!string.IsNullOrEmpty(self) && File.Exists(self))
                {
                    string dst = Path.Combine(dir, "Uninstall.exe");
                    if (!string.Equals(Path.GetFullPath(self), Path.GetFullPath(dst), StringComparison.OrdinalIgnoreCase))
                        File.Copy(self, dst, true);
                }
            }
            catch { }
            string exe = Path.Combine(dir, "CatCursor.exe");
            CreateShortcut(DesktopShortcut, exe, dir, "Cat Cursor · 桌面小猫");
            CreateShortcut(StartMenuShortcut, exe, dir, "Cat Cursor · 桌面小猫");
            try
            {
                using (RegistryKey k = Registry.CurrentUser.CreateSubKey(UninstallRegPath))
                {
                    k.SetValue("DisplayName", "Cat Cursor 桌面小猫");
                    k.SetValue("DisplayVersion", Version);
                    k.SetValue("Publisher", "非官方复刻版 · 个人学习项目");
                    k.SetValue("URLInfoAbout", "https://github.com/Linductor-alkaid/catcursor");
                    k.SetValue("InstallLocation", dir);
                    k.SetValue("DisplayIcon", exe);
                    k.SetValue("UninstallString", "\"" + Path.Combine(dir, "Uninstall.exe") + "\" --uninstall");
                    k.SetValue("NoModify", 1, RegistryValueKind.DWord);
                    k.SetValue("NoRepair", 1, RegistryValueKind.DWord);
                    k.SetValue("EstimatedSize", 4096, RegistryValueKind.DWord);
                }
            }
            catch { }
            BroadcastEnvironmentChange();
        }

        public static void Uninstall(string dir, bool silent)
        {
            if (!silent)
            {
                DialogResult r = MessageBox.Show("确定要卸载 Cat Cursor 吗？\n\n将移除程序文件、桌面与开始菜单快捷方式。", "卸载 Cat Cursor",
                    MessageBoxButtons.YesNo, MessageBoxIcon.Question, MessageBoxDefaultButton.Button2);
                if (r != DialogResult.Yes) return;
            }
            dir = Path.GetFullPath(dir).TrimEnd('\\');
            StopInstances(dir);
            try
            {
                if (File.Exists(DesktopShortcut)) File.Delete(DesktopShortcut);
                if (File.Exists(StartMenuShortcut)) File.Delete(StartMenuShortcut);
            }
            catch { }
            try { Registry.CurrentUser.DeleteSubKeyTree(UninstallRegPath, false); } catch { }
            try
            {
                string data = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "CatCursorXi");
                if (Directory.Exists(data)) DeleteDirectoryWithRetry(data);
            }
            catch { }
            bool fromInside = false;
            string selfPath = "";
            try
            {
                string self = Assembly.GetExecutingAssembly().Location;
                selfPath = self;
                fromInside = self != null && Path.GetFullPath(self).StartsWith(dir + "\\", StringComparison.OrdinalIgnoreCase);
            }
            catch { }
            if (fromInside)
            {
                // 先移除除自身外的全部内容，再交给 cmd 延迟删除自身与目录
                try
                {
                    string selfFull = Path.GetFullPath(selfPath);
                    foreach (string f in Directory.GetFiles(dir))
                    {
                        if (string.Equals(Path.GetFullPath(f), selfFull, StringComparison.OrdinalIgnoreCase)) continue;
                        try { File.Delete(f); } catch { }
                    }
                    foreach (string sub in Directory.GetDirectories(dir))
                    {
                        try { Directory.Delete(sub, true); } catch { }
                    }
                }
                catch { }
                try
                {
                    ProcessStartInfo psi = new ProcessStartInfo("cmd.exe",
                        "/c ping -n 3 127.0.0.1 >nul & del /f /q \"" + selfPath + "\" & rmdir /s /q \"" + dir + "\"");
                    psi.UseShellExecute = false;
                    psi.CreateNoWindow = true;
                    psi.WindowStyle = ProcessWindowStyle.Hidden;
                    Process.Start(psi);
                }
                catch { }
            }
            else
            {
                DeleteDirectoryWithRetry(dir);
            }
            if (!silent)
            {
                MessageBox.Show("Cat Cursor 已卸载。", "卸载 Cat Cursor", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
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
            if (!Installer.IsWebView2Installed())
            {
                DialogResult r = MessageBox.Show(this,
                    "未检测到 Microsoft Edge WebView2 运行时，小猫需要它才能显示。\n\n" +
                    "是否打开微软官方下载页面，安装运行时后再回来重试？",
                    "缺少运行环境", MessageBoxButtons.YesNo, MessageBoxIcon.Warning);
                if (r == DialogResult.Yes)
                {
                    try { Process.Start("https://developer.microsoft.com/zh-cn/microsoft-edge/webview2/"); } catch { }
                }
                SetStatus("等待安装 WebView2 运行时...");
                return;
            }
            installBtn.Enabled = false;
            browseBtn.Enabled = false;
            dirBox.Enabled = false;
            runBox.Enabled = false;
            Cursor = Cursors.WaitCursor;
            try
            {
                SetStatus("正在关闭旧的实例...");
                Installer.StopInstances(dir);
                SetStatus("正在安装文件到 " + dir);
                Installer.DeleteDirectoryWithRetry(dir);
                Directory.CreateDirectory(dir);
                Installer.ExtractPayload(dir);
                try
                {
                    string self = Application.ExecutablePath;
                    string dst = Path.Combine(dir, "Uninstall.exe");
                    if (!string.Equals(Path.GetFullPath(self), Path.GetFullPath(dst), StringComparison.OrdinalIgnoreCase)) File.Copy(self, dst, true);
                }
                catch { }
                string exe = Path.Combine(dir, "CatCursor.exe");
                SetStatus("正在创建快捷方式...");
                Installer.CreateShortcut(Installer.DesktopShortcut, exe, dir, "Cat Cursor · 桌面小猫");
                Installer.CreateShortcut(Installer.StartMenuShortcut, exe, dir, "Cat Cursor · 桌面小猫");
                try
                {
                    using (RegistryKey k = Registry.CurrentUser.CreateSubKey(Installer.UninstallRegPath))
                    {
                        k.SetValue("DisplayName", "Cat Cursor 桌面小猫");
                        k.SetValue("DisplayVersion", Installer.Version);
                        k.SetValue("Publisher", "非官方复刻版 · 个人学习项目");
                        k.SetValue("URLInfoAbout", "https://github.com/Linductor-alkaid/catcursor");
                        k.SetValue("InstallLocation", dir);
                        k.SetValue("DisplayIcon", exe);
                        k.SetValue("UninstallString", "\"" + Path.Combine(dir, "Uninstall.exe") + "\" --uninstall");
                        k.SetValue("NoModify", 1, RegistryValueKind.DWord);
                        k.SetValue("NoRepair", 1, RegistryValueKind.DWord);
                        k.SetValue("EstimatedSize", 4096, RegistryValueKind.DWord);
                    }
                }
                catch { }
                SetStatus("安装完成。");
                Cursor = Cursors.Default;
                if (runBox.Checked)
                {
                    try
                    {
                        ProcessStartInfo psi = new ProcessStartInfo(exe);
                        psi.WorkingDirectory = dir;
                        psi.UseShellExecute = true;
                        Process.Start(psi);
                    }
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
            bool uninstall = false;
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
                Installer.Uninstall(dir, silent);
                return 0;
            }
            if (silent)
            {
                try
                {
                    Installer.Install(dir);
                    if (!noRun)
                    {
                        ProcessStartInfo psi = new ProcessStartInfo(Path.Combine(dir, "CatCursor.exe"));
                        psi.WorkingDirectory = dir;
                        psi.UseShellExecute = true;
                        Process.Start(psi);
                    }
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
