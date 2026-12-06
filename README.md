# 目录驱动的工具箱框架

一个基于纯 Win32 SDK + GDI 的底层 GUI 框架，附带一个图吧工具箱式的桌面启动器。
每个子目录即一个分类，目录里的可执行文件即工具，启动器负责展示并启动它们。
界面视觉与动效按 WinUI 3 的 Gallery 组件规范实现，但底层不依赖 WinUI / Windows App SDK。

## 界面预览

主界面：左侧 NavigationView 分类栏，右侧卡片网格。

![主界面](docs/screenshots/01-main.png)

切换分类：

![切换分类](docs/screenshots/02-category.png)

搜索实时过滤：

![搜索过滤](docs/screenshots/03-search.png)

右键菜单：

![右键菜单](docs/screenshots/04-context-menu.png)

## 特性

- 兼容 Windows XP 及更高版本：32 位 PE32 可执行文件，显式以 `_WIN32_WINNT=0x0501` 编译，
  不依赖 MFC、.NET Framework、Common Controls 6.0 或任何 Vista 之后的系统 API。
- 全部界面自绘，GDI 双缓冲，无闪烁。
- **字体内嵌**：Noto Sans SC（SIL OFL）裁剪后作为 RCDATA 资源打包进 EXE，启动时用
  `AddFontMemResourceEx` 进程私有加载。不依赖系统字体、字体链接或 ClearType 设置；
  创建字体时用 `ANTIALIASED_QUALITY` 强制抗锯齿。许可文本在 `res/font/OFL.txt`。
- **WinUI 3 视觉**：48px 标题栏、320px NavigationView 侧栏、36px 页面内边距、300x96 卡片、
  8px 卡片圆角、InfoBar 空状态，配色来自 WinUI 3 dark token（#202020 / #4CC2FF / #2B2B2B 等）。
- **动效**：由 16ms `WM_TIMER` 驱动，不依赖 DWM 或 Vista+ 合成 API。
  - 标题栏按钮填充 83ms
  - NavigationView 选中指示条滑动 600ms
  - 卡片 hover 填充 83ms
  - 页面进入 24px 位移 400ms
- 左侧分类列表、右侧卡片网格、搜索过滤、F5 重新扫描、右键菜单（启动 / 定位文件 / 详情）。
- 工具图标自动从可执行文件提取并缓存。
- 启动方式采用 `ShellExecuteExW`，支持 exe/com/bat/cmd/msi/lnk/url/jar/vbs/ps1/reg/msc 等。

## 目录结构

```
ToolboxFramework/
├── include/wbui/          框架头文件（core.h / controls.h / iconcache.h）
├── src/framework/         框架实现（core.cpp / controls.cpp / iconcache.cpp）
├── src/app/               应用实现（扫描、配置、启动、主窗口、入口）
├── tests/scanner_test.cpp 扫描器冒烟测试
├── res/                   图标、manifest、资源脚本、内嵌字体与 OFL 许可
├── tools/                 示例工具目录（每个子目录 = 一个分类）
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
; 文件名=显示名|描述|启动参数|图标路径|图标索引
系统信息.cmd=系统信息|显示本机系统概要|
计算器.cmd=计算器|快速打开计算器|
```

`list.ini` 支持 UTF-8（带或不带 BOM）、UTF-16LE（带 BOM）和 ANSI 编码。
没有 `list.ini` 时自动扫描目录内所有受支持的可执行文件，显示名取文件名（不含扩展名）。

## 操作

| 操作 | 说明 |
| --- | --- |
| 单击左侧分类 | 切换分类，选中指示条滑动 |
| 双击工具卡片 | 启动工具 |
| 右键工具卡片 | 启动 / 打开所在文件夹 / 查看详情 |
| 搜索框输入 | 按名称和描述实时过滤当前分类 |
| F5 | 重新扫描目录 |
| Esc | 清空搜索（焦点在搜索框时） |
| 拖拽标题栏 / 窗口边缘 | 移动 / 调整窗口大小 |
| 标题栏三个按钮 | 最小化 / 最大化 / 关闭 |

窗口位置、尺寸和工具目录在退出时写入 `config.ini`。

## 框架 API

- `wbui::Application::Init / Run`：注册实例、运行消息循环。
- `wbui::Window`：窗口基类。`Create` 创建窗口，`WndProc` 把消息路由到 `OnPaint`、
  `OnSize`、鼠标、键盘、定时器等虚函数；`OnMessage` 可拦截原始消息（如 `WM_NCHITTEST`）。
- `wbui::Painter`：矩形、渐变、圆角、边框、直线、文字、图标绘制。
- `wbui::DoubleBuffer`：离屏画布，`Present` 一次拷回，消除闪烁。
- `wbui::Button` / `CategoryList` / `ToolGrid`：自绘控件，通过回调通知事件。
- `wbui::Transition`：用 `GetTickCount` 插值的轻量过渡，配合 `WM_TIMER` 使用。
- `wbui::IconCache`：`ExtractIconExW` 提取图标并全局缓存。
- `wbui::InitEmbeddedFonts()` / `InitTheme()`：私有加载内嵌字体并初始化主题资源。
- 新增控件时继承 `wbui::Window`，实现需要的虚函数并调用 `Create` 即可；
  默认类名 `WBUIWindowClass` 已包含 `CS_DBLCLKS` 与 `CS_HREDRAW|CS_VREDRAW`。

## 验证记录

- `make` / `make 32` / `make test` 均通过，编译期开启 `-Wall -Wextra`，无警告。
- `bin/scanner-test.exe tools` 正确读出 3 个分类、4 个工具及中文显示名。
- 32 位程序实机启动，逐项真实输入验证：
  - 点击“系统工具”：选中项切换、指示条滑动、卡片从 1 个变 2 个；
  - 对比动画中间帧与结束帧，只有 3px 指示条区域变化，确认是插值而非跳变；
  - 搜索框输入“计算”：实时过滤到只剩“计算器”卡片；
  - 双击“计算器”卡片：成功拉起 `win32calc`；
  - 右键卡片：弹出“启动工具 / 打开文件所在位置 / 工具详情”菜单；
  - 刷新按钮与 F5：均重新扫描。
- 关闭系统字体平滑前后截图逐像素一致，确认内嵌字体 + 抗锯齿不依赖系统设置。
- 设置 `WINXPSP3` 兼容模式后再次实跑，界面与字体均正常；测试后已清除兼容模式注册表项。
- 32 位程序仅导入 `KERNEL32 / USER32 / GDI32 / SHELL32 / msvcrt`，无 Vista+ 依赖。
- XP 真机未测（当前环境 Win10 17763）；兼容性通过 32 位 PE + XP 目标宏 + 导入表检查保证。
