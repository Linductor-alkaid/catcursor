<p align="center">
  <a href="https://cat-cursor-xi.vercel.app/"><img src="docs/images/cover.png" width="100%" alt="Cat Cursor · 非官方桌面复刻版 · Windows 与 Linux"></a>
</p>

<h1 align="center">Cat Cursor · 非官方桌面复刻版</h1>

<p align="center">
  <strong><a href="https://cat-cursor-xi.vercel.app/">体验并支持原版 Cat Cursor ↗</a></strong>
  &nbsp; · &nbsp; <a href="https://x.com/bitan_builds">原作者 Bitan Paul</a>
  &nbsp; · &nbsp; <a href="#workshop">创意工坊</a>
  &nbsp; · &nbsp; <a href="#linux">Linux 安装</a>
  &nbsp; · &nbsp; <a href="#wayland">Wayland 扩展</a>
  &nbsp; · &nbsp; <a href="#windows">Windows 安装</a>
</p>

移动鼠标，小猫会转身跟上来。让它从侧面碰一下毛线球，看球往哪边滚。还可以按住球或线尾拖动，松手把球甩出去。停一会儿，小猫会坐下、趴好，慢慢睡着。

> **请优先支持原作。** 这是独立的个人学习项目，与原作者没有隶属关系。角色、动作和音效来自原版网页存档。本仓库的原创适配部分仅供个人非商业学习与技术参考，**禁止商用**。请保留原作署名和支持入口，详见 [使用许可](LICENSE)。

<p align="center">
  <img src="docs/images/live-motion.gif" width="684" alt="原生版黑猫连续转向、抓球、松手与拍球">
  <br><sub>原生渲染器测试轨迹 · 黑点标出虚拟指针位置</sub>
</p>

## Cat Cursor 0.4.2 · EUI-NEO

**桌面跟随、音效、试玩和动作图鉴都能离线使用。** 小猫的朝向、步幅和落爪位置随鼠标轨迹实时计算。碰球、抓取、甩出和反弹沿用存档里的动作控制与物理逻辑。想对照旧版，可以查看 [v0.3.7](https://github.com/sudoevolve/catcursor-personal/tree/v0.3.7)。

- **日常跟随**　CPU 计算关节、步态、触球和反弹，用 PlutoVG 绘制宠物和毛线球。Windows 使用两个小型透明窗口，Linux 用 GTK 和 Cairo 更新动画所在区域。静止和睡眠时降低刷新频率。
- **试玩与图鉴**　Cat Cursor Studio 采用 [EUI-NEO v0.6.9](https://github.com/sudoevolve/EUI-NEO/tree/v0.6.9)，只在打开试玩、动作图鉴、骨骼视图或创意工坊时启动。Studio 用 OpenGL 绘制界面，宠物和球沿用桌面版的动画引擎。图鉴提供 7 个角色、16 个动作和 8 个观察方向，使用原作的帧数和时长。桌面跟随和试玩支持连续转向。
- **本地资源**　实时绘制宠物、毛线球和骨骼。图鉴仅保留当前大图和可见的 8 张缩略图。图标、音效和字体约占 3.2 MiB 磁盘空间。构建和运行都无需 Node.js、npm、WebView2 或 WebKitGTK。

### 先选运行方式

| 桌面环境 | 启动方式 |
| :--- | :--- |
| Windows 10 / 11 x64 | [启动 CatCursor.exe](#windows)，从通知区打开设置 |
| Linux · 开启桌面合成的 Xorg / X11 | [启动 catcursor](#linux)，直接进入桌面跟随 |
| GNOME 46–50 · Wayland | [启用配套扩展](#wayland)，实验性桌面跟随 |
| 旧版 GNOME、禁用扩展的 GNOME、KDE Plasma · Wayland | [眨眼小猫光标](#theme)或窗口试玩 |
| 其他 Wayland 桌面 | 窗口试玩，支持 Xcursor 的桌面可尝试手动选择主题 |

只看试玩、图鉴或骨骼无需 GNOME 扩展。Ubuntu 20.04、22.04、24.04 和 26.04 的 amd64 包均已在对应版本的用户空间通过 X11（Xvfb，100% / 200% 缩放）、Studio 启动和 `.deb` 隔离安装、卸载测试。四个环境共用宿主内核，未逐台验证实体机或显卡驱动。

Wayland 桌面跟随已验证 Ubuntu 24.04 的 GNOME Shell 46（嵌套会话）和 Ubuntu 26.04 的 GNOME Shell 50（无头会话）。扩展也声明兼容 GNOME 47–49，但尚未实测。

<a id="windows"></a>
## Windows 安装

**Windows 10 / 11 x64 可离线安装。** 两种包都包含桌面程序、Studio、音效、图标和字体，安装和首次启动都无需下载资源。Studio 需要支持 OpenGL 3.3 的显卡驱动。访问原作网站才需要联网。

| 选择 | 用法 |
| :--- | :--- |
| 免安装 ZIP | 将 `CatCursor-Portable-0.4.2-x64.zip` 完整解压，双击 `CatCursor.exe`。无需 .NET Framework，保留同目录的 `CatCursorStudio.exe` 和整个 `assets` 文件夹 |
| 一键安装 | 双击 `CatCursor-Setup-0.4.2.exe`。安装器和卸载器使用 .NET Framework，建议预装 4.8。升级时选择已注册的安装目录，保留个人设置 |

升级前从通知区退出旧版。右键黑猫图标打开设置，双击打开试玩。图标可能收在「显示隐藏的图标」中。首次安装默认目录为 `%LOCALAPPDATA%\Programs\CatCursor`，也可选空文件夹。安装版可从桌面或开始菜单启动，在「设置 → 应用」中卸载。

### 从源码构建

安装 Visual Studio 的「使用 C++ 的桌面开发」工作负载、Windows SDK、CMake 3.18 或更高版本和 Git。首次下载 C++ 依赖通常需要联网。建议使用 Visual Studio 2022 或更新版本。Studio 使用 GLFW 和 OpenGL，请安装显卡驱动。先退出正在运行的旧版和 Studio，在项目根目录打开 PowerShell。

```powershell
.\build.ps1
.\dist\CatCursor.exe
```

只想保留系统指针、完全禁用光标替换时，先退出桌面实例，再运行 `.\dist\CatCursor.exe --no-cursor`。

#### 让小猫盖住开始菜单和系统浮层（UIAccess 构建）

Windows 8 起桌面 z 序按 band（`ZBID_*`）分层：开始菜单、搜索、通知中心、控制中心等系统浮层在比普通置顶窗口更高的 band，默认构建的小猫只能从它们下方经过。需要**管理员身份**的 PowerShell 运行：

```powershell
.\build.ps1 -UiAccess
& 'C:\Program Files\CatCursor\CatCursor.exe'
```

脚本会构建带 `uiAccess="true"` 清单的 `CatCursor.exe`，创建（或复用）本机自签名代码签名证书，把证书加入「受信任的根证书颁发机构」，签名后连同 Studio 与资源安装到 `C:\Program Files\CatCursor`。运行时浮层进入最高的 `ZBID_UIACCESS` band（`CatCursor.exe --band` 应输出 `uiAccess=1 band=2`），开始菜单、搜索、通知中心、控制中心和任务管理器置顶窗口都会被小猫盖住；锁屏、UAC 安全桌面和独占全屏程序仍在最上层。未启用 `-UiAccess`、或证书不被信任时，程序自动回退到普通构建的行为。

清理：退出后删除 `C:\Program Files\CatCursor`，在 `certlm.msc` 的「个人 → 证书」和「受信任的根证书颁发机构 → 证书」中删除 `CatCursor UIAccess (Local)`。再次运行不带 `-UiAccess` 的 `.\build.ps1` 会把 `dist` 还原为普通构建，但不会改动 Program Files 里的已安装副本。

### 生成离线安装包和免安装 ZIP

构建完成后运行下列命令。两个文件都生成在 `dist` 目录。测试会核对安装器内嵌压缩包、解压文件、卸载清单和 ZIP 的一致性，并从临时目录运行桌面测试。它不会注册软件、创建快捷方式或替换系统指针。

```powershell
.\packaging\windows\build-setup.ps1
.\tests\package.ps1 -RunDesktop
```

<a id="linux"></a>
## Linux 安装

### 安装 `.deb` 并启动

先在目标系统上[构建安装包](#deb-build)。Linux 离线安装须预先备齐系统动态库和包依赖。下面以 Ubuntu 24.04 amd64 为例，请按本机发行版和架构替换文件名。

```bash
sudo apt install ./dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb
catcursor
```

也可以运行 `sudo dpkg -i ./dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb`。缺依赖时运行 `sudo apt -f install`，确认安装清单后再继续。

**从 0.3 系列升级**　先运行 `catcursor --exit`。GNOME Wayland 用户如更新了扩展或配套客户端，请保存工作，注销并重新登录，确保 Shell 加载配套扩展（版本 3）。仅重启应用不会更新 Shell 已加载的扩展。

安装后，在应用菜单中搜索 **Cat Cursor** 或以普通用户运行 `catcursor`。**不要用 sudo 启动。** 安装过程不会自动开启扩展、修改光标、注销桌面或设置自启动。

- **X11**　开启合成器后可直接跟随。没有合成器时会打开试玩窗口。Ubuntu 20.04 和 22.04 自带的 GNOME 版本不在扩展支持范围内，需要全局跟随时请在登录界面选择 Xorg 会话。
- **Wayland**　启动器优先尝试 GNOME 扩展，不可用时会说明原因并提供兼容选项。单独设置 `GDK_BACKEND=x11` 不能让 XWayland 获得整个桌面的输入。
- **仅打开窗口**　运行 `catcursor --play` 试玩，`catcursor --sheet` 查看动作图鉴，`catcursor --bones` 查看骨骼。单独打开时，关窗即退出。

<a id="wayland"></a>
### GNOME Wayland · 桌面跟随（实验性）

1. 用 `gnome-shell --version` 确认版本。`.deb` 已包含 `catcursor@local`，**不需要再运行 `gnome/install.sh`**。
2. 首次启动时，阅读[扩展源码](gnome/extension.js)和权限说明，信任后选择「启用并启动」。扩展在 GNOME Shell 内运行，负责全局指针事件、窗口定位和光标恢复。启动命令返回终端后，桌面进程仍由扩展管理。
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

<a id="deb-build"></a>
<details>
<summary><strong>从源码构建 Linux 版或制作 .deb</strong></summary>

请在目标版本的 Ubuntu 上分别构建。先在仓库根目录安装公共依赖，再按本机版本选择工具链。切换系统或编译器时，请使用独立的源码目录，不要复用 `.cache/native-linux`。

```bash
sudo apt update
sudo apt install build-essential git pkg-config ninja-build \
  libgtk-3-dev libayatana-appindicator3-dev libpulse-dev libglib2.0-dev \
  libcurl4-openssl-dev libgl-dev libegl-dev \
  libx11-dev libxext-dev libxrandr-dev libxinerama-dev libxcursor-dev \
  libxi-dev libxfixes-dev libwayland-dev wayland-protocols libxkbcommon-dev \
  dpkg-dev desktop-file-utils python3-pil x11-apps

. /etc/os-release
case "$VERSION_ID" in
  20.04)
    sudo apt install g++-10 libdouble-conversion-dev python3-pip
    python3 -m pip install --user --only-binary=:all: cmake==3.31.6
    export PATH="$HOME/.local/bin:$PATH" CC=gcc-10 CXX=g++-10 ;;
  22.04) sudo apt install g++-12 cmake; export CC=gcc-12 CXX=g++-12 ;;
  24.04) sudo apt install g++-13 cmake; export CC=gcc-13 CXX=g++-13 ;;
  26.04) sudo apt install g++-15 cmake; export CC=gcc-15 CXX=g++-15 ;;
esac
./package-deb.sh
ls -lh dist/*.deb
```

`package-deb.sh` 会运行 `./build.sh`，为桌面程序、Studio 和共享引擎计算动态库依赖，再打包启动器、光标主题与 GNOME 扩展。Ubuntu 20.04 的系统 CMake 低于项目要求的 3.18，且 GCC 10 的标准库缺少浮点 `std::to_chars`。构建时仅在检测到缺少该接口时使用 `double-conversion` 格式化波纹透明度，不引入脚本引擎。

**不安装系统包**　仅运行 `./build.sh`，X11 下直接启动 `./dist/catcursor`。移动构建产物时，请将 `catcursor`、`CatCursorStudio`、`libcatcursor_engine.so` 和 `assets/` 保留在同一目录。

如需在 GNOME 46–50 Wayland 上试用，运行 `./gnome/install.sh` 安装到当前用户目录，注销并重新登录，执行 `gnome-extensions enable catcursor@local` 和 `./dist/catcursor`。更新后请重新安装用户扩展并重新登录。未启用扩展时，独立程序只打开试玩窗口。`--theme` 和 `--restore` 仅由 `.deb` 启动器提供。

</details>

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
| 命令行暂停 / 恢复 | `catcursor --toggle` | `.\dist\CatCursor.exe --toggle` |
| 恢复跟随并找回球 | `catcursor --recall` | `.\dist\CatCursor.exe --recall` |
| 退出并恢复指针 | `catcursor --exit` | `.\dist\CatCursor.exe --exit` |

Linux 命令使用 `.deb` 入口。直接运行源码构建时，将 `catcursor` 换成 `./dist/catcursor`。再次运行程序可打开试玩页，Studio 在前台时桌面宠物暂时隐藏。快捷键冲突时请使用托盘或命令行。两个平台都支持 `--active`，退出码 `0` 表示正在跟随，`2` 表示暂未跟随，`1` 表示没有桌面实例。

<a id="workshop"></a>
## 创意工坊 · 自定义宠物

在 Studio 选择「创意工坊」，点 **模型示例 → 编辑动画**，试着给橘灯小狐做一个歪头动作。也可以点「导入模型」直接选择 Blender 导出的 GLB。也可以直接运行 `catcursor --workshop` 或 `.\dist\CatCursor.exe --workshop`。

<p align="center"><img src="docs/images/workshop.png" width="820" alt="创意工坊预览薄荷虎斑的骨骼与连续转向，左侧是本地作品列表，右侧可导出或使用作品"></p>

- **模型作品（`model`）**　支持自带蒙皮和骨骼的 GLB / glTF。绑定已有动作，或在 Studio 选择关节、调整 XYZ 转角、打关键帧。自定义动作随作品包分享。

<p align="center"><img src="docs/images/workshop-editor.png" width="820" alt="橘灯小狐的动画编辑器，选中头部关节并在时间轴中点设置 20 度旋转"></p>

- **骨骼作品（`rig`）**　只需一份 `manifest.json`。从七个内置体型中选择模板，自定义配色、头身比例、爪子、尾巴和关节关键帧。桌面和试玩支持连续转向，工坊可拖动角度并显示骨骼。
- **帧图作品（`sprite`）**　一张透明的 `pet.png` 加一份 `manifest.json`，从一帧待机开始，按需补充走路、拍爪、滚动、睡觉等 16 种动作。支持左右镜像。

工坊离线工作，支持导入、预览、切换和导出。分享时发送完整作品文件夹即可。系统指针设置独立保留。

[创作指南与接口文档](docs/workshop.md) · [JSON Schema](docs/workshop.schema.json) · [小狐模型](assets/workshop/ember/model.glb) · [薄荷虎斑示例](assets/workshop/mint/manifest.json) · [豆芽啾示例](assets/workshop/sprout/)

## 试玩与动作图鉴

可从托盘进入 Studio。两个平台都可以给桌面程序附加 `--play`、`--sheet`、`--bones` 参数，分别打开试玩、动作图鉴、骨骼视图。例如 Windows 运行 `.\dist\CatCursor.exe --sheet`。

<p align="center"><img src="docs/images/play.png" width="820" alt="Cat Cursor Studio 试玩页，顶部切换七个角色，底部有十一个互动按钮"></p>

试玩页有 **11 个交互按钮**。试试拖动 `meow.txt`、调节虚拟音量，或按 `L` 演示加载。这里的文件都是模拟的，不会改动真实桌面。角色和音效开关与桌面同步。试玩里的毛线球独立于桌面开关。

| 动作图鉴 · Sprite sheet | 骨骼视图 · Mechanism |
| :---: | :---: |
| ![动作图鉴中的行走动画和逐帧控制](docs/images/sheet.png) | ![骨骼视图中的关节和运动方向](docs/images/bones.png) |
| 16 个动作、8 个方向、3 档速度 | 暂停、逐帧、拖动进度，观察关节如何联动 |

按空格键暂停或继续播放，左右方向键逐帧查看，上下方向键切换朝向。也可以点击底部缩略图直接选帧。

<details>
<summary><strong>指针、隐私与平台差异</strong></summary>

- **Windows**　小猫始终在同一个可穿透点击的透明置顶窗口里跟随鼠标，毛线球留在工作区。经过任务栏和弹窗时保持原大小和跟随间距；窗口弹出或切到前台时由系统事件立即修正前后顺序，睡眠动画也能响应，其余时间每 250 ms 才做一次兜底巡检，不逐帧遍历 z 序。普通构建的浮层位于桌面 band，开始菜单、应用预览、通知中心和控制中心等更高 band 的系统浮层会把小猫盖住，此时小猫沿原轨迹从面板下方经过；用 `build.ps1 -UiAccess` 生成、签名并安装到 Program Files 的版本会把浮层放进最高的 `ZBID_UIACCESS` band，可以盖住这些系统浮层（锁屏、UAC 安全桌面和独占全屏除外）。“系统箭头”模式保留原指针。只有“仅显示宠物”和“定位圆点”需要守护进程临时替换箭头，请通过托盘或 `--exit` 退出以恢复原指针。
- **GNOME Wayland**　扩展通过私有管道向配套客户端发送指针坐标、Ctrl 状态、鼠标按键、滚轮和显示器工作区。不读取键入的文本，不需要访问 `/dev/input`。暂停、进入概览或客户端心跳超时会恢复系统指针。禁用扩展会结束桌面进程。普通箭头根据指针热点近似判断，部分主题可能误判，暂不自动识别忙碌光标。
- **Linux X11**　使用 XInput2 获取鼠标按键和滚轮，用 XFixes 临时隐藏普通箭头，不修改光标主题。动画心跳中断时会释放隐藏状态，进程结束后由 X 服务器清理。忙碌指针识别取决于主题提供的名称。合成器管理的顶栏、概览和锁屏无法保证覆盖。
- 独占全屏、受保护窗口、应用自绘指针可能绕过效果。两端均不设置开机自启，不保存鼠标轨迹。运行时资源来自本地，主动点击原作链接才会打开外部浏览器。
- Windows 设置保存在 `%LOCALAPPDATA%\CatCursorXi\settings.txt`。Linux 使用 `${XDG_CONFIG_HOME:-~/.config}/catcursor/settings.txt`。

</details>

## 卡顿诊断

桌面端和 Studio 在帧间隔或单次处理耗时达到 100 ms 时异步写入 `slow-frames.log`。同样达到 100 ms 的音频操作单独写入 `slow-audio.log`。日志按本地时间记录，首次出现慢操作时创建，单个文件达到 1 MiB 后从头写入。

- Linux 默认目录为 `~/.local/state/catcursor/`，设置了 `XDG_STATE_HOME` 时使用 `$XDG_STATE_HOME/catcursor/`。
- Windows 目录为 `%LOCALAPPDATA%\CatCursorXi\`。
- `gap_ms` 是两次更新开始之间的间隔，`work_ms` 是本次处理耗时。若前者大、后者小，请结合上一帧耗时和系统日志判断。主动暂停后恢复跟随会重置计时。
- `update_ms` 和 `draw_ms` 分别记录更新与绘制阶段。Linux 的 GTK 实际绘制另记为 `gtk-paint`，Studio 将更新和界面构建分开记录。日志不测量合成器最终上屏时间。

## 开发与回归测试

首次构建通常需要联网以获取第三方源码。CMake 优先复用与锁定提交一致的同级 `../EUI-NEO` 源码，也可以将环境变量 `EUI_NEO_DIR` 指向本地 v0.6.9 源码。PlutoVG 和 Kairo 使用 [CMakeLists.txt](CMakeLists.txt) 锁定的版本。已备齐三份源码时，可在配置 CMake 时指定本地 `EUI_NEO_DIR`、`FETCHCONTENT_SOURCE_DIR_PLUTOVG` 和 `FETCHCONTENT_SOURCE_DIR_KAIRO`，并设 `FETCHCONTENT_FULLY_DISCONNECTED=ON`。

[audio.h](src/native/audio.h) 使用 [Kairo v0.7.4](https://github.com/Linductor-alkaid/kairo/tree/v0.7.4) 的独立头文件 `SerialExecutionContext`，按需创建串行工作线程。播放器在该线程初始化、加载、播放和释放。只保留最新的待处理音效，加载完成时跳过已被替换或已等待 250 ms 的请求。连续使用时复用设备，静音、暂停跟随或约 30 秒没有新音效时释放设备。

[clips.cpp](src/native/clips.cpp) 实现 16 个动作的采样，以及猫、犬、巴哥、腊肠犬、仓鼠和兔子的动作变体。[keyframes.cpp](src/native/keyframes.cpp) 定义关键姿态、命中点和各组通道的延时曲线，所有场景共享同一份只读数据。实时播放与 Studio 图鉴共用采样器。图鉴从 [clips.h](src/native/clips.h) 的动作目录读取帧数、时长和循环方式，独立采样和绘制，不覆盖实时快照。

[motion.cpp](src/native/motion.cpp) 用 70 个姿态通道计算关键帧插值、双爪混合、动作过渡、待机呼吸与眨眼、身体惯性和视线跟随。指针追随、转向、冲刺与后退避让也在这里按最长 6 ms 的子步计算。[gait.cpp](src/native/gait.cpp) 生成各物种的走跑姿态，处理步态切换、步幅、腾空、四爪贴地、补步和拍爪或拖拽时的落点修正。每种足迹用 72 个相位样本计算步幅中点和腾空区间，切步时从中选取 24 组足端坐标匹配当前落点，无需重新生成完整姿态。

[pose.cpp](src/native/pose.cpp) 和 [samples.cpp](src/native/samples.cpp) 负责骨骼解算、四肢与尾巴贴地、几何采样和投影。[face.cpp](src/native/face.cpp) 绘制眼睛、猫和仓鼠的嘴部、仓鼠和兔子的鼻子及加载标记。[dog.cpp](src/native/dog.cpp) 计算三种犬的体型、垂耳、下颌与舌头。轮廓采样与 [markings.cpp](src/native/markings.cpp) 的分层绘制共用同一组耳朵和口鼻剖面，后者还处理犬类色块、眉斑和遮挡。[stripes.cpp](src/native/stripes.cpp) 绘制橘猫条纹。[small_pet.cpp](src/native/small_pet.cpp) 在快照上调整仓鼠和兔子的体型、抬爪、眨眼和尾部姿态，计算耳朵、脸颊与鼻子的动作，处理斑块、遮挡和分层绘制。

实时更新在基础动作上依次叠加拍爪、拉伸和叫声，再处理过渡、落脚和特效。所有动作的 70 个通道都留在 C++，绘制直接读取最终姿态快照。[layers.cpp](src/native/layers.cpp) 按角色选择体型、配色和绘制顺序，毛色填充与斑纹裁剪共用轮廓。[effects.cpp](src/native/effects.cpp) 和 [bubble.cpp](src/native/bubble.cpp) 直接读取骨骼和姿态，绘制星星、爱心、呼噜、击爪、睡眠标记、叫声气泡和骨骼预览。

[yarn_physics.cpp](src/native/yarn_physics.cpp) 计算毛线球的碰撞、抓取跟随、滚动、反弹和 15 个绳点的位置。每个场景独立保存球和绳子的状态，[yarn.cpp](src/native/yarn.cpp) 绘制时直接读取这份状态。

[gesture.cpp](src/native/gesture.cpp) 根据连续折返的方向、长度和速度区分轻摇和猛摇。[controller.cpp](src/native/controller.cpp) 处理动作切换、连击队列、休息与唤醒，向绘制层提供最终姿态。[scene.cpp](src/native/scene.cpp) 管理输入、拖放、互动演示和音效事件，按最长 50 ms 的时间步推进控制器与毛线球。引擎不再嵌入 JavaScript 或依赖脚本运行时。GNOME Shell 扩展和测试探针仍使用 JavaScript，不参与动画计算或宠物绘制。

Windows（含 UIAccess）、Linux 和 Studio 的宠物、毛线球、骨骼预览都由同一个 C++ 引擎通过 PlutoVG 直接绘制到像素缓冲区，没有浏览器渲染后备路径。[assets](assets/) 只保留界面图标和 43 个音效，字体随 EUI-NEO 构建一起复制。

共享动画引擎、Windows 宿主和 Studio 在 [src/native/](src/native/)，Linux 宿主在 [src/linux/](src/linux/)，GNOME Shell 扩展在 [gnome/](gnome/)。Linux 桌面程序与 Studio 共用私有库 `libcatcursor_engine.so`，日常跟随不启动 Studio。Linux 宿主接收 X11 事件或通过私有管道接收 GNOME 扩展的事件，随后直接调用 C++ 引擎。

### Windows

在项目根目录运行以下命令。测试实例使用独立的控制通道。

```powershell
.\tests\windows.ps1 -Benchmark
```

脚本会暂停动画并检查新弹窗出现时能否立即恢复置顶。随后还会在移动中反复打开和关闭模拟弹窗，逐帧检查宠物窗口是否始终可见、保持置顶和点击穿透，并对照动画坐标核对窗口位置和大小。还会测试指针样式、暂停、找回毛线球与退出。附加 `-Taskbar` 会在主屏的真实任务栏上短暂显示测试猫，核对桌面合成后的像素和点击目标。请先解锁桌面，确保任务栏可见且未被其他窗口覆盖。附加 `-Start` 会在 UIAccess 构建中短暂打开并关闭开始菜单，采样合成像素确认小猫位于开始菜单之上（普通构建输出 `skipped`），同样需要已解锁的交互桌面。CTest 另行检查多档 DPI、负坐标显示器及穿过任务栏边界时的连续运动。自动测试不会移动真实鼠标、替换系统指针或改写设置。

附加 `-Benchmark` 会让模型按固定轨迹移动，再保持静止，分别报告进程 CPU 时间、占整机 CPU 的百分比、平均工作集和私有内存。基准关闭音效、托盘和守护进程，不包含 Studio、系统合成器或 GPU 占用。短时间内计时器可能显示 0，不能据此推断零开销。

### Linux

在目标系统完成构建后，用普通用户运行。脚本使用临时配置、隔离显示器和私有 D-Bus。下列命令按 Ubuntu 24.04 amd64 举例，其他版本请替换包名。

```bash
# 20.04 / 22.04 请将 adwaita-icon-theme 换成 adwaita-icon-theme-full
sudo apt install xvfb xauth xcompmgr xdotool procps dbus-x11 python3-gi gir1.2-gtk-3.0 python3-pil \
  gsettings-desktop-schemas fonts-dejavu-core libgl1-mesa-dri libglx-mesa0 adwaita-icon-theme
./tests/linux.sh
./tests/deb.sh dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb

# 仅 GNOME Shell 46 或 50，无参数时测试源码版
./tests/wayland.sh dist/catcursor_0.4.2-1+ubuntu24.04_amd64.deb
# 仅 GNOME 46，额外检查 150% 和 200% 缩放
CATCURSOR_TEST_SCALE=1.5 ./tests/wayland.sh
CATCURSOR_TEST_SCALE=2 ./tests/wayland.sh
```

- CTest 的 `workshop` 在临时配置目录检查导入导出、非法清单、损坏图片、镜像、动作回退、骨骼模板、模型蒙皮、动作绑定、关键帧保存、连续转向、切换角色和设置持久化。
- CTest 的 `motion` 直接检查 C++ 的摇动识别、连击队列、冲击关键帧、部件延时、跨角度混合、镜像和过渡中断、指针追随和转向、走跑切换、落脚顺序、缩放平移、拍爪与拖拽、毛线球的平移、击打与抓取、犬类垂耳与口鼻、兔耳骨骼与轮廓的时序和仓鼠脸颊形变，无需创建绘图表面。
- CTest 的 `native_only` 扫描产物中的脚本引擎标记。Linux 检查动态依赖（包括私有引擎），Windows 扫描两个程序中的浏览器运行库标记。
- `tests/linux.sh` 使用 Xvfb 检查残影、拖放、Ctrl 穿透、快捷键和跨进程命令，确认日常跟随不启动 Studio、不加载 WebKit 或 QuickJS。随后打开图鉴，确认 Studio 窗口可见且加载了原生引擎，再发送工坊、骨骼和试玩命令。
- `tests/deb.sh` 使用私有 dpkg 数据库，检查两个程序能否加载包内引擎、私有引擎目录是否混入网页或脚本文件、包是否引入浏览器或 QuickJS 依赖，以及安装与卸载、桌面入口、资源清单和主题恢复，还会在 100% 和 200% 缩放下运行包内 X11 程序。Plasma 部分只模拟命令接口。
- `tests/wayland.sh` 关闭 XWayland，GNOME 46 使用嵌套会话，GNOME 50 使用无头合成器和虚拟指针。日志和 GNOME 46 截图位于 `test-output/wayland/`。

[Build installers 打包示例](packaging/installers.yml.example) 包含 Windows x64 离线安装器、免安装 ZIP，并在 Ubuntu 20.04 / 22.04 / 24.04 / 26.04 容器中分别构建 `.deb`、运行 X11 和安装包测试。本仓库未启用该工作流。示例中由标签触发的任务还会发布构建产物，请遵循下方许可，勿对外分发原作素材。

### 动画逐像素对照与性能回归（Linux）

用同一台机器、同一编译器和 Release 配置构建两版引擎。下面以迁移前的 `f1c873c` 为基线，从仓库根目录运行；已有基线库时可跳过前两步，直接传入其所在目录。两版 `libcatcursor_engine.so` 的 C++ ABI 必须兼容。工坊扩展了 `Settings`，请使用更新后的准备脚本在新目录重新构建旧版对照库。

```bash
python3 tests/prepare-animation-control.py --layout-only .cache/animation/reference
(cd .cache/animation/reference && ./build.sh)
./build.sh
cmake --build .cache/native-linux --target cat_replay
python3 tests/compare-animation.py .cache/animation/reference/dist dist --all-clips --large-gallery --pursuit --gait --effects --controller
```

- 同一回放程序分别加载两版库，向 7 个角色输入固定时间步、指针轨迹、拖拽、点击和 11 种互动，覆盖 100%、150%、200% 屏幕缩放。每个角色另有 320 帧连续操作，覆盖拍爪连击、滚轮、加载、拖放、休息与唤醒。逐帧比较位置、动作状态、毛线轨迹、图层边界和完整 BGRA 字节，任一差异即失败。
- 图鉴默认每个动作、方向抽一帧（总计 5,852 帧）；`--all-clips` 覆盖 16 个动作 × 8 个方向的每一帧（总计 29,932 帧），按动作和方向交替开关骨骼视图。加上 `--large-gallery` 会另起场景，在 640 × 640 的高精度路径抽查 896 帧。`--pursuit` 另加 1,792 帧，以 4–80 ms 变化的时间步检查指针绕圈、折返、跨屏跳变与急停。`--gait` 另加 1,568 帧，检查慢行、冲刺、急停和拍爪期间切换角色与缩放，全程不重置控制器。`--effects` 另加 756 帧，检查毛线球召回闪光、加载、音量变化触发的叫声、角色切换和穿插绘制的骨骼预览。`--controller` 另加 3,584 帧，用实际指针折返触发轻摇和猛摇，检查睡眠与唤醒、冲刺连击、反向滚轮、长按与毛线球演示。六个选项同时启用共对照 38,528 帧，不改变性能测试的工作量。
- 对照通过后，固定在同一逻辑 CPU 上，两版进程在每批开始前同步，依次运行同一小段操作（4 帧移动、6 帧互动或 320 帧仅更新），按角色和轮次交换先后顺序，通信不计时。每轮普通 742 帧、高精度 140 帧，整帧耗时包含输入处理、动画更新及宠物与毛线球绘制。不计初始化、预热、像素对照、图鉴和系统合成。另将连续操作重复 3 次（每轮 6,720 帧），只计输入与 `Engine::tick`，不调用绘制，不计入整帧合计。
- 默认 5 轮，普通、高精度、整帧合计和仅更新四项都须每帧平均耗时的轮间中位数下降且过半轮次更快，否则返回非零。可用 `--cpu` 指定核心、`--rounds` 增加轮次。分阶段迁移时，先备份上阶段通过验收的库并将其作为第一个参数，再单独与迁移前基线比较。

Ubuntu 20.04、22.04、24.04 和 26.04 的 amd64 安装包分别解包后，与各自系统上编译的 `f1c873c` 对照，每版 38,528 帧的状态和像素均一致。

直接与 `f1c873c` 比较测得的是整版收益，包含光栅优化。要单独评估动画迁移收益，可以用 [prepare-animation-control.py](tests/prepare-animation-control.py) 从该提交导出一份对照源码。它保留 JS 动作、骨骼和分层绘制，只同步 PlutoVG 内存池、阴影排序、距离场、轮廓扫描及填充与裁剪复用。目标目录必须不存在，仓库中须有基线提交。

```bash
python3 tests/prepare-animation-control.py .cache/animation/js-control
(cd .cache/animation/js-control && ./build.sh)
python3 tests/compare-animation.py .cache/animation/js-control/dist dist --pursuit --gait --effects --controller --rounds 7
```

## 原作、来源与许可

- **原作**　[Cat Cursor](https://cat-cursor-xi.vercel.app/) · [Bitan Paul / @bitan_builds](https://x.com/bitan_builds)。喜欢小猫，请到原站体验、分享原作链接并支持作者。两个平台的托盘菜单都提供支持原版的入口。
- **动作和资源来源**　骨骼、动作控制、毛线球和音效改编自[固定版本的原作存档](https://github.com/w1258729725-hub/cat-cursor-windows/tree/e8d32b92fdbdf9a020b9dab3572cd7c4edb4b880/research/site)。完整网页和旧版字体许可保留在 [v0.3.7](https://github.com/sudoevolve/catcursor-personal/tree/v0.3.7)。本地版开放了存档中已有动画但标记为即将推出的五种动物，不代表原站当前发布状态。
- **字体和图标**　原生版所用的字体、图标字体来自 EUI-NEO，遵循各自上游许可。
- **原生组件**　[EUI-NEO v0.6.9](https://github.com/sudoevolve/EUI-NEO/tree/v0.6.9)、[PlutoVG](https://github.com/sammycage/plutovg) 和 [Kairo](https://github.com/Linductor-alkaid/kairo) 各自遵循上游许可。构建所用提交见 [CMakeLists.txt](CMakeLists.txt)。

**本项目仅供个人学习，未确认原作素材的再发布授权。** [个人学习许可](LICENSE) 仅覆盖本仓库有权授权的原创部分，不授予原版网页、角色、美术、音效等素材的再分发权。请勿打包传播、售卖或用于商业产品。
