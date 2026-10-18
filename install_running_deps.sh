#!/bin/bash
set -e
# ============================================================
# Easy_Desktop 运行时依赖
#
# 用法: ./install_running_deps.sh [选项]
#   --arch=amd64|i386|armhf   目标架构 (默认 amd64)
#   --all                     非交互安装全部可选依赖
#   --no-optional             只装 Qt 基础
# ============================================================

TARGET_ARCH="amd64"
INSTALL_ALL=0
NO_OPTIONAL=0

while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch=*)     TARGET_ARCH="${1#--arch=}"; shift ;;
        --all)        INSTALL_ALL=1; shift ;;
        --no-optional) NO_OPTIONAL=1; shift ;;
        -h|--help)    sed -n 's/^# \{0,1\}//p' "$0" | head -10; exit 0 ;;
        *) echo "未知参数: $1"; exit 1 ;;
    esac
done

case "$TARGET_ARCH" in
    amd64|x86_64) TARGET_ARCH="amd64" ;;
    i386|i686|x86) TARGET_ARCH="i386" ;;
    armhf|armv7|armv7l) TARGET_ARCH="armhf" ;;
esac

SFX=""
if [[ "$TARGET_ARCH" == "i386" ]]; then
    SFX=":i386"
    dpkg --print-foreign-architectures | grep -q "^i386$" || {
        sudo dpkg --add-architecture i386
        sudo apt update
    }
fi

echo "=== 安装 Qt5 运行时基础 ==="
sudo apt install -y "libqt5core5a${SFX}" "libqt5gui5${SFX}" "libqt5widgets5${SFX}"

[[ "$NO_OPTIONAL" == "1" ]] && { echo "=== 跳过可选依赖 ==="; exit 0; }

OPT_PKGS=(
    libx11-6 libxext6 libdbus-1-3 libqt5network5 libqt5svg5
    libpulse0 libasound2 libcairo2 libglib2.0-0 librsvg2-2
    libgdk-pixbuf-2.0-0 libarchive13
)

for base in libavformat libavcodec libavutil libswscale libswresample libavfilter; do
    for ver in 60 59 58; do
        if apt-cache show "${base}${ver}${SFX}" >/dev/null 2>&1; then
            OPT_PKGS+=("${base}${ver}")
            break
        fi
    done
done

if [[ "$INSTALL_ALL" != "1" ]]; then
    if [ -t 0 ]; then
        echo
        echo "可选依赖 (提供额外功能, 未安装程序仍可启动):"
        printf '  - %s\n' "${OPT_PKGS[@]}"
        echo
        read -p "是否安装全部可选依赖? [y/N] " ans
        [[ "$ans" =~ ^[Yy] ]] || { echo "=== 跳过 ==="; exit 0; }
    else
        echo "=== 非交互环境, 跳过 (使用 --all 强制安装) ==="
        exit 0
    fi
fi

FINAL=()
for p in "${OPT_PKGS[@]}"; do
    if apt-cache show "${p}${SFX}" >/dev/null 2>&1; then
        FINAL+=("${p}${SFX}")
    fi
done

[[ ${#FINAL[@]} -gt 0 ]] && sudo apt install -y "${FINAL[@]}"
echo "=== 完成 ==="
