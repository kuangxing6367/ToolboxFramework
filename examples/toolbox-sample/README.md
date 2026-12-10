# Toolbox Framework — 示例工具包

这是 Toolbox Framework 的示例数据，用来演示「按目录分类、卡片展示、全局搜索、收藏、图标显示」的完整效果。

## 这是什么

- 9 个分类、79 个工具条目，目录结构与工具名称与图吧工具箱 WinUI3 版收录清单一致。
- 每个条目都带一个可见的图标、名称、说明和发布者信息，用来验证框架的图标管线与卡片渲染。
- 每个 `.exe` 是用 `placeholder.c` 现场编译的原创占位程序：双击后弹出该条目的来源与许可提示。
  它不含任何第三方代码，也不是原工具。每张卡片的图标由框架从这个 exe 的资源中真实读取。

## 重要：本示例包不包含任何第三方软件

**本包内没有、也不会附带图吧工具箱中收录的任何第三方可执行程序或第三方图标。**

- `tools/` 下的 `.exe` 全是用 `placeholder.c` 编译的原创占位程序，不是真实工具。
- 图标由 `generate.py` 按语义绘制（芯片 / 显示器 / 磁盘 / 盾牌等图形）并嵌入 exe 资源，
  不是原软件的商标或图标，也不是手绘字母。
- 想使用某个工具，请从其官方渠道自行获取，并遵守该工具自己的许可协议。

这样做的原因见 [SOURCES.md](SOURCES.md) 与 [REDISTRIBUTION.md](REDISTRIBUTION.md)。简言之：这些工具分属不同发布者，许可条款各不相同，其中相当一部分是商业软件或明确禁止未经许可的二次分发；图吧工具箱项目本身也不对它们做再许可。为避免侵权，本示例只做「目录与展示」层面的演示，不分发任何二进制。

## 来源声明

工具名称、分类、说明文字与发布者信息来源于开源项目 **图吧工具箱 WinUI3 版**（luolangaga/tubatools），取自其公开仓库的 `TubaWinUi3.WinUI3/Tools/` 目录与 `TubaWinUi3.WinUI3/Metadata/tools.json`。图吧工具箱项目依 GPL-3.0 授权其原创部分；第三方工具依其各自许可，不在此列。

本示例包的原创部分（生成脚本、配色、自制图标、说明文档）依 Toolbox Framework License 1.0.1 授权，见仓库根目录 [LICENSE.md](../../LICENSE.md)。

## 不保证质量

本示例包以「原样」提供，不保证其中任何信息准确、完整或适用于任何用途，也不对通过本示例获取的任何第三方工具的质量、安全性、适用性承担责任。详见 [REDISTRIBUTION.md](REDISTRIBUTION.md)。

## 怎么用

把 `tools/` 目录指向框架即可，三种方式任取其一：

1. 把整个 `tools/` 放到 `Toolbox.exe` 同级目录；
2. 在 `config.ini` 里写 `RootDir=<tools 目录路径>`；
3. 启动时把工作目录设为包含 `tools/` 的目录。

重新生成示例包（需要 Python 3 与 Pillow）：

```
python generate.py
```

`catalog.json` 是工具清单的数据源，`generate.py` 从中生成目录、占位程序（含图标资源）与配置文件。
需要 Python 3、Pillow，以及 32 位 MinGW-w64 工具链（gcc + windres，可用 `MINGW32_BIN` 环境变量指定）。
