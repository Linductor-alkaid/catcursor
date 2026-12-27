<p align="center">
  <a href="https://cat-cursor-xi.vercel.app/"><img src="docs/images/cover.png" width="100%" alt="Cat Cursor · 非官方桌面复刻版 · Windows 与 Linux X11"></a>
</p>

<h1 align="center">Cat Cursor · 非官方桌面复刻版</h1>

<p align="center">
  <strong><a href="https://cat-cursor-xi.vercel.app/">体验并支持原版 Cat Cursor ↗</a></strong>
  &nbsp; · &nbsp; <a href="https://x.com/bitan_builds">原作者 Bitan Paul</a>
  &nbsp; · &nbsp; <a href="#linux">Linux 安装</a>
  &nbsp; · &nbsp; <a href="#windows">Windows 安装</a>
</p>

移动鼠标，小猫会跟着跑；停下来，它会打盹。试试把毛线球拖到另一边，松开鼠标，看它伸爪去接。

> **请优先支持原作。** 这是个人学习项目，不是官方发行版，与原作者没有隶属关系。角色、动作和音效来自原版网页存档。本仓库的原创适配部分仅供个人非商业学习与技术参考，**禁止商用**。请保留原作署名和支持入口，详见 [使用许可](LICENSE)。

<p align="center">
  <img src="docs/images/desktop.gif" width="872" alt="Linux X11 实录：黑猫跟随定位点移动，抓住毛线球并把它甩出去">
  <br><sub>Linux X11 桌面实录 · 黑猫 · 125% 大小 · 定位圆点</sub>
</p>

## 先选运行方式

| 环境 | 桌面跟随、全局交互和毛线球 | 窗口内试玩、图鉴和骨骼 |
| :--- | :---: | :---: |
| Windows 10 / 11 x64 | 支持 | 支持 |
| Ubuntu 20.04 起，Xorg / X11 + 桌面合成 | 支持 | 支持 |
| Linux Wayland 或未开启合成的 X11 | 不支持 | 自动打开试玩窗口 |

两端共用同一套离线动画、物理和音效。可选黑猫、橘色虎斑猫、棕色小狗、巴哥犬、腊肠犬、金丝熊和灰兔。桌面模式可调 **50%–200%** 大小，切换「仅显示宠物」「定位圆点」「系统箭头」，也可以单独关闭音效和毛线球。

<a id="linux"></a>
## Linux 安装

在项目根目录运行以下命令。请先安装系统更新，尤其是 Ubuntu 20.04 的 WebKitGTK 更新。脚本使用系统的 C++ 编译器和 Node.js，不需要 npm 安装依赖。

```bash
echo "$XDG_SESSION_TYPE"   # 完整桌面模式应输出 x11
sudo apt update
sudo apt install g++ pkg-config nodejs libgtk-3-dev libayatana-appindicator3-dev \
  libxi-dev libxfixes-dev libx11-dev libpulse-dev \
  gstreamer1.0-plugins-good gstreamer1.0-pulseaudio

# 选择当前发行版提供的 WebKitGTK 开发包
if apt-cache show libwebkit2gtk-4.1-dev 2>/dev/null | grep -q '^Package:'; then
  sudo apt install libwebkit2gtk-4.1-dev
else
  sudo apt install libwebkit2gtk-4.0-dev
fi

./build.sh
./dist/catcursor
```

- **想让小猫走出窗口？** 如果上面输出 `wayland`，请注销，在登录界面的齿轮菜单里选择可用的 Xorg 会话（如「Ubuntu on Xorg」）。仅设置 `GDK_BACKEND=x11` 不能让 XWayland 获得整个桌面的输入。不要用 `sudo` 启动小猫。
- **找不到托盘？** GNOME 需要启用 AppIndicator / Ubuntu AppIndicators 扩展。也可以从另一个终端执行下方命令。桌面模式需要图形会话的 D-Bus，音量联动需要 PulseAudio 或 `pipewire-pulse`。
- **只想看动画？** 运行 `./dist/catcursor --play`、`--sheet` 或 `--bones`，分别打开试玩、动作图鉴或骨骼视图。单独打开时，关窗即退出。

<a id="windows"></a>
## Windows 安装

需要 64 位 Windows 10 / 11、.NET Framework 4.8、Microsoft Edge WebView2 运行时和 Node.js。在项目根目录打开 PowerShell：

```powershell
.\build.ps1
.\dist\CatCursor.exe
```

首次构建会从 NuGet 下载固定版本的 WebView2 SDK 并校验 SHA-256。已有本地构建时，保留 `dist` 中的 DLL 和 `web` 文件夹，双击 `CatCursor.exe` 即可。右键通知区的黑猫图标打开设置，双击打开试玩。图标可能收在「显示隐藏的图标」中。

## 在桌面上玩

| 你的操作 | 小猫的反应 |
| :--- | :--- |
| 缓慢移动、快速甩动、停住再移动 | 转身、走路、跑步；坐下、趴下、睡着再醒来 |
| 左键 / 右键 / 中键 | 左爪 / 右爪 / 双爪拍打 |
| 按住毛线球或线尾拖动，松手甩出 | 伸爪抓取，毛线球滚动、反弹 |
| 滚动滚轮 | 随滚动方向和速度翻滚 |
| 小幅匀速摇动 / 快速大幅摇动 | 转圈打呼噜 / 转晕摔倒 |
| 调节默认输出音量或静音 | 叫声、气泡和音量指示 |
| 系统指针进入可识别的忙碌状态 | 额头出现加载动画，也可从托盘演示 |

**点击会穿过动画层**，只有毛线球和线尾会接收鼠标操作。按住 `Ctrl` 可穿过球点击下面的窗口。找不到球时，从托盘选择「找回毛线球」，它会回到鼠标所在显示器的工作区中央，闪现金色提示圈。多屏布局中，球会尽量避开面板和屏幕间的空白区。

| 控制 | Linux | Windows |
| :--- | :--- | :--- |
| 暂停 / 恢复 | `Ctrl + Shift + F8` | `Ctrl + Alt + F8` |
| 命令行暂停 / 恢复 | `./dist/catcursor --toggle` | `.\dist\CatCursor.exe --toggle` |
| 恢复跟随并找回球 | `./dist/catcursor --recall` | `.\dist\CatCursor.exe --recall` |
| 退出并恢复指针 | `./dist/catcursor --exit` | `.\dist\CatCursor.exe --exit` |

再次运行程序可打开试玩页。试玩窗口在前台时，桌面上的小猫会暂时隐藏。快捷键冲突时请使用托盘或命令行。两个平台都支持 `--active`：退出码 `0` 表示正在跟随，`2` 表示暂未跟随，`1` 表示没有桌面实例。

## 试玩与动作图鉴

<p align="center"><img src="docs/images/play.png" width="820" alt="离线试玩页：顶部可切换七个角色，底部有十一个互动按钮，右上角是虚拟文件 meow.txt"></p>

试玩页有 **11 个交互按钮**。试试拖动 `meow.txt`、调节虚拟音量，或按 `L` 演示加载。这里的文件都是模拟的，不会改动真实桌面。角色和音效开关与桌面同步。

| 动作图鉴 · Sprite sheet | 骨骼视图 · Mechanism |
| :---: | :---: |
| ![动作图鉴中的行走动画和逐帧控制](docs/images/sheet.png) | ![方形骨骼视图中的关节和运动方向](docs/images/bones.png) |
| 16 个动作、8 个方向、3 档速度 | 暂停、逐帧、拖动进度，观察关节如何联动 |

<details>
<summary><strong>指针、隐私与平台差异</strong></summary>

- Linux 使用 XInput2 获取鼠标按键和滚轮，用 XFixes 临时隐藏普通箭头，不修改光标主题。动画心跳中断时会释放隐藏状态；进程结束后由 X 服务器清理。忙碌指针识别取决于主题提供的名称。桌面合成器管理的顶栏、概览和锁屏不能保证覆盖。
- Windows 通过原始输入观察鼠标。在任务栏、开始菜单等系统面板上，程序会临时切换为原生动画指针，大小与跟随距离受系统限制。独立看护进程负责恢复箭头。请用托盘退出；如同时强制结束两个进程后箭头异常，重新登录即可恢复。
- 独占全屏、受保护窗口、应用自绘指针可能绕过效果。两端均不设置开机自启，不保存鼠标轨迹。运行时资源来自本地，主动点击原作链接才会打开外部浏览器。
- Linux 设置：`${XDG_CONFIG_HOME:-~/.config}/catcursor/settings.txt`；Windows 设置与 WebView2 缓存：`%LOCALAPPDATA%\CatCursorXi`。

</details>

<details>
<summary><strong>开发与回归测试</strong></summary>

`tools/prepare.cjs` 检查 `upstream/` 快照并接入 `src/connect.js`，不改写存档。Windows 宿主在 `src/*.cs`，Linux 宿主在 `src/linux/`。不同 Ubuntu 版本请分别编译，不要把链接 WebKitGTK 4.1 的可执行文件直接复制到只有 4.0 的系统。

Linux 构建后，推荐在独立虚拟显示器上测试。脚本会启动自己的 Xvfb 和会话总线，不会移动真实桌面的鼠标。

```bash
sudo apt install xvfb xauth xcompmgr xdotool dbus-x11
./tests/linux.sh
```

`./dist/catcursor --test` 可单独运行共享动画和图鉴检查，需要已合成的 X11 桌面。完整脚本还会测试毛线球命中、Ctrl 穿透、拖放、全局快捷键和跨进程命令。Ubuntu 20.04（WebKitGTK 4.0）与 24.04（4.1）已在隔离 X11 环境中验证。音量和静音通知另用 PipeWire 虚拟输出测试，未覆盖所有窗口管理器、实体多屏布局或音频设备。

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
