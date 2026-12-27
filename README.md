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

| 环境 | 桌面跟随、全局交互和毛线球 | 窗口内试玩、图鉴和骨骼 |
| :--- | :---: | :---: |
| Windows 10 / 11 x64 | 支持 | 支持 |
| Ubuntu 20.04 起，Xorg / X11 + 桌面合成 | 支持 | 支持 |
| Ubuntu 24.04 · GNOME Shell 46 + Wayland | [实验性支持，需安装扩展](#wayland) | 支持 |
| 其他 Wayland、未启用扩展或未开启合成的 X11 | 不支持 | 自动打开试玩窗口 |

两端共用同一套离线动画、物理和音效。可选黑猫、橘色虎斑猫、棕色小狗、巴哥犬、腊肠犬、金丝熊和灰兔。桌面模式可调 **50%–200%** 大小，切换「仅显示宠物」「定位圆点」「系统箭头」，也可以单独关闭音效和毛线球。

<a id="linux"></a>
## Linux 安装

在项目根目录运行以下命令。请先安装系统更新，尤其是 Ubuntu 20.04 的 WebKitGTK 更新。脚本使用系统的 C++ 编译器和 Node.js，不需要 npm 安装依赖。

```bash
echo "$XDG_SESSION_TYPE"   # x11 或 wayland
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
```

**X11 / Xorg：** 在开启桌面合成的会话里运行 `./dist/catcursor` 即可。Ubuntu 20.04 要使用桌面跟随，请在登录时从齿轮菜单选择 Xorg 会话。仅设置 `GDK_BACKEND=x11` 不能让 XWayland 获取整个 Wayland 桌面的输入。

**只想看动画？** 两种会话都能直接运行 `./dist/catcursor --play`、`--sheet` 或 `--bones`，分别打开试玩、动作图鉴或骨骼视图。单独打开时，关窗即退出。不需要安装扩展。

<a id="wayland"></a>
### Wayland · GNOME Shell 46（实验性）

<p align="center">
  <img src="docs/images/wayland.png" width="920" alt="GNOME Wayland 实测截图：跟随指针、找回毛线球、按住拖动">
  <br><sub>来自关闭 XWayland 的嵌套 GNOME 46 会话，截取自原生 GTK 窗口上方。</sub>
</p>

先执行 `gnome-shell --version` 确认主版本是 **46**，再按下面的步骤操作。扩展在 GNOME Shell 内运行，能观察全局指针事件。请先阅读[扩展源码](gnome/extension.js)，只在信任它时安装。**不要使用 sudo**。

1. 完成上面的构建，关闭独立试玩窗口，在项目根目录运行 `./gnome/install.sh`。脚本只安装到当前用户的扩展目录，不会自动启用。
2. 保存工作，**注销并重新登录 Wayland 会话**。回到项目目录，执行：

   ```bash
   gnome-extensions enable catcursor@local
   ./dist/catcursor
   ```

3. 等几秒，移动鼠标试试。启动命令返回终端是正常的，桌面进程由扩展启动。用 `./dist/catcursor --recall` 找回球，`./dist/catcursor --exit` 退出。

**如果只出现试玩窗口**，关闭它，运行 `gnome-extensions info catcursor@local` 确认扩展已启用，再重新启动。其他 GNOME 主版本、KDE Plasma 和 wlroots 会话尚无对应的桌面适配。

**如果没有托盘图标**，请检查 AppIndicator / Ubuntu AppIndicators 扩展。它负责显示设置菜单，与提供跟随功能的 Cat Cursor 扩展不同。没有托盘也能使用[快捷键和命令行](#controls)。Linux 桌面模式需要图形会话的 D-Bus，音量联动需要 PulseAudio 或 `pipewire-pulse`。

<details>
<summary><strong>升级、停用与卸载扩展</strong></summary>

扩展从 `${XDG_DATA_HOME:-$HOME/.local/share}/gnome-shell/extensions/catcursor@local/app/` 启动安装时复制的客户端。只重新编译 `dist/` 不会更新它。

```bash
./dist/catcursor --exit                  # 如仍在运行
gnome-extensions disable catcursor@local
```

- **升级：** 重新执行 `./build.sh` 和 `./gnome/install.sh`，注销、重新登录后再启用并启动。
- **卸载：** 禁用后运行 `gnome-extensions uninstall catcursor@local`。个人设置单独保存，不会随扩展删除。

</details>

<a id="windows"></a>
## Windows 安装

需要 64 位 Windows 10 / 11、.NET Framework 4.8、Microsoft Edge WebView2 运行时和 Node.js。在项目根目录打开 PowerShell：

```powershell
.\build.ps1
.\dist\CatCursor.exe
```

首次构建会从 NuGet 下载固定版本的 WebView2 SDK 并校验 SHA-256。已有本地构建时，保留 `dist` 中的 DLL 和 `web` 文件夹，双击 `CatCursor.exe` 即可。右键通知区的黑猫图标打开设置，双击打开试玩。图标可能收在「显示隐藏的图标」中。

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

- **GNOME Wayland：** 扩展通过私有管道向配套客户端发送指针坐标、Ctrl 状态、鼠标按键、滚轮和显示器工作区。不读取键入的文本，不需要访问 `/dev/input`。暂停、进入概览或客户端心跳超时会恢复系统指针；禁用扩展会结束桌面进程。普通箭头根据指针热点近似判断，部分主题可能误判，暂不自动识别忙碌光标。
- **Linux X11：** 使用 XInput2 获取鼠标按键和滚轮，用 XFixes 临时隐藏普通箭头，不修改光标主题。动画心跳中断时会释放隐藏状态；进程结束后由 X 服务器清理。忙碌指针识别取决于主题提供的名称。桌面合成器管理的顶栏、概览和锁屏不能保证覆盖。
- Windows 通过原始输入观察鼠标。在任务栏、开始菜单等系统面板上，程序会临时切换为原生动画指针，大小与跟随距离受系统限制。独立看护进程负责恢复箭头。请用托盘退出；如同时强制结束两个进程后箭头异常，重新登录即可恢复。
- 独占全屏、受保护窗口、应用自绘指针可能绕过效果。两端均不设置开机自启，不保存鼠标轨迹。运行时资源来自本地，主动点击原作链接才会打开外部浏览器。
- Linux 设置：`${XDG_CONFIG_HOME:-~/.config}/catcursor/settings.txt`；Windows 设置与 WebView2 缓存：`%LOCALAPPDATA%\CatCursorXi`。

</details>

<details>
<summary><strong>开发与回归测试</strong></summary>

`tools/prepare.cjs` 检查 `upstream/` 快照并接入 `src/connect.js`，不改写存档。Windows 宿主在 `src/*.cs`，Linux 宿主在 `src/linux/`，GNOME Shell 扩展在 `gnome/`。不同 Ubuntu 版本请分别编译，不要把链接 WebKitGTK 4.1 的可执行文件直接复制到只有 4.0 的系统。

Linux 构建后，推荐在独立虚拟显示器上测试。脚本会启动自己的 Xvfb 和会话总线，不会移动真实桌面的鼠标。

```bash
sudo apt install xvfb xauth xcompmgr xdotool dbus-x11
./tests/linux.sh
```

`./dist/catcursor --test` 可单独运行共享动画和图鉴检查，需要已合成的 X11 桌面。完整脚本还会测试毛线球命中、Ctrl 穿透、拖放、全局快捷键和跨进程命令。Ubuntu 20.04（WebKitGTK 4.0）与 24.04（4.1）已在隔离 X11 环境中验证。音量和静音通知另用 PipeWire 虚拟输出测试，未覆盖所有窗口管理器、实体多屏布局或音频设备。

GNOME Shell 46 还可运行原生 Wayland 回归测试。脚本在临时用户目录和私有 D-Bus 中安装扩展，启动关闭 XWayland 的嵌套 GNOME Shell。Xvfb 仅承载外层测试显示器。测试覆盖跟随、拖球、Ctrl 穿透、快速点击、滚轮、焦点、暂停、试玩切换、客户端卡住时恢复箭头，以及退出和禁用扩展。截图和 Shell 日志保存在 `test-output/wayland/`。实体多屏与分数缩放仍需实机验证。

```bash
sudo apt install xvfb xauth xdotool dbus-x11 python3-gi gir1.2-gtk-3.0 python3-pil
./tests/wayland.sh
```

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
