# Easy_Desktop

一个非常规桌面。

## 软件截图

![p1.png](screenshots/p1.png)

![p2.png](screenshots/p2.png)

![p3.png](screenshots/p3.png)

![p4.png](screenshots/p4.png)

![weston.png](screenshots/weston.png)

## 特性

- **多页桌面**：滚轮或控制条切页；可新建/移除桌面、锚定桌面（禁用滚轮切页）、显示/隐藏控制窗口、控制窗口归中、控制窗口上下/左右朝向与外观设置
- **桌面控件**：时钟、标签、富文本框、纯文本框、进程按钮、文件按钮、树状视图文件夹、图标视图文件夹、进程/文件按钮载体、自载体、内嵌窗口、插件窗口
- **可视化图表**：CPU / 内存 / 网络 / 磁盘 / 声音服务（`QPaintEvent` 自绘）
- **壁纸**：本地图像 / 本地视频 / 插件 / 远程图像 / 远程视频；支持缩放、偏移、鼠标移动效果
- **文件预览**：文本（7 种模式）、图像、视频、音频、PDF、字体、归档
- **PDF / 图像标注**：高亮笔、自由划线、文字注释、图像标注；选区拖动平移，`Scale`/`Rotate`/`Corner` 三模式手柄；撤销重做；剪贴板 JSON
- **全局菜单**：消费 `com.canonical.dbusmenu` 和 `org.gtk.Menus`（Geany 等 GTK3 应用）
- **主题与样式**：菜单圆角、模糊、描边、图标、字体，各控件样式均可配置
- **拖放与选择**：文件拖入桌面、Shift 拖入/拖出载体、框选、批量操作
- **运行时动态加载**：X11 / Wayland / FFmpeg / Poppler / PulseAudio / ALSA / DBus 等全部通过 `QLibrary` 按需加载，未安装时自动降级，程序仍能启动
- **命令黑名单**：`make_command` 执行前经 `CommandBlacklist` 检查，命中时弹框确认

> 实现原理（架构、动态加载层、ABI 自适应、线程模型、插件传递机制等）见 ARCHITECTURE.md。

## 安装

### 本体

从 `https://github.com/3084793958/Easy_Desktop/releases/latest` 下载。

命名：`Easy_Desktop_<arch>_<platform>_<variant>`

- `<arch>`：`amd64` / `i386` / `armhf`
- `<platform>`：`x11` / `wayland`
- `<variant>`：`empty` / `dtk`

| 变体 | 说明 |
|------|------|
| `empty` | 基础版本；所有架构与平台可用 |
| `dtk`   | DTK 支持，用于 dde-dock 插件 V2.0.0；仅 `amd64` + `x11` 提供 |

### 依赖

通过 `QLibrary` 运行时加载后端库，**未安装时程序仍能启动**，仅对应功能被禁用。`.deb` 的 `postinst` 会弹出勾选界面引导安装，也可手动：

```bash
./build_sh/install_running_deps.sh              # 交互式
./build_sh/install_running_deps.sh --all        # 全部可选
./build_sh/install_running_deps.sh --no-optional  # 仅 Qt 基础
```

核心依赖（`Depends`）：`libqt5core5a libqt5gui5 libqt5widgets5`

可选依赖（`Suggests`）：

| 后端 | 提供的功能 | 运行时库 |
|------|------------|----------|
| X11_Loader | X11 窗口操作（嵌入窗口/设为桌面/工作区切换） | `libx11-6 libxext6` |
| Wayland_Loader | Wayland 背景（layer-shell） | `libwayland-client0` |
| QDbus_Loader | D-Bus 通信（全局菜单） | `libdbus-1-3` |
| QNetwork_Loader | 远程图像 / 网络请求 | `libqt5network5` |
| QSvg_Loader | SVG 渲染（QtSvg 后端） | `libqt5svg5` |
| QPdf_Loader | PDF 预览（QPdf 后端） | `libqt5pdf5 libqt5pdfwidgets5` |
| KF5_Loader | 菜单背景模糊 | `libkf5windowsystem5` |
| Pulse_Loader | 音频采集/播放（PulseAudio 后端） | `libpulse0` |
| Alsa_Loader | 音频采集/播放（ALSA 后端） | `libasound2` |
| Cairo_Loader | SVG 渲染（Rsvg 后端必需） | `libcairo2` |
| Glib_Loader | GLib 基础库（Rsvg 后端必需） | `libglib2.0-0` |
| Rsvg_Loader | SVG 渲染（Rsvg 后端） | `librsvg2-2 libgdk-pixbuf-2.0-0` |
| Archive_Loader | 归档文件预览 | `libarchive13` |
| Poppler_Loader | PDF 渲染（Poppler 后端） | `libpoppler-cpp0v5` |
| Ffmpeg_Loader | 音视频解码（视频壁纸/预览） | `libavformat* libavcodec* libavutil* libswscale* libswresample* libavfilter*` |

> `wayland` 平台的 `.deb` 额外 `Suggests: libwayland-client0`。
> 无交互终端时 `postinst` 会打印一份可直接复制的 `apt install` 命令。

### tips

记得储存。Easy_Desktop 不会自动替你存（`/tmp` 下那份是备份）。

## 命令行

### 选项

| 选项 | 描述 |
|------|------|
| `-config, -C <路径>` | 配置文件路径 |
| `-translation, -T <路径>` | 翻译文件路径，`\|` 分隔；`:/base/qtbase_zh_CN.qm` 为基础 QT 中文翻译 |
| `-workspace, -WS <索引号>` | 工作空间索引（0 表示任意空间） |
| `-dbus_id, -D_I <ID>` | dbus_id（-1 为不使用，默认 -1） |
| `-always_refresh, -A_R <布尔值>` | 是否持续刷新空间结构 |
| `-Geometry, -G <x y width height>` | 空间结构（设置后 `-always_refresh` 自动为 false） |
| `-library_path, -LP <库名称> <路径>` | 动态库路径。路径以 `@` 开头表示"加载到该库即停止"，不再回退默认列表 |
| `-class_size, -CS <类名称> <大小值>` | 类大小 |
| `-icon_theme, -I_T <路径>` | icon 主题路径，`\|` 分隔；空字符串恢复默认 |
| `-send_dbus, -S_D <dbus_id> <方法> [参数]` | 发送 DBus 消息（Windows 走 `QLocalServer`，Linux 走 DBus `my.Easy_Desktop`） |
| `-help, -H, --help, --usage, help` | 帮助 |
| `-version, -V, --version, version` | 版本信息 |

可用库名称（`-LP`）：

```text
Qt5Network, Qt5Pdf, Qt5Svg
KF5WindowSystem
libpulse, libpulse-simple, libasound
libcairo, libarchive, librsvg, libglib, dbus-1
X11, Xext, Poppler
wayland-client
libavformat, libavcodec, libavutil
libswscale, libswresample, libavfilter
```

可用类名称（`-CS`）：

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
| `geometry`, `G <值>` | `x y width height`（禁用自动刷新）或 `true/false`（自动刷新开关） |
| `library_path`, `LP <库名称> <路径>` | 动态库路径（支持 `@` 前缀） |
| `class_size`, `CS <类名称> <大小值>` | 类大小 |
| `icon_theme`, `I_T <路径>` | icon 主题路径，`\|` 分隔 |
| `volume_slider`, `V_S <数值>` | 音量（0-300） |
| `position_slider`, `P_S <数值>` | 位置（0-100） |
| `speed_slider`, `S_S <数值>` | 速度（10-300） |
| `pitch_slider`, `Pit_S <数值>` | 声调（10-300） |
| `position_slider_qint64`, `P_S_I64 <数值>` | 位置（直接映射帧） |
| `set_wallpaper`, `S_W <id>` | 设置壁纸 |
| `remove_wallpaper`, `R_W <id>` | 移除壁纸 |
| `add_wallpaper`, `A_W [参数]` | 添加壁纸 |

`add_wallpaper` 参数：

```text
ID(UInt32)
名称(String)
显示方式(String)               [图像:true/视频:false]（gif 属于图像）
路径(String)
缩放方式(String)               [Scale_Type::No/Each/Width/Height/Short/Long/Full/User] 或索引号
居中(String)                   [true/false] 或 [T/F]
鼠标效果(String)               [true/false] 或 [T/F]
鼠标效果宽度系数(Double)
鼠标效果高度系数(Double)
X轴偏移量(Int32)
Y轴偏移量(Int32)
抗锯齿(String)                 [true/false] 或 [T/F]
鼠标控制类型(String)           [Mouse_Control_Type::Follow_Desktop/Follow_Wallpaper] 或索引号（可空）
自定宽(Int32)                  （可空）
自定高(Int32)                  （可空）
壁纸类型(Int32)                （可空）[0:本地图像/1:本地视频/2:插件/3:远程图像/4:远程视频]
```

### 示例

```bash
./Easy_Desktop -G 0 0 1440 900

./Easy_Desktop -S_D 0 add_wallpaper 0 deepin true \
    /usr/share/wallpapers/deepin/Deepin-Technology-Brand-Logo.jpg \
    Scale_Type::Full true true 0.1 0.1 0 0 true
```

> **Wayland 限制**：`platformName == "wayland"` 时壁纸鼠标效果与 `keyscan` 被禁用；X11 专属功能（嵌入窗口、设为桌面、工作区切换）不可用。

## 编译

```bash
./build_sh/install_dev_deps.sh     # 构建依赖（会询问是否安装 DTK）
./build_sh/build_deb.sh            # 默认 empty，amd64 + x11
./build_sh/build_deb.sh all        # empty + dtk（仅 amd64）
```

选项：

```text
--arch=amd64|i386|armhf
--platform=x11|wayland          wayland 需 qtbase5-private-dev
--target=linux|windows
--win-arch=win64|win32
--qmake=<MXE qmake>
```

Ubuntu 14.04：

```bash
./build_sh/install_dev_deps_on_ubuntu1404.sh
```

AppImage（需自备 `appimagetool`、`linuxdeployqt`、`runtime`、`icon`、`libdsvg`、`libdsvgicon`）：

```bash
./build_appimage.sh [--arch=...] [--platform=...] <appimagetool> <linuxdeployqt> <runtime> <icon> <libdsvg> <libdsvgicon>
```

输出：

- `build_sh/build/debs/<arch>/<platform>/`：`*.deb`
- `build_sh/build/releases/<arch>/`：剥离符号后的可执行文件
- `build_sh/build/win/<win_arch>/deploy/`：Windows 输出
- `build_sh/build/build_appimage/<arch>/<platform>/`：AppImage 输出

## 多架构

| 架构 | 状态 | 说明 |
|------|------|------|
| `amd64` (x86_64) | ✅ 主线 | 唯一发布 `dtk` 变体的架构 |
| `i386` (x86 32 位) | ✅ 已测试 | 仅 `empty` 变体 |
| `armhf` (ARM 32 位) | ✅ 已测试 | 仅 `empty` 变体 |
| 其它（`arm64` / `riscv64` / `ppc64el` 等） | ⚠️ 未测试 | 脚本警告后按通用流程继续 |

```bash
./build_sh/build_deb.sh              empty --arch=i386
./build_sh/build_deb.sh              empty --arch=armhf
./build_sh/install_dev_deps.sh       --arch=armhf
./build_sh/install_running_deps.sh   --arch=armhf
```

> 各架构的构建环境搭建（i386 多架构、armhf chroot）、源码侧的 ABI 自适应改造、32 位可行性分析等细节见 ARCHITECTURE.md。

## 插件接口

四类插件接口在 `interfaces/` 目录，通过 `QPluginLoader` 运行时加载，**不 include 任何 Qt 之外的第三方头文件**。

| 接口 | 接口版本 | 说明 |
|------|----------|------|
| `Ext_Plugin`（dde-dock v1.2.3） | `{0, 0, 3}` | 嵌入 dde-dock 插件 |
| `Ext_Plugin`（dde-dock v2.0.0） | `{0, 0, 3}` | 需 DTK，仅 `dtk` 变体 |
| `Ext_Preview_PluginInterface` | `{0, 0, 4}` | 文件预览扩展 |
| `Ext_Wallpaper_PluginInterface` | `{0, 0, 3}` | 壁纸类型扩展 |
| `Ext_Carrier_Geometry_PluginInterface` | `{0, 0, 1}` | 载体几何/动画 |

通用约定：

- **`Ext_Name`**：在 JSON 元数据里声明，多扩展用 `|` 分隔
- **`Plugin_Version`**：宿主按 `P_Version{Major, Minor, Patch}` 决定调用哪些 `V_0_0_x` 增量接口
- **`easy_desktop_version()`**：宿主告知当前版本与 AKA 名称
- **Loader 传递**：插件不直接链接第三方库，通过一对 `P_Sender` 向宿主请求（`seek_loader_sender` 走 `Send_Data(QString)`，`recive_loader_sender` 回 `Send_Ptr(void*)`）

官方接口仓库：

- `https://github.com/3084793958/Easy_Desktop_Plugin_Interface`
- 旧接口（仅 V0.0.1）：`https://github.com/3084793958/Ext_Plugin_Interface.git`

插件实例：

- music-island：`https://github.com/3084793958/music-island-B-QT-P`
- Window_Container：`https://github.com/3084793958/Window_Container`
- PPT_LibreOffice_Previewer：`https://github.com/3084793958/PPT_LibreOffice_Previewer`
- Two_SOI_Previewer：`https://github.com/3084793958/Two_SOI_Previewer.git`
- Metro_Wallpaper：`https://github.com/3084793958/Metro_Wallpaper.git`
- three_d_plugin: `https://github.com/3084793958/three_d_plugin.git`
- gravity_plugin: `https://github.com/3084793958/gravity_plugin.git`

> 插件的版本协商机制、生命周期、`libtray.so` 特殊处理、`P_Sender` 协议细节见 ARCHITECTURE.md。

## 开发版本

- QT 5.15.8
- C++11
- GCC 8.3.0
- 当前版本 `1.2.2`，AKA `d26.11.29`

## 许可

GPL v3.0
