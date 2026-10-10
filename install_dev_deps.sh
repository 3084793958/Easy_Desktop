#!/bin/bash
set -e

# ========================================================
# install_dev_deps.sh
# Easy_Desktop 开发依赖安装脚本
#
# 【强制安装】.pro 中明确需要的构建依赖
# 【可选安装】DTK 开发包 (仅 dtk 变体需要)
#
# 注意: 所有 Loader 均通过 QLibrary 运行时动态加载符号,
#       不 include 任何第三方头文件, 因此无编译依赖。
#       对应功能所需的库请在 install_running_deps.sh 中按需安装。
# ========================================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

WORKDIR="${HOME}/deepin-dtk-build"
DTK_VERSION="5.6.12"

# ---------- 检测系统发行版 ----------
detect_distro() {
    if [ -f /etc/os-release ]; then
        . /etc/os-release
        if [[ "$ID" == "deepin" || "$ID" == "uos" || "$NAME" =~ "Deepin" || "$NAME" =~ "UOS" ]]; then
            echo "deepin"
        elif [[ "$ID" == "ubuntu" || "$ID" == "debian" ]]; then
            echo "debian"
        else
            echo "unknown"
        fi
    else
        echo "unknown"
    fi
}

DISTRO=$(detect_distro)
echo -e "${GREEN}发行版: $DISTRO${NC}"

# ---------- 交互询问 ----------
ask_install() {
    local name="$1"
    local desc="$2"
    local pkgs="$3"
    if [ ! -t 0 ]; then
        return 1
    fi
    echo
    echo -e "${BLUE}>>> $name${NC}"
    echo -e "    作用: $desc"
    echo -e "    包:   $pkgs"
    read -p "    是否安装? [y/N] " ans
    case "$ans" in
        [Yy]|[Yy][Ee][Ss]) return 0 ;;
        *) return 1 ;;
    esac
}

# ========================================================
# 1. 强制安装: .pro 明确要求的构建依赖
# ========================================================
install_required_deps() {
    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  强制安装: Easy_Desktop 构建必需依赖${NC}"
    echo -e "${GREEN}  (.pro 中明确要求)${NC}"
    echo -e "${GREEN}================================================================${NC}"
    echo -e "    build-essential      C/C++ 编译工具链"
    echo -e "    qtbase5-dev          QT += core gui widgets"
    echo -e "    qttools5-dev-tools   TRANSLATIONS / lrelease / lupdate"
    echo -e "${GREEN}================================================================${NC}"
    sudo apt update
    sudo apt install -y \
        build-essential \
        qtbase5-dev \
        qttools5-dev-tools
}

# ========================================================
# 2. 可选安装: DTK 开发包
#    .pro 中: contains(DEFINES, USE_DTK) { QT += dtkcore dtkgui dtkwidget }
#    仅编译带 'dtk' 标签的变体时需要
# ========================================================
install_dtk() {
    echo
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "${YELLOW}  DTK 开发包 (可选)${NC}"
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "只有在编译带 'dtk' 标签的版本 (DEFINES+=USE_DTK) 时才需要。"
    echo -e "用途: 支持 dde-dock 插件 V2.0.0。"
    echo -e "若只编译 empty / chart / pdf 等变体, 请选择 N。"
    echo -e "${YELLOW}================================================================${NC}"

    if [ ! -t 0 ]; then
        echo -e "${YELLOW}非交互环境, 跳过 DTK。${NC}"
        return
    fi

    read -p "是否安装 DTK 开发包? [y/N] " ans
    if [[ ! "$ans" =~ ^[Yy] ]]; then
        echo -e "${YELLOW}跳过 DTK${NC}"
        return
    fi

    if [[ "$DISTRO" == "deepin" ]]; then
        echo -e "${GREEN}在 Deepin/UOS 上通过官方源安装 DTK...${NC}"
        sudo apt install -y libdtkwidget-dev libdtkgui-dev libdtkcore-dev
        return 0
    fi

    if [[ "$DISTRO" == "debian" ]]; then
        echo -e "${GREEN}尝试通过 PPA (ubuntudde-dev/stable) 安装 DTK...${NC}"
        if sudo add-apt-repository -y ppa:ubuntudde-dev/stable 2>/dev/null; then
            sudo apt update
            if sudo apt install -y libdtkwidget-dev libdtkgui-dev libdtkcore-dev; then
                echo -e "${GREEN}通过 PPA 成功安装 DTK。${NC}"
                return 0
            fi
        fi
        echo -e "${YELLOW}PPA 不可用, 回退到源码编译...${NC}"
    fi

    echo -e "${YELLOW}正在从源码编译 DTK (版本 $DTK_VERSION), 可能需要较长时间...${NC}"
    mkdir -p "$WORKDIR"

    for repo in dtkcore dtkgui dtkwidget; do
        cd "$WORKDIR"
        if [ ! -d "$repo" ]; then
            git clone --depth 1 --branch "$DTK_VERSION" \
                "https://github.com/linuxdeepin/$repo.git" \
                || git clone --depth 1 "https://github.com/linuxdeepin/$repo.git"
        fi
        cd "$repo"
        git checkout "$DTK_VERSION" 2>/dev/null || git checkout master
        rm -rf build
        mkdir -p build && cd build
        cmake .. -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
        make -j"$(nproc)"
        sudo make install
    done

    sudo ldconfig
    echo -e "${GREEN}DTK 编译安装完成。${NC}"
}

# ========================================================
# 主流程
# ========================================================
main() {
    install_required_deps
    install_dtk

    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  开发依赖处理完毕${NC}"
    echo -e "${GREEN}  提示: 所有 Loader 的额外服务依赖 (运行时库)${NC}"
    echo -e "${GREEN}       请运行 ./install_running_deps.sh 按需安装${NC}"
    echo -e "${GREEN}================================================================${NC}"
}

main