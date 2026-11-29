#!/bin/bash
set -e
# ============================================================
# 编译 Easy_Desktop 并生成 .deb (或 Windows exe)
#
# 用法: ./build_deb.sh [变体] [选项]
#
# 变体 (仅 linux):
#   empty      仅 empty (默认)
#   dtk        仅 dtk (仅 amd64)
#   all        两个都编译 (仅 amd64)
#
# 选项:
#   --arch=amd64|i386|armhf   目标架构 (默认 amd64)
#   --platform=x11|wayland    目标平台 (默认 x11)
#   --target=linux|windows    构建目标 (默认 linux)
#   --win-arch=win64|win32    Windows 架构 (默认 win64)
#   --qmake=CMD               MXE qmake 命令 (默认按 --win-arch 推导)
#                             例: x86_64-w64-mingw32.shared-qmake-qt5
#
# 说明:
#   - Windows 构建需先把 MXE 的 bin 加入 PATH:
#       export PATH=$HOME/mxe/usr/bin:$PATH
#   - deb 的 postinst 会通过 whiptail/dialog 交互式提示
#     用户选择需要安装的可选依赖。
#   - empty 与 dtk 共用构建目录, empty 编译出的 .o 可被 dtk 复用;
#     变体切换时仅重编受 USE_DTK 影响的文件。
# ============================================================
# 脚本位于 build_sh/, 工程根为其父目录, build 输出到 build_sh/build
SCRIPT_DIR="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
SOURCE_DIR="$(dirname "$SCRIPT_DIR")"
BUILD_ROOT="${SCRIPT_DIR}/build"

BUILD_TARGET="empty"
TARGET_ARCH="amd64"
TARGET_PLATFORM="x11"
TARGET_KIND="linux"
WIN_ARCH="win64"
WIN_QMAKE=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        empty)         BUILD_TARGET="empty"; shift ;;
        dtk)           BUILD_TARGET="dtk";   shift ;;
        all|both|full) BUILD_TARGET="all";   shift ;;
        --arch=*)     TARGET_ARCH="${1#--arch=}"; shift ;;
        --platform=*) TARGET_PLATFORM="${1#--platform=}"; shift ;;
        --target=*)   TARGET_KIND="${1#--target=}"; shift ;;
        --win-arch=*) WIN_ARCH="${1#--win-arch=}"; shift ;;
        --qmake=*)    WIN_QMAKE="${1#--qmake=}"; shift ;;
        -h|--help)    sed -n 's/^# \{0,1\}//p' "$0" | head -26; exit 0 ;;
        *) echo "未知参数: $1"; exit 1 ;;
    esac
done

case "$TARGET_ARCH" in
    amd64|x86_64) TARGET_ARCH="amd64" ;;
    i386|i686|x86) TARGET_ARCH="i386" ;;
    armhf|armv7|armv7l) TARGET_ARCH="armhf" ;;
esac

# ============================================================
# Windows 交叉编译
# ============================================================
build_windows() {
    # 1. 决定 qmake 命令
    local QMAKE_CMD="$WIN_QMAKE"
    if [[ -z "$QMAKE_CMD" ]]; then
        case "$WIN_ARCH" in
            win64) QMAKE_CMD="x86_64-w64-mingw32.shared-qmake-qt5" ;;
            win32) QMAKE_CMD="i686-w64-mingw32.shared-qmake-qt5" ;;
            *) echo "未知 Windows 架构: $WIN_ARCH"; exit 1 ;;
        esac
    fi

    # 2. 解析 qmake 绝对路径 (命令名 / 绝对路径都支持)
    local QMAKE_BIN
    if [[ -x "$QMAKE_CMD" ]]; then
        QMAKE_BIN="$QMAKE_CMD"
    elif command -v "$QMAKE_CMD" >/dev/null 2>&1; then
        QMAKE_BIN="$(command -v "$QMAKE_CMD")"
    else
        echo "错误: 未找到 qmake: $QMAKE_CMD"
        echo
        echo "请先安装 MXE 环境:"
        echo "  ./install_dev_deps.sh --target=windows --win-arch=$WIN_ARCH"
        echo
        echo "或显式指定绝对路径:"
        echo "  ./build_deb.sh --target=windows \\"
        echo "      --qmake=/usr/lib/mxe/usr/bin/x86_64-w64-mingw32.shared-qmake-qt5"
        exit 1
    fi
    echo ">>> qmake: $QMAKE_BIN"

    # 3. 自动把 MXE 的 bin 加入 PATH (临时, 仅本进程)
    #    解决 "Cannot run target compiler 'xxx-g++'" 问题
    local MXE_BIN
    MXE_BIN="$(dirname "$QMAKE_BIN")"
    if [[ ":$PATH:" != *":$MXE_BIN:"* ]]; then
        export PATH="$MXE_BIN:$PATH"
        echo ">>> 已临时加入 PATH: $MXE_BIN"
    fi

    # 4. 校验交叉编译器可用 (x86_64-w64-mingw32.shared-g++)
    local CXX_NAME
    CXX_NAME="$(basename "$QMAKE_BIN" | sed 's/-qmake-qt5$/-g++/')"
    if ! command -v "$CXX_NAME" >/dev/null 2>&1; then
        echo "错误: 未找到交叉编译器 $CXX_NAME"
        echo "  预期位置: $MXE_BIN/$CXX_NAME"
        echo "  请确认 MXE 安装完整 (make MXE_TARGETS=... qtbase)"
        exit 1
    fi
    echo ">>> 编译器: $(command -v "$CXX_NAME")"

    # 5. 从 qmake 推导 Qt 路径
    local QT_PREFIX
    QT_PREFIX=$("$QMAKE_BIN" -query QT_INSTALL_PREFIX 2>/dev/null)
    if [[ -z "$QT_PREFIX" || ! -d "$QT_PREFIX" ]]; then
        echo "错误: 无法从 qmake 推导 QT_INSTALL_PREFIX"
        echo "  qmake: $QMAKE_BIN"
        echo "  输出: '${QT_PREFIX}'"
        exit 1
    fi
    echo ">>> QT_PREFIX: $QT_PREFIX"

    local QT_BIN="$QT_PREFIX/bin"
    local QT_PLUGINS="$QT_PREFIX/plugins/platforms"
    # MXE 布局: <prefix>/qt5, mingw 运行时在 <prefix>/../bin
    local MINGW_BIN
    MINGW_BIN="$(dirname "$QT_PREFIX")/bin"

    # 6. 检测 winextras 模块是否可用
    local HAVE_WINEXTRAS=0
    [[ -f "$QT_PREFIX/mkspecs/modules/qt_lib_winextras.pri" ]] && HAVE_WINEXTRAS=1

    # 7. 准备构建目录
    local BUILD_DIR="${BUILD_ROOT}/win/${WIN_ARCH}"
    local DEPLOY_DIR="$BUILD_DIR/deploy"
    rm -rf "$BUILD_DIR"
    mkdir -p "$BUILD_DIR" "$DEPLOY_DIR"

    cd "$BUILD_DIR"
    cp "$SOURCE_DIR/Easy_Desktop.pro" .

    # 如果 winextras 不可用, 在构建目录的 .pro 里自动注释掉
    # 不修改源码树里的 .pro, 只影响本次构建
    if [[ "$HAVE_WINEXTRAS" == "0" ]]; then
        if grep -qE '^[[:space:]]*QT[[:space:]]*\+?=.*winextras' Easy_Desktop.pro; then
            echo ">>> MXE 缺少 winextras 模块, 自动注释 .pro 中的引用"
            echo "    (如需启用, 在 MXE 里 make qtwinextras 后重新构建)"
            sed -i -E 's|^([[:space:]]*)(QT[[:space:]]*\+?=.*winextras.*)$|\1# [build_deb.sh auto] \2|' Easy_Desktop.pro
        fi
    fi

    # 软链接源码 (排除 build/)
    for f in "$SOURCE_DIR"/*; do
        local bn
        bn=$(basename "$f")
        [[ "$bn" == "build" ]] && continue
        [[ -e "$bn" || -L "$bn" ]] || ln -sfn "$f" "$bn"
    done

    # 8. 编译 (强制 release, 关闭 debug_and_release)
    echo "=== 编译 Windows $WIN_ARCH ==="
    "$QMAKE_BIN" Easy_Desktop.pro \
        CONFIG+=release \
        CONFIG-=debug_and_release \
        CONFIG-=debug
    make -j"$(nproc)"

    # 9. 定位产物
    local exe="$BUILD_DIR/release/Easy_Desktop.exe"
    [[ -f "$exe" ]] || exe="$BUILD_DIR/Easy_Desktop.exe"
    [[ -f "$exe" ]] || { echo "错误: 未找到 Easy_Desktop.exe"; exit 1; }

    file "$exe"
    cp "$exe" "$DEPLOY_DIR/"

    # 10. 收集 Qt DLL
    if [[ -d "$QT_BIN" ]]; then
        for dll in Qt5Core Qt5Gui Qt5Widgets Qt5Network Qt5Svg; do
            [[ -f "$QT_BIN/$dll.dll" ]] && cp "$QT_BIN/$dll.dll" "$DEPLOY_DIR/"
        done
        # 如果 winextras 可用, 一并收集
        [[ "$HAVE_WINEXTRAS" == "1" && -f "$QT_BIN/Qt5WinExtras.dll" ]] && \
            cp "$QT_BIN/Qt5WinExtras.dll" "$DEPLOY_DIR/"
    else
        echo "警告: 未找到 Qt bin 目录: $QT_BIN"
    fi

    # 11. 平台插件
    if [[ -d "$QT_PLUGINS" ]]; then
        mkdir -p "$DEPLOY_DIR/platforms"
        cp "$QT_PLUGINS"/qwindows*.dll "$DEPLOY_DIR/platforms/" 2>/dev/null || true
    fi

    # 12. MinGW 运行时
    if [[ -d "$MINGW_BIN" ]]; then
        for f in "$MINGW_BIN"/libgcc_s_*.dll \
                 "$MINGW_BIN"/libstdc++-6.dll \
                 "$MINGW_BIN"/libwinpthread-1.dll; do
            [[ -f "$f" ]] && cp "$f" "$DEPLOY_DIR/"
        done
    fi

    echo "=== Windows 构建完成 ==="
    echo "  输出: $DEPLOY_DIR/Easy_Desktop.exe"
    echo "  winextras: $([[ "$HAVE_WINEXTRAS" == "1" ]] && echo 已启用 || echo 未启用(已注释引用))"
    cd "$SOURCE_DIR"
}


if [[ "$TARGET_KIND" == "windows" ]]; then
    build_windows
    exit 0
fi

# ============================================================
# Linux .deb 构建
# ============================================================
case "$TARGET_PLATFORM" in
    x11|X11) TARGET_PLATFORM="x11" ;;
    wayland|Wayland) TARGET_PLATFORM="wayland" ;;
    *) echo "未知平台: $TARGET_PLATFORM"; exit 1 ;;
esac

case "$TARGET_ARCH" in
    amd64) QMAKE_BIN="qmake"; QMAKE_SPEC=""; QMAKE_ARGS=""; DEB_ARCH="amd64" ;;
    i386)
        QMAKE_BIN="/usr/lib/i386-linux-gnu/qt5/bin/qmake"
        QMAKE_SPEC="linux-g++-32"; QMAKE_ARGS="EASY_DESKTOP_32BIT=1"
        DEB_ARCH="i386"
        [[ -x "$QMAKE_BIN" ]] || {
            echo "错误: 未找到 $QMAKE_BIN"
            echo "  请先运行: ./install_dev_deps.sh --arch=i386"
            exit 1
        }
        ;;
    armhf) QMAKE_BIN="qmake"; QMAKE_SPEC=""; QMAKE_ARGS="EASY_DESKTOP_32BIT=1"; DEB_ARCH="armhf" ;;
    *)     QMAKE_BIN="qmake"; QMAKE_SPEC=""; QMAKE_ARGS=""; DEB_ARCH="$TARGET_ARCH" ;;
esac

if [[ "$TARGET_PLATFORM" == "wayland" ]]; then
    PLATFORM_SUFFIX="wayland"
    PLATFORM_ARG="USE_PLATFORM=wayland"
    SUPPORTS_DTK=0
else
    PLATFORM_SUFFIX="x11"
    PLATFORM_ARG="USE_PLATFORM=x11"
    SUPPORTS_DTK=1
fi

if [[ "$SUPPORTS_DTK" == "0" || "$TARGET_ARCH" != "amd64" ]]; then
    if [[ "$BUILD_TARGET" == "dtk" ]]; then
        echo "错误: 当前架构/平台不支持 dtk 变体 (仅 amd64 + x11)"
        exit 1
    fi
    BUILD_VARIANTS=("empty:0")
else
    case "$BUILD_TARGET" in
        empty) BUILD_VARIANTS=("empty:0") ;;
        dtk)   BUILD_VARIANTS=("dtk:1") ;;
        all)   BUILD_VARIANTS=("empty:0" "dtk:1") ;;
    esac
fi

PRO_FILE="Easy_Desktop.pro"
VERSION="1.2.2-AKA-d26.11.29"
MAINTAINER="3084793958 <3084793958@qq.com>"
OUTPUT_DIR="${BUILD_ROOT}/debs/${TARGET_ARCH}/${PLATFORM_SUFFIX}"
RELEASE_DIR="${BUILD_ROOT}/releases/${TARGET_ARCH}"
mkdir -p "$OUTPUT_DIR" "$RELEASE_DIR"

SUGGESTS="libx11-6, libxext6, libdbus-1-3, libqt5network5, libqt5svg5, \
libpulse0, libasound2, libcairo2, libglib2.0-0, librsvg2-2, \
libgdk-pixbuf-2.0-0, libarchive13, libpoppler-cpp0v5, \
libqt5pdf5, libqt5pdfwidgets5"
[[ "$TARGET_PLATFORM" == "wayland" ]] && SUGGESTS+=", libwayland-client0"

# ============================================================
# 生成 postinst —— 安装时交互式选择可选依赖
# ============================================================
generate_postinst() {
    local install_dir="$1"
    local postinst="${install_dir}/DEBIAN/postinst"

    cat > "$postinst" <<'POSTINST_EOF'
#!/bin/bash
# Easy_Desktop 可选依赖交互式安装
# - 首次安装时提示一次 (marker 文件避免重复)
# - 非交互式环境 (apt -y / CI) 直接打印提示并退出
# - 交互式环境通过 whiptail/dialog 让用户勾选

case "$1" in
    configure) ;;
    *) exit 0 ;;
esac

MARKER_DIR="/var/lib/easy-desktop"
MARKER_FILE="$MARKER_DIR/optional-deps-prompted"
[ -f "$MARKER_FILE" ] && exit 0
mkdir -p "$MARKER_DIR"
touch "$MARKER_FILE"

# ---------- 非交互式: 打印提示 ----------
if [ ! -t 0 ] || [ ! -t 1 ]; then
    cat <<'MSG'

===================================================================
 Easy_Desktop: 可选依赖说明 (非交互式安装)
===================================================================
 Easy_Desktop 通过动态加载以下库提供额外功能。
 未安装时程序仍可正常启动, 只会禁用对应功能。

 如需安装可选依赖, 请手动执行:

   sudo apt install \
       libx11-6 libxext6 libdbus-1-3 libqt5network5 \
       libqt5svg5 libpulse0 libasound2 libcairo2 \
       libglib2.0-0 librsvg2-2 libgdk-pixbuf-2.0-0 \
       libarchive13 libpoppler-cpp0v5 libqt5pdf5 libqt5pdfwidgets5

 FFmpeg 运行时库请按系统版本选择, 例如:
   sudo apt install libavformat58 libavcodec58 libavutil56 \
                    libswscale5 libswresample3 libavfilter7
===================================================================

MSG
    exit 0
fi

# ---------- 选择对话框工具 ----------
DIALOG_TOOL=""
if command -v whiptail >/dev/null 2>&1; then
    DIALOG_TOOL="whiptail"
elif command -v dialog >/dev/null 2>&1; then
    DIALOG_TOOL="dialog"
else
    echo "Easy_Desktop: 未检测到 whiptail 或 dialog, 跳过交互式选择。"
    echo "如需安装可选依赖: sudo apt install whiptail"
    exit 0
fi

CHOICES=$($DIALOG_TOOL \
    --title "Easy_Desktop 可选依赖" \
    --checklist \
"请选择需要安装的可选依赖。
未选中不影响程序启动, 仅禁用对应功能。" \
    24 82 16 \
    "X11"        "X11 窗口操作 (嵌入窗口/设为桌面/工作区切换)"        ON  \
    "DBus"       "D-Bus 通信 (全局菜单等)"                            ON  \
    "QNetwork"   "远程图片 / 网络请求"                                ON  \
    "QSvg"       "SVG 渲染 (QtSvg 后端)"                              ON  \
    "KF5"        "菜单背景模糊效果"                                   OFF \
    "Pulse"      "音频采集/播放 (PulseAudio 后端)"                    ON  \
    "Alsa"       "音频采集/播放 (ALSA 后端)"                          OFF \
    "Cairo"      "SVG 渲染 (Cairo, Rsvg 后端必需)"                    ON  \
    "Glib"       "GLib 基础库 (Rsvg 后端必需)"                        ON  \
    "Rsvg"       "SVG 渲染 (Rsvg 后端)"                               ON  \
    "Archive"    "归档文件预览 (zip/tar/7z 等)"                       ON  \
    "Poppler"    "PDF 渲染 (Poppler 后端)"                            OFF \
    "QPdf"       "PDF 预览 (QPdf 后端)"                               OFF \
    "FFmpeg"     "音视频解码 (视频壁纸/音视频预览)"                   OFF \
    3>&1 1>&2 2>&3) || {
    echo "Easy_Desktop: 用户取消, 未安装任何可选依赖。"
    exit 0
}

[ -z "$CHOICES" ] && { echo "Easy_Desktop: 未选择任何可选依赖。"; exit 0; }

CHOICES=$(echo "$CHOICES" | tr -d '"')

PKGS=""
FFMPEG_NEEDED=0

for item in $CHOICES; do
    case "$item" in
        X11)       PKGS="$PKGS libx11-6 libxext6" ;;
        DBus)      PKGS="$PKGS libdbus-1-3" ;;
        QNetwork)  PKGS="$PKGS libqt5network5" ;;
        QSvg)      PKGS="$PKGS libqt5svg5" ;;
        KF5)       PKGS="$PKGS libkf5windowsystem5" ;;
        Pulse)     PKGS="$PKGS libpulse0" ;;
        Alsa)      PKGS="$PKGS libasound2" ;;
        Cairo)     PKGS="$PKGS libcairo2" ;;
        Glib)      PKGS="$PKGS libglib2.0-0" ;;
        Rsvg)      PKGS="$PKGS librsvg2-2 libgdk-pixbuf-2.0-0" ;;
        Archive)   PKGS="$PKGS libarchive13" ;;
        Poppler)   PKGS="$PKGS libpoppler-cpp0v5" ;;
        QPdf)      PKGS="$PKGS libqt5pdf5 libqt5pdfwidgets5" ;;
        FFmpeg)    FFMPEG_NEEDED=1 ;;
    esac
done

# FFmpeg 版本探测
if [ "$FFMPEG_NEEDED" = "1" ]; then
    echo "Easy_Desktop: 探测 FFmpeg 运行时库版本..."
    for base in libavformat libavcodec libavutil \
                libswscale libswresample libavfilter; do
        for ver in 60 59 58; do
            if apt-cache show "${base}${ver}" >/dev/null 2>&1; then
                PKGS="$PKGS ${base}${ver}"
                break
            fi
        done
    done
fi

PKGS=$(echo "$PKGS" | xargs)
[ -z "$PKGS" ] && { echo "Easy_Desktop: 无可安装的包。"; exit 0; }

# ---------- 后台安装 ----------
INSTALL_SCRIPT="/tmp/easy-desktop-install-optional-deps.sh"
LOG_FILE="/var/log/easy-desktop-optional-deps.log"

cat > "$INSTALL_SCRIPT" <<INSTALL_EOF
#!/bin/bash
# postinst 运行期间 dpkg 自身持有 /var/lib/dpkg/lock-frontend,
# 直接起 apt-get 会因锁冲突失败。这里先轮询等待前台安装事务结束,
# 再给 apt 自身加锁等待超时, 双保险。
echo "\$(date '+%Y-%m-%d %H:%M:%S') 等待 apt/dpkg 锁释放..."
for _ in \$(seq 1 300); do
    if ! pgrep -x 'dpkg|apt|apt-get' > /dev/null 2>&1; then
        break
    fi
    sleep 1
done
sleep 2
echo "\$(date '+%Y-%m-%d %H:%M:%S') 开始安装 Easy_Desktop 可选依赖..."
apt-get install -y -o DPkg::Lock::Timeout=300 $PKGS
echo "\$(date '+%Y-%m-%d %H:%M:%S') 安装结束 (退出码: \$?)"
INSTALL_EOF

chmod 0755 "$INSTALL_SCRIPT"
setsid /bin/bash "$INSTALL_SCRIPT" > "$LOG_FILE" 2>&1 < /dev/null &

echo ""
echo "==================================================================="
echo " Easy_Desktop: 可选依赖正在后台安装"
echo "==================================================================="
for p in $PKGS; do echo "   - $p"; done
echo ""
echo " 安装日志: $LOG_FILE"
echo " 查看进度: tail -f $LOG_FILE"
echo "==================================================================="
echo ""

exit 0
POSTINST_EOF

    chmod 0755 "$postinst"
}

# ============================================================
# 编译 + 打包单个变体
#
# 共用构建目录 build/build_${arch}_${platform}:
#   - empty 与 dtk 共享 .o, 避免重复编译
#   - 变体切换时, 清理受 USE_DTK 影响的 .o / moc, 保证正确性
#   - 变体切换时删除 Easy_Desktop, 强制重新链接
# ============================================================
build_one() {
    local suffix=$1 use_dtk=$2
    local pkg_name="easy-desktop-${PLATFORM_SUFFIX}-${suffix}"
    local build_dir="${BUILD_ROOT}/build_${TARGET_ARCH}_${PLATFORM_SUFFIX}"
    local install_dir="${build_dir}/install_root"

    echo "=== 构建 $pkg_name (DTK=$use_dtk) ==="

    mkdir -p "$build_dir"; cd "$build_dir"

    # ---- 变体切换: 只清理受 USE_DTK 影响的文件 ----
    local variant_marker="$build_dir/.last_variant"
    if [[ -f "$variant_marker" && "$(cat "$variant_marker")" != "$suffix" ]]; then
        echo ">>> 变体切换: $(cat "$variant_marker") -> $suffix"
        local cf cbn cbase
        for cf in "$SOURCE_DIR"/*.cpp "$SOURCE_DIR"/*.h; do
            [[ -f "$cf" ]] || continue
            if grep -q 'USE_DTK' "$cf" 2>/dev/null; then
                cbn=$(basename "$cf")
                cbase="${cbn%.*}"
                echo "    重编: $cbn"
                rm -f "$build_dir/$cbase.o" \
                      "$build_dir/moc_$cbase.cpp" \
                      "$build_dir/moc_$cbase.o"
            fi
        done
        # 链接库可能随 USE_DTK 变化, 强制重新链接
        rm -f "$build_dir/Easy_Desktop"
    fi
    echo "$suffix" > "$variant_marker"

    # ---- 软链接源码 (排除 build/ 与 .pro) ----
    local f bn
    for f in "$SOURCE_DIR"/*; do
        bn=$(basename "$f")
        [[ "$bn" == "build" ]] && continue
        [[ "$bn" == "$PRO_FILE" ]] && continue
        [[ ! -L "$bn" ]] && ln -sfn "$f" "$bn"
    done

    # ---- 复制并修改 .pro ----
    # 先 rm 再 cp: 避免构建目录里残留的软链接让 cp 跟随写回源码树
    rm -f "$PRO_FILE"
    cp "$SOURCE_DIR/$PRO_FILE" .
    sed -i '/DEFINES += USE_DTK/d' "$PRO_FILE"
    [[ "$use_dtk" == "1" ]] && sed -i "1i\\DEFINES += USE_DTK" "$PRO_FILE"

    # ---- qmake + make ----
    if [[ -n "$QMAKE_SPEC" ]]; then
        "$QMAKE_BIN" -spec "$QMAKE_SPEC" "$PRO_FILE" CONFIG+=release "$PLATFORM_ARG" $QMAKE_ARGS
    else
        "$QMAKE_BIN" "$PRO_FILE" CONFIG+=release "$PLATFORM_ARG" $QMAKE_ARGS
    fi
    make -j"$(nproc)"

    [[ -f "Easy_Desktop" ]] || { echo "ERROR: 编译产物不存在"; exit 1; }
    strip Easy_Desktop; file Easy_Desktop

    # ---- 组装 install_root ----
    rm -rf "$install_dir"
    mkdir -p "$install_dir/usr/local/bin" \
             "$install_dir/usr/share/applications" \
             "$install_dir/usr/share/bash-completion/completions" \
             "$install_dir/DEBIAN"

    cp Easy_Desktop "$install_dir/usr/local/bin/"
    cp Easy_Desktop "$RELEASE_DIR/Easy_Desktop_${TARGET_ARCH}_${PLATFORM_SUFFIX}_${suffix}"

    # bash completion: 安装到 /usr/share/bash-completion/completions/Easy_Desktop
    # 新开终端后即可对 Easy_Desktop 的命令行参数进行 Tab 补全。
    cat > "$install_dir/usr/share/bash-completion/completions/Easy_Desktop" <<'COMPLETION_EOF'
# Easy_Desktop bash completion
_Easy_Desktop_completions()
{
    local cur prev opts
    COMPREPLY=()
    cur="${COMP_WORDS[COMP_CWORD]}"
    prev="${COMP_WORDS[COMP_CWORD-1]}"

    local opts="-h --help -version --version -config -C -translation -T \
-workspace -WS -dbus_id -D_I -always_refresh -A_R -G -Geometry \
-library_path -LP -class_size -CS -icon_theme -I_T -send_dbus -S_D"
    local libs="Qt5Network Qt5Pdf Qt5Svg KF5WindowSystem libpulse libpulse-simple libasound \
libcairo libarchive librsvg libglib dbus-1 X11 Xext Poppler \
wayland-client libavformat libavcodec libavutil libswscale libswresample libavfilter"
    local classes="QNetworkAccessManager QNetworkRequest QPdfDocument QPdfPageNavigation QSvgRenderer \
poppler::image poppler::page_renderer"

    case "${prev}" in
        -library_path|-LP)
            COMPREPLY=( $(compgen -W "${libs}" -- "${cur}") )
            return 0
            ;;
        -class_size|-CS)
            COMPREPLY=( $(compgen -W "${classes}" -- "${cur}") )
            return 0
            ;;
        -config|-C|-translation|-T|-icon_theme|-I_T)
            COMPREPLY=( $(compgen -f -- "${cur}") )
            return 0
            ;;
    esac

    if [[ "${cur}" == -* ]]; then
        COMPREPLY=( $(compgen -W "${opts}" -- "${cur}") )
        return 0
    fi

    COMPREPLY=( $(compgen -f -- "${cur}") )
}
complete -F _Easy_Desktop_completions Easy_Desktop
COMPLETION_EOF

    cat > "$install_dir/usr/share/applications/easy-desktop.desktop" <<EOF
[Desktop Entry]
Name=Easy Desktop
Comment=Easy Desktop - a desktop
Exec=/usr/local/bin/Easy_Desktop
Icon=easy-desktop
Terminal=false
Type=Application
Categories=Utility;
EOF

    # control
    local depends="libqt5core5a, libqt5gui5, libqt5widgets5"
    [[ "$use_dtk" == "1" ]] && depends+=", libdtkwidget5, libdtkgui5, libdtkcore5"

    local conflicts=""
    for v in empty dtk; do
        [[ "$v" == "$suffix" ]] && continue
        conflicts+="easy-desktop-${PLATFORM_SUFFIX}-${v}, "
    done
    conflicts=${conflicts%, }

    cat > "$install_dir/DEBIAN/control" <<EOF
Package: $pkg_name
Version: $VERSION
Architecture: $DEB_ARCH
Maintainer: $MAINTAINER
Section: utils
Priority: optional
Depends: $depends
Recommends: bash-completion
Suggests: $SUGGESTS
Conflicts: $conflicts
Description: Easy Desktop - a desktop
 Built from Easy_Desktop.pro
 .
 Arch: $TARGET_ARCH  Platform: $PLATFORM_SUFFIX  DTK: $use_dtk
 .
 Optional loader backends can be selected interactively during
 installation. Skipping them is safe - the application will
 still start and simply disable the corresponding features.
EOF

    # 生成 postinst (交互式可选依赖)
    generate_postinst "$install_dir"

    # 打包
    local deb_file="${pkg_name}_${VERSION}_${DEB_ARCH}.deb"
    dpkg-deb --build "$install_dir" "$deb_file"
    mv "$deb_file" "$OUTPUT_DIR/"

    cd "$SOURCE_DIR"
    echo "  -> $OUTPUT_DIR/$deb_file"
    echo ""
}

for v in "${BUILD_VARIANTS[@]}"; do
    IFS=':' read -r suffix use_dtk <<< "$v"
    build_one "$suffix" "$use_dtk"
done

echo "=== 完成: $OUTPUT_DIR ==="
ls -lh "$OUTPUT_DIR"/*.deb
