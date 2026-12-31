# 安装与操作

[返回项目首页](../README.md) · [创意工坊使用指南](workshop-guide.md) · [从源码构建](development.md)

[Windows](#windows) · [Linux](#linux) · [GNOME Wayland](#wayland) · [小猫光标主题](#theme) · [快捷键与互动](#controls) · [Studio](#studio)

| 桌面环境 | 启动方式 |
| :--- | :--- |
| Windows 10 / 11 x64 | [启动 CatCursor.exe](#windows)，从通知区打开设置 |
| Linux · 开启桌面合成的 Xorg / X11 | [启动 catcursor](#linux)，直接进入桌面跟随 |
| GNOME 46–50 · Wayland | [启用配套扩展](#wayland)，实验性桌面跟随 |
| 旧版 GNOME、禁用扩展的 GNOME、KDE Plasma · Wayland | [眨眼小猫光标](#theme)或窗口试玩 |
| 其他 Wayland 桌面 | 窗口试玩，支持 Xcursor 的桌面可尝试手动选择主题 |

试玩、图鉴、骨骼视图和工坊都可以单独打开，无需 GNOME 扩展。Studio 需要显卡驱动支持 OpenGL 3.3。

<a id="windows"></a>
## Windows 安装

**Windows 10 / 11 x64 可离线安装。** 两种包都包含桌面程序、Studio、音效、图标和字体，安装和首次启动都无需下载资源。访问原作网站才需要联网。

| 选择 | 用法 |
| :--- | :--- |
| 免安装 ZIP | 将 `CatCursor-Portable-0.4.2-x64.zip` 完整解压，双击 `CatCursor.exe`。无需 .NET Framework，保留同目录的 `CatCursorStudio.exe` 和整个 `assets` 文件夹 |
| 一键安装 | 双击 `CatCursor-Setup-0.4.2.exe`。安装器和卸载器使用 .NET Framework，建议预装 4.8。升级时选择已注册的安装目录，保留个人设置 |

升级前从通知区退出旧版。右键黑猫图标打开设置，双击打开试玩。图标可能收在「显示隐藏的图标」中。首次安装默认目录为 `%LOCALAPPDATA%\Programs\CatCursor`，也可选空文件夹。安装版可从桌面或开始菜单启动，在「设置 → 应用」中卸载。

如果手上只有源码，请看 [Windows 构建说明](development.md#windows-build)。如需完全禁用光标替换，先退出桌面实例，再从程序目录运行 `.\CatCursor.exe --no-cursor`。

<a id="linux"></a>
## Linux 安装

### 安装 `.deb` 并启动

选择与 Ubuntu 版本和架构对应的 `.deb`。如果手上只有源码，请先[构建安装包](development.md#deb-build)。离线安装须预先备齐系统依赖。下面以仓库 `dist/` 目录下的 Ubuntu 24.04 amd64 包为例，其他版本请替换路径和文件名。

```bash
sudo apt install ./dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb
catcursor
```

也可以运行 `sudo dpkg -i ./dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb`。缺依赖时运行 `sudo apt -f install`，确认安装清单后再继续。

**从 0.3 系列升级**　先运行 `catcursor --exit`。GNOME Wayland 用户如更新了扩展或配套客户端，请保存工作，注销并重新登录，确保 Shell 加载配套扩展（版本 3）。仅重启应用不会更新 Shell 已加载的扩展。

安装后，在应用菜单中搜索 **Cat Cursor** 或以普通用户运行 `catcursor`。**不要用 sudo 启动。** 安装过程不会自动开启扩展、修改光标、注销桌面或设置自启动。

- **X11**　开启合成器后可直接跟随。没有合成器时会打开试玩窗口。Ubuntu 20.04 和 22.04 自带的 GNOME 版本不在扩展支持范围内，需要全局跟随时请在登录界面选择 Xorg 会话。
- **Wayland**　启动器优先尝试 GNOME 扩展，不可用时会说明原因并提供兼容选项。单独设置 `GDK_BACKEND=x11` 不能让 XWayland 获得整个桌面的输入。
- **仅打开窗口**　运行 `catcursor --play` 试玩，`catcursor --sheet` 查看动作图鉴，`catcursor --bones` 查看骨骼，`catcursor --workshop` 打开[创意工坊](workshop-guide.md)。单独打开时，关窗即退出。

<a id="wayland"></a>
### GNOME Wayland · 桌面跟随（实验性）

1. 用 `gnome-shell --version` 确认版本。`.deb` 已包含 `catcursor@local`，**不需要再运行 `gnome/install.sh`**。
2. 首次启动时，阅读[扩展源码](../gnome/extension.js)和权限说明，信任后选择「启用并启动」。扩展在 GNOME Shell 内运行，负责全局指针事件、窗口定位和光标恢复。启动命令返回终端后，桌面进程仍由扩展管理。
3. 若提示 **GNOME 尚未发现扩展**，可先选择「使用小猫光标」。保存工作，注销并重新登录一次，再启动 Cat Cursor。进入完整模式前，启动器会恢复它先前替换的主题。

运行 `gnome-extensions info catcursor@local` 可查看扩展状态和路径。若全局扩展开关已关，程序不会代你打开。若以前手动安装过用户版，请先退出旧实例、禁用扩展，确认路径位于自己的用户扩展目录后再运行 `gnome-extensions uninstall catcursor@local`，重新登录以加载系统包。升级后若提示仍在使用旧版，也需重新登录。

**没有托盘图标？** 检查 AppIndicator / Ubuntu AppIndicators 扩展。它与负责跟随的 Cat Cursor 扩展不同。没有托盘也可用[快捷键和命令行](#controls)。桌面模式需要图形会话 D-Bus，音量联动需要 PulseAudio 或 `pipewire-pulse`。

<a id="theme"></a>
### 兼容模式 · 眨眼小猫光标

只想把普通箭头换成黑猫，或暂时无法使用 GNOME 扩展时，可在退出桌面跟随后使用光标主题。

```bash
catcursor --theme     # 切换到 Cat Cursor 主题，左耳尖是点击位置
catcursor --restore   # 恢复先前的主题，不退出试玩窗口
```

这是**持久的系统光标主题**，不需要后台进程。它只有眨眼动作，没有跟随物理、毛线球、按键反应或音效。文本、缩放等指针继承基础主题。某些应用会缓存或自行绘制指针，可能需要重新打开应用才能看到变化。

GNOME 使用当前用户的桌面设置。Plasma 需要 `kreadconfig6` 或 `kreadconfig5` 以及 `plasma-apply-cursortheme`。程序不会覆盖你后来手动选择的新主题。其他桌面若支持 Xcursor，可在光标设置中手动选择 **Cat Cursor**（目录名 `CatCursor`），也请手动恢复。

### 退出与卸载

**先恢复光标，再卸载包。** 每个启用过主题的用户都需要在自己的桌面会话中恢复一次。若已先卸载，可在系统设置中重新选择原来的光标主题。

```bash
catcursor --exit                             # 退出应用并恢复启动器替换的光标
gnome-extensions disable catcursor@local      # 仅 GNOME 且已启用时执行
sudo apt remove catcursor
```

<a id="controls"></a>
## 在桌面上玩

托盘可选黑猫、橘色虎斑猫、棕色小狗、巴哥犬、腊肠犬、金丝熊和灰兔。大小可调 **50%–200%**，可切换「仅显示宠物」「定位圆点」「系统箭头」，也可单独关闭音效和毛线球。

| 你的操作 | 小猫的反应 |
| :--- | :--- |
| 缓慢移动、快速甩动、停住再移动 | 转身、走路、跑步，坐下、趴下、睡着再醒来 |
| 左键 / 右键 / 中键 | 左爪 / 右爪 / 双爪拍打 |
| 轻点毛线球 | 抬爪、拍下，击中时球弹起并滚动 |
| 让宠物跑过毛线球 | 身体碰到球时，球沿碰撞方向滚开 |
| 按住毛线球或线尾拖动，松手甩出 | 抓取、滚动、反弹 |
| 滚动滚轮 | 随滚动方向和速度翻滚 |
| 小幅匀速摇动 / 快速大幅摇动 | 转圈打呼噜 / 转晕摔倒 |
| 调节默认输出音量或静音 | 叫声和音量指示 |
| 系统指针进入可识别的忙碌状态（Windows / X11） | 额头出现加载动画，也可从托盘演示 |

**点击会穿过宠物**，只有毛线球和线尾会接收鼠标操作。按住 `Ctrl` 可穿过球点击下面的窗口。找不到球时，从托盘选择「找回毛线球」，它会回到鼠标所在显示器的工作区中央，闪现金色提示圈。多屏布局中，球会尽量避开面板和屏幕间的空白区。

| 控制 | Linux | Windows |
| :--- | :--- | :--- |
| 暂停 / 恢复 | `Ctrl + Shift + F8` | `Ctrl + Alt + F8` |
| 命令行暂停 / 恢复 | `catcursor --toggle` | `.\CatCursor.exe --toggle` |
| 恢复跟随并找回球 | `catcursor --recall` | `.\CatCursor.exe --recall` |
| 退出并恢复指针 | `catcursor --exit` | `.\CatCursor.exe --exit` |

如果在 Windows 上强制结束了 CatCursor 和光标守护进程，箭头可能仍然隐形或显示为圆点。即使程序已经退出，也可以在程序目录运行 `.\CatCursor.exe --exit`。检测到残留的透明箭头或定位圆点时，程序会重新加载当前 Windows 光标方案。下次正常启动时也会自动检查。

Windows 命令假设你在程序目录中打开 PowerShell。Linux 命令使用 `.deb` 入口。直接运行源码构建时，将 `catcursor` 换成 `./dist/catcursor`。再次运行程序可打开试玩页，Studio 在前台时桌面宠物暂时隐藏。快捷键冲突时请使用托盘或命令行。两个平台都支持 `--active`，退出码 `0` 表示正在跟随，`2` 表示暂未跟随，`1` 表示没有桌面实例。

<a id="studio"></a>
## Cat Cursor Studio

从托盘打开试玩，点击顶部标签切换页面。也可以在启动程序时加参数，例如 `catcursor --play` 或 `.\CatCursor.exe --play`。

| 页面 | 参数 | 可以做什么 |
| --- | --- | --- |
| 试玩 | `--play` | 在模拟桌面试动作、拖动毛线球、调节虚拟音量 |
| 动作图鉴 | `--sheet` | 从 8 个方向查看 16 个动作，切换 3 档速度 |
| 骨骼视图 | `--bones` | 逐帧观察关节联动 |
| [创意工坊](workshop-guide.md) | `--workshop` | 导入作品或模型、编辑动画、切换宠物 |

![试玩页顶部可以切换宠物，底部可以触发不同动作](images/play.png)

试玩页有 **11 个交互按钮**。试试拖动 `meow.txt`、调节虚拟音量，或按 `L` 演示加载。这里的文件都是模拟的，不会改动真实桌面。角色和音效开关与桌面同步。试玩里的毛线球独立于桌面开关。

在动作图鉴或骨骼视图中，按空格键暂停或继续播放，左右方向键逐帧查看，上下方向键切换朝向。也可以点击底部缩略图直接选帧。

## 指针、隐私与平台差异

- **Windows**　「系统箭头」保留原指针。「仅显示宠物」和「定位圆点」会临时替换箭头，请从托盘或用 `--exit` 正常退出。默认情况下，开始菜单和通知中心等系统面板可能盖住宠物。详情见 [UIAccess 构建说明](development.md#windows-build)。
- **GNOME Wayland**　扩展通过私有管道向配套客户端发送指针坐标、Ctrl 状态、鼠标按键、滚轮和显示器工作区。不读取键入的文本，不需要访问 `/dev/input`。暂停、进入概览或客户端心跳超时会恢复系统指针。禁用扩展会结束桌面进程。普通箭头根据指针热点近似判断，部分主题可能误判，暂不自动识别忙碌光标。
- **Linux X11**　使用 XInput2 获取鼠标按键和滚轮，用 XFixes 临时隐藏普通箭头，不修改光标主题。动画心跳中断时会释放隐藏状态，进程结束后由 X 服务器清理。忙碌指针识别取决于主题提供的名称。合成器管理的顶栏、概览和锁屏无法保证覆盖。
- 独占全屏、受保护窗口、应用自绘指针可能绕过效果。两端均不设置开机自启，不保存鼠标轨迹。运行时资源来自本地，主动点击原作链接才会打开外部浏览器。
- Windows 设置保存在 `%LOCALAPPDATA%\CatCursorXi\settings.txt`。Linux 使用 `${XDG_CONFIG_HOME:-~/.config}/catcursor/settings.txt`。

若动画卡顿，可查阅[诊断日志说明](development.md#diagnostics)。
