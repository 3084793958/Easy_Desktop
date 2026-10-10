# Easy_Desktop

一个非常规桌面

## 软件截图

![p1.png](screenshots/p1.png)

![p2.png](screenshots/p2.png)

![table.png](screenshots/table.png)

![p4.png](screenshots/p4.png)

## 安装方法

### 1. 安装本体

`https://github.com/3084793958/Easy_Desktop/releases/latest`

命名标准：`Easy_Desktop_` + 支持名称（小写），如 `Easy_Desktop_dtk`

| 变体 | 说明 |
|------|------|
| `empty` | 基础版本，无 dtk 支持 |
| `dtk` | DTK 支持，用于 dde-dock 插件 V2.0.0 |

> 注：`chart` 与 `pdf` 相关的编译变体已废弃。可视化图表改由 `QPaintEvent` 自绘实现，PDF 相关的动态库由 `libraryload` 模块在运行时按需加载，无需在编译期区分。

### 2. 安装依赖

Easy_Desktop 运行时使用 `QLibrary` 动态加载各类后端库，**未安装对应库时程序仍可正常启动**，只是对应功能会被禁用。安装 `.deb` 时 `postinst` 会弹出勾选界面引导安装，也可按需手动安装。

核心运行时依赖（`.deb` 的 `Depends` 字段）：

```text
libqt5core5a libqt5gui5 libqt5widgets5
```

可选运行时依赖（`.deb` 的 `Suggests` 字段，`postinst` 交互安装）：

| 后端 | 提供的额外功能 | 运行时库 |
|------|----------------|----------|
| X11_Loader | X11 窗口操作（嵌入窗口/设为桌面/工作区切换） | `libx11-6 libxext6` |
| QDbus_Loader | D-Bus 通信（全局菜单等） | `libdbus-1-3` |
| QNetwork_Loader | 远程图片 / 网络请求 | `libqt5network5` |
| QSvg_Loader | SVG 渲染（QtSvg 后端） | `libqt5svg5` |
| QPdf_Loader | PDF 预览（QPdf 后端） | `libqt5pdf5 libqt5pdfwidgets5` |
| KF5_Loader | 菜单背景模糊效果 | `libkf5windowsystem5` |
| Pulse_Loader | 音频采集/播放（PulseAudio 后端） | `libpulse0` |
| Alsa_Loader | 音频采集/播放（ALSA 后端） | `libasound2` |
| Cairo_Loader | SVG 渲染（Rsvg 后端必需） | `libcairo2` |
| Glib_Loader | GLib 基础库（Rsvg 后端必需） | `libglib2.0-0` |
| Rsvg_Loader | SVG 渲染（Rsvg 后端） | `librsvg2-2 libgdk-pixbuf-2.0-0` |
| Archive_Loader | 归档文件预览（zip/tar/7z 等） | `libarchive13` |
| Poppler_Loader | PDF 渲染（Poppler 后端） | `libpoppler-cpp0v5` |
| Ffmpeg_Loader | 音视频解码（视频壁纸/音视频预览） | `libavformat* libavcodec* libavutil* libswscale* libswresample* libavfilter*` |

> 若在无交互终端环境安装，`postinst` 会打印一份可直接复制执行的 `apt install` 命令，请手动运行。

### 3. tips

记得储存，Easy_Desktop 不会帮你储存（`/tmp` 那个是用来备份的）。

## 关于编译

### 1. 安装依赖

```bash
./install_dev_deps.sh
```

该脚本会**强制安装** `.pro` 中明确要求的构建依赖（`build-essential`、`qtbase5-dev`、`qttools5-dev-tools`），并**询问**是否安装 DTK 开发包（仅 `dtk` 变体需要）。所有 Loader 都通过运行时动态加载符号，**不 include 任何第三方头文件**，因此没有编译依赖。

若在 Ubuntu 14.04（Trusty）上构建，请使用：

```bash
./install_dev_deps_on_ubuntu1404.sh
```

该脚本会安装 GCC 7（Ubuntu 14.04 默认 GCC 4.8 不满足 C++11 要求），并可选地从源码编译 Qt 5.15.8。

### 2. 编译（这个过程大概要 20min）

```bash
./build_deb.sh
```

### 3. 取文件

在 `build/` 中：

- `debs/` 为 `*.deb` 输出路径
- `releases/` 为剥离符号后的可执行文件
- `build_empty/`、`build_dtk/` 为各变体的编译中间目录

## 命令行控制服务

### 命令行选项

| 选项 | 描述 |
|------|------|
| `-config, -C <路径>` | 指定配置文件路径 |
| `-translation, -T <路径>` | 设置自定义翻译文件路径，用竖线 `\|` 分隔不同文件；`:/base/qtbase_zh_CN.qm` 为基础 QT 中文翻译 |
| `-workspace, -WS <索引号>` | 设置工作空间索引（0 表示任意空间） |
| `-dbus_id, -D_I <ID>` | 设置 dbus_id 号（-1 为不使用，默认 -1） |
| `-always_refresh, -A_R <布尔值>` | 是否持续刷新空间结构（true/false） |
| `-Geometry, -G <x y width height>` | 设置空间结构（设置后 `-always_refresh` 自动为 false） |
| `-library_path, -LP <库名称> <路径>` | 设置动态库路径（库名称见下方列表） |
| `-class_size, -CS <类名称> <大小值>` | 设置类大小（类名称见下方列表） |
| `-icon_theme, -I_T <路径>` | 设置 icon 主题加载路径。**多个路径用竖线 `\|` 分隔**，不要用空格。传空字符串恢复默认 |
| `-send_dbus, -S_D <dbus_id> <方法> [参数]` | 发送 DBus 消息 |
| `-help, -H, --help, -help, help, --usage` | 获取帮助 |
| `-version, -V, --version, version` | 获取版本信息 |

**可用库名称（-LP）：**

```text
Qt5Network, Qt5Pdf, Qt5Svg
KF5WindowSystem
libpulse, libpulse-simple, libasound
libcairo, libarchive, librsvg, libglib, dbus-1
X11, Xext, Poppler
libavformat, libavcodec, libavutil
libswscale, libswresample, libavfilter
```

**可用类名称（-CS）：**

```text
QNetworkAccessManager, QNetworkRequest
QPdfDocument, QPdfPageNavigation, QSvgRenderer
poppler::image, poppler::page_renderer
```

### DBus 方法

| 方法 | 描述 |
|------|------|
| `save`, `S` | 储存 |
| `load`, `L` | 读取 |
| `exit`, `E` | 退出 |
| `config`, `C <路径>` | 设置配置文件路径（不自动加载） |
| `translation`, `T <路径>` | 设置翻译文件路径（自动加载） |
| `workspace`, `WS <索引>` | 切换工作空间 |
| `geometry`, `G <值>` | 设置空间结构或刷新模式。格式 1：`x y width height`（禁用自动刷新）；格式 2：`true/false`（设置自动刷新开关） |
| `library_path`, `LP <库名称> <路径>` | 设置动态库路径 |
| `class_size`, `CS <类名称> <大小值>` | 设置类大小 |
| `icon_theme`, `I_T <路径>` | 设置 icon 主题加载路径，**多个路径用竖线 `\|` 分隔** |
| `volume_slider`, `V_S <数值>` | 设置音量进度条（0-300） |
| `position_slider`, `P_S <数值>` | 设置位置进度条（0-100） |
| `speed_slider`, `S_S <数值>` | 设置速度进度条（10-300） |
| `pitch_slider`, `Pit_S <数值>` | 设置声调进度条（10-300） |
| `position_slider_qint64`, `P_S_I64 <数值>` | 设置位置进度条（直接映射帧） |
| `set_wallpaper`, `S_W <wallpaper_id>` | 设置壁纸 |
| `remove_wallpaper`, `R_W <wallpaper_id>` | 移除壁纸 |
| `add_wallpaper`, `A_W [参数]` | 添加壁纸（参数见下） |

**`add_wallpaper` 参数：**

```text
ID(UInt32)
名称(String)
显示方式(String)               [图像:true/视频:false]（gif 属于图像）
路径(String)
缩放方式(String)               [Scale_Type::No/Each/Width/Height/Short/Long/Full/User] 或对应索引号
居中(String)                   [true/false] 或 [T/F]
鼠标效果(String)               [true/false] 或 [T/F]
鼠标效果宽度系数(Double)
鼠标效果高度系数(Double)
X轴偏移量(Int32)
Y轴偏移量(Int32)
抗锯齿(String)                 [true/false] 或 [T/F]
鼠标控制类型(String)           [Mouse_Control_Type::Follow_Desktop/Follow_Wallpaper] 或对应索引号（允许为空）
自定宽(Int32)                  （允许为空）
自定高(Int32)                  （允许为空）
壁纸类型(Int32)                （允许为空）[0:本地图像/1:本地视频/2:插件/3:远程图像/4:远程视频]
```

### 使用示例

```bash
./Easy_Desktop -G 0 0 1440 900

./Easy_Desktop -S_D 0 add_wallpaper 0 deepin true \
    /usr/share/wallpapers/deepin/Deepin-Technology-Brand-Logo.jpg \
    Scale_Type::Full true true 0.1 0.1 0 0 true
```

## 主要功能

- **多页桌面**：滚轮或控制条切换，支持锚定、复制、删除、拖到中心
- **桌面控件**：时钟、标签、富文本、纯文本、进程按钮、文件按钮、树状/图标视图文件夹、进程/文件按钮载体、自载体、内嵌窗口、插件窗口
- **可视化图表**：CPU / 内存 / 网络 / 磁盘 / 声音服务。
- **壁纸**：本地图像 / 本地视频 / 插件 / 远程图像 / 远程视频，支持缩放、偏移、鼠标移动效果
- **文件预览**：文本（纯文本/HTML/Markdown/SVG/十六进制）、图像、视频、音频、PDF、字体、归档（zip/tar/7z 等）
- **PDF / 图像标注**：完整的标注系统
- **全局菜单**：消费 `com.canonical.dbusmenu` 和 `org.gtk.Menus` 协议，支持 Geany 等 GTK3 应用
- **主题与样式**：菜单外观（圆角、模糊、描边、图标、字体）、各控件样式均可配置
- **拖放与选择**：文件拖入桌面、Shift 拖入/拖出载体、框选、批量操作

## 文本编辑器 / 纯文本编辑器

- **`My_LineEdit`**（富文本控件）内部是 `Basic_TextEdit`，继承自 `QTextEdit`，支持富文本、表格、图像、列选择等
- **`My_PlainLineEdit`**（纯文本控件）内部是 `Basic_PlainTextEdit`，继承自 `QPlainTextEdit`，仅支持纯文本 + 列选择

两者在标注语法与行标记上共享同一套设施，且都支持**自动标记（语法高亮）**。

### 列选择（Alt 拖拽）

- 按住 `Alt` 键左键拖拽即可进行矩形列选择
- 支持跨行同时插入、删除、复制、剪切
- 列选择状态下支持插入模式（`Insert`）、鼠标中键粘贴

### 行标记

- 点击行数区左侧的空白处可给该行添加/移除标记
- 标记会在**垂直滚动条**上以彩色短线标出，方便快速跳转
- 标记随文档内容一起保存（`markedLines`）

### 自动标记（语法高亮）

自动标记由 `Mark_Rule_Highlighter` 驱动。规则从外部文件加载，支持 **JSON** 与 **INI** 两种格式，按文件后缀自动选择解析器：

- `.json` → `load_from_json_file`
- `.ini` / `.conf` / `.cfg` → `load_from_ini_file`

内置两份现成规则（在 `base.qrc` 中）：

- `:/base/cpp11_rules.json` —— C++11（QC 风格）
- `:/base/ini_rules.ini` —— ini 文件

菜单入口：

- 富文本框 / 纯文本框 右键菜单 → **"自动标记规则"**
  - **加载标记规则**：从磁盘打开自定义规则文件
  - **清空标记规则**：清空当前规则
  - **现成标记规则** → C++11 标记规则（QC 风格） / ini 标记规则

#### 单个规则的字段

| 字段 | 类型 | 说明 |
|------|------|------|
| `name` | String | 规则名称（仅作标识） |
| `kind` | String | `singleline` 或 `multiline`。缺省视为 `singleline` |
| `pattern` | String | 单行规则的正则表达式 |
| `start` / `end` | String | 多行规则的开始、结束正则表达式 |
| `capture` | Integer | 捕获组索引。缺省为 `0`（整个匹配） |
| `color` | String | 前景色（`#RRGGBB` 或 `#AARRGGBB`） |
| `background` | String | 背景色（同上） |
| `bold` | String | `"true"` 则加粗 |
| `italic` | String | `"true"` 则斜体 |
| `underline` | String | `"true"` 则下划线 |
| `strikeout` | String | `"true"` 则删除线 |

#### 应用顺序

1. 先应用所有**单行规则**（后应用的会覆盖先应用的，因此数组顺序即优先级）
2. 再应用所有**多行规则**（会覆盖单行规则的颜色）
3. 多行规则使用 `QTextBlock::userState()` 记录跨行状态，逐块扫描并着色

## 标注功能（PDF / 图像预览）

PDF 预览（`QPdf_Viewer`）和图像/视频预览（`GraphicsViewer`）共享同一套标注系统，由 `core/module/annotation/` 提供。

### 组件结构

| 组件 | 职责 |
|------|------|
| `Annotation_Manager` | 标注数据管理：增删改查、历史栈、选择集、剪贴板、文件 I/O |
| `AnnotationTool_Manager` | 工具栏：工具切换、颜色/宽度/字体设置、撤销/重做、缩放、文件菜单 |
| `Annotation_SelectionBox` | 选区框：缩放模式 / 旋转模式 / 角模式，8 个手柄 + 内部拖动 |
| `Annotation_Overlay` | 叠加层：`WA_TransparentForMouseEvents`，只负责绘制 |

### 标注类型

| 类型 | 说明 |
|------|------|
| 高亮笔 | 半透明（alpha=80），用于文本高亮 |
| 自由划线 | 不透明线条，按最小步长采样，路径自动优化 |
| 文字注释 | 圆角框 + 背景色 + 字体 + 可自定义框大小，支持鼠标悬停显示内容 |
| 图像标注 | 本地或远程图像，支持异步加载，可指定默认显示尺寸 |

### 工具与交互

- **工具**：平移、选择、高亮笔、自由划线、文字注释、图像标注、橡皮擦
- **选区框三模式**（单击已选中标注切换，或双击）：
  - 缩放模式（蓝色虚线，8 个方形手柄）
  - 旋转模式（橙色实线，8 个圆形手柄）
  - 角模式（绿色点划线，8 个菱形手柄）
- **Alt 键**：拖拽时切换为"每个标注绕自身中心变换"（否则绕选区包围盒中心）
- **鼠标中键**：快速平移视图（PDF / 图像均支持）
- **滚轮**：缩放视图，以鼠标位置为锚点
- **橡皮擦**：单击删除命中的标注（一次会话结束后合并为一条历史记录）
- **框选**：左键在空白处拖动，选区内的标注被加入选中集
- **右键菜单**：可切换工具栏、底部状态栏的显示/隐藏，可打开外观设置

### 键盘快捷键

| 快捷键 | 功能 |
|--------|------|
| `Ctrl+Z` | 撤销 |
| `Ctrl+Shift+Z` / `Ctrl+Y` | 重做 |
| `Ctrl+C` | 复制选中标注（JSON 格式） |
| `Ctrl+X` | 剪切 |
| `Ctrl+V` | 粘贴（在鼠标/视口中心） |
| `Ctrl+D` | 原地复制（偏移 20, 20） |
| `Ctrl+A` | 全选当前页 |
| `Del` / `Backspace` | 删除选中 |
| `Esc` | 取消选择 |
| 方向键 | 平移选中（`Shift` 加速 10 倍） |

### 持久化

- 标注文件格式：`.annotations.json`（JSON，含 `version` 字段）
- **自动加载**：打开 PDF 时，若同目录下存在 `<basename>.annotations.json` 会自动加载
- **手动加载/保存**：工具栏菜单提供"加载推导标注文件"和"另存为自定义标注文件"
- **剪贴板**：使用自定义 MIME 类型 `application/x-pdf-annotations+json`，可跨实例复制粘贴

### PDF 专属

- **多页**：支持单页 / 双页 / 全部横排 / n 页（3-10）四种排布
- **视图旋转**：底部状态栏滑块，或点击角度标签数值输入，范围 -180° 到 180°
- **渲染后端**：QPdf 或 Poppler，底部组合框切换
- **页跳转**：点击底部"设置页数"标签，或右键菜单"移动到页"
- **降采样**：旋转拖动时自动切换低质量模式，释放后恢复

## 关于 DTK 插件的 `libtray.so` 特化处理

dde-dock 生态中有一个特殊的插件 —— `libtray.so`（dde-tray），它本身是作为系统托盘组件存在的。Easy_Desktop 在 `plugin_widget.cpp` 中对它做了**专门的兼容处理，目的仅仅是让它能正常运行**。

按普通插件那样直接嵌入载体时，`libtray.so` 的内部逻辑会失效或崩溃，因为它期望自己是一个独立的顶层窗口，并且需要从窗口管理器和系统托盘协议中获得事件。因此宿主必须对它做一些特殊的处理，才能让它跑起来。

### 识别方式

```cpp
static bool is_tray_plugin_name(const QString &name)
{
    static const QStringList whitelist = {
        QStringLiteral("tray"),
        QStringLiteral("application-tray")
    };
    return whitelist.contains(name);
}
```

匹配插件 `pluginName()` 返回的字符串。

### 特化处理

| 处理 | 目的 |
|------|------|
| 插件 widget 提升为独立顶层窗口（`Qt::Tool` + `FramelessWindowHint` + `BypassWindowManagerHint`） | `libtray.so` 需要作为独立窗口运行，直接嵌入会失效 |
| 加 `WA_TranslucentBackground` | 托盘背景需要透明 |
| 加 `WA_ShowWithoutActivating` | 显示时不抢焦点 |
| `sync_tray_top_window_position()` 实时同步位置 | 载体移动时跟随载体，让托盘跟随桌面控件位置 |
| 右键菜单中 `event->reason() == Mouse` 时直接返回 | 交由插件自身处理右键菜单 |
| `mousePressEvent` 中对右键同样拦截 | 同上 |
| 强制 `adjustSize()` + `sizeHint` 兜底 | 托盘尺寸常随系统栏变化，需要动态重算 |

### 影响范围

普通插件不受影响；只有插件名精确匹配 `tray` 或 `application-tray` 时才会走特殊路径。普通插件按常规父子关系嵌入到 `Plugin_Widget` 的载体里。

## 内置对话框

`core/dialog/` 下提供了一整套通用对话框，供各控件和预览器调用。所有对话框都支持 `Trans_Sender` 翻译热更新。

### 数值 / 文本输入

| 对话框 | 用途 |
|--------|------|
| `Single_Int_Dialog` | 单整数输入（带范围、步长、占位符模板） |
| `Single_Int64_Dialog` | 单 int64 输入（`QLineEdit` + 正则校验） |
| `Single_Double_Dialog` | 单浮点输入 |
| `Two_Int_Dialog` | 双整数 |
| `Two_Double_Dialog` | 双浮点 |
| `Four_Text_Dialog` | 四行文本 |
| `MultiLineTextInputDialog` | 多行文本（内嵌 `Basic_TextEdit`，支持全部标注语法） |
| `Load_Text_Dialog` | 加载文本文件（多编码：UTF-8/16、GBK、Big5、Latin1、Shift-JIS） |
| `Move_Item_Dialog` | 列表项移动 |
| `Single_Item_Dialog` | 列表项单选 |
| `Region_Dialog` | 区域数值输入（X/Y/W/H） |
| `Region_Editor_Dialog` | **可视化遮罩编辑器**：左键拖拽画矩形、Ctrl+拖拽移动/缩放、双击数值编辑、右键删除 |

### 颜色 / 字体

| 对话框 | 用途 |
|--------|------|
| `Two_Color_Dialog` | 双色选择 |
| `Three_Color_Dialog` | 三色选择 |
| `Double_Font_Dialog` | 字体选择（浮点字号、粗体、斜体、下划线、删除线、实时预览） |
| `QTextCharFormat_Dialog` | 字符格式（字体 + 前景/背景色） |
| `Audio_Wave_Color_Dialog` | 音频波形颜色（左/右声道，峰值模式下含谷值） |
| `Audio_Wave_Style_Dialog` | 音频波形样式（左波/右波/标线/上下栏背景/箭头/箭头悬停） |

### 外观 / 样式

| 对话框 | 用途 |
|--------|------|
| `Theme_Style_Dialog` | 菜单主题：主题色、背景色、字体色、选择色、禁用色、分格栏、外框、高亮、选中图标、模糊方式、圆角、图标大小、最小宽度、外框宽度、模糊半径、字体 |
| `Desktop_Control_Dock_Style_Dialog` | 桌面控制窗口：背景/按钮/按下/悬浮色、窗口/按钮圆角、按钮长度、按钮间距 |
| `Page_Control_Dock_Style_Dialog` | 分页控制窗口：按钮颜色、圆角、长度、间距 |
| `Dock_Bar_Appearance_Dialog` | 边栏（顶部工具栏/底部状态栏通用）：停靠位置、背景色、文字色、悬浮文字色、禁用文字色、圆角、字体 |
| `Viewer_Appearance_Dialog` | 视口外观：文档背景色、文档圆角、视口底色、视口圆角 |
| `TextEdit_Appearance_Dialog` | 文本编辑器文档外观：背景色、圆角 |
| `TextEdit_Style_Dialog` | 文本编辑器样式：列选择色、行数区背景/圆角、行标注色、行数区文字色、当前行文字色、搜索栏圆角/文字/禁用/控件/悬浮/按下、搜索框外框/大小/文字、查找替换色、状态栏圆角/文字/背景、控件字体 |
| `Preview_File_Style_Dialog` | 预览控件样式：按钮圆角/文字/禁用/控件/悬浮/按下、信息栏圆角/背景、图标圆角/背景、控件字体 |
| `File_Tree_Style_Dialog` | 文件树样式：悬浮/选择色、视图圆角、首列/次列/选择项/表头文字色、按钮圆角/文字/禁用/控件/悬浮/按下、搜索框外框悬浮/大小/文字、状态栏文字/圆角/背景、交替背景色 |
| `Visual_Chart_Settings_Dialog` | 图表设置：X/Y 轴刻度数、网格色、文字色、高亮色、图例位置（上/下/左/右）、图例风格（圆角/非圆角） |

### 时间 / 图像

| 对话框 | 用途 |
|--------|------|
| `Time_Dialog` | 时间输入。支持两种模式：`秒.毫秒` 或 `分:秒.毫秒`；根据最大值自动选择合适模式；上限 59:59.999 |
| `Local_or_Remote_Image_Dialog` | 图像源：本地文件 / 网络 URL 二选一 |

### 动态加载

| 对话框 | 用途 |
|--------|------|
| `LibraryLoad_Dialog` | 21 个动态库路径 + 7 个类大小的批量编辑。路径以 `@` 开头表示加载到该库即停止，不尝试后续默认路径 |
| `Loader_Result_Dialog` | 动态库加载结果展示。状态：完全成功 / 部分成功 / 加载失败 / 保留旧库。对"保留旧库"的项提供"强制重载"复选框 |

## 开发版本

- QT 5.15.8
- C++11
- GCC 8.3.0

## Easy_Desktop 插件接口

Easy_Desktop 支持四类插件接口，全部位于 `interfaces/` 目录。所有接口都在运行时通过 `QPluginLoader` 加载，通过 `qobject_cast` 转换，通过 `Ext_Name` 字段鉴别。接口本身**不 include 任何 Qt 之外的第三方头文件**。

### 通用约定

- **`Ext_Name`**：插件在 JSON 元数据中通过 `"Ext_Plugin": ""` 等键声明自己支持哪类接口；宿主用 `Plugin_Root::Contains_Ext_Plugin(Ext_Name, "Easy_Desktop_xxx")` 判断
- **`Ext_Spec`**：保留字段
- **`Plugin_Version`**：`P_Version{Major, Minor, Patch}`。宿主按版本号决定调用哪些 V_0_0_x 接口
- **`inited`**：由宿主维护，插件不要修改
- **`your_plugin_loader`**：由宿主维护，插件不要修改
- **`plugin_path`**：由宿主维护，插件不要修改
- **`easy_desktop_version(P_Version, QString)`**：宿主告知插件当前 Easy_Desktop 版本与 AKA 名称，插件可据此做兼容性判断

### 1. Ext_Plugin_Interface —— dde-dock 插件

用于把 dde-dock 插件嵌入到 Easy_Desktop 的 `Plugin_Widget` 中。当前有 **V1.2.3** 与 **V2.0.0** 两个变体。

| 变体 | 基类 | 头文件 |
|------|------|--------|
| V1.2.3 | `PluginsItemInterface` | `interfaces/dde-dock/v1.2.3/pluginsiteminterface.h` |
| V2.0.0 | `PluginsItemInterface_V_2_0_0` | `interfaces/dde-dock/v2.0.0/pluginsiteminterface_v2.0.0.h` |

**V2.0.0 变体需要 `USE_DTK` 宏**，即使用 `dtk` 变体编译。

主要接口（以 V1.2.3 为例）：

```text
pluginName() / pluginDisplayName()   插件名 / 显示名
init(PluginProxyInterface*)          初始化
itemWidget(itemKey)                  主 widget
itemTipsWidget(itemKey)              hover 时显示的 tips
itemPopupApplet(itemKey)             点击时弹出的 popup
itemCommand(itemKey)                 点击时执行的命令
itemContextMenu(itemKey)             右键菜单的 JSON 定义
invokedMenuItem(itemKey, menuId, ...) 菜单项被点击
pluginIsAllowUnload() / pluginUnload() 是否允许卸载 / 卸载
pluginGetSender(update, send_data)   获取两个 sender 用于主动刷新
pluginSetCarrierSpacing/Offset/Color/Radius/Size/Page 载体参数回调
pluginAddToCarrierQMenu(...)         添加插件自定义菜单
update_style_V2(...)                 V0.0.3 样式回调
init_V_0_0_3(loaderNames, seek, recv) V0.0.3 加载器访问
easy_desktop_version(...)            版本回调
```

### 2. Ext_Preview_PluginInterface —— 预览插件

用于扩展 `Preview_File_Widget` 支持的预览类型。宿主每遇到一个文件就会依次问每个已加载的预览插件。

当前版本：`Plugin_Version 0.0.4`

主要接口：

```text
init(Preview_File_Interface*, QWidget*)   初始化，拿到接口和载体
init_V_0_0_2(Preview_File_Interface_V_0_0_2*)  V0.0.2 扩展
init_V_0_0_3(Preview_File_Interface_V_0_0_3*)  V0.0.3 扩展
init_V_0_0_4(Preview_File_Interface_V_0_0_4*, loaderNames, seek, recv)  V0.0.4 扩展
previewFile(QFileInfo&) -> bool           是否处理该文件
previewItem() -> QWidget*                 预览控件（返回 nullptr 用宿主默认）
willThrowFileToNextPreview() -> bool      是否把文件继续传给下一个预览插件
clear()                                   切换文件时清理
resetZoom()                               重置缩放
update_style(...) / update_style_V2(...)  样式回调
call_plugin_save()                        通知保存
easy_desktop_version(...)                 版本回调
```

### 3. Ext_Wallpaper_PluginInterface —— 壁纸插件

用于扩展桌面壁纸类型。一个壁纸插件对应 `Path_Info` 中的一种"插件"壁纸。

当前版本：`Plugin_Version 0.0.3`

主要接口：

```text
RemovePlugin()                            卸载，释放资源
init(const Path_Info&, P_Sender*)         V0.0.1 初始化
init_V_0_0_3(const Ext_Path_Info_V_0_0_1&, loaderNames, seek, recv)  V0.0.3 初始化
wallpaperItem() -> QWidget*               壁纸控件（宿主负责渲染）
mouseMoveEvent(int, int)                  鼠标移动回调
play() / pause()                          播放 / 暂停
setPosition(int) / setPosition_qint64(qint64)  进度回调
setVolume(int) / setSpeed(int) / setPitch(int) 音量 / 倍速 / 音调
sizeChange(QSize)                         载体尺寸变化
settingsEvent()                           呼出插件设置窗口
update_style(...) / update_style_V2(...)  样式回调
call_plugin_save()                        通知保存
get_qint64_pos_and_dur_sender(pos, dur)   给 dialog 提供当前帧和总帧数
Trans_Update()                            翻译更新
easy_desktop_version(...)                 版本回调
```

### 4. Ext_Carrier_Geometry_PluginInterface —— 载体几何插件

用于控制载体中控件的布局、视觉变换、tick 动画。是四类接口中最新、功能最完整的一类。

当前版本：`Plugin_Version 0.0.1`

**元数据要求：**

```json
{
    "MetaData": {
        "Ext_Carrier_Geometry_Plugin": ""
    }
}
```

生命周期：

1. 宿主加载 `.so`
2. 校验元数据与版本
3. 调用 `init(Carrier_Geometry_Interface*)`
4. 若 `tick_interval_ms() > 0`，按该间隔调用 `on_tick(elapsed_ms)`
5. 用户操作时调用 `on_widget_*` / `on_page_changed` / `on_container_resized`
6. 用户保存时调用 `on_host_save()`
7. 插件被移除或载体销毁时调用 `RemovePlugin()`

约束：

- 插件只能操作当前挂载的载体，不能越级到父/子/兄弟载体
- 直接子项若是可载体，也当普通 `Basic_Widget` 处理
- 插件必须在 `on_widget_removed()` 中清空对该 widget 的所有引用
- 插件乱用指针导致崩溃，由插件自身负责

主要接口：

```text
必须实现:
  RemovePlugin()
  Plugin_Name() -> QString
  init(Carrier_Geometry_Interface*)

生命周期:
  clear()                      清理（可能被多次调用）
  tick_interval_ms() -> int    返回 tick 间隔，0 表示不需要
  on_tick(elapsed_ms)          每次 tick 回调

控件通知:
  on_widget_added(widget, page)
  on_widget_removed(widget, page)
  on_widget_page_changed(widget, old, new)
  on_widget_geometry_changed(widget, old_rect, new_rect)
  on_widget_selected_changed(widget, selected)
  on_widget_z_changed(widget, old_z, new_z)
  on_widget_pressed(widget)
  on_widget_released(widget)

容器通知:
  on_page_changed(old_page, new_page)
  on_container_resized(old_size, new_size)

持久化:
  on_host_save()

设置窗口:
  call_settings_widget()

主题与翻译:
  update_style(...)
  Trans_Update()
  Get_Loader(loaderNames, seek, recv)
  easy_desktop_version(version, AKA_name)
```

宿主通过 `Carrier_Geometry_Interface` 提供给插件的操作接口包括：载体信息、页管理、控件信息、几何操作、视觉变换（旋转/倾斜/缩放/透明度/透视）、可见性、z-index、信号发送、拖入拖出、鼠标查询、能力位查询。

### 官方接口仓库

`https://github.com/3084793958/Easy_Desktop_Plugin_Interface`

旧接口（仅 V0.0.1）：`https://github.com/3084793958/Ext_Plugin_Interface.git`

### 插件实例

- music-island (Ext_Plugin_Interface)：`https://github.com/3084793958/music-island-B-QT-P`
- Window_Container (Ext_Plugin_Interface)：`https://github.com/3084793958/Window_Container`
- PPT_LibreOffice_Previewer (Ext_Preview_PluginInterface)：`https://github.com/3084793958/PPT_LibreOffice_Previewer`
- Two_SOI_Previewer (Ext_Preview_PluginInterface)：`https://github.com/3084793958/Two_SOI_Previewer.git`
- Metro_Wallpaper (Ext_Wallpaper_PluginInterface)：`https://github.com/3084793958/Metro_Wallpaper.git`

## 关于 32 位构建

**结论：技术上可以构建，但需要大量改造，不建议。**

Easy_Desktop 当前只在 `amd64`（x86_64）上构建和测试。虽然 `build_deb.sh` 的 `Architecture` 字段和包名中的架构可以改成 `i386`，Qt5 本身也提供 i386 包，但程序中的 `libraryload` 模块大量使用**运行时 ABI 假设**，这些假设全部基于 64 位。

### 硬编码的 64 位假设

**1. `global_loader.cpp` 中硬编码了 64 位的类大小**

```cpp
size_t Global_Loader::size_QNetworkAccessManager = 16;
size_t Global_Loader::size_QNetworkRequest       = 8;
size_t Global_Loader::size_QPdfDocument          = 24;
size_t Global_Loader::size_QPdfPageNavigation    = 16;
size_t Global_Loader::size_QSvgRenderer          = 16;
size_t Global_Loader::size_poppler_image         = 8;
size_t Global_Loader::size_poppler_page_renderer = 8;
```

这些值对应 64 位下各 Qt 类的 `sizeof`。`QPdf_Loader::createDocument` 会用 `operator new(size_QPdfDocument)` 分配内存后调用构造函数，32 位下会造成**堆溢出**。用户虽然可以用 `-CS` 参数覆盖，但需要**逐个实测 32 位的 `sizeof`**。

**2. `multimedia_loader.cpp` 中按 8 字节步长扫描 `AVStream`**

```cpp
for (int off = 0; off <= searchLimit - sizeof(void *); off += 8)
```

这段代码假设 `AVStream` 中所有指针字段按 8 字节对齐。32 位下指针宽度和对齐都是 4，扫描会完全失效，导致 **FFmpeg 后端无法找到 `codecpar`**，视频和音频解码全部不可用。

**3. `x11_internal_types.h` 手写的 X11 结构体**

```cpp
typedef struct {
    ...
    void *visual;                 // 8 → 4
    Window root;                  // unsigned long，8 → 4
    ...
    unsigned long backing_planes; // 8 → 4
    long all_event_masks;         // 8 → 4
    ...
} XWindowAttributes;
```

32 位下 `long` 和 `void *` 都是 4 字节，整个结构体偏移全部错乱。`XEvent` 中的 `long pad[24]` 也是同理（虽然大小巧合地兼容，但其它结构对不上）。**X11_Loader 全部功能会失效**。

**4. `qdbus_loader.cpp` 手写的 `DBusMessageIter`**

```cpp
struct DBusMessageIter {
    void *dummy1;      // 8 → 4
    void *dummy2;      // 8 → 4
    dbus_uint32_t dummy3;
    int dummy4;
    ...
    void *pad2;        // 8 → 4
    void *pad3;        // 8 → 4
};
```

32 位下布局完全变。DBus 消息递归解析会拿到错误指针。**QDbus_Loader 全部功能会失效**。

**5. `qpdf_loader.cpp` 的 C++ mangled name 一致但调用约定不同**

`_ZN12QPdfDocumentC1EP7QObject` 这类符号名不编码指针宽度，32 位下能 `resolve` 到地址，但**调用约定、参数传递、`this` 指针宽度都变了**，实际调用时会崩。

### 各模块的 32 位可行性

| 模块 | 32 位可行性 |
|------|-------------|
| Easy_Desktop 主体（Qt 窗口/控件/布局） | 可以 |
| Alsa_Loader / Cairo_Loader / Glib_Loader / Rsvg_Loader | 大概率可以（不透明指针 + 简单结构体） |
| Ffmpeg_Loader | 需要重写 `findCodecparInStream`，改了也不保证可用 |
| X11_Loader | 需要重写整个手写结构体，工作量大 |
| QDbus_Loader | 需要重写手写 iterator 结构 |
| QNetwork_Loader / QPdf_Loader / QSvg_Loader / Poppler_Loader | 需要实测 32 位下各 Qt 类的 `sizeof` 并改默认值 |
| DTK 变体 | Deepin/UOS 不提供 i386 DTK，无法构建 |

### 若一定要改，最低改造清单

1. `build_deb.sh` 增加 `TARGET_ARCH` 变量，`qmake` 时加 `-m32`，`control` 文件的 `Architecture` 与包名同步改
2. `global_loader.cpp` 中按 `sizeof(void*)` 选择 64/32 位的类大小默认值，**每个值都需实测**
3. `multimedia_loader.cpp` 中 `findCodecparInStream` 的步长改为 `sizeof(void*)`
4. `x11_internal_types.h` 重写为按 `sizeof(long)` 自适应，`XEvent` 的 padding 重新计算
5. `qdbus_loader.cpp` 中 `DBusMessageIter` 结构体重写
6. i386 下自动跳过 `dtk` 变体

**改造量相当于重做一遍 `libraryload` 模块的 ABI 层**，且需要一台 32 位机器或 32 位 chroot 环境逐项验证。在 64 位系统仍占绝对主流的今天，投入产出比极低。

### 如果你只是想要一个轻量的 32 位版本

只需 `empty` 变体（不要 DTK），且**只使用不依赖 loader 的功能**（不需要 PDF 预览、视频壁纸、音频预览、X11 嵌入窗口、全局菜单等），改造量可以缩小到：

1. `build_deb.sh` 支持 `TARGET_ARCH=i386`
2. `global_loader.cpp` 的类大小默认值改为按架构自适应
3. `main.cpp` 与 `multimedia_loader.cpp` 中涉及 `findCodecparInStream` 的部分可以保留不用

即便如此，仍然建议在真正的 32 位环境里完整测试一遍。

**总而言之：改 32 位不是不能改，而是要重新验一遍 `libraryload` 的整套 ABI 假设，代价远高于收益。项目主线仍将只维护 `amd64`。**