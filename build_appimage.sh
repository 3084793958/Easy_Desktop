#!/bin/bash
set -e

# ========================================================
# build_appimage.sh
# 使用外部工具从 build/releases/ 产物构建 Easy_Desktop AppImage
#
# 用法:
#   ./build_appimage.sh <appimagetool> <linuxdeployqt> <runtime> \
#                       <icon> <libdsvg> <libdsvgicon>
#
# 示例:
#   ./build_appimage.sh \
#       ./tools/appimagetool-x86_64.AppImage \
#       ./tools/linuxdeployqt \
#       ./tools/runtime-x86_64 \
#       ./easy-desktop.png \
#       ./libs/libdsvg.so \
#       ./libs/libdsvgicon.so
#
# 可选 (通过环境变量控制):
#   VARIANT=empty|dtk        打包哪个变体 (默认 empty)
#   SOURCE_DIR=<路径>        build/releases 所在目录 (默认 ./build/releases)
#   OUTPUT=<路径>            输出 AppImage 路径
#   APP_ID=<ID>              desktop 文件 ID (默认 easy-desktop)
#   APP_NAME=<名称>          程序名 (默认 Easy_Desktop)
#   NO_LOADER=1              跳过 loader 依赖打包
# ========================================================

# ---------- 参数 ----------
if [ $# -lt 6 ]; then
    echo "用法: $0 <appimagetool> <linuxdeployqt> <runtime> <icon> <libdsvg> <libdsvgicon>"
    echo
    echo "示例:"
    echo "  $0 ./tools/appimagetool-x86_64.AppImage \\"
    echo "         ./tools/linuxdeployqt \\"
    echo "         ./tools/runtime-x86_64 \\"
    echo "         ./easy-desktop.png \\"
    echo "         ./libs/libdsvg.so \\"
    echo "         ./libs/libdsvgicon.so"
    echo
    echo "可选环境变量:"
    echo "  VARIANT=empty|dtk    打包变体 (默认 empty)"
    echo "  SOURCE_DIR=<路径>    build/releases 目录"
    echo "  OUTPUT=<路径>        输出 AppImage"
    echo "  APP_ID=<ID>          desktop 文件 ID"
    echo "  APP_NAME=<名称>      程序名"
    echo "  NO_LOADER=1          跳过 loader 依赖打包"
    exit 1
fi

APPIMAGETOOL="$1"
LINUXDEPLOYQT="$2"
RUNTIME="$3"
ICON="$4"
LIBDSVG="$5"
LIBDSVGICON="$6"

# ---------- 可选环境变量 ----------
VARIANT="${VARIANT:-empty}"
SOURCE_DIR="${SOURCE_DIR:-}"
OUTPUT="${OUTPUT:-}"
APP_ID="${APP_ID:-easy-desktop}"
APP_NAME="${APP_NAME:-Easy_Desktop}"
ARCH="x86_64"
BUNDLE_LOADERS=1
[ "${NO_LOADER:-0}" == "1" ] && BUNDLE_LOADERS=0

# ---------- 颜色 ----------
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# ---------- 校验 ----------
for pair in \
    "appimagetool:$APPIMAGETOOL" \
    "linuxdeployqt:$LINUXDEPLOYQT" \
    "runtime:$RUNTIME" \
    "icon:$ICON" \
    "libdsvg:$LIBDSVG" \
    "libdsvgicon:$LIBDSVGICON"; do
    name="${pair%%:*}"; path="${pair#*:}"
    if [ ! -f "$path" ]; then
        echo -e "${RED}$name 不存在: $path${NC}"
        exit 1
    fi
done

[ ! -x "$LINUXDEPLOYQT" ] && chmod +x "$LINUXDEPLOYQT"

case "$VARIANT" in
    empty|dtk) ;;
    *) echo -e "${RED}无效变体: $VARIANT (必须是 empty 或 dtk)${NC}"; exit 1 ;;
esac

# ---------- 路径 ----------
SOURCE_DIR="${SOURCE_DIR:-$(pwd)/build/releases}"
BASE_DIR="$(pwd)/build/build_appimage"
APPDIR="${BASE_DIR}/AppDir"
OUTPUT="${OUTPUT:-${BASE_DIR}/${APP_NAME}-${VARIANT}-${ARCH}.AppImage}"
mkdir -p "$BASE_DIR"

if [ "$VARIANT" == "dtk" ]; then
    BINARY_SRC="${SOURCE_DIR}/Easy_Desktop_dtk"
else
    BINARY_SRC="${SOURCE_DIR}/Easy_Desktop_empty"
fi
[ ! -f "$BINARY_SRC" ] && BINARY_SRC="$(pwd)/build/build_${VARIANT}/Easy_Desktop"
if [ ! -f "$BINARY_SRC" ]; then
    echo -e "${RED}未找到编译产物${NC}"
    echo -e "${YELLOW}  尝试过: ${SOURCE_DIR}/Easy_Desktop_${VARIANT}${NC}"
    echo -e "${YELLOW}  尝试过: $(pwd)/build/build_${VARIANT}/Easy_Desktop${NC}"
    echo -e "${YELLOW}请先运行 ./build_deb.sh, 或用 SOURCE_DIR= 指定目录${NC}"
    exit 1
fi

echo -e "${GREEN}================================================================${NC}"
echo -e "${GREEN}  Easy_Desktop AppImage 打包${NC}"
echo -e "${GREEN}================================================================${NC}"
echo -e "  变体:        $VARIANT"
echo -e "  源二进制:    $BINARY_SRC"
echo -e "  打包 loader: $([ "$BUNDLE_LOADERS" == "1" ] && echo 是 || echo 否)"
echo -e "  输出:        $OUTPUT"
echo -e "${GREEN}================================================================${NC}"

# ========================================================
# 1. 准备 AppDir
# ========================================================
echo
echo -e "${GREEN}[1/6] 准备 AppDir${NC}"
rm -rf "$APPDIR"
mkdir -p "$APPDIR/usr/bin"
mkdir -p "$APPDIR/usr/lib"
mkdir -p "$APPDIR/usr/share/applications"
mkdir -p "$APPDIR/usr/share/icons/hicolor/256x256/apps"
mkdir -p "$APPDIR/usr/plugins/imageformats"
mkdir -p "$APPDIR/usr/plugins/iconengines"

cp "$BINARY_SRC" "$APPDIR/usr/bin/Easy_Desktop"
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

cat > "$APPDIR/AppRun" <<'APPRUN_EOF'
#!/bin/bash
HERE="$(dirname "$(readlink -f "${0}")")"
export PATH="${HERE}/usr/bin:${PATH}"
export LD_LIBRARY_PATH="${HERE}/usr/lib:${HERE}/usr/lib/x86_64-linux-gnu:${LD_LIBRARY_PATH}"
export QT_PLUGIN_PATH="${HERE}/usr/plugins"
export QT_QPA_PLATFORM_PLUGIN_PATH="${HERE}/usr/plugins/platforms"
export XDG_DATA_DIRS="${HERE}/usr/share:${XDG_DATA_DIRS:-/usr/local/share:/usr/share}"
exec "${HERE}/usr/bin/Easy_Desktop" "$@"
APPRUN_EOF
chmod +x "$APPDIR/AppRun"

echo -e "  ✓ 骨架已创建"

# ========================================================
# 2. 插入 libdsvg / libdsvgicon
# ========================================================
echo
echo -e "${GREEN}[2/6] 插入 libdsvg / libdsvgicon${NC}"

cp -v "$LIBDSVG"     "$APPDIR/usr/lib/$(basename "$LIBDSVG")"
cp -v "$LIBDSVGICON" "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")"
cp -v "$LIBDSVG"     "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")"
cp -v "$LIBDSVGICON" "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")"

echo -e "  ✓ 已插入"

# ========================================================
# 3. linuxdeployqt 收集 Qt 依赖
# ========================================================
echo
echo -e "${GREEN}[3/6] linuxdeployqt 收集 Qt 依赖${NC}"
"$LINUXDEPLOYQT" "$APPDIR/usr/share/applications/${APP_ID}.desktop" \
    -bundle-non-qt-libs \
    -no-translations \
    -no-copy-copyright-files \
    -verbose=1 \
    2>&1 | sed 's/^/    /'
echo -e "  ✓ Qt 依赖已收集"

# ========================================================
# 4. 打包 loader 运行时依赖
# ========================================================
bundle_loader_libs() {
    echo
    echo -e "${GREEN}[4/6] 打包 loader 运行时依赖${NC}"
    echo -e "  ${YELLOW}这些库通过 QLibrary/dlopen 加载, ldd 看不到, linuxdeployqt 不会自动处理${NC}"

    mkdir -p "$APPDIR/usr/lib"
    mkdir -p "$APPDIR/usr/lib/x86_64-linux-gnu"

    local libs=(
        # --- X11_Loader ---
        "libX11.so*" "libXext.so*"
        "libxcb.so*" "libxcb-*.so*"
        "libXau.so*" "libXdmcp.so*"

        # --- QDbus_Loader ---
        "libdbus-1.so*"

        # --- QNetwork_Loader ---
        "libQt5Network.so*"

        # --- QSvg_Loader ---
        "libQt5Svg.so*"

        # --- QPdf_Loader ---
        "libQt5Pdf.so*" "libQt5PdfWidgets.so*"

        # --- KF5_Loader ---
        "libKF5WindowSystem.so*"

        # --- Pulse_Loader ---
        "libpulse.so*" "libpulse-simple.so*" "libpulsecommon-*.so*"

        # --- Alsa_Loader ---
        "libasound.so*"

        # --- Cairo_Loader ---
        "libcairo.so*" "libpixman-1.so*" "libpng*.so*"
        "libxcb-render.so*" "libxcb-shm.so*" "libXrender.so*"

        # --- Glib_Loader ---
        "libglib-2.0.so*" "libgobject-2.0.so*" "libgmodule-2.0.so*"
        "libgio-2.0.so*" "libgthread-2.0.so*"
        "libffi.so*" "libpcre*.so*"

        # --- Rsvg_Loader ---
        "librsvg-2.so*" "libgdk_pixbuf-2.0.so*" "libgdk-pixbuf-2.0.so*"
        "libcroco-0.6.so*"

        # --- Archive_Loader ---
        "libarchive.so*" "liblzma.so*" "libbz2.so*" "libzstd.so*"
        "liblz4.so*" "libacl.so*" "liblzo2.so*" "libxml2.so*"
        "libcrypto.so*" "libssl.so*"

        # --- Poppler_Loader ---
        "libpoppler-cpp.so*" "libpoppler.so*"
        "libjpeg.so*" "libopenjp2.so*" "libtiff.so*"
        "libnss3.so*" "libnspr4.so*"

        # --- Ffmpeg_Loader (版本自适应) ---
        "libavformat.so.*" "libavcodec.so.*" "libavutil.so.*"
        "libswscale.so.*" "libswresample.so.*" "libavfilter.so.*"
        "libavdevice.so.*" "libpostproc.so.*"

        # --- FFmpeg 常见依赖 ---
        "libnuma.so*" "libspeex.so*" "libopus.so*" "libvorbis.so*"
        "libvorbisenc.so*" "libogg.so*" "libmp3lame.so*"
        "libx264.so*" "libx265.so*" "libvpx.so*" "libwebp.so*"
        "libtheora.so*" "libtheoraenc.so*" "libtheoradec.so*"
    )

    local search_paths=(
        "/usr/lib/x86_64-linux-gnu"
        "/lib/x86_64-linux-gnu"
        "/usr/lib64"
        "/usr/lib"
        "/usr/local/lib"
    )

    local copied=0
    local missing=()

    for pattern in "${libs[@]}"; do
        local found_any=0
        for dir in "${search_paths[@]}"; do
            [ ! -d "$dir" ] && continue
            for lib in $dir/$pattern; do
                [ ! -f "$lib" ] && continue
                [ -L "$lib" ] && continue

                local bn=$(basename "$lib")
                if [ ! -f "$APPDIR/usr/lib/$bn" ]; then
                    cp -a "$lib" "$APPDIR/usr/lib/"
                    copied=$((copied+1))
                fi
                found_any=1
            done
        done
        [ "$found_any" == "0" ] && missing+=("$pattern")
    done

    echo -e "  ✓ 复制了 ${GREEN}$copied${NC} 个 .so"

    if [ ${#missing[@]} -gt 0 ]; then
        echo -e "  ${YELLOW}以下库未找到 (对应功能在 AppImage 中将不可用):${NC}"
        for m in "${missing[@]}"; do
            echo -e "    - $m"
        done
    fi

    # ---------- 递归补充依赖 ----------
    echo -e "  ${BLUE}递归补充依赖...${NC}"
    local max_iter=5
    local iter=0
    while [ $iter -lt $max_iter ]; do
        iter=$((iter+1))
        local added=0
        for lib in "$APPDIR/usr/lib/"*.so*; do
            [ ! -f "$lib" ] && continue
            [ -L "$lib" ] && continue
            while IFS= read -r dep; do
                [ -z "$dep" ] && continue
                local bn=$(basename "$dep")
                if [ ! -f "$APPDIR/usr/lib/$bn" ]; then
                    cp -a "$dep" "$APPDIR/usr/lib/" 2>/dev/null && added=$((added+1))
                fi
            done < <(ldd "$lib" 2>/dev/null | awk '/=>/ {print $3}' | grep -v '^$')
        done
        [ "$added" == "0" ] && break
        echo -e "    第 $iter 轮: 补充 $added 个依赖"
    done

    # ---------- Qt 平台插件 ----------
    local qmake_bin=$(command -v qmake || echo "")
    if [ -n "$qmake_bin" ]; then
        local qt_root=$(dirname "$(dirname "$qmake_bin")")
        if [ -d "$qt_root/plugins" ]; then
            for subdir in platforms imageformats iconengines xcbglintegrations styles; do
                if [ -d "$qt_root/plugins/$subdir" ]; then
                    mkdir -p "$APPDIR/usr/plugins/$subdir"
                    cp -an "$qt_root/plugins/$subdir/"*.so "$APPDIR/usr/plugins/$subdir/" 2>/dev/null || true
                fi
            done
        fi
    fi
}

if [ "$BUNDLE_LOADERS" == "1" ]; then
    bundle_loader_libs
else
    echo
    echo -e "${YELLOW}[4/6] 跳过 loader 依赖打包${NC}"
fi

# ========================================================
# 5. 复核 libdsvg / libdsvgicon
# ========================================================
echo
echo -e "${GREEN}[5/6] 复核 libdsvg / libdsvgicon${NC}"

mkdir -p "$APPDIR/usr/plugins/imageformats"
mkdir -p "$APPDIR/usr/plugins/iconengines"

[ -f "$APPDIR/usr/lib/$(basename "$LIBDSVG")" ] || \
    cp -v "$LIBDSVG" "$APPDIR/usr/lib/$(basename "$LIBDSVG")"
[ -f "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")" ] || \
    cp -v "$LIBDSVGICON" "$APPDIR/usr/lib/$(basename "$LIBDSVGICON")"
[ -f "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")" ] || \
    cp -v "$LIBDSVG" "$APPDIR/usr/plugins/imageformats/$(basename "$LIBDSVG")"
[ -f "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")" ] || \
    cp -v "$LIBDSVGICON" "$APPDIR/usr/plugins/iconengines/$(basename "$LIBDSVGICON")"

echo -e "  ✓ 已在位"

# ========================================================
# 6. appimagetool 打包
# ========================================================
echo
echo -e "${GREEN}[6/6] appimagetool 打包${NC}"

FUSE_FLAG=""
if [ ! -e /dev/fuse ] || [ ! -r /dev/fuse ]; then
    echo -e "  ${YELLOW}无 FUSE, 使用 --appimage-extract-and-run${NC}"
    FUSE_FLAG="--appimage-extract-and-run"
fi

chmod +x "$APPIMAGETOOL" "$RUNTIME"
export ARCH="$ARCH"

"$APPIMAGETOOL" $FUSE_FLAG \
    --runtime-file "$RUNTIME" \
    "$APPDIR" \
    "$OUTPUT"

chmod +x "$OUTPUT"

# ---------- 完成 ----------
echo
echo -e "${GREEN}================================================================${NC}"
echo -e "${GREEN}  打包完成${NC}"
echo -e "${GREEN}================================================================${NC}"
echo -e "  文件: $OUTPUT"
echo -e "  大小: $(du -h "$OUTPUT" | cut -f1)"
echo -e "${GREEN}================================================================${NC}"
echo
echo -e "调试方法:"
echo -e "  # 看 loader 是否真的打包进去了"
echo -e "  \"$OUTPUT\" --appimage-extract && ls squashfs-root/usr/lib/ | grep -E 'avcodec|pulse|poppler'"
echo -e ""
echo -e "  # 查看运行时实际加载了哪些 loader"
echo -e "  LD_DEBUG=libs \"$OUTPUT\" 2>&1 | grep -iE 'libraryload|loader'"
echo