#!/bin/bash
set -e
# ============================================================
# Ubuntu 14.04 专用开发依赖安装
#
# 用法: ./install_dev_deps_on_ubuntu1404.sh [选项]
#   --arch=amd64|i386          目标架构 (默认 amd64)
#   --target=linux|windows|both 构建目标 (默认 linux)
#   --win-arch=win64|win32     Windows 架构 (默认 win64)
#   --mirror=tuna|aliyun|ustc|official  临时镜像 (默认 tuna)
#   --mxe-root=PATH            MXE 目录 (默认 $HOME/mxe)
#
# 换源仅在脚本运行期间生效, 退出后自动恢复
# ============================================================

TARGET_ARCH="amd64"
TARGET_KIND="linux"
WIN_ARCH="win64"
MIRROR="tuna"
MXE_ROOT="${MXE_ROOT:-$HOME/mxe}"

while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch=*)     TARGET_ARCH="${1#--arch=}"; shift ;;
        --target=*)   TARGET_KIND="${1#--target=}"; shift ;;
        --win-arch=*) WIN_ARCH="${1#--win-arch=}"; shift ;;
        --mirror=*)   MIRROR="${1#--mirror=}"; shift ;;
        --official)   MIRROR="official"; shift ;;
        -h|--help)    sed -n 's/^# \{0,1\}//p' "$0" | head -15; exit 0 ;;
        *) echo "未知参数: $1"; exit 1 ;;
    esac
done

case "$TARGET_ARCH" in
    amd64|x86_64) TARGET_ARCH="amd64" ;;
    i386|i686|x86) TARGET_ARCH="i386" ;;
    *) echo "不支持的架构: $TARGET_ARCH"; exit 1 ;;
esac

. /etc/os-release
[[ "$ID" == "ubuntu" && "$VERSION_ID" == "14.04" ]] || {
    echo "此脚本仅适用于 Ubuntu 14.04, 当前: $ID $VERSION_ID"; exit 1
}

case "$MIRROR" in
    tuna)     MAIN_URL="https://mirrors.tuna.tsinghua.edu.cn/ubuntu-old-releases" ;;
    aliyun)   MAIN_URL="https://mirrors.aliyun.com/ubuntu-old-releases" ;;
    ustc)     MAIN_URL="https://mirrors.ustc.edu.cn/ubuntu-old-releases" ;;
    official) MAIN_URL="http://old-releases.ubuntu.com/ubuntu" ;;
    *) echo "未知镜像: $MIRROR"; exit 1 ;;
esac

BACKUP_DIR=""
restore_sources() {
    if [[ -n "$BACKUP_DIR" && -d "$BACKUP_DIR" ]]; then
        sudo cp -af "$BACKUP_DIR/sources.list" /etc/apt/sources.list 2>/dev/null || true
        if [[ -d "$BACKUP_DIR/sources.list.d" ]]; then
            sudo rm -rf /etc/apt/sources.list.d
            sudo cp -a "$BACKUP_DIR/sources.list.d" /etc/apt/sources.list.d
        fi
        sudo apt update >/dev/null 2>&1 || true
        rm -rf "$BACKUP_DIR"
    fi
}
trap 'restore_sources' EXIT

if [[ "$MIRROR" != "official" ]]; then
    BACKUP_DIR=$(mktemp -d)
    sudo cp -a /etc/apt/sources.list "$BACKUP_DIR/" 2>/dev/null || true
    [[ -d /etc/apt/sources.list.d ]] && sudo cp -a /etc/apt/sources.list.d "$BACKUP_DIR/"
    sudo tee /etc/apt/sources.list >/dev/null <<EOF
deb ${MAIN_URL}/ trusty main restricted universe multiverse
deb ${MAIN_URL}/ trusty-updates main restricted universe multiverse
deb ${MAIN_URL}/ trusty-security main restricted universe multiverse
EOF
    sudo rm -rf /etc/apt/sources.list.d/* 2>/dev/null || true
    sudo apt update
fi

echo "=== 安装 GCC 7 ==="
sudo apt install -y software-properties-common python-software-properties
sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
sudo apt update
sudo apt install -y gcc-7 g++-7

if [[ "$TARGET_ARCH" == "amd64" ]]; then
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-7 60 \
        --slave /usr/bin/g++ g++ /usr/bin/g++-7
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-4.8 50 \
        --slave /usr/bin/g++ g++ /usr/bin/g++-4.8
fi

if [[ "$TARGET_KIND" == "windows" || "$TARGET_KIND" == "both" ]]; then
    echo "=== MXE 交叉编译环境 ==="
    sudo apt install -y \
        autoconf automake autopoint bison bzip2 flex g++-multilib \
        gawk gettext git gperf intltool libc6-dev-i386 libgdk-pixbuf2.0-dev \
        libltdl-dev libncurses5-dev libssl-dev libtool libxml-parser-perl \
        lzip make openssl p7zip-full patch perl pkg-config python3 ruby \
        scons sed texinfo unzip wget xz-utils cmake

    [[ ! -d "$MXE_ROOT/.git" ]] && \
        git clone --depth 1 https://github.com/mxe/mxe.git "$MXE_ROOT"

    case "$WIN_ARCH" in
        win64) targets="x86_64-w64-mingw32.shared" ;;
        win32) targets="i686-w64-mingw32.shared" ;;
        both)  targets="x86_64-w64-mingw32.shared i686-w64-mingw32.shared" ;;
        *) echo "未知 Windows 架构: $WIN_ARCH"; exit 1 ;;
    esac

    echo ">>> 构建 MXE Qt5 (qtbase), 预计 30-60 分钟..."
    (cd "$MXE_ROOT" && make -j"$(nproc)" MXE_TARGETS="$targets" qtbase)

    echo
    echo "=== MXE 就绪: $MXE_ROOT ==="
    echo "请把 MXE 的 bin 加入 PATH:"
    echo "  export PATH=$MXE_ROOT/usr/bin:\$PATH"
    echo "然后编译:"
    case "$WIN_ARCH" in
        win64|both) echo "  ./build_deb.sh --target=windows --win-arch=win64" ;;
    esac
    case "$WIN_ARCH" in
        win32|both) echo "  ./build_deb.sh --target=windows --win-arch=win32" ;;
    esac
fi

if [[ "$TARGET_KIND" == "linux" || "$TARGET_KIND" == "both" ]]; then
    echo "=== 安装 Linux 构建依赖 ==="
    sudo apt install -y build-essential git wget cmake \
        libgl1-mesa-dev libglu1-mesa-dev \
        libxcb1-dev libxcb-xinerama0-dev libxcb-xfixes0-dev \
        libxcb-xkb-dev libxcb-xtest0-dev libxcb-util-dev libxcb-image0-dev \
        libxcb-keysyms1-dev libxcb-randr0-dev libxcb-render-util0-dev \
        libxcb-shape0-dev libxcb-sync-dev libxcb-icccm4-dev \
        libxkbcommon-dev libxkbcommon-x11-dev \
        libfontconfig1-dev libfreetype6-dev libdbus-1-dev \
        libharfbuzz-dev libjpeg-dev libpng-dev libtiff-dev libwebp-dev

    echo
    echo "注意: 14.04 官方仓库 Qt 是 5.2.1, 与项目要求的 5.15 不符。"
    read -p "是否从源码编译 Qt 5.15.8? (约 1-2 小时) [y/N] " ans
    if [[ "$ans" =~ ^[Yy] ]]; then
        QT_VERSION="5.15.8"
        QT_PREFIX="/opt/qt-${QT_VERSION}-${TARGET_ARCH}"
        SRC_DIR="$HOME/qt-src"
        TARBALL="qt-everywhere-src-${QT_VERSION}.tar.xz"
        QT_MIRROR="https://mirrors.tuna.tsinghua.edu.cn/qt"
        [[ "$MIRROR" == "official" ]] && QT_MIRROR="https://download.qt.io"

        mkdir -p "$SRC_DIR"; cd "$SRC_DIR"
        [[ ! -f "$TARBALL" ]] && \
            wget -c "$QT_MIRROR/archive/qt/5.15/${QT_VERSION}/single/${TARBALL}"
        [[ ! -d "qt-everywhere-src-${QT_VERSION}" ]] && tar xf "$TARBALL"
        cd "qt-everywhere-src-${QT_VERSION}"

        PLATFORM_ARG=""
        [[ "$TARGET_ARCH" == "i386" ]] && PLATFORM_ARG="-platform linux-g++-32"

        ./configure -prefix "$QT_PREFIX" -opensource -confirm-license -release \
            $PLATFORM_ARG -nomake examples -nomake tests -no-openssl \
            -skip qtwebengine -skip qtwebkit -skip qtmultimedia \
            -skip qtsensors -skip qtconnectivity -skip qtlocation \
            -skip qtserialport -skip qtserialbus

        make -j"$(nproc)"
        sudo make install

        sudo tee /etc/profile.d/qt-5.15.8-${TARGET_ARCH}.sh >/dev/null <<EOF
export PATH=$QT_PREFIX/bin:\$PATH
export LD_LIBRARY_PATH=$QT_PREFIX/lib:\$LD_LIBRARY_PATH
export PKG_CONFIG_PATH=$QT_PREFIX/lib/pkgconfig:\$PKG_CONFIG_PATH
EOF
        echo "Qt 5.15.8 完成, 请执行: source /etc/profile.d/qt-5.15.8-${TARGET_ARCH}.sh"
        cd - >/dev/null
    fi
fi

echo "=== 完成 ==="
