#!/bin/bash
set -e

# ========================================================
# install_dev_deps_on_ubuntu1404.sh
# Ubuntu 14.04 专用开发依赖安装脚本
#
# 目标环境: QT 5.15.8 + GCC 7
#
# 步骤:
#   1. 安装 GCC 7 并切换默认版本
#   2. 安装 Qt 5.15.8 编译依赖
#   3. (可选) 从源码编译 Qt 5.15.8
#
# 注意: Ubuntu 14.04 仓库中没有 Qt 5.15.8 的官方包,
#       必须从源码编译或使用第三方 PPA。
# ========================================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

# ---------- 检查是否为 Ubuntu 14.04 ----------
if [ ! -f /etc/os-release ]; then
    echo -e "${RED}无法检测系统发行版${NC}"
    exit 1
fi
. /etc/os-release
if [[ "$ID" != "ubuntu" || "$VERSION_ID" != "14.04" ]]; then
    echo -e "${RED}此脚本仅适用于 Ubuntu 14.04, 当前系统: $ID $VERSION_ID${NC}"
    exit 1
fi
echo -e "${GREEN}系统: Ubuntu 14.04 (Trusty)${NC}"
echo

# ---------- 交互询问 ----------
ask_install() {
    local name="$1"
    local desc="$2"
    if [ ! -t 0 ]; then
        return 1
    fi
    echo
    echo -e "${BLUE}>>> $name${NC}"
    echo -e "    作用: $desc"
    read -p "    是否执行? [y/N] " ans
    case "$ans" in
        [Yy]|[Yy][Ee][Ss]) return 0 ;;
        *) return 1 ;;
    esac
}

# ========================================================
# 1. 安装 GCC 7
# ========================================================
install_gcc7() {
    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  1. 安装 GCC 7${NC}"
    echo -e "${GREEN}================================================================${NC}"
    echo -e "    Ubuntu 14.04 默认 GCC 4.8, Qt 5.15.8 需要 C++11/14 支持,"
    echo -e "    必须升级到 GCC 7。"
    echo -e "${GREEN}================================================================${NC}"

    sudo apt-get update
    sudo apt-get install -y software-properties-common python-software-properties

    echo -e "${GREEN}>>> 添加 ubuntu-toolchain-r/test PPA...${NC}"
    sudo add-apt-repository -y ppa:ubuntu-toolchain-r/test
    sudo apt-get update

    echo -e "${GREEN}>>> 安装 gcc-7 g++-7...${NC}"
    sudo apt-get install -y gcc-7 g++-7

    echo -e "${GREEN}>>> 切换默认编译器为 GCC 7...${NC}"
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-7 60 \
        --slave /usr/bin/g++ g++ /usr/bin/g++-7
    sudo update-alternatives --install /usr/bin/gcc gcc /usr/bin/gcc-4.8 50 \
        --slave /usr/bin/g++ g++ /usr/bin/g++-4.8

    echo -e "${GREEN}>>> 验证: ${NC}"
    gcc --version | head -1
    g++ --version | head -1
}

# ========================================================
# 2. 安装 Qt 5.15.8 编译依赖
# ========================================================
install_qt_build_deps() {
    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  2. 安装 Qt 5.15.8 编译依赖${NC}"
    echo -e "${GREEN}================================================================${NC}"

    # ---------- 基础构建工具 ----------
    echo -e "${GREEN}>>> 基础构建工具...${NC}"
    sudo apt-get install -y \
        build-essential \
        git \
        perl \
        python3 \
        python3-dev \
        pkg-config \
        libtool \
        cmake \
        wget \
        unzip

    # ---------- Qt 编译所需依赖 ----------
    echo -e "${GREEN}>>> Qt 编译依赖...${NC}"
    sudo apt-get install -y \
        libgl1-mesa-dev \
        libglu1-mesa-dev \
        libegl1-mesa-dev \
        libgles2-mesa-dev \
        libxcb1-dev \
        libxcb-xinerama0-dev \
        libxcb-xfixes0-dev \
        libxcb-xkb-dev \
        libxcb-xtest0-dev \
        libxcb-util-dev \
        libxcb-util0-dev \
        libxcb-image0-dev \
        libxcb-keysyms1-dev \
        libxcb-randr0-dev \
        libxcb-render-util0-dev \
        libxcb-shape0-dev \
        libxcb-sync-dev \
        libxcb-icccm4-dev \
        libxkbcommon-dev \
        libxkbcommon-x11-dev \
        libfontconfig1-dev \
        libfreetype6-dev \
        libssl-dev \
        libdbus-1-dev \
        libglib2.0-dev

    # ---------- 可选: 字体渲染 ----------
    echo -e "${GREEN}>>> 字体渲染依赖...${NC}"
    sudo apt-get install -y \
        libharfbuzz-dev \
        libjpeg-dev \
        libpng-dev \
        libtiff-dev \
        libwebp-dev

    # ---------- Qt 编译工具 ----------
    echo -e "${GREEN}>>> Qt 工具...${NC}"
    sudo apt-get install -y \
        qt5-qmake \
        qtbase5-dev-tools \
        qtchooser

    echo -e "${GREEN}编译依赖安装完成。${NC}"
}

# ========================================================
# 3. (可选) 从源码编译 Qt 5.15.8
# ========================================================
install_qt_from_source() {
    echo
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "${YELLOW}  3. 从源码编译 Qt 5.15.8 (可选)${NC}"
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "    Ubuntu 14.04 仓库中没有 Qt 5.15.8, 必须从源码编译。"
    echo -e "    编译过程可能需要 1-2 小时, 且需要约 20GB 磁盘空间。"
    echo -e "    源码下载地址: https://download.qt.io/archive/qt/5.15/5.15.8/single/"
    echo -e "${YELLOW}================================================================${NC}"

    if ! ask_install "从源码编译 Qt 5.15.8" \
        "下载 Qt 5.15.8 源码并编译安装到 /opt/qt-5.15.8 (耗时较长)"; then
        echo -e "${YELLOW}跳过 Qt 源码编译。${NC}"
        echo -e "${YELLOW}你可以稍后手动执行以下步骤:${NC}"
        echo -e "  1. 下载: https://download.qt.io/archive/qt/5.15/5.15.8/single/qt-everywhere-src-5.15.8.tar.xz"
        echo -e "  2. 解压: tar xf qt-everywhere-src-5.15.8.tar.xz"
        echo -e "  3. 配置: ./configure -prefix /opt/qt-5.15.8 -opensource -confirm-license -nomake examples -nomake tests"
        echo -e "  4. 编译: make -j\$(nproc)"
        echo -e "  5. 安装: sudo make install"
        return
    fi

    local QT_VERSION="5.15.8"
    local QT_PREFIX="/opt/qt-${QT_VERSION}"
    local SRC_DIR="${HOME}/qt-src"
    local TARBALL="qt-everywhere-src-${QT_VERSION}.tar.xz"
    local DOWNLOAD_URL="https://download.qt.io/archive/qt/5.15/${QT_VERSION}/single/${TARBALL}"

    mkdir -p "$SRC_DIR"
    cd "$SRC_DIR"

    # ---------- 下载 ----------
    if [ ! -f "$TARBALL" ]; then
        echo -e "${GREEN}>>> 下载 Qt ${QT_VERSION} 源码...${NC}"
        wget -c "$DOWNLOAD_URL" -O "$TARBALL"
    else
        echo -e "${GREEN}>>> 源码包已存在, 跳过下载。${NC}"
    fi

    # ---------- 解压 ----------
    if [ ! -d "qt-everywhere-src-${QT_VERSION}" ]; then
        echo -e "${GREEN}>>> 解压...${NC}"
        tar xf "$TARBALL"
    fi
    cd "qt-everywhere-src-${QT_VERSION}"

    # ---------- 配置 ----------
    echo -e "${GREEN}>>> 配置 (前缀: ${QT_PREFIX})...${NC}"
    ./configure \
        -prefix "$QT_PREFIX" \
        -opensource \
        -confirm-license \
        -release \
        -nomake examples \
        -nomake tests \
        -no-opengl \
        -no-openssl \
        -qt-zlib \
        -qt-libpng \
        -qt-libjpeg \
        -qt-freetype \
        -qt-harfbuzz \
        -skip qtwebengine \
        -skip qtwebkit \
        -skip qtquick3d \
        -skip qtmultimedia \
        -skip qtsensors \
        -skip qtconnectivity \
        -skip qtlocation \
        -skip qtserialport \
        -skip qtserialbus

    # ---------- 编译 ----------
    echo -e "${GREEN}>>> 编译 (使用 $(nproc) 个核心, 预计 1-2 小时)...${NC}"
    make -j"$(nproc)"

    # ---------- 安装 ----------
    echo -e "${GREEN}>>> 安装到 ${QT_PREFIX}...${NC}"
    sudo make install

    # ---------- 设置环境 ----------
    echo -e "${GREEN}>>> 设置环境变量...${NC}"
    local ENV_FILE="/etc/profile.d/qt-${QT_VERSION}.sh"
    sudo tee "$ENV_FILE" > /dev/null <<EOF
export QT_VERSION=${QT_VERSION}
export QT_PREFIX=${QT_PREFIX}
export PATH=${QT_PREFIX}/bin:\$PATH
export LD_LIBRARY_PATH=${QT_PREFIX}/lib:\$LD_LIBRARY_PATH
export PKG_CONFIG_PATH=${QT_PREFIX}/lib/pkgconfig:\$PKG_CONFIG_PATH
EOF
    sudo chmod +x "$ENV_FILE"

    echo -e "${GREEN}Qt ${QT_VERSION} 编译安装完成。${NC}"
    echo -e "${YELLOW}请执行以下命令使环境变量生效:${NC}"
    echo -e "  source ${ENV_FILE}"
    echo -e "或重新登录终端。"
    echo -e "验证: ${QT_PREFIX}/bin/qmake --version"
}

# ========================================================
# 主流程
# ========================================================
main() {
    install_gcc7
    install_qt_build_deps
    install_qt_from_source

    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  Ubuntu 14.04 开发依赖安装完成${NC}"
    echo -e "${GREEN}================================================================${NC}"
    echo -e "  编译器: GCC 7"
    echo -e "  Qt:     5.15.8 (如选择源码编译)"
    echo -e "${GREEN}================================================================${NC}"
}

main