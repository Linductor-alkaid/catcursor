<p align="center">
  <a href="https://cat-cursor-xi.vercel.app/"><img src="docs/images/cover.png" width="100%" alt="Cat Cursor · 非官方桌面复刻版 · Windows 与 Linux"></a>
</p>

<h1 align="center">Cat Cursor · 非官方桌面复刻版</h1>

<p align="center">
  <strong><a href="https://cat-cursor-xi.vercel.app/">体验并支持原版 Cat Cursor ↗</a></strong>
  &nbsp; · &nbsp; <a href="https://x.com/bitan_builds">原作者 Bitan Paul</a>
  &nbsp; · &nbsp; <a href="#linux">Linux 安装</a>
  &nbsp; · &nbsp; <a href="#wayland">Wayland 扩展</a>
  &nbsp; · &nbsp; <a href="#windows">Windows 安装</a>
</p>

移动鼠标，小猫会跟着跑；停下来，它会打盹。试试把毛线球拖到另一边，松开鼠标，看它伸爪去接。

> **请优先支持原作。** 这是个人学习项目，不是官方发行版，与原作者没有隶属关系。角色、动作和音效来自原版网页存档。本仓库的原创适配部分仅供个人非商业学习与技术参考，**禁止商用**。请保留原作署名和支持入口，详见 [使用许可](LICENSE)。

<p align="center">
  <img src="docs/images/desktop.gif" width="872" alt="Linux X11 实录：黑猫跟随定位点移动，抓住毛线球并把它甩出去">
  <br><sub>Linux X11 桌面实录 · 黑猫 · 125% 大小 · 定位圆点</sub>
</p>

## 先选运行方式

| 桌面环境 | 启动 Cat Cursor 后 | 验证情况 |
| :--- | :--- | :--- |
| Windows 10 / 11 x64 | 桌面跟随、毛线球和全局交互 | [Windows 使用说明](#windows) |
| Ubuntu 20.04 起 · Xorg / X11，已开启桌面合成 | 直接进入桌面跟随 | 20.04、22.04、24.04、26.04 隔离 X11 测试 |
| GNOME 46–50 · Wayland | [启用随包扩展](#wayland)后进入桌面跟随 | 46、50 已做隔离会话测试；47–49 仅做接口适配 |
| 旧版 GNOME、禁用扩展的 GNOME、KDE Plasma · Wayland | 可选[眨眼小猫光标](#theme)或窗口试玩 | GNOME 已验证；Plasma 只测过命令接口模拟 |
| 其他 Wayland 桌面 | 窗口试玩；支持 Xcursor 的桌面可尝试手动选主题 | 不提供全局交互 |

桌面跟随模式可选黑猫、橘色虎斑猫、棕色小狗、巴哥犬、腊肠犬、金丝熊和灰兔。可调 **50%–200%** 大小，切换「仅显示宠物」「定位圆点」「系统箭头」，也可以单独关闭音效和毛线球。只看动画、图鉴或骨骼不需要扩展。

<a id="linux"></a>
## Linux 安装

### 安装 `.deb` 并启动

请在本机[构建安装包](#deb-build)，使用与系统版本、架构匹配的文件。下面以 Ubuntu 24.04 amd64 为例：

```bash
sudo apt install ./dist/catcursor_0.3.1-1+ubuntu24.04_amd64.deb
catcursor
```

也可以用 `sudo dpkg -i ./dist/catcursor_0.3.1-1+ubuntu24.04_amd64.deb` 安装。若提示缺依赖，运行 `sudo apt -f install`，确认会安装所需组件后再继续。

**从 0.3.0 升级：** 先运行 `catcursor --exit`，再安装新版。GNOME Wayland 用户请保存工作，注销后重新登录，让 Shell 加载新版扩展（版本 3），再运行 `catcursor`。仅重启应用不会更新已加载的扩展。

安装后，在应用菜单中搜索 **Cat Cursor** 或以普通用户运行 `catcursor`。**不要用 sudo 启动。** 安装过程不会代替用户开启扩展、修改光标、注销桌面或设置自启动。

- **X11：** 直接移动鼠标试试。没有合成器时会打开试玩窗口。Ubuntu 20.04 / 22.04 的默认 GNOME 版本较旧，需要毛线球等完整交互时，请在登录界面选择 Xorg 会话。
- **Wayland：** 启动器优先尝试 GNOME 扩展，不可用时说明原因并提供兼容选项。单独设置 `GDK_BACKEND=x11` 不能让 XWayland 获得整个桌面的输入。
- **仅打开窗口：** `catcursor --play` 试玩，`catcursor --sheet` 查看动作图鉴，`catcursor --bones` 查看骨骼。单独打开时，关窗即退出。

<a id="wayland"></a>
### GNOME Wayland · 桌面跟随（实验性）

<p align="center">
  <img src="docs/images/wayland.png" width="920" alt="GNOME Wayland 实测截图：跟随指针、找回毛线球、按住拖动">
  <br><sub>来自关闭 XWayland 的嵌套 GNOME 46 会话，截取自原生 GTK 窗口上方。</sub>
</p>

1. 用 `gnome-shell --version` 确认版本。`.deb` 已包含 `catcursor@local`，**不需要再运行 `gnome/install.sh`**。
2. 首次启动时，阅读[扩展源码](gnome/extension.js)和权限说明，信任后选择「启用并启动」。扩展在 GNOME Shell 内运行，负责全局指针事件、窗口定位和光标恢复。启动命令返回终端后，桌面进程仍由扩展管理。
3. 若提示 **GNOME 尚未发现扩展**，说明当前会话还没有加载新安装的扩展。可以先选择「使用小猫光标」。保存工作、注销并重新登录一次，再启动 Cat Cursor。进入完整模式前，启动器会恢复它先前替换的主题。

**排查：** `gnome-extensions info catcursor@local` 可查看状态和路径。若全局扩展开关已关，程序不会代你打开。若以前手动安装过用户版，请先退出旧实例、禁用扩展，确认路径位于自己的用户扩展目录后再运行 `gnome-extensions uninstall catcursor@local`，重新登录以加载系统包。升级后若提示仍在使用旧版，也需重新登录。

**没有托盘图标？** 检查 AppIndicator / Ubuntu AppIndicators 扩展。它与负责跟随的 Cat Cursor 扩展不同。没有托盘也可用[快捷键和命令行](#controls)。桌面模式需要图形会话 D-Bus，音量联动需要 PulseAudio 或 `pipewire-pulse`。

<a id="theme"></a>
### 兼容模式 · 眨眼小猫光标

只想把普通箭头换成黑猫，或暂时无法使用 GNOME 扩展时，可直接运行：

```bash
catcursor --theme     # 切换到 Cat Cursor 主题，左耳尖是点击位置
catcursor --restore   # 恢复先前的主题，不退出试玩窗口
```

这是**持久的系统光标主题**，不需要后台进程。它只有眨眼动作，没有跟随物理、毛线球、按键反应或音效。文本、缩放等指针继承基础主题。某些应用会缓存或自行绘制指针，可能需要重新打开应用才能看到变化。

GNOME 使用当前用户的桌面设置；Plasma 需要 `kreadconfig6` 或 `kreadconfig5` 以及 `plasma-apply-cursortheme`。程序不会覆盖你后来手动选择的新主题。其他桌面若支持 Xcursor，可在光标设置中手动选择 **Cat Cursor**（目录名 `CatCursor`），也请手动恢复。

### 退出与卸载

**先恢复光标，再卸载包。** 每个启用过主题的用户都需要在自己的桌面会话中恢复一次。若已先卸载，可在系统设置中重新选择原来的光标主题。

```bash
catcursor --exit                             # 退出应用并恢复启动器替换的光标
gnome-extensions disable catcursor@local      # 仅 GNOME 且已启用时执行
sudo apt remove catcursor
```

<a id="deb-build"></a>
<details>
<summary><strong>从源码构建 .deb 或直接运行</strong></summary>

在项目根目录运行以下命令。先更新系统，尤其是 Ubuntu 20.04 的 WebKitGTK。构建使用系统 C++ 编译器和 Node.js，不需要 npm 安装依赖。

```bash
sudo apt update
sudo apt install g++ pkg-config nodejs libgtk-3-dev libayatana-appindicator3-dev \
  libxi-dev libxfixes-dev libx11-dev libpulse-dev \
  gstreamer1.0-plugins-good gstreamer1.0-pulseaudio \
  dpkg-dev desktop-file-utils python3-pil x11-apps

if apt-cache show libwebkit2gtk-4.1-dev 2>/dev/null | grep -q '^Package:'; then
  sudo apt install libwebkit2gtk-4.1-dev
else
  sudo apt install libwebkit2gtk-4.0-dev
fi

./package-deb.sh
ls -lh dist/*.deb
```

`package-deb.sh` 会先运行 `./build.sh`，再根据本机库生成依赖和版本号。请在目标发行版上分别构建，不要混用不同的 WebKitGTK 和系统 ABI。安装包只供个人本地学习，请勿发布或传播。

**不安装系统包：** 运行 `./build.sh`，X11 下直接启动 `./dist/catcursor`。若要在 GNOME 46–50 Wayland 上试用，运行 `./gnome/install.sh` 安装到当前用户目录，注销并重新登录，执行 `gnome-extensions enable catcursor@local` 和 `./dist/catcursor`。每次更新都需重新安装用户扩展并重新登录。未启用扩展时，独立程序只打开试玩窗口；`--theme` 和 `--restore` 仅由 `.deb` 启动器提供。

</details>

<a id="windows"></a>
## Windows 安装

需要 64 位 Windows 10 / 11、.NET Framework 4.8、Microsoft Edge WebView2 运行时和 Node.js。在项目根目录打开 PowerShell：

```powershell
.\build.ps1
.\dist\CatCursor.exe
```

首次构建会从 NuGet 下载固定版本的 WebView2 SDK 并校验 SHA-256。已有本地构建时，保留 `dist` 中的 DLL 和 `web` 文件夹，双击 `CatCursor.exe` 即可。右键通知区的黑猫图标打开设置，双击打开试玩。图标可能收在「显示隐藏的图标」中。

**一键安装包：** 已有 `dist` 构建时运行：

```powershell
.\packaging\windows\build-setup.ps1
```

会在 `dist` 生成单文件 `CatCursor-Setup-0.3.5.exe`，安装到 `%LOCALAPPDATA%\Programs\CatCursor`，创建桌面与开始菜单快捷方式，并在「设置 → 应用」中注册卸载项。推送 `v*` 标签时，GitHub Actions 的 `Build installers` 工作流会自动构建 Windows 安装包和 Ubuntu 22.04 / 24.04 的 `.deb`，并发布到 Release；也可以在 Actions 页面手动触发并下载构建产物（仅供个人学习使用，请勿传播）。

<a id="controls"></a>
## 在桌面上玩

| 你的操作 | 小猫的反应 |
| :--- | :--- |
| 缓慢移动、快速甩动、停住再移动 | 转身、走路、跑步；坐下、趴下、睡着再醒来 |
| 左键 / 右键 / 中键 | 左爪 / 右爪 / 双爪拍打 |
| 按住毛线球或线尾拖动，松手甩出 | 伸爪抓取，毛线球滚动、反弹 |
| 滚动滚轮 | 随滚动方向和速度翻滚 |
| 小幅匀速摇动 / 快速大幅摇动 | 转圈打呼噜 / 转晕摔倒 |
| 调节默认输出音量或静音 | 叫声、气泡和音量指示 |
| 系统指针进入可识别的忙碌状态（Windows / X11） | 额头出现加载动画，也可从托盘演示 |

**点击会穿过动画层**，只有毛线球和线尾会接收鼠标操作。按住 `Ctrl` 可穿过球点击下面的窗口。找不到球时，从托盘选择「找回毛线球」，它会回到鼠标所在显示器的工作区中央，闪现金色提示圈。多屏布局中，球会尽量避开面板和屏幕间的空白区。

| 控制 | Linux | Windows |
| :--- | :--- | :--- |
| 暂停 / 恢复 | `Ctrl + Shift + F8` | `Ctrl + Alt + F8` |
| 命令行暂停 / 恢复 | `catcursor --toggle` | `.\dist\CatCursor.exe --toggle` |
| 恢复跟随并找回球 | `catcursor --recall` | `.\dist\CatCursor.exe --recall` |
| 退出并恢复指针 | `catcursor --exit` | `.\dist\CatCursor.exe --exit` |

表中 Linux 命令使用 `.deb` 入口；直接运行源码构建时，将 `catcursor` 换成 `./dist/catcursor`。再次运行程序可打开试玩页。试玩窗口在前台时，桌面上的小猫会暂时隐藏。快捷键冲突时请使用托盘或命令行。两个平台都支持 `--active`：退出码 `0` 表示正在跟随，`2` 表示暂未跟随，`1` 表示没有桌面实例。

## 试玩与动作图鉴

<p align="center"><img src="docs/images/play.png" width="820" alt="离线试玩页：顶部可切换七个角色，底部有十一个互动按钮，右上角是虚拟文件 meow.txt"></p>

试玩页有 **11 个交互按钮**。试试拖动 `meow.txt`、调节虚拟音量，或按 `L` 演示加载。这里的文件都是模拟的，不会改动真实桌面。角色和音效开关与桌面同步。

| 动作图鉴 · Sprite sheet | 骨骼视图 · Mechanism |
| :---: | :---: |
| ![动作图鉴中的行走动画和逐帧控制](docs/images/sheet.png) | ![方形骨骼视图中的关节和运动方向](docs/images/bones.png) |
| 16 个动作、8 个方向、3 档速度 | 暂停、逐帧、拖动进度，观察关节如何联动 |

<details>
<summary><strong>指针、隐私与平台差异</strong></summary>

- **GNOME Wayland：** 扩展通过私有管道向配套客户端发送指针坐标、Ctrl 状态、鼠标按键、滚轮和显示器工作区。不读取键入的文本，不需要访问 `/dev/input`。暂停、进入概览或客户端心跳超时会恢复系统指针；禁用扩展会结束桌面进程。普通箭头根据指针热点近似判断，部分主题可能误判，暂不自动识别忙碌光标。
- **Linux X11：** 使用 XInput2 获取鼠标按键和滚轮，用 XFixes 临时隐藏普通箭头，不修改光标主题。动画心跳中断时会释放隐藏状态；进程结束后由 X 服务器清理。忙碌指针识别取决于主题提供的名称。桌面合成器管理的顶栏、概览和锁屏不能保证覆盖。
- Windows 通过原始输入观察鼠标。在任务栏、开始菜单等系统面板上，程序会临时切换为原生动画指针，大小与跟随距离受系统限制。独立看护进程负责恢复箭头。请用托盘退出；如同时强制结束两个进程后箭头异常，重新登录即可恢复。
- 独占全屏、受保护窗口、应用自绘指针可能绕过效果。两端均不设置开机自启，不保存鼠标轨迹。运行时资源来自本地，主动点击原作链接才会打开外部浏览器。
- Linux 设置：`${XDG_CONFIG_HOME:-~/.config}/catcursor/settings.txt`；Windows 设置与 WebView2 缓存：`%LOCALAPPDATA%\CatCursorXi`。

</details>

<details>
<summary><strong>开发与回归测试</strong></summary>

`tools/prepare.cjs` 检查 `upstream/` 快照并接入 `src/connect.js`，不改写存档。Windows 宿主在 `src/*.cs`，Linux 宿主在 `src/linux/`，GNOME Shell 扩展在 `gnome/`。不同 Ubuntu 版本请分别编译，不要把链接 WebKitGTK 4.1 的可执行文件直接复制到只有 4.0 的系统。

构建后，在独立虚拟显示器上测试。脚本使用临时用户目录和私有 D-Bus，不会移动真实桌面的鼠标。下面以 Ubuntu 24.04 为例，请替换成自己的包名：

```bash
sudo apt install xvfb xauth xcompmgr xdotool dbus-x11 python3-gi gir1.2-gtk-3.0 python3-pil
./tests/linux.sh
./tests/deb.sh dist/catcursor_0.3.1-1+ubuntu24.04_amd64.deb
# 仅 GNOME Shell 46 或 50，无参数时测试源码版
./tests/wayland.sh dist/catcursor_0.3.1-1+ubuntu24.04_amd64.deb
# GNOME 46：额外检查 150% 分数缩放、200% 整数缩放
CATCURSOR_TEST_SCALE=1.5 ./tests/wayland.sh
CATCURSOR_TEST_SCALE=2 ./tests/wayland.sh
```

- **X11：** `./tests/linux.sh` 在 Xvfb 中运行共享动画、图鉴、快速移动后的残影像素对比、拖放、Ctrl 穿透、快捷键和跨进程命令测试。`./tests/deb.sh` 还检查宿主依赖、私有 dpkg 数据库中的安装与卸载、桌面入口、主题恢复及包内 X11 程序，并在禁用 WebKit 合成、200% 缩放下重复检查拖影和命中位置。无需 sudo 运行测试。
- **Wayland：** 测试关闭 XWayland。GNOME 46 使用嵌套会话检查跟随、拖球、穿透、快速点击、滚轮、焦点、暂停、试玩、卡死保护和退出；包测试还验证首次授权和切换主题。GNOME 50 使用无头合成器、虚拟显示器和虚拟指针检查启动、点击穿透、拖球、暂停、恢复及退出。日志和 GNOME 46 截图位于 `test-output/wayland/`。
- **范围：** 音量和静音通知另用 PipeWire 虚拟输出测试。GNOME 46 嵌套会话另测了 150% / 200% 下的定位点、找回球和拖动。实体多屏、混合缩放、不同显卡驱动及真实 Plasma 会话仍需验证。

Windows 请先退出桌面实例，再运行 `dist\CatCursor.exe --test`，保持测试窗口可见。两端的截图和结果保存在 `test-output/`。如需额外检查 Windows 桌面命中，请重新启动普通实例、打开毛线球并露出部分桌面：

```powershell
& "$env:SystemRoot\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /nowarn:0649 /platform:x64 /out:.cache\DesktopProbe.exe src\Windows.cs tests\DesktopProbe.cs
.\.cache\DesktopProbe.exe --yarn
```

该检查不会打开文件或移动图标。退出码 `0` 表示通过，`1` 表示遮挡或毛线球未命中，`2` 表示未采到可见桌面。

</details>

## 原作、来源与许可

- **原作：** [Cat Cursor](https://cat-cursor-xi.vercel.app/) · [Bitan Paul / @bitan_builds](https://x.com/bitan_builds)。喜欢小猫，请到原站体验、分享原作链接并支持作者。两个平台的托盘菜单也提供「支持原版 · 打开官网」。
- **网页存档：** `upstream/index.html` 与 `upstream/app.js` 来自[固定版本的公开存档](https://github.com/w1258729725-hub/cat-cursor-windows/tree/e8d32b92fdbdf9a020b9dab3572cd7c4edb4b880/research/site)。本地版开放了存档中已有动画但标记为即将推出的五种动物，不代表原站当前发布状态。
- **字体与组件：** Figtree 来自[网页镜像](https://github.com/jiji262/cat-cursor/tree/8803d6aa897d755585956f4e090c7be00235b8ba/fonts)，遵循 [SIL OFL](web/OFL.txt)。WebView2 许可和声明随 Windows 构建一同保留。

**本项目不是原作授权的替代发行版。** [个人学习许可](LICENSE) 仅覆盖本仓库有权授权的原创部分，不授予原版网页、角色、美术、音效等素材的再分发权。原作素材的再发布授权尚未确认，请勿打包传播、售卖或用于商业产品。
