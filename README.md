# 目录驱动的工具箱框架

一个基于纯 Win32 SDK + GDI 的底层 GUI 框架，附带一个图吧工具箱式的桌面启动器。
每个子目录即一个分类，目录里的可执行文件即工具，启动器负责展示并启动它们。
界面、控件、动画与字体全部自绘自包含，底层不依赖任何第三方 UI 框架或运行时。

## 界面预览

主界面：左侧分类导航，右侧卡片网格；支持亮暗双主题。这是随包示例数据的实际效果——
9 个分类、79 个工具条目，每张卡片都有图标。

![主界面](docs/screenshots/01-main.png)

亮色主题：

![亮色主题](docs/screenshots/02-light.png)

全部分类实时搜索，卡片显示来源分类：

![搜索过滤](docs/screenshots/03-search.png)

悬停工具卡片弹出信息卡（右键"工具详情"也用它），说明工具是什么、负责什么、谁发布：

![信息卡](docs/screenshots/06-info-tip.png)

侧边栏可折叠成窄条，点击导航头部的汉堡按钮切换：

![折叠侧边栏](docs/screenshots/07-collapsed.png)

右键菜单：

![右键菜单](docs/screenshots/04-context-menu.png)

收藏星标：

![收藏](docs/screenshots/05-favorite.png)

## 特性

- 兼容 Windows XP 及更高版本：32 位 PE32 可执行文件，显式以 `_WIN32_WINNT=0x0501` 编译，
  不依赖 MFC、.NET Framework、Common Controls 6.0 或任何 Vista 之后的系统 API。
- 全部界面自绘，GDI 双缓冲，无闪烁。
- **字体内嵌**：Noto Sans SC（SIL OFL）裁剪后作为 RCDATA 资源打包进 EXE，启动时用
  `AddFontMemResourceEx` 进程私有加载。不依赖系统字体、字体链接或 ClearType 设置；
  创建字体时用 `ANTIALIASED_QUALITY` 强制抗锯齿。许可文本在 `res/font/OFL.txt`。
- **亮暗双主题**：标题栏一键切换，配色常量集中在框架层；主题写入 `config.ini`，下次启动沿用。
- **布局**：48px 标题栏、320px 分类栏、36px 页面内边距、300x96 卡片、8px 卡片圆角、
  InfoBar 空状态。配色对齐 Fluent 的深/浅两套常量。
- **卡片信息**：工具图标、名称、文件类型徽章（EXE / CMD / LNK 等）、两行说明、
  所属分类标签、收藏星标与"打开"按钮。星标以 GDI 直线绘制，不占用字体字形。
- **全局搜索**：输入即跨所有分类检索名称、说明与分类名；结果页集中展示，卡片标注来源分类。
- **信息卡**：悬停卡片或右键"工具详情"，弹出 WinUI 风格的浮层卡片，显示名称、类型徽章、
  用途说明、发布者与分类；浮层是独立置顶窗口，不会被卡片网格盖住。
- **可折叠侧边栏**：点击导航头部的汉堡按钮，在 320px 完整视图与 56px 图标窄条间平滑切换，
  状态写入 `config.ini`，下次启动沿用。
- **真实文件图标**：卡片图标由 `ExtractIconExW` 从工具文件资源读取；示例里的占位程序
  都内嵌各自的图形图标，不是手绘字母。
- **收藏**：点击卡片右上角星标收藏，路径写入 `config.ini`，重启后保留。
- **动效**：由 16ms `WM_TIMER` 驱动，不依赖 DWM 或 Vista+ 合成 API。
  - 标题栏按钮填充 83ms
  - 分类选中指示条滑动 600ms
  - 卡片 hover 填充 83ms
  - 页面进入 24px 位移 400ms
- 左侧分类列表、右侧卡片网格、F5 重新扫描、右键菜单（启动 / 定位文件 / 详情）。
- 工具图标自动从可执行文件提取并缓存；`list.ini` 可指定自定义图标（相对路径按工具目录解析）。
- 启动方式采用 `ShellExecuteExW`，支持 exe/com/bat/cmd/msi/lnk/url/jar/vbs/ps1/reg/msc 等。

## 示例工具包

`examples/toolbox-sample/` 是一份可直接运行的示例数据：9 个分类、79 个工具条目，
分类与工具名称对齐图吧工具箱 WinUI3 版收录清单，每张卡片都有图标。把其中的 `tools/`
目录放到 EXE 同级即可看到上面的预览效果。

关于这份示例包的三点重要说明：

1. **不附带任何第三方软件**。所有 `.exe` 都是用 `placeholder.c` 现场编译的原创占位程序，
   双击弹出该条目的来源与许可提示；没有使用任何第三方代码或二进制。
2. **图标内嵌在这些占位程序的资源里**，由脚本按语义绘制（芯片 / 显示器 / 磁盘 / 盾牌等图形），
   框架用 `ExtractIconExW` 从文件真实读取——不是手绘字母。生成脚本为 `generate.py`，
   数据源为 `catalog.json`。
3. **来源、免责与二次分发**分别写在示例包的 `README.md`、`SOURCES.md` 和
   [REDISTRIBUTION.md](examples/toolbox-sample/REDISTRIBUTION.md)：工具信息来源于图吧工具箱
   WinUI3 版；不保证其中软件的质量；示例包原创部分在保留本框架协议许可的前提下可二次分发；
  第三方工具因许可各异且部分为商业软件，一律不随包分发，原因在文档中逐条说明。

## 目录结构

```
ToolboxFramework/
├── include/wbui/          框架头文件（core.h / controls.h / iconcache.h）
├── src/framework/         框架实现（core.cpp / controls.cpp / iconcache.cpp）
├── src/app/               应用实现（扫描、配置、启动、主窗口、入口）
├── tests/                 扫描器冒烟测试与 UI 点击验证脚本
├── res/                   图标、manifest、资源脚本、内嵌字体与 OFL 许可
├── tools/                 内置小示例目录（每个子目录 = 一个分类）
├── examples/toolbox-sample/
│   ├── generate.py        示例包生成脚本（含图标绘制与 PE 资源嵌入）
│   ├── placeholder.c      占位程序源码（Win32 SDK，XP 兼容）
│   ├── catalog.json       工具清单数据源
│   ├── tools/             生成的 9 分类 / 79 个带图标的占位 exe
│   ├── README.md          示例包说明与来源
│   ├── SOURCES.md         逐工具来源与许可状态
│   └── REDISTRIBUTION.md  不分发第三方二进制的原因
├── docs/screenshots/      界面截图
├── bin/                   构建产物
├── Makefile
└── build.bat
```

## 授权

本框架依 [Toolbox Framework License 1.0.1](LICENSE.md) 授权，第三方组件归属见 [NOTICE](NOTICE)。

核心边界：

- 用本框架接口编写、未改动框架源码的应用程序，不受框架协议约束，
  可以闭源、商用、采用任何许可证，也无须保留框架声明。
- 改动框架源码并向他人提供修改版的，须公开所改部分的源码；义务仅及于框架源码，
  不及于使用框架编写的应用程序。
- 内嵌字体 Noto Sans SC 子集依 SIL OFL 1.1 单独授权，见 `res/font/OFL.txt`。

## 构建

在 MSYS2 的 MinGW-w64 环境中：

```bash
make            # 64 位：bin/Toolbox-x64.exe
make test       # 扫描器测试：bin/scanner-test.exe
make 32         # 32 位（XP 可运行）：bin/Toolbox-x86.exe
make clean
```

`make 32` 需要 32 位 MinGW-w64 工具链。在 MSYS2 MINGW32 shell 中直接运行即可；
若在 MSYS bash 中运行，先把 `mingw32/bin` 加入 PATH：

```bash
export PATH=/c/zc-dev/msys64/mingw32/bin:$PATH
make 32 CXX32=i686-w64-mingw32-g++.exe RC32=windres.exe
```

注意：编译 32 位后不要把该 PATH 带入下一次默认 `make`，否则 64 位目标会用 32 位编译器产生混合目标文件，
链接会失败。切换目标前先 `make clean`。

因为内嵌了两个字体，EXE 约 5 MB。Windows 命令行下可用 `build.bat`（需要 PATH 中有 GNU make）。

## 工具目录约定

启动器默认按以下顺序寻找工具目录：

1. 可执行文件所在目录下的 `tools`
2. 可执行文件所在目录的上一级目录下的 `tools`（源码布局，即 `bin/` 旁边的 `tools`）
3. 当前工作目录下的 `tools`

也可以在 `config.ini` 的 `[General] RootDir` 中显式指定绝对路径或相对路径。

每个一级子目录是一个分类。目录名即分类名；可在目录内放 `list.ini` 覆盖显示信息：

```ini
[category]
name=系统工具          ; 分类显示名，缺省用目录名
desc=日常系统维护       ; 分类副标题
onlylisted=false       ; true 时只显示 files 段列出的文件

[files]
; 文件名=显示名|描述|启动参数|图标路径|图标索引|发布者
系统信息.cmd=系统信息|显示本机系统概要|
计算器.cmd=计算器|快速打开计算器|calc.exe|icons/calc.ico|0|Microsoft
```

图标路径可以是相对路径（按工具所在目录解析）或绝对路径；留空时从可执行文件本身提取。
`list.ini` 支持 UTF-8（带或不带 BOM）、UTF-16LE（带 BOM）和 ANSI 编码。
没有 `list.ini` 时自动扫描目录内所有受支持的可执行文件，显示名取文件名（不含扩展名）。

## 操作

| 操作 | 说明 |
| --- | --- |
| 单击左侧分类 | 切换分类，选中指示条滑动 |
| 点击导航头部汉堡按钮 | 折叠 / 展开侧边栏（带动画，状态持久化） |
| 悬停工具卡片 | 弹出信息卡：名称、用途、发布者、分类 |
| 双击工具卡片 | 启动工具 |
| 点击卡片右上角星标 | 收藏 / 取消收藏，写入 `config.ini` |
| 右键工具卡片 | 启动 / 打开所在文件夹 / 查看详情 |
| 搜索框输入 | 跨全部分类按名称、说明和分类名实时过滤 |
| 标题栏主题按钮 | 切换亮色 / 暗色主题 |
| F5 | 重新扫描目录 |
| Esc | 清空搜索（焦点在搜索框时） |
| 拖拽标题栏 / 窗口边缘 | 移动 / 调整窗口大小 |
| 标题栏右侧按钮 | 主题 / 最小化 / 最大化 / 关闭 |

窗口位置、尺寸、工具目录、主题与收藏在退出时或操作当时写入 `config.ini`（位于 EXE 同目录）。

## 框架 API

- `wbui::Application::Init / Run`：注册实例、运行消息循环。
- `wbui::Window`：窗口基类。`Create` 创建窗口，`WndProc` 把消息路由到 `OnPaint`、
  `OnSize`、鼠标、键盘、定时器等虚函数；`OnMessage` 可拦截原始消息（如 `WM_NCHITTEST`）。
- `wbui::Painter`：矩形、渐变、圆角、边框、直线、多边形、文字、图标绘制。
- `wbui::DoubleBuffer`：离屏画布，`Present` 一次拷回，消除闪烁。
- `wbui::Button` / `CategoryList` / `ToolGrid`：自绘控件，通过回调通知事件。
- `wbui::Transition`：用 `GetTickCount` 插值的轻量过渡，配合 `WM_TIMER` 使用。
- `wbui::IconCache`：`ExtractIconExW` 提取图标并全局缓存。
- `wbui::InitEmbeddedFonts()` / `InitTheme()`：私有加载内嵌字体并初始化主题资源。
- `wbui::SetTheme(bool)` / `IsDarkTheme()`：切换与查询当前主题。
- 新增控件时继承 `wbui::Window`，实现需要的虚函数并调用 `Create` 即可；
  默认类名 `WBUIWindowClass` 已包含 `CS_DBLCLKS` 与 `CS_HREDRAW|CS_VREDRAW`。

## 验证记录

- `make` / `make 32` / `make test` 均通过，编译期开启 `-Wall -Wextra`，无警告。
- `bin/scanner-test.exe tools` 正确读出内置小示例的 3 个分类、4 个工具及中文显示名。
- 示例包实机验证：9 个分类、79 个条目全部渲染；每张卡片的图标都是框架从占位 exe 的
  资源中真实读取的图形（非字母、非空白）；搜索"CPU"跨分类命中 9 个工具并标注来源分类；
  分类切换、收藏、右键菜单正常。
- 信息卡实机验证：悬停卡片弹出 WinUI 风格浮层，显示名称、用途说明、发布者与分类；
  置顶窗口不被卡片网格遮挡。侧边栏折叠实机验证：窄条仅显示图标，主区自动变宽（2 列→3 列），
  再次点击恢复展开，状态写入 `config.ini`。
- 32 位程序实机启动，逐项真实输入验证：
  - 点击分类：选中项切换、指示条滑动、卡片数量变化；
  - 对比动画中间帧与结束帧，确认指示条是插值而非跳变；
  - 搜索框输入"计算"：标题切换为"搜索结果"，跨分类找到"计算器"卡片并标注来源分类；
  - 双击卡片：成功拉起目标程序；
  - 点击卡片星标：星标变实心，`config.ini` 写入收藏路径；
  - 点击标题栏主题按钮：亮暗主题切换，无残留线条，文字对比正常；
  - 右键卡片：弹出"启动工具 / 打开文件所在位置 / 工具详情"菜单；
  - 刷新按钮与 F5：均重新扫描。
- 关闭系统字体平滑前后截图逐像素一致，确认内嵌字体 + 抗锯齿不依赖系统设置。
- 设置 `WINXPSP3` 兼容模式后再次实跑，界面与字体均正常；测试后已清除兼容模式注册表项。
- 32 位程序仅导入 `KERNEL32 / USER32 / GDI32 / SHELL32 / msvcrt`，无 Vista+ 依赖。
- XP 真机未测（当前环境 Win10 17763）；兼容性通过 32 位 PE + XP 目标宏 + 导入表检查保证。
