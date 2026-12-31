<p align="center">
  <a href="https://cat-cursor-xi.vercel.app/"><img src="docs/images/cover.png" width="100%" alt="Cat Cursor · Windows 与 Linux 非官方桌面版"></a>
</p>

<h1 align="center">Cat Cursor · 非官方桌面版</h1>

<p align="center">
  让一只小猫跟着鼠标在桌面上散步，也可以换成你亲手做的宠物。
</p>

<p align="center">
  <strong><a href="https://cat-cursor-xi.vercel.app/">体验并支持 Bitan Paul 的原作 ↗</a></strong>
  &nbsp; · &nbsp; <a href="#start">开始使用</a>
  &nbsp; · &nbsp; <a href="docs/workshop-guide.md">创意工坊使用指南</a>
</p>

慢慢移动鼠标，小猫会转身跟上来。甩一下鼠标，它就迈开步子追。停得久了，它会坐下、趴好，最后在光标旁边打个盹。

<p align="center">
  <img src="docs/images/live-motion.gif" width="684" alt="黑猫跟随指针连续转身，追逐、抓住并拍开毛线球">
</p>

## 选一只桌面伙伴

<p align="center">
  <img src="assets/black/badge.png" width="72" alt="黑猫">
  <img src="assets/orange/badge.png" width="72" alt="橘色虎斑猫">
  <img src="assets/dog/badge.png" width="72" alt="棕色小狗">
  <img src="assets/pug/badge.png" width="72" alt="巴哥犬">
  <img src="assets/dachshund/badge.png" width="72" alt="腊肠犬">
  <img src="assets/hamster/badge.png" width="72" alt="金丝熊">
  <img src="assets/rabbit/badge.png" width="72" alt="灰兔">
</p>

从托盘菜单切换 **7 个内置角色**，把宠物调到喜欢的大小，或保留熟悉的系统箭头。桌面跟随、音效和 Studio 都能离线使用。

- **逗它玩**　左右键分别让它伸出左爪和右爪，按中键会一起出爪。滚动滚轮，看它顺势打个滚。
- **扔一颗毛线球**　按住球或线尾，拖动后松手。试试让它从侧面跑过来，把球撞向另一边。
- **照常工作**　点击会穿过宠物。毛线球挡住按钮时，按住 <kbd>Ctrl</kbd> 就能点到下面的窗口。

<a id="workshop"></a>
## 创意工坊 · 让自己的角色跟着鼠标走

可以给内置角色换毛色、改体型，用一张透明 PNG 画出逐帧动画，或导入带骨骼的 **GLB / glTF** 模型。模型能沿用 Blender 制作的动作，也能在 Studio 里直接选关节、摆姿势、打关键帧。

<p align="center">
  <a href="docs/workshop-guide.md#animate"><img src="docs/images/workshop-editor.png" width="820" alt="在 Studio 中为橘灯小狐设置歪头动作，时间轴停在 50%，头部旋转 20 度"></a>
</p>

**第一次创作**可以从 [给橘灯小狐做一个歪头动作](docs/workshop-guide.md#animate) 开始。工坊自带三个示例，做好的宠物和动画可以一起导出，分享给朋友继续编辑。

[完整工坊指南](docs/workshop-guide.md) · [导入自己的模型](docs/workshop-guide.md#import) · [导出与分享](docs/workshop-guide.md#share)

## 在 Studio 里看清每一步

在[试玩窗口](docs/usage.md#studio)里拖动毛线球、摇动鼠标，或试试拖动模拟文件 `meow.txt`。打开动作图鉴和骨骼视图，换个方向、放慢速度，看看它起跑时先抬哪只爪子。

| 动作图鉴 | 骨骼视图 |
| :---: | :---: |
| [![从不同方向查看角色的行走动作](docs/images/sheet.png)](docs/images/sheet.png) | [![观察四肢、脊柱和尾巴的联动](docs/images/bones.png)](docs/images/bones.png) |
| 16 个动作 · 8 个方向 · 3 档速度 | 拖动时间轴或逐帧观察关节 |

<a id="start"></a>
## 开始使用

| 平台 | 如何启动 |
| --- | --- |
| [Windows 10 / 11 x64](docs/usage.md#windows) | 安装或完整解压后，双击 `CatCursor.exe`。右键通知区的黑猫图标打开菜单。 |
| [Ubuntu · X11](docs/usage.md#linux) | 安装对应版本的 `.deb`，从应用菜单启动 Cat Cursor。桌面跟随需要开启桌面合成。 |
| [GNOME 46–50 · Wayland](docs/usage.md#wayland) | 启用配套扩展即可体验实验性桌面跟随。其他 Wayland 桌面可使用窗口试玩，或尝试[小猫光标主题](docs/usage.md#theme)。 |

想暂停或恢复跟随，Windows 按 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>F8</kbd>，Linux 按 <kbd>Ctrl</kbd> + <kbd>Shift</kbd> + <kbd>F8</kbd>。

[安装与操作指南](docs/usage.md) · [创意工坊使用指南](docs/workshop-guide.md) · [从源码构建](docs/development.md)

## 原作与许可

感谢 [Bitan Paul](https://x.com/bitan_builds) 创作 [Cat Cursor](https://cat-cursor-xi.vercel.app/)。喜欢这些小动物，欢迎到原站体验并支持作者。

这是独立的非官方桌面复刻项目，与原作者没有隶属关系。内置角色、动作、毛线球和音效改编自[原作网页存档](https://github.com/w1258729725-hub/cat-cursor-windows/tree/e8d32b92fdbdf9a020b9dab3572cd7c4edb4b880/research/site)。[个人学习许可](LICENSE)仅适用于本仓库有权授权的原创部分。**仅供个人非商业学习，请勿商用或公开再分发。** 工坊作品也请只分享自己有权分享的素材。
