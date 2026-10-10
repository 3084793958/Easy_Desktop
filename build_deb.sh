#!/bin/bash
set -e

# ========== 配置 ==========
PRO_FILE="Easy_Desktop.pro"
VERSION="1.2.0-AKA-d26.10.10"
MAINTAINER="3084793958 <3084793958@qq.com>"
DESCRIPTION="Easy Desktop - a desktop"
SECTION="utils"
PRIORITY="optional"

SOURCE_DIR="$(pwd)"
BASE_BUILD_DIR="${SOURCE_DIR}/build"
OUTPUT_DIR="${BASE_BUILD_DIR}/debs"
RELEASE_DIR="${BASE_BUILD_DIR}/releases"
mkdir -p "$OUTPUT_DIR"
mkdir -p "$RELEASE_DIR"

# ========== 变体表 ==========
# .pro 只识别 USE_DTK 一个宏:
#   contains(DEFINES, USE_DTK) { QT += dtkcore dtkgui dtkwidget }
# QChart 已被 QPaintEvent 虚构类替代, QtPdf 已由动态加载管理,
# 因此不再有 USE_CHART / USE_PDF 变体。
#
# 格式: "后缀:use_dtk"
VARIANTS=(
    "empty:0"
    "dtk:1"
)

# ========== Suggests 字段 (可选依赖声明) ==========
# 这些包不会自动安装, 仅作为元信息供 apt show 展示。
# 实际安装由 postinst 交互式引导完成。
SUGGESTS_FIXED="libx11-6, libxext6, libdbus-1-3, libqt5network5, libqt5svg5, \
libkf5windowsystem5, libpulse0, libasound2, libcairo2, libglib2.0-0, \
librsvg2-2, libgdk-pixbuf-2.0-0, libarchive13, libpoppler-cpp0v5, \
libqt5pdf5, libqt5pdfwidgets5"

# ========== 依赖收集 ==========
get_depends() {
    local use_dtk=$1
    local deps=""
    [[ "$use_dtk" == "1" ]] && deps+="libdtkwidget5, libdtkgui5, libdtkcore5, "
    deps=${deps%, }
    echo "$deps"
}

# ========== 生成 postinst 脚本 ==========
generate_postinst() {
    local install_dir="$1"
    local postinst_path="${install_dir}/DEBIAN/postinst"

    cat > "$postinst_path" <<'POSTINST_EOF'
#!/bin/bash
# ========================================================
# Easy_Desktop postinst 脚本
# 交互式引导用户安装可选依赖 (loader 运行时库)
# ========================================================

case "$1" in
    configure) ;;
    *) exit 0 ;;
esac

# ---------- 幂等标记 ----------
MARKER_DIR="/var/lib/easy-desktop"
MARKER_FILE="$MARKER_DIR/optional-deps-prompted"
if [ -f "$MARKER_FILE" ]; then
    exit 0
fi
mkdir -p "$MARKER_DIR"
touch "$MARKER_FILE"

# ---------- 非交互式: 只打印提示 ----------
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
       libqt5svg5 libkf5windowsystem5 libpulse0 libasound2 \
       libcairo2 libglib2.0-0 librsvg2-2 libgdk-pixbuf-2.0-0 \
       libarchive13 libpoppler-cpp0v5 libqt5pdf5 libqt5pdfwidgets5

 FFmpeg 运行时库 (libavformat/avcodec/avutil/swscale/swresample/avfilter)
 请按系统版本自行选择, 例如:
   sudo apt install libavformat58 libavcodec58 libavutil56 \
                    libswscale5 libswresample3 libavfilter7
===================================================================

MSG
    exit 0
fi

# ---------- 检测 whiptail / dialog ----------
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

# ---------- 弹出勾选界面 ----------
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

if [ -z "$CHOICES" ]; then
    echo "Easy_Desktop: 未选择任何可选依赖。"
    exit 0
fi

# 去掉 whiptail 返回的双引号
CHOICES=$(echo "$CHOICES" | tr -d '"')

# ---------- 映射为包名 ----------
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

# ---------- FFmpeg 版本自适应 ----------
if [ "$FFMPEG_NEEDED" = "1" ]; then
    echo "Easy_Desktop: 正在探测 FFmpeg 运行时库版本..."
    for base in libavformat libavcodec libavutil \
                libswscale libswresample libavfilter; do
        found=""
        for ver in 60 59 58; do
            if apt-cache show "${base}${ver}" >/dev/null 2>&1; then
                found="${base}${ver}"
                break
            fi
        done
        if [ -n "$found" ]; then
            PKGS="$PKGS $found"
        else
            echo "Easy_Desktop: 未找到 ${base} 的可用版本, 跳过"
        fi
    done
fi

PKGS=$(echo "$PKGS" | xargs)
if [ -z "$PKGS" ]; then
    echo "Easy_Desktop: 无可安装的包, 退出。"
    exit 0
fi

# ---------- 生成后台安装脚本 ----------
# postinst 运行期间 dpkg 持有锁, 不能直接 apt install,
# 所以把安装动作延迟到后台, 等待 apt/dpkg 释放锁。
INSTALL_SCRIPT="/tmp/easy-desktop-install-optional-deps.sh"
LOG_FILE="/var/log/easy-desktop-optional-deps.log"

cat > "$INSTALL_SCRIPT" <<INSTALL_EOF
#!/bin/bash
sleep 5
echo "\$(date '+%Y-%m-%d %H:%M:%S') 开始安装 Easy_Desktop 可选依赖..."
apt-get install -y $PKGS
echo "\$(date '+%Y-%m-%d %H:%M:%S') 安装结束 (退出码: \$?)"
INSTALL_EOF

chmod 0755 "$INSTALL_SCRIPT"

setsid /bin/bash "$INSTALL_SCRIPT" > "$LOG_FILE" 2>&1 < /dev/null &

# ---------- 用户提示 ----------
echo ""
echo "==================================================================="
echo " Easy_Desktop: 可选依赖正在后台安装"
echo "==================================================================="
echo " 选中的依赖:"
for p in $PKGS; do echo "   - $p"; done
echo ""
echo " 安装日志: $LOG_FILE"
echo " 查看进度: tail -f $LOG_FILE"
echo ""
echo " 提示: 若安装失败(如网络问题), 可手动执行:"
echo "   sudo apt install $PKGS"
echo "==================================================================="
echo ""

exit 0
POSTINST_EOF

    chmod 0755 "$postinst_path"
}

# ========== 构建单个变体 ==========
build_one() {
    local suffix_under=$1
    local use_dtk=$2

    local suffix_dash="${suffix_under//_/-}"
    local pkg_name="easy-desktop-${suffix_dash}"
    local build_dir="${BASE_BUILD_DIR}/build_${suffix_under}"
    local install_dir="${build_dir}/install_root"

    echo "=========================================="
    echo "Building: $pkg_name (DTK=$use_dtk)"
    echo "=========================================="

    rm -rf "$build_dir"
    mkdir -p "$build_dir"
    cd "$build_dir"

    cp "${SOURCE_DIR}/${PRO_FILE}" .

    # 清除原有的 USE_* 定义, 避免与本次构建冲突
    sed -i '/DEFINES += USE_DTK/d' "$PRO_FILE"

    # 只有 dtk 变体需要注入 USE_DTK
    if [[ "$use_dtk" == "1" ]]; then
        sed -i "1i\\DEFINES += USE_DTK" "$PRO_FILE"
    fi

    # 符号链接其余源码
    for item in "${SOURCE_DIR}"/*; do
        base=$(basename "$item")
        [[ "$base" == "build" ]] && continue
        [[ ! -e "$base" ]] && ln -sf "$item" "$base"
    done

    qmake "$PRO_FILE" CONFIG+=release
    make -j$(nproc)

    rm -rf "$install_dir"
    mkdir -p "$install_dir/usr/local/bin"
    mkdir -p "$install_dir/usr/share/applications"

    if [[ -f "Easy_Desktop" ]]; then
        strip Easy_Desktop
    else
        echo "ERROR: Easy_Desktop not found!"
        exit 1
    fi
    cp "Easy_Desktop" "$install_dir/usr/local/bin/"
    cp "Easy_Desktop" "$RELEASE_DIR/Easy_Desktop_${suffix_dash}"

    cat > "$install_dir/usr/share/applications/easy-desktop.desktop" <<EOF
[Desktop Entry]
Name=Easy Desktop
Comment=$DESCRIPTION
Exec=/usr/local/bin/Easy_Desktop
Icon=easy-desktop
Terminal=false
Type=Application
Categories=Utility;
EOF

    # ---------- DEBIAN 目录 ----------
    mkdir -p "$install_dir/DEBIAN"

    local depends=$(get_depends "$use_dtk")

    # Conflicts: 与其他所有变体互斥
    local conflicts=""
    for v in "${VARIANTS[@]}"; do
        other_suffix_under="${v%%:*}"
        other_suffix_dash="${other_suffix_under//_/-}"
        conflicts+="easy-desktop-${other_suffix_dash}, "
    done
    conflicts=${conflicts%, }

    cat > "$install_dir/DEBIAN/control" <<EOF
Package: $pkg_name
Version: $VERSION
Architecture: amd64
Maintainer: $MAINTAINER
Section: $SECTION
Priority: $PRIORITY
Depends: $depends
Suggests: $SUGGESTS_FIXED
Conflicts: $conflicts
Description: $DESCRIPTION
 This package is built with:
 DTK=${use_dtk}
 .
 Choose the variant that matches your needs.
 .
 Optional runtime dependencies (loader backends) are listed in the
 Suggests field. During installation, an interactive dialog will
 let you pick which ones to install. Skipping them is safe - the
 application will still start and simply disable the corresponding
 features.
EOF

    # ---------- 生成 postinst ----------
    generate_postinst "$install_dir"

    # ---------- 打包 ----------
    dpkg-deb --build "$install_dir" "${pkg_name}_${VERSION}_amd64.deb"
    mv "${pkg_name}_${VERSION}_amd64.deb" "$OUTPUT_DIR/"

    cd "$SOURCE_DIR"
    echo "Finished: $pkg_name"
    echo ""
}

# ========== 主流程 ==========
for var in "${VARIANTS[@]}"; do
    IFS=':' read -r suffix use_dtk <<< "$var"
    build_one "$suffix" "$use_dtk"
done

echo "All ${#VARIANTS[@]} .deb packages have been created in: $OUTPUT_DIR"
ls -lh "$OUTPUT_DIR"/*.deb