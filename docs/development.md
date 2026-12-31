# 构建与开发

[返回项目首页](../README.md) · [安装与操作](usage.md) · [作品格式与接口](workshop.md)

在仓库根目录执行下列命令。若已有安装包，请直接阅读[安装指南](usage.md)。

[Windows 构建](#windows-build) · [Linux 构建](#deb-build) · [引擎与资源](#engine) · [卡顿诊断](#diagnostics) · [回归测试](#tests)

首次构建通常需要联网以获取第三方源码。CMake 优先复用与锁定提交一致的同级 `../EUI-NEO` 源码，也可以将环境变量 `EUI_NEO_DIR` 指向本地 v0.6.9 源码。PlutoVG 和 Kairo 使用 [CMakeLists.txt](../CMakeLists.txt) 锁定的版本。已备齐三份源码时，可在配置 CMake 时指定本地 `EUI_NEO_DIR`、`FETCHCONTENT_SOURCE_DIR_PLUTOVG` 和 `FETCHCONTENT_SOURCE_DIR_KAIRO`，并设 `FETCHCONTENT_FULLY_DISCONNECTED=ON`。

<a id="windows-build"></a>
## Windows 构建

安装 Visual Studio 的「使用 C++ 的桌面开发」工作负载、Windows SDK、CMake 3.18 或更高版本和 Git。首次下载 C++ 依赖通常需要联网。建议使用 Visual Studio 2022 或更新版本。Studio 使用 GLFW 和 OpenGL，请安装显卡驱动。先退出正在运行的旧版和 Studio，在项目根目录打开 PowerShell。

```powershell
.\build.ps1
.\dist\CatCursor.exe
```

只想保留系统指针、完全禁用光标替换时，先退出桌面实例，再运行 `.\dist\CatCursor.exe --no-cursor`。

### 可选的 UIAccess 构建

Windows 8 起，系统用不同的层级（`ZBID_*`）管理窗口。开始菜单、搜索、通知中心、控制中心等系统浮层在比普通置顶窗口更高的 band，默认构建的小猫只能从它们下方经过。如需覆盖这些面板，请先阅读下方的证书和安装说明，再以**管理员身份**打开 PowerShell 执行命令。

```powershell
.\build.ps1 -UiAccess
& 'C:\Program Files\CatCursor\CatCursor.exe'
```

脚本会构建带 `uiAccess="true"` 清单的 `CatCursor.exe`，创建（或复用）本机自签名代码签名证书，把证书加入「受信任的根证书颁发机构」，签名后连同 Studio 与资源安装到 `C:\Program Files\CatCursor`。运行时浮层进入最高的 `ZBID_UIACCESS` band（`CatCursor.exe --band` 应输出 `uiAccess=1 band=2`），开始菜单、搜索、通知中心、控制中心和任务管理器置顶窗口都会被小猫盖住。锁屏、UAC 安全桌面和独占全屏程序仍在最上层。未启用 `-UiAccess`、或证书不被信任时，程序自动回退到普通构建的行为。

清理时，退出程序后删除 `C:\Program Files\CatCursor`，在 `certlm.msc` 的「个人 → 证书」和「受信任的根证书颁发机构 → 证书」中删除 `CatCursor UIAccess (Local)`。再次运行不带 `-UiAccess` 的 `.\build.ps1` 会把 `dist` 还原为普通构建，但不会改动 Program Files 里的已安装副本。

### 生成离线安装包和免安装 ZIP

构建完成后运行下列命令。两个文件都生成在 `dist` 目录。测试会核对安装器内嵌压缩包、解压文件、卸载清单和 ZIP 的一致性，并从临时目录运行桌面测试。它不会注册软件、创建快捷方式或替换系统指针。

```powershell
.\packaging\windows\build-setup.ps1
.\tests\package.ps1 -RunDesktop
```

<a id="deb-build"></a>
## Linux 构建与打包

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

如需直接运行，执行 `./build.sh`，X11 下直接启动 `./dist/catcursor`。移动构建产物时，请将 `catcursor`、`CatCursorStudio`、`libcatcursor_engine.so` 和 `assets/` 保留在同一目录。

如需在 GNOME 46–50 Wayland 上试用，运行 `./gnome/install.sh` 安装到当前用户目录，注销并重新登录，执行 `gnome-extensions enable catcursor@local` 和 `./dist/catcursor`。更新后请重新安装用户扩展并重新登录。未启用扩展时，独立程序只打开试玩窗口。`--theme` 和 `--restore` 仅由 `.deb` 启动器提供。

<a id="engine"></a>
## 引擎与资源

共享动画引擎、Windows 宿主和 Studio 在 [src/native/](../src/native/)，Linux 宿主在 [src/linux/](../src/linux/)，GNOME Shell 扩展在 [gnome/](../gnome/)。Linux 桌面程序与 Studio 共用私有库 `libcatcursor_engine.so`，日常跟随不启动 Studio。Linux 宿主接收 X11 事件或通过私有管道接收 GNOME 扩展的事件，随后直接调用 C++ 引擎。

内置角色、模板骨骼和毛线球使用 PlutoVG。Studio 使用 EUI-NEO 和 OpenGL。图标、工坊示例及音效位于 [assets](../assets/)，字体随 EUI-NEO 一起安装。

[workshop.cpp](../src/native/workshop.cpp) 校验作品包，读写本地副本和动作数据。[gltf.cpp](../src/native/gltf.cpp) 解析模型和动画轨道，[model.cpp](../src/native/model.cpp) 计算关节变换、蒙皮和投影，用深度缓冲绘制三角网格。[studio.cpp](../src/native/studio.cpp) 提供预览、动作绑定和关键帧编辑。文件规范及 C++ 示例见[作品格式与接口](workshop.md)。

[audio.h](../src/native/audio.h) 使用 [Kairo v0.7.4](https://github.com/Linductor-alkaid/kairo/tree/v0.7.4) 的独立头文件 `SerialExecutionContext`，按需创建串行工作线程。播放器在该线程初始化、加载、播放和释放。只保留最新的待处理音效，加载完成时跳过已被替换或已等待 250 ms 的请求。连续使用时复用设备，静音、暂停跟随或约 30 秒没有新音效时释放设备。

[clips.cpp](../src/native/clips.cpp) 实现 16 个动作的采样，以及猫、犬、巴哥、腊肠犬、仓鼠和兔子的动作变体。[keyframes.cpp](../src/native/keyframes.cpp) 定义关键姿态、命中点和各组通道的延时曲线，所有场景共享同一份只读数据。实时播放与 Studio 图鉴共用采样器。图鉴从 [clips.h](../src/native/clips.h) 的动作目录读取帧数、时长和循环方式，独立采样和绘制，不覆盖实时快照。

[motion.cpp](../src/native/motion.cpp) 用 70 个姿态通道计算关键帧插值、双爪混合、动作过渡、待机呼吸与眨眼、身体惯性和视线跟随。指针追随、转向、冲刺与后退避让也在这里按最长 6 ms 的子步计算。[gait.cpp](../src/native/gait.cpp) 生成各物种的走跑姿态，处理步态切换、步幅、腾空、四爪贴地、补步和拍爪或拖拽时的落点修正。每种足迹用 72 个相位样本计算步幅中点和腾空区间，切步时从中选取 24 组足端坐标匹配当前落点，无需重新生成完整姿态。

[pose.cpp](../src/native/pose.cpp) 和 [samples.cpp](../src/native/samples.cpp) 负责骨骼解算、四肢与尾巴贴地、几何采样和投影。[face.cpp](../src/native/face.cpp) 绘制眼睛、猫和仓鼠的嘴部、仓鼠和兔子的鼻子及加载标记。[dog.cpp](../src/native/dog.cpp) 计算三种犬的体型、垂耳、下颌与舌头。轮廓采样与 [markings.cpp](../src/native/markings.cpp) 的分层绘制共用同一组耳朵和口鼻剖面，后者还处理犬类色块、眉斑和遮挡。[stripes.cpp](../src/native/stripes.cpp) 绘制橘猫条纹。[small_pet.cpp](../src/native/small_pet.cpp) 在快照上调整仓鼠和兔子的体型、抬爪、眨眼和尾部姿态，计算耳朵、脸颊与鼻子的动作，处理斑块、遮挡和分层绘制。

实时更新在基础动作上依次叠加拍爪、拉伸和叫声，再处理过渡、落脚和特效。所有动作的 70 个通道都留在 C++，绘制直接读取最终姿态快照。[layers.cpp](../src/native/layers.cpp) 按角色选择体型、配色和绘制顺序，毛色填充与斑纹裁剪共用轮廓。[effects.cpp](../src/native/effects.cpp) 和 [bubble.cpp](../src/native/bubble.cpp) 直接读取骨骼和姿态，绘制星星、爱心、呼噜、击爪、睡眠标记、叫声气泡和骨骼预览。

[yarn_physics.cpp](../src/native/yarn_physics.cpp) 计算毛线球的碰撞、抓取跟随、滚动、反弹和 15 个绳点的位置。每个场景独立保存球和绳子的状态，[yarn.cpp](../src/native/yarn.cpp) 绘制时直接读取这份状态。

[gesture.cpp](../src/native/gesture.cpp) 根据连续折返的方向、长度和速度区分轻摇和猛摇。[controller.cpp](../src/native/controller.cpp) 处理动作切换、连击队列、休息与唤醒，向绘制层提供最终姿态。[scene.cpp](../src/native/scene.cpp) 管理输入、拖放、互动演示和音效事件，按最长 50 ms 的时间步推进控制器与毛线球。GNOME Shell 扩展和测试探针仍使用 JavaScript，不参与动画计算或宠物绘制。

<a id="diagnostics"></a>
## 卡顿诊断

桌面端和 Studio 在帧间隔或单次处理耗时达到 100 ms 时异步写入 `slow-frames.log`。同样达到 100 ms 的音频操作单独写入 `slow-audio.log`。日志按本地时间记录，首次出现慢操作时创建，单个文件达到 1 MiB 后从头写入。

- Linux 默认目录为 `~/.local/state/catcursor/`，设置了 `XDG_STATE_HOME` 时使用 `$XDG_STATE_HOME/catcursor/`。
- Windows 目录为 `%LOCALAPPDATA%\CatCursorXi\`。
- `gap_ms` 是两次更新开始之间的间隔，`work_ms` 是本次处理耗时。若前者大、后者小，请结合上一帧耗时和系统日志判断。主动暂停后恢复跟随会重置计时。
- `update_ms` 和 `draw_ms` 分别记录更新与绘制阶段。Linux 的 GTK 实际绘制另记为 `gtk-paint`，Studio 将更新和界面构建分开记录。日志不测量合成器最终上屏时间。

<a id="tests"></a>
## 回归测试

Ubuntu 20.04、22.04、24.04 和 26.04 的 amd64 包均已在对应版本的用户空间通过 X11（Xvfb，100% / 200% 缩放）、Studio 启动和 `.deb` 隔离安装、卸载测试。四个环境共用宿主内核，未逐台验证实体机或显卡驱动。

Wayland 桌面跟随已验证 Ubuntu 24.04 的 GNOME Shell 46（嵌套会话）和 Ubuntu 26.04 的 GNOME Shell 50（无头会话）。扩展也声明兼容 GNOME 47–49，但尚未实测。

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

[Build installers 打包示例](../packaging/installers.yml.example) 包含 Windows x64 离线安装器、免安装 ZIP，并在 Ubuntu 20.04 / 22.04 / 24.04 / 26.04 容器中分别构建 `.deb`、运行 X11 和安装包测试。本仓库未启用该工作流。示例中由标签触发的任务还会发布构建产物，请遵循[个人学习许可](../LICENSE)，勿对外分发原作素材。

### 动画逐像素对照与性能回归（Linux）

用同一台机器、同一编译器和 Release 配置构建两版引擎。下面以迁移前的 `f1c873c` 为基线，从仓库根目录运行。已有基线库时可跳过前两步，直接传入其所在目录。两版 `libcatcursor_engine.so` 的 C++ ABI 必须兼容。工坊扩展了 `Settings`，请使用更新后的准备脚本在新目录重新构建旧版对照库。

```bash
python3 tests/prepare-animation-control.py --layout-only .cache/animation/reference
(cd .cache/animation/reference && ./build.sh)
./build.sh
cmake --build .cache/native-linux --target cat_replay
python3 tests/compare-animation.py .cache/animation/reference/dist dist --all-clips --large-gallery --pursuit --gait --effects --controller
```

- 同一回放程序分别加载两版库，向 7 个角色输入固定时间步、指针轨迹、拖拽、点击和 11 种互动，覆盖 100%、150%、200% 屏幕缩放。每个角色另有 320 帧连续操作，覆盖拍爪连击、滚轮、加载、拖放、休息与唤醒。逐帧比较位置、动作状态、毛线轨迹、图层边界和完整 BGRA 字节，任一差异即失败。
- 图鉴默认每个动作、方向抽一帧（总计 5,852 帧）。`--all-clips` 覆盖 16 个动作 × 8 个方向的每一帧（总计 29,932 帧），按动作和方向交替开关骨骼视图。加上 `--large-gallery` 会另起场景，在 640 × 640 的高精度路径抽查 896 帧。`--pursuit` 另加 1,792 帧，以 4–80 ms 变化的时间步检查指针绕圈、折返、跨屏跳变与急停。`--gait` 另加 1,568 帧，检查慢行、冲刺、急停和拍爪期间切换角色与缩放，全程不重置控制器。`--effects` 另加 756 帧，检查毛线球召回闪光、加载、音量变化触发的叫声、角色切换和穿插绘制的骨骼预览。`--controller` 另加 3,584 帧，用实际指针折返触发轻摇和猛摇，检查睡眠与唤醒、冲刺连击、反向滚轮、长按与毛线球演示。六个选项同时启用共对照 38,528 帧，不改变性能测试的工作量。
- 对照通过后，固定在同一逻辑 CPU 上，两版进程在每批开始前同步，依次运行同一小段操作（4 帧移动、6 帧互动或 320 帧仅更新），按角色和轮次交换先后顺序，通信不计时。每轮普通 742 帧、高精度 140 帧，整帧耗时包含输入处理、动画更新及宠物与毛线球绘制。不计初始化、预热、像素对照、图鉴和系统合成。另将连续操作重复 3 次（每轮 6,720 帧），只计输入与 `Engine::tick`，不调用绘制，不计入整帧合计。
- 默认 5 轮，普通、高精度、整帧合计和仅更新四项都须每帧平均耗时的轮间中位数下降且过半轮次更快，否则返回非零。可用 `--cpu` 指定核心、`--rounds` 增加轮次。分阶段迁移时，先备份上阶段通过验收的库并将其作为第一个参数，再单独与迁移前基线比较。

此前的原生动画迁移回归在 Ubuntu 20.04、22.04、24.04 和 26.04 上分别与 `f1c873c` 对照，每版 38,528 帧的状态和像素均一致。该对照仅覆盖内置角色。

直接与 `f1c873c` 比较测得的是整版收益，包含光栅优化。要单独评估动画迁移收益，可以用 [prepare-animation-control.py](../tests/prepare-animation-control.py) 从该提交导出一份对照源码。它保留 JS 动作、骨骼和分层绘制，只同步 PlutoVG 内存池、阴影排序、距离场、轮廓扫描及填充与裁剪复用。目标目录必须不存在，仓库中须有基线提交。

```bash
python3 tests/prepare-animation-control.py .cache/animation/js-control
(cd .cache/animation/js-control && ./build.sh)
python3 tests/compare-animation.py .cache/animation/js-control/dist dist --pursuit --gait --effects --controller --rounds 7
```

## 来源与第三方组件

原作者为 [Bitan Paul](https://x.com/bitan_builds)，请支持[原版 Cat Cursor](https://cat-cursor-xi.vercel.app/)。历史网页和旧版字体许可见 [v0.3.7](https://github.com/sudoevolve/catcursor-personal/tree/v0.3.7)。桌面版启用了存档中已有动画、当时标记为即将推出的五种动物，原站可用角色以原站为准。

Studio 使用 [EUI-NEO v0.6.9](https://github.com/sudoevolve/EUI-NEO/tree/v0.6.9) 提供的字体和图标字体。[PlutoVG](https://github.com/sammycage/plutovg)、[Kairo](https://github.com/Linductor-alkaid/kairo)、EUI-NEO 及其中的资源遵循各自的上游许可。构建所用提交见 [CMakeLists.txt](../CMakeLists.txt)。
