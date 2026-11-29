#!/bin/bash
set -e
# ============================================================
# 将 Easy_Desktop 打包为 AppImage
#
# 用法:
#   ./build_appimage.sh [选项] <appimagetool> <linuxdeployqt> \
#       <runtime> <icon> <libdsvg> <libdsvgicon>
#
# 选项:
#   --arch=amd64|i386|armhf   目标架构 (默认 amd64)
#   --platform=x11|wayland    目标平台 (默认 x11)
#
# 环境变量:
#   VARIANT=empty|dtk    打包变体 (默认 empty)
#   OUTPUT=<路径>        输出路径
#   APP_ID=<ID>          desktop ID (默认 easy-desktop)
#   APP_NAME=<名称>      程序名 (默认 Easy_Desktop)
#   NO_LOADER=1          跳过 loader 依赖打包
# ============================================================
# 脚本位于 build_sh/, build 输出到 build_sh/build
SCRIPT_DIR="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
BUILD_ROOT="${SCRIPT_DIR}/build"

TARGET_ARCH="amd64"
TARGET_PLATFORM="x11"
POSITIONAL=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch=*)     TARGET_ARCH="${1#--arch=}"; shift ;;
        --platform=*) TARGET_PLATFORM="${1#--platform=}"; shift ;;
        -h|--help)    sed -n 's/^# \{0,1\}//p' "$0" | head -18; exit 0 ;;
        *) POSITIONAL+=("$1"); shift ;;
    esac
done
set -- "${POSITIONAL[@]}"

case "$TARGET_ARCH" in
    amd64|x86_64) TARGET_ARCH="amd64"; APPIMAGE_ARCH="x86_64" ;;
    i386|i686|x86) TARGET_ARCH="i386"; APPIMAGE_ARCH="i386" ;;
    armhf|armv7|armv7l) TARGET_ARCH="armhf"; APPIMAGE_ARCH="armhf" ;;
    *) APPIMAGE_ARCH="$TARGET_ARCH" ;;
esac

case "$TARGET_PLATFORM" in
    x11|X11) TARGET_PLATFORM="x11"; PLATFORM_SUFFIX="x11" ;;
    wayland|Wayland) TARGET_PLATFORM="wayland"; PLATFORM_SUFFIX="wayland" ;;
    *) echo "未知平台: $TARGET_PLATFORM"; exit 1 ;;
esac

VARIANT="${VARIANT:-empty}"
[[ "$TARGET_PLATFORM" == "wayland" && "$VARIANT" == "dtk" ]] && {
    echo "错误: wayland 平台下不支持 dtk 变体"
    exit 1
}
[[ "$TARGET_ARCH" != "amd64" && "$VARIANT" == "dtk" ]] && {
    echo "错误: 非 amd64 下不支持 dtk 变体"
    exit 1
}

if [ $# -lt 6 ]; then
    echo "用法: $0 [--arch=ARCH] [--platform=PLATFORM] <appimagetool> <linuxdeployqt> <runtime> <icon> <libdsvg> <libdsvgicon>"
    exit 1
fi

APPIMAGETOOL="$1"
LINUXDEPLOYQT="$2"
RUNTIME="$3"
ICON="$4"
LIBDSVG="$5"
LIBDSVGICON="$6"

for pair in "appimagetool:$APPIMAGETOOL" "linuxdeployqt:$LINUXDEPLOYQT" \
            "runtime:$RUNTIME" "icon:$ICON" \
            "libdsvg:$LIBDSVG" "libdsvgicon:$LIBDSVGICON"; do
    n="${pair%%:*}"; p="${pair#*:}"
    [ -f "$p" ] || { echo "错误: $n 不存在: $p"; exit 1; }
done

[ ! -x "$LINUXDEPLOYQT" ] && chmod +x "$LINUXDEPLOYQT"

SOURCE_DIR="${BUILD_ROOT}/releases/${TARGET_ARCH}"
BASE_DIR="${BUILD_ROOT}/build_appimage/${TARGET_ARCH}/${PLATFORM_SUFFIX}"
APPDIR="${BASE_DIR}/AppDir"
OUTPUT="${OUTPUT:-${BASE_DIR}/${APP_NAME:-Easy_Desktop}-${VARIANT}-${PLATFORM_SUFFIX}-${APPIMAGE_ARCH}.AppImage}"
APP_ID="${APP_ID:-easy-desktop}"
APP_NAME="${APP_NAME:-Easy_Desktop}"
BUNDLE_LOADERS=1
[ "${NO_LOADER:-0}" == "1" ] && BUNDLE_LOADERS=0

BINARY="${SOURCE_DIR}/Easy_Desktop_${TARGET_ARCH}_${PLATFORM_SUFFIX}_${VARIANT}"
[ ! -f "$BINARY" ] && BINARY="${BUILD_ROOT}/build_${TARGET_ARCH}_${PLATFORM_SUFFIX}_${VARIANT}/Easy_Desktop"
[ ! -f "$BINARY" ] && {
    echo "错误: 未找到编译产物"
    echo "  请先运行: ./build_deb.sh ${VARIANT} --arch=${TARGET_ARCH} --platform=${TARGET_PLATFORM}"
    exit 1
}

echo "=== AppImage: $TARGET_ARCH $TARGET_PLATFORM $VARIANT ==="
echo "  源: $BINARY"
echo "  出: $OUTPUT"

# 修复: 只建 BASE_DIR 和 OUTPUT 的父目录; 原版把 OUTPUT 当目录创建,
# 导致 mksquashfs 报 "Destination not block device or regular file"
mkdir -p "$BASE_DIR" "$(dirname "$OUTPUT")"

# 1. 准备 AppDir
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin" "$APPDIR/usr/lib" \
         "$APPDIR/usr/share/applications" \
         "$APPDIR/usr/share/icons/hicolor/256x256/apps" \
         "$APPDIR/usr/plugins/imageformats" \
         "$APPDIR/usr/plugins/iconengines"

cp "$BINARY" "$APPDIR/usr/bin/Easy_Desktop"
chmod +x "$APPDIR/usr/bin/Easy_Desktop"
cp "$ICON" "$APPDIR/usr/share/icons/hicolor/256x256/apps/${APP_ID}.png"
ln -sf "usr/share/icons/hicolor/256x256/apps/${APP_ID}.png" "$APPDIR/${APP_ID}.png"

cat > "$APPDIR/usr/share/applications/${APP_ID}.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=Easy Desktop
Comment=Easy Desktop - a desktop
Exec=Easy_Desktop
Icon=${APP_ID}
Categories=Utility;
Terminal=false
StartupNotify=true
EOF
ln -sf "usr/share/applications/${APP_ID}.desktop" "$APPDIR/${APP_ID}.desktop"

case "$APPIMAGE_ARCH" in
    i386)  LIB_ARCH_PATH="i386-linux-gnu" ;;
    armhf) LIB_ARCH_PATH="arm-linux-gnueabihf" ;;
    *)     LIB_ARCH_PATH="x86_64-linux-gnu" ;;
esac

cat > "$APPDIR/AppRun" <<APPRUN_EOF
#!/bin/bash
HERE="\$(dirname "\$(readlink -f "\${0}")")"
export PATH="\${HERE}/usr/bin:\${PATH}"
export LD_LIBRARY_PATH="\${HERE}/usr/lib:\${HERE}/usr/lib/${LIB_ARCH_PATH}:\${LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="\${HERE}/usr/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="\${HERE}/usr/plugins/platforms"
export XDG_DATA_DIRS="\${HERE}/usr/share:\${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
exec "\${HERE}/usr/bin/Easy_Desktop" "\$@"
APPRUN_EOF
chmod +x "$APPDIR/AppRun"

# 2. libdsvg / libdsvgicon
cp "$LIBDSVG"     "$APPDIR/usr/lib/$(basename "$LIBDSVG")"
cp "$LIBDSVGICON" "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")"
cp "$LIBDSVG"     "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")"
cp "$LIBDSVGICON" "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")"

# 3. linuxdeployqt
"$LINUXDEPLOYQT" "$APPDIR/usr/share/applications/${APP_ID}.desktop" \
    -bundle-non-qt-libs -no-translations -verbose=1 2>&1 | sed 's/^/    /'

# 4. loader 库
if [ "$BUNDLE_LOADERS" == "1" ]; then
    echo "=== 打包 loader 运行时依赖 ==="
    mkdir -p "$APPDIR/usr/lib/$LIB_ARCH_PATH"

    LIBS=(
        "libX11.so*" "libXext.so*" "libxcb.so*" "libxcb-*.so*"
        "libXau.so*" "libXdmcp.so*" "libdbus-1.so*"
        "libQt5Network.so*" "libQt5Svg.so*" "libQt5Pdf.so*" "libQt5PdfWidgets.so*"
        "libKF5WindowSystem.so*" "libpulse.so*" "libasound.so*"
        "libcairo.so*" "libpixman-1.so*" "libpng*.so*"
        "libglib-2.0.so*" "libgobject-2.0.so*" "libgio-2.0.so*"
        "libffi.so*" "libpcre*.so*"
        "librsvg-2.so*" "libgdk-pixbuf-2.0.so*" "libcroco-0.6.so*"
        "libarchive.so*" "liblzma.so*" "libbz2.so*" "libzstd.so*"
        "libxml2.so*" "libcrypto.so*" "libssl.so*"
        "libpoppler-cpp.so*" "libpoppler.so*"
        "libjpeg.so*" "libopenjp2.so*" "libtiff.so*"
        "libavformat.so.*" "libavcodec.so.*" "libavutil.so.*"
        "libswscale.so.*" "libswresample.so.*" "libavfilter.so.*"
    )
    # 修复: wayland 版补 libQt5WaylandClient.so*,
    # libqwayland-*.so 自身 NEEDED 它, 而 linuxdeployqt 不分析插件依赖
    [[ "$TARGET_PLATFORM" == "wayland" ]] && LIBS+=(
        "libQt5WaylandClient.so*"
        "libwayland-client.so*" "libwayland-cursor.so*"
        "libwayland-egl.so*" "libxkbcommon.so*"
    )

    case "$TARGET_ARCH" in
        amd64) SEARCH=("/usr/lib/x86_64-linux-gnu" "/lib/x86_64-linux-gnu" "/usr/lib" "/usr/local/lib") ;;
        i386)  SEARCH=("/usr/lib/i386-linux-gnu" "/lib/i386-linux-gnu" "/usr/lib" "/usr/local/lib") ;;
        armhf) SEARCH=("/usr/lib/arm-linux-gnueabihf" "/lib/arm-linux-gnueabihf" "/usr/lib" "/usr/local/lib") ;;
        *)     SEARCH=("/usr/lib/${APPIMAGE_ARCH}-linux-gnu" "/lib/${APPIMAGE_ARCH}-linux-gnu" "/usr/lib" "/usr/local/lib") ;;
    esac

    # 修复: 分两遍复制。
    # 第一遍复制实体文件, 第二遍按 readlink 重建 soname 软链接。
    # 原版用 [ ! -L ] 过滤掉软链接, 导致 libX.so.1、libavformat.so.60
    # 这类 soname 名缺失, 运行时 ELF 加载器找不到库。
    declare -A SYMLINK_TARGETS=()
    for pat in "${LIBS[@]}"; do
        for d in "${SEARCH[@]}"; do
            [ -d "$d" ] || continue
            for lib in $d/$pat; do
                [ -f "$lib" ] || continue
                bn=$(basename "$lib")
                if [ -L "$lib" ]; then
                    SYMLINK_TARGETS["$bn"]="$(readlink "$lib")"
                else
                    [ -f "$APPDIR/usr/lib/$bn" ] || cp -a "$lib" "$APPDIR/usr/lib/"
                fi
            done
        done
    done
    for bn in "${!SYMLINK_TARGETS[@]}"; do
        [ -e "$APPDIR/usr/lib/$bn" ] && continue
        target="${SYMLINK_TARGETS[$bn]}"
        tbn=$(basename "$target")
        [ -f "$APPDIR/usr/lib/$tbn" ] && ln -sf "$tbn" "$APPDIR/usr/lib/$bn"
    done

    echo "=== 递归补依赖 ==="
    for iter in 1 2 3 4 5; do
        added=0
        for lib in "$APPDIR/usr/lib/"*.so*; do
            [ -f "$lib" ] && [ ! -L "$lib" ] || continue
            while IFS= read -r dep; do
                [ -z "$dep" ] && continue
                bn=$(basename "$dep")
                # 用 -e 而非 -f, 使 dangling 链接也视为已处理
                if [ ! -e "$APPDIR/usr/lib/$bn" ]; then
                    # cp -aL 解引用, 避免原版 cp -a 复制软链接产生 dangling
                    # 下一轮 -f 判假又重复复制的死循环
                    if cp -aL "$dep" "$APPDIR/usr/lib/" 2>/dev/null; then
                        added=$((added+1))
                    fi
                fi
            done < <(
                LD_LIBRARY_PATH="$APPDIR/usr/lib:$APPDIR/usr/lib/$LIB_ARCH_PATH:$LD_LIBRARY_PATH" \
                ldd "$lib" 2>/dev/null | \
                awk '/=>/ && $3 != "not" {print $3}' | grep -v '^$'
            )
        done
        [ "$added" == "0" ] && break
        echo "  第 $iter 轮: +$added"
    done

    # 修复: Qt 插件路径。
    # 原版用 dirname dirname $(command -v qmake) 推导, 在 Debian/Deepin
    # 布局下得到 /usr/plugins (不存在), 导致 platforms/ 下的插件
    # (尤其 wayland 的 libqwayland-*.so) 从未被拷进 AppImage。
    QT_PLUGINS_DIR=""
    if command -v qmake >/dev/null 2>&1; then
        QT_PLUGINS_DIR=$(qmake -query QT_INSTALL_PLUGINS 2>/dev/null)
    fi
    if [ -z "$QT_PLUGINS_DIR" ] || [ ! -d "$QT_PLUGINS_DIR" ]; then
        for d in /usr/lib/x86_64-linux-gnu/qt5/plugins \
                 /usr/lib/i386-linux-gnu/qt5/plugins \
                 /usr/lib/arm-linux-gnueabihf/qt5/plugins \
                 /usr/lib/qt5/plugins; do
            [ -d "$d" ] && { QT_PLUGINS_DIR="$d"; break; }
        done
    fi
    if [ -n "$QT_PLUGINS_DIR" ] && [ -d "$QT_PLUGINS_DIR" ]; then
        echo "=== 收集 Qt 插件: $QT_PLUGINS_DIR ==="
        for sub in platforms imageformats iconengines xcbglintegrations styles; do
            [ -d "$QT_PLUGINS_DIR/$sub" ] && {
                mkdir -p "$APPDIR/usr/plugins/$sub"
                cp -an "$QT_PLUGINS_DIR/$sub/"*.so "$APPDIR/usr/plugins/$sub/" 2>/dev/null || true
            }
        done
    fi
else
    echo "=== 跳过 loader 依赖打包 ==="
fi

# 5. 复核 libdsvg / libdsvgicon (防止被 ldqt 处理掉)
mkdir -p "$APPDIR/usr/plugins/imageformats" "$APPDIR/usr/plugins/iconengines"
[ -f "$APPDIR/usr/lib/$(basename "$LIBDSVG")" ] || \
    cp "$LIBDSVG" "$APPDIR/usr/lib/$(basename "$LIBDSVG")"
[ -f "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")" ] || \
    cp "$LIBDSVGICON" "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")"
[ -f "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")" ] || \
    cp "$LIBDSVG" "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")"
[ -f "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")" ] || \
    cp "$LIBDSVGICON" "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")"

# 6. appimagetool
FUSE_FLAG=""
[ ! -e /dev/fuse ] || [ ! -r /dev/fuse ] && FUSE_FLAG="--appimage-extract-and-run"

chmod +x "$APPIMAGETOOL" "$RUNTIME"
export ARCH="$APPIMAGE_ARCH"

"$APPIMAGETOOL" $FUSE_FLAG --runtime-file "$RUNTIME" "$APPDIR" "$OUTPUT"
chmod +x "$OUTPUT"

echo "=== 完成 ==="
echo "  $OUTPUT"
echo "  大小: $(du -h "$OUTPUT" | cut -f1)"