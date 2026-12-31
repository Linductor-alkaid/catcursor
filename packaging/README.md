# Cat Cursor · EUI-NEO 桌面版

感谢原作者 [Bitan Paul](https://x.com/bitan_builds)。请支持 [原版 Cat Cursor](https://cat-cursor-xi.vercel.app/)。本项目是非官方的个人学习作品，仅限非商业学习，请勿分发。角色、动作及音效改编自[原作存档](https://github.com/w1258729725-hub/cat-cursor-windows/tree/e8d32b92fdbdf9a020b9dab3572cd7c4edb4b880/research/site)。许可见同目录下的 LICENSE 和第三方许可文件。

## 离线使用

动作、图标、音效和字体随包提供。日常跟随、试玩、图鉴和骨骼视图均可离线使用。点击支持原作会打开外部网站。Studio 需要显卡驱动支持 OpenGL 3.3。

- Windows 10 / 11 x64 请运行 CatCursor.exe。免安装版先完整解压，保留 CatCursorStudio.exe 和整个 assets 文件夹。只有安装器和卸载器需要 .NET Framework，建议 4.8。
- Linux 请先安装发行版所需的系统依赖。手动部署时，请将 `catcursor`、`CatCursorStudio`、`libcatcursor_engine.so` 和 `assets/` 保留在同一目录。X11 需要桌面合成。GNOME Wayland 的桌面跟随需要启用配套扩展。以普通用户运行 catcursor，使用光标主题时请在卸载前运行 catcursor --restore。

## 创意工坊

打开 Studio 的「创意工坊」或用 `--workshop` 启动，点「骨骼示例」和「使用作品」试用薄荷虎斑。导入带蒙皮的 GLB 或 glTF 后，可点「编辑动画」绑定模型动作、选关节和打关键帧。点「模型示例」可试用橘灯小狐。保存动画后导出完整作品目录。骨骼作品（`rig`）支持连续转向，可在 `manifest.json` 中设置体型、颜色和关节关键帧。帧图作品（`sprite`）另附 `pet.png`。导出后请先修改清单的 `id`，再编辑并导入作品文件夹。点顶部任一内置角色可恢复。只分享自己有权分享的作品素材。

创作指南和 JSON Schema 位于程序目录的 `docs/` 下，Linux 系统包安装在 `/usr/lib/catcursor/docs/`。Linux 目录选择对话框需要 Zenity 或 KDialog。

## 操作

右键通知区图标可以换角色、调整大小、找回毛线球或退出。移动鼠标让小猫跟上你，点击毛线球让它落爪拍球。按住球或线尾可以拖动，松手甩出。按住 Ctrl 可以穿过球点击下方窗口。

Windows 上，宠物始终由同一个透明置顶窗口绘制。经过系统控件时会保持原大小和跟随间距。普通构建中，开始菜单、应用预览、通知中心和控制中心等系统浮层会显示在宠物上方；以管理员身份运行 `build.ps1 -UiAccess` 生成、签名并安装到 Program Files 的版本会把浮层放进最高的 `ZBID_UIACCESS` band，宠物可以盖住这些系统面板（锁屏、UAC 安全桌面和独占全屏除外）。选择“系统箭头”可保留原指针，添加 `--no-cursor` 启动可完全禁用指针替换。

Windows 按 Ctrl + Alt + F8 暂停或恢复，Linux 按 Ctrl + Shift + F8。启动时加上 `--play`、`--sheet` 或 `--bones` 可打开试玩、图鉴或骨骼视图。使用托盘菜单或 `--exit` 正常退出，可恢复系统指针。
