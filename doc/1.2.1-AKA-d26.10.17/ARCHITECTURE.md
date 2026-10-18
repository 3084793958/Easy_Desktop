# Easy_Desktop 实现原理

本文说明 Easy_Desktop 的架构设计、动态加载层、ABI 自适应、线程模型与插件协议。用户向内容见 README.md。

## 目录分层

```
项目根
├── main.cpp                      入口：参数解析 + 构造 All_Control
├── all_control.*                 顶层协调器（持有下列四大件）
├── desktop_main.*                桌面主体：页、选中、拖放、右键菜单
├── desktop_background.*          壁纸渲染（图像/GIF/视频/插件/远程）
├── setting_widget.*              壁纸设置表格
├── experimental_settings.*       高级设置面板
│
├── core/                         核心实现层
│   ├── basic_widget.*            所有桌面控件的基类
│   ├── my_clock/label/lineedit/… 具体控件
│   ├── file_widget, process_widget
│   ├── self_carrier, my_process_carrier   ← Container 实现
│   ├── file_tree, plugin_widget
│   ├── carrier_geometry/         几何插件宿主（Host + Root + Effect）
│   ├── select/                   选中系统（Sender + Registry + Container 接口）
│   ├── visual_chart/             自绘 CPU/RAM/NET/DISK/PulseAudio 图表
│   ├── libraryload/              动态加载层
│   ├── tools/                    工具层
│   ├── module/                   模块层
│   └── dialog/                   通用对话框
│
├── interfaces/                   插件接口 + Loader 接口
│   ├── dde-dock/v1.2.3, v2.0.0
│   ├── file-preview/
│   ├── wallpaper/
│   ├── carrier-geometry/
│   ├── media-widget-action/
│   └── loader/                   22 个 loader 的纯虚接口
│
├── build_deb.sh / build_appimage.sh / install_*.sh
└── doc/                          版本记录 + 截图
```

## 核心抽象

### Basic_Widget

所有桌面控件的基类，提供：

- 背景/关闭按钮/选中按钮的可视化与交互
- 拖动、八向 resize、`Shift` 拖入/拖出载体
- 信号分发 `dispatch_signal(Signal, QVariant)`：批量操作时 `Select_Sender` 把同一个信号广播给所有选中控件，每个控件按自己的类型处理（`SetRadius` / `MoveToPage` / `OpenWay` 等）
- 序列化 `save/load(QSettings*, Token)`
- z-index 排序

### Container 接口 + Carrier_Registry

`Container` 是"能装控件的东西"的抽象（`Desktop_Main` 自身也是 Container）。实现者：

- `Desktop_Main`（多页桌面）
- `Self_Carrier`（自载体）
- `My_Process_Carrier`（进程/文件按钮载体）

`Carrier_Registry` 是全局 id→Container 映射，供 `Basic_Widget::find_target_carrier` 在 Shift 拖动时找落点，也供 `Carrier_Geometry_Host` 定位所属载体。

### Select_Sender 单例

批量操作中枢：`Send_Sig(sender, Signal, data)` 遍历所有已注册的选中控件（同父级、非自身），逐个 `dispatch_signal`。

### Carrier_Geometry_Host / Carrier_Geometry_Plugin_Root

几何插件系统。每个 Container 持有一个 `Host`：

- `Host` 实现 `Carrier_Geometry_Interface`，维护控件表（`m_tracked`）
- 为控件安装 `Carrier_Transform_Effect`（QGraphicsEffect 做 3D 倾斜/旋转/缩放/透视）
- 鼠标靠近时临时回正（`update_mouse_suppress`），保证点击命中
- 维护 pressed 状态、tick 定时器

`Root` 负责插件加载/卸载，并缓存最后一次样式（`m_has_style`），以便插件重载后立即套用。

## 动态加载层（core/libraryload）

全项目的技术核心。

### 结构

```
global_loader        底层：QLibrary 池 + 符号表 + loadLibrary 结果码
├── x11_loader       X11 + Xext
├── wayland_loader   libwayland-client + wlr_layer_shell ABI
├── qdbus_loader     libdbus-1
├── kf5_loader       KF5WindowSystem（模糊）
├── qnetwork_loader  Qt5Network（手动构造 QNetworkAccessManager）
├── qpdf_loader      Qt5Pdf（手动构造 QPdfDocument，含 PDF 页面旋转解析）
├── poppler_loader   poppler-cpp
├── qsvg_loader      Qt5Svg
├── rsvg_loader      librsvg-2 + glib
├── cairo_loader     libcairo
├── archive_loader   libarchive
├── pulse_loader     libpulse + libpulse-simple
├── alsa_loader      libasound
├── ffmpeg_loader    avformat/avcodec/avutil/swscale/swresample/avfilter
└── multimedia_loader 把 ffmpeg + pulse + alsa 组合成 QMediaPlayer 替代品
```

### loadLibrary 结果码

- `0`：全部符号有效
- `1`：部分符号有效
- `-1`：加载失败，指针清空
- `-2`：加载失败但保留旧库指针

`mergeLoadResults` 合并多个 loader 的结果（`-2` 优先，其次 `-1`，全 0 才 0，否则 1）。

### @ 前缀

路径以 `@` 开头表示"加载到此即停"，不再尝试默认回退列表。

### 手动构造 Qt 类

`QNetworkAccessManager`、`QPdfDocument`、`QPdfPageNavigation`、`QSvgRenderer`、`poppler::image`、`poppler::page_renderer` 都是先 `operator new(size)` 再调用构造函数符号（`_ZN...C1E...` / `_ZN...C2E...`）。类大小通过命令行 `-CS` 或 `experimental_settings` 可调，默认值在 `global_loader.cpp` 按 `sizeof(void*)` 分支。

### ABI 手写

`compile_header/` 下手写 `ffmpeg_internal_types.h`、`x11_internal_types.h`、`wayland_internal_types.h`、`wlr_layer_shell_abi.h`，完全绕过第三方头文件。

### FFmpeg 版本自适应

`FfmpegABI` 用 `avutil_version()` 判断 4.x/5.x/6.x。`AVStream::codecpar` 偏移不稳定，所以用**三重校验扫描**从 `AVStream` 前 512 字节的指针槽里找：

1. `mincore(2)` 检查候选指针指向的内存已映射
2. 候选前 4 字节 `codec_type` 在 `[0, 4]`
3. 候选偏移 4 处的 `codec_id` 等于 `avcodec_find_decoder` 得到的 id

条件 3 的 `codec_id` 是唯一具体值，随机指针满足概率可忽略。`AVCodec::id` 读取用 `offsetof(AVCodec, id)`，不硬编码偏移。

## Multimedia_Loader

`QMediaPlayer` 的替代实现，基于 FFmpeg。

### 线程模型

`Ffmpeg_Player` 持有一个解码线程 `decodeThreadFunc`，通过 `abort` / `paused` / `seekRequested` 等原子标志通信。

- 音频：FFmpeg 解码 → `swresample` 转 S16 → `avfilter graph`（`asetrate` + `atempo` 链）实现 pitch/rate 独立调节 → PulseAudio 或 ALSA 输出
- 视频：FFmpeg 解码 → `swscale` 转 BGRA → `Ffmpeg_Video_Item`（`QGraphicsObject`），通过 `setImageThreadSafe` + 16ms 定时 `refreshFromPending` 跨线程投递帧

### 音视频同步

视频侧维护 `videoBaseWall` / `videoBasePts` 基准，按 `ptsDelta / playbackRate` 计算目标墙钟时间，提前就分片睡（50ms 一片，可响应 abort），落后超过 200ms 就重置基准。

音频侧维护 `audioClock`，按每次输出的样本数 × 1000 × rate / sampleRate 累加；纯音频时用它更新 position。

### 播放列表与结束行为

`playbackOption`：

- `0` 播完暂停
- `1` 播下一项，到末尾停
- `2` 播下一项，到末尾回开头
- `3` 单曲循环
- `4` 用 `nextIndexController` 决定下一项

EOF 后若进入等待，`waitForUserResume` 轮询 `seekRequested` 与 `paused`；用户按播放键时从 0 重开当前条目。

### 网络容错

`avformat_open_input` 前用 `avformat_alloc_context` 设置 `interrupt_callback`（abort 时返回非 0），并设 `timeout` / `rw_timeout` 为 10 秒。`av_read_frame` 返回可重试错误时等待 5 秒重试，超过 `kMaxRetries=10` 次才放弃。

### 三音频后端

`AudioBackend` 接口 + 三个实现：

- `PulseAudioBackend`（PulseAudio）
- `Alsa_Backend`（ALSA）
- `Wasapi_Backend`（Windows）

音频示波器通过它们的 `startCapture(input)` / `timer_update()` 拉取 PCM 数据。

## 工具层

| 模块 | 作用 |
|------|------|
| `trans/` | `TranslatableBase` 注册表 + `Trans_Sender` 单例，`Trans_Action/Menu/PushButton/CheckBox/Label` 语言切换时自动 `retranslate()` |
| `secure_settings/` | `SecureSettings`（QSettings 写 `/dev/null`，`syncSecure` 时用 `SettingsSerializer` 序列化 → `SecureFileSaver` 原子替换 + 600 权限） |
| `file/` | `File_Control`（`copy_file_range`、递归复制、符号链接、冲突对话框）、`File_MessageBox` |
| `pulse/` | 三个音频后端 + `AudioBackend` 接口 |
| `rsvg/` | `RsvgGraphicsItem`（Rsvg 或 QtSvg 渲染 SVG） |
| `style/` | `StyleUpdate_Sender` 单例 |
| `my_linux_libs` | CPU/RAM/NET/DISK 数据采集、`make_command`、`copy_file_range`、`isReadableMapped`（mincore）、崩溃处理器 |
| `my_x11_libs` | X11 平台抽象，内部转发到 `X11_Loader`，同时处理 Win32/Wayland 分支 |
| `my_wayland_libs` | Wayland layer-shell 设为桌面背景 |
| `commandblacklist` | 命令黑名单（正则 + 危险程序名 + 危险子串），执行前 `QMessageBox` 确认 |
| `widget_control.hpp` | 控件头文件统一 include |

## 模块层

| 子模块 | 内容 |
|--------|------|
| `annotation/` | 4 组件（Manager / Overlay / SelectionBox / ToolManager） |
| `previewfile/` | `Preview_File_Widget` 总调度 + 4 后端（Pdf / Graphics / AudioWave / Zip） |
| `previewfile/pdf_viewer/` | `IPdf_Backend` 抽象 + `QPdf_Backend` + `Poppler_Backend`，各带 `QAbstractScrollArea` 视口 |
| `treeview/` | `AsyncFileSystemModel` + `FlatFileListModel` + `AsyncIconLoader` + `My_ProxyModel` + `View_Wrapper`（树/表切换） |
| `textedit/` | `Mark_Rule_Highlighter`（JSON/INI 规则）+ `MarkScrollBar` |
| `file_icon_provider` | 图标 + emblem 叠加 |
| `plugincontroller` | dde-dock v1.2.3 和 v2.0.0 的 Proxy 实现 |

## 插件协议细节

### 版本协商

插件头文件里 `Plugin_Version{0, 0, 3}` 这种写法表示该接口目前覆盖到 0.0.3。宿主用 `if (plugin->Plugin_Version >= P_Version{0, 0, 2}) { plugin->init_V_0_0_2(...); }` 决定调用哪些增量接口。默认实现都是空，插件按需 override。

### 生命周期

`inited` / `your_plugin_loader` / `plugin_path` 由宿主维护。`easy_desktop_version(P_Version, QString)` 在 `init_V_0_0_x` 之前调用。

几何插件额外有：

- `init(Carrier_Geometry_Interface*)`
- `tick_interval_ms()` / `on_tick(qint64)`
- `on_widget_added / removed / page_changed / geometry_changed / selected_changed / z_changed / pressed / released`
- `on_page_changed / on_container_resized`
- `on_host_save`
- `RemovePlugin()`

约束：只能操作当前挂载的载体；`on_widget_removed()` 中必须清空引用；指针误用由插件自负。

### P_Sender 协议

`P_Sender` 有三个信号：`sig_Send` / `sig_Send_Data(QVariant)` / `sig_Send_Ptr(void*)`。构造时用 `allow_Send_Data` / `allow_Send_Ptr` 决定允许哪条路线。

Loader 传递约定：

- `seek_loader_sender`：只走 `Send_Data`，发送 `QString` 名称（全匹配，无模糊）
- `recive_loader_sender`：只走 `Send_Ptr`，回传 `void*`；没有该 loader 时给 `nullptr`

宿主侧用一个 lambda 监听 `seek_loader_sender->sig_Send_Data`，按名称 switch 后 `Send_Ptr`。

### libtray.so 特化

`libtray.so`（dde-tray）期望自己是独立顶层窗口并从 WM/托盘协议拿事件，直接嵌入会失效或崩溃。`plugin_widget.cpp` 中对插件名精确匹配 `tray` / `application-tray` 的插件走特殊路径：

- 提升为独立顶层窗口（`Qt::Tool` + `FramelessWindowHint` + `BypassWindowManagerHint`）
- 加 `WA_TranslucentBackground` / `WA_ShowWithoutActivating`
- `sync_tray_top_window_position()` 实时同步位置
- 右键菜单和 `mousePressEvent` 中拦截右键，交由插件处理
- 强制 `adjustSize()` + `sizeHint` 兜底

普通插件不受影响。

## 多架构 ABI 自适应

`libraryload` 全部通过运行时 `dlopen` 加载符号，编译器不参与——因此**没有编译期依赖**，但手写结构体和硬编码常量必须按指针宽度自适应，否则 32 位下会崩。

| 文件 | 改造点 |
|------|--------|
| `core/libraryload/global_loader.cpp` | 各 Qt 类的 `sizeof` 默认值按 `sizeof(void*)` 分支（64 位 / 32 位两套实测值） |
| `core/libraryload/multimedia_loader.cpp` | `findCodecparInStream` 扫描步长改为 `sizeof(void*)`；`readCodecIdFromCodec` 用 `offsetof(AVCodec, id)` |
| `core/libraryload/compile_header/x11_internal_types.h` | 手写 X11 结构体按 `sizeof(long)` 自适应 |
| `core/libraryload/qdbus_loader.cpp` | 手写 `DBusMessageIter` 按指针宽度自适应 |
| `core/tools/my_x11_libs.h` | 补 `#include <sys/types.h>`（提供 `pid_t`） |
| `core/tools/my_linux_libs.cpp` | `isReadableMapped` 的用户空间上界按 `sizeof(void*)` 分支（64 位 `0x00007fffffffffff`，32 位 `0xBFFFFFFF`） |
| `core/libraryload/compile_header/ffmpeg_player.h` | 8 字节原子类型改用 `QAtomicInteger<quint64>` / `AtomicQReal`，避免链接 `-latomic` |

`Easy_Desktop.pro` 中 `EASY_DESKTOP_QT_ARCH` 按 `QT_ARCH` 分支：

```qmake
equals(EASY_DESKTOP_32BIT, 1) {
    DEFINES += _FILE_OFFSET_BITS=64 _LARGEFILE_SOURCE _LARGEFILE64_SOURCE
    exists(/usr/include/i386-linux-gnu)     { INCLUDEPATH += /usr/include/i386-linux-gnu }
    exists(/usr/include/arm-linux-gnueabihf){ INCLUDEPATH += /usr/include/arm-linux-gnueabihf }
    contains(QT_ARCH, arm) {
        DEFINES += EASY_DESKTOP_QT_ARCH=\\\"armhf\\\"
    } else {
        DEFINES += EASY_DESKTOP_QT_ARCH=\\\"i386\\\"
    }
}
```

### 各模块 32 位可行性

| 模块 | 状态 |
|------|------|
| Easy_Desktop 主体（Qt 窗口/控件/布局） | ✅ 可运行 |
| Alsa / Cairo / Glib / Rsvg | ✅ 大概率可用（不透明指针 + 简单结构体） |
| Ffmpeg | ⚠️ 需重写 `findCodecparInStream` |
| X11 | ⚠️ 需重写手写结构体 |
| QDbus | ⚠️ 需重写手写 iterator |
| QNetwork / QPdf / QSvg / Poppler | ⚠️ 需实测 32 位 Qt 类 `sizeof` |
| DTK 变体 | ❌ Deepin/UOS 不提供 32 位 DTK，无法构建 |

32 位下建议只使用 `empty` 变体，且只用不依赖 loader 的功能。即便如此，仍建议在真实 32 位环境完整测试一遍。

## 构建环境搭建

### i386

在 x86_64 宿主上开多架构：

```bash
sudo dpkg --add-architecture i386
sudo apt update
sudo apt install qtbase5-dev:i386 libqt5svg5-dev:i386 libqt5network5:i386
sudo apt install g++-i686-linux-gnu
```

### armhf

需要在原生 armhf 环境里构建。推荐 `debootstrap` + `qemu-user-static` 搭 chroot：

```bash
sudo apt install qemu-user-static binfmt-support

CHROOT=/srv/armhf-chroot
sudo debootstrap --arch=armhf --foreign bullseye \
    "$CHROOT" http://ftp.cn.debian.org/debian
sudo cp /usr/bin/qemu-arm-static "$CHROOT/usr/bin/"

sudo mount -t proc  /proc   "$CHROOT/proc"
sudo mount -t sysfs /sys    "$CHROOT/sys"
sudo mount --bind  /dev     "$CHROOT/dev"
sudo mount --bind  /dev/pts "$CHROOT/dev/pts"
sudo mount -t tmpfs tmpfs   "$CHROOT/tmp"

sudo chroot "$CHROOT" /debootstrap/debootstrap --second-stage

sudo mkdir -p "$CHROOT/src/Easy_Desktop"
sudo mount --bind /path/to/Easy_Desktop "$CHROOT/src/Easy_Desktop"

sudo chroot "$CHROOT" /bin/bash
```

chroot 内：

```bash
apt install -y build-essential qtbase5-dev qttools5-dev-tools \
    pkg-config file binutils

cd /src/Easy_Desktop
./install_dev_deps.sh --arch=armhf
./build_deb.sh --arch=armhf empty
```

重启宿主机后 chroot 目录内容不会丢，只需重新挂载 `proc/sys/dev/tmp` 和源码目录。

`install_dev_deps_on_ubuntu1404.sh` 在 armhf 下**无法通过 PPA 安装 GCC 7**（`ubuntu-toolchain-r/test` 只提供 amd64/i386）。只想编 armhf 的话直接用 Debian bullseye chroot。

### 32 位实战要点

- **qmake 调用**：i386 用 `/usr/lib/i386-linux-gnu/qt5/bin/qmake -spec linux-g++-32`；armhf 用系统 `qmake`，不加 `-spec`
- **编译宏**：两者都传 `EASY_DESKTOP_32BIT=1`，触发 `.pro` 的 32 位分支
- **ELF 校验**：编完脚本用 `file` 校验 ELF 类型，i386 期望 `ELF 32-bit`，armhf 期望 `ELF 32-bit ... ARM`
- **无 X 环境测试**：chroot 里跑 `QT_QPA_PLATFORM=offscreen ./Easy_Desktop -version` 冒烟；需要 GUI 时起 `Xvfb :99` 配合 `x11vnc` 远程查看
- **DTK 自动跳过**：非 amd64 下请求 `dtk` 变体报错退出；`all` 自动降级为仅 `empty`