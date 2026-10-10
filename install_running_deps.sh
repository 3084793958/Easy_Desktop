#!/bin/bash
set -e

# ========================================================
# install_running_deps.sh
# Easy_Desktop 运行时依赖安装脚本
#
# 【强制安装】Qt5 运行时基础 (启动应用必需)
# 【可选安装】各 Loader 提供额外服务所需的运行时库
#
# 说明: Easy_Desktop 通过 QLibrary/dlopen 动态加载以下库,
#       只有在对应库存在时, 才会启用相应的额外服务。
#       未安装不会影响程序启动, 只会禁用对应功能。
# ========================================================

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[0;33m'
BLUE='\033[0;34m'
NC='\033[0m'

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
# 参数: 名称 描述 包
ask_install() {
    local name="$1"
    local desc="$2"
    local pkgs="$3"
    if [ ! -t 0 ]; then
        return 1
    fi
    echo
    echo -e "${BLUE}>>> $name${NC}"
    echo -e "    提供额外服务: $desc"
    echo -e "    需要运行时库: $pkgs"
    read -p "    是否安装? [y/N] " ans
    case "$ans" in
        [Yy]|[Yy][Ee][Ss]) return 0 ;;
        *) return 1 ;;
    esac
}

# ========================================================
# 1. 强制安装: Qt5 运行时基础
# ========================================================
install_required_deps() {
    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  强制安装: Easy_Desktop 运行时基础${NC}"
    echo -e "${GREEN}  (Qt5 应用启动必需)${NC}"
    echo -e "${GREEN}================================================================${NC}"
    echo -e "    libqt5core5a     Qt5 核心"
    echo -e "    libqt5gui5       Qt5 GUI"
    echo -e "    libqt5widgets5   Qt5 控件"
    echo -e "${GREEN}================================================================${NC}"
    sudo apt update
    sudo apt install -y \
        libqt5core5a \
        libqt5gui5 \
        libqt5widgets5
}

# ========================================================
# 2. 可选安装: 各 Loader 提供额外服务所需的运行时库
# ========================================================
install_loader_deps() {
    echo
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "${YELLOW}  Loader 额外服务依赖 (可选)${NC}"
    echo -e "${YELLOW}================================================================${NC}"
    echo -e "Easy_Desktop 通过 dlopen 动态加载以下库以提供额外功能:"
    echo -e "  ${GREEN}已安装${NC} → 对应额外服务启用"
    echo -e "  ${RED}未安装${NC} → 对应额外服务禁用 (程序仍可正常启动)"
    echo -e "请按需选择要安装的项:"
    echo -e "${YELLOW}================================================================${NC}"

    local pkgs=()

    # -------- X11 Loader --------
    if ask_install "X11_Loader" \
        "X11 窗口操作 (嵌入窗口 / 设为桌面 / 工作区切换)" \
        "libx11-6 libxext6"; then
        pkgs+=(libx11-6 libxext6)
    fi

    # -------- D-Bus Loader --------
    if ask_install "QDbus_Loader" \
        "D-Bus 通信 (全局菜单、单实例通信等)" \
        "libdbus-1-3"; then
        pkgs+=(libdbus-1-3)
    fi

    # -------- Qt5Network Loader --------
    if ask_install "QNetwork_Loader" \
        "远程图片 / 网络请求" \
        "libqt5network5"; then
        pkgs+=(libqt5network5)
    fi

    # -------- Qt5Svg Loader --------
    if ask_install "QSvg_Loader" \
        "SVG 渲染 (QtSvg 后端)" \
        "libqt5svg5"; then
        pkgs+=(libqt5svg5)
    fi

    # -------- Qt5Pdf Loader --------
    if ask_install "QPdf_Loader" \
        "PDF 预览 (QPdf 后端)" \
        "libqt5pdf5 libqt5pdfwidgets5"; then
        pkgs+=(libqt5pdf5 libqt5pdfwidgets5)
    fi

    # -------- KF5WindowSystem Loader --------
    if ask_install "KF5_Loader" \
        "菜单背景模糊效果" \
        "libkf5windowsystem5"; then
        pkgs+=(libkf5windowsystem5)
    fi

    # -------- PulseAudio Loader --------
    if ask_install "Pulse_Loader" \
        "音频采集/播放 (PulseAudio 后端)" \
        "libpulse0"; then
        pkgs+=(libpulse0)
    fi

    # -------- ALSA Loader --------
    if ask_install "Alsa_Loader" \
        "音频采集/播放 (ALSA 后端)" \
        "libasound2"; then
        pkgs+=(libasound2)
    fi

    # -------- Cairo Loader --------
    if ask_install "Cairo_Loader" \
        "SVG 渲染 (Cairo 2D 图形库, Rsvg 后端必需)" \
        "libcairo2"; then
        pkgs+=(libcairo2)
    fi

    # -------- Glib Loader --------
    if ask_install "Glib_Loader" \
        "GLib 基础库 (Rsvg 后端必需)" \
        "libglib2.0-0"; then
        pkgs+=(libglib2.0-0)
    fi

    # -------- Rsvg Loader --------
    if ask_install "Rsvg_Loader" \
        "SVG 渲染 (Rsvg 后端)" \
        "librsvg2-2 libgdk-pixbuf-2.0-0"; then
        pkgs+=(librsvg2-2 libgdk-pixbuf-2.0-0)
    fi

    # -------- Archive Loader --------
    if ask_install "Archive_Loader" \
        "归档文件预览 (zip / tar / 7z 等)" \
        "libarchive13"; then
        pkgs+=(libarchive13)
    fi

    # -------- Poppler Loader --------
    if ask_install "Poppler_Loader" \
        "PDF 渲染 (Poppler 后端)" \
        "libpoppler-cpp0v5"; then
        pkgs+=(libpoppler-cpp0v5)
    fi

    # -------- FFmpeg Loader --------
    echo
    echo -e "${BLUE}>>> Ffmpeg_Loader${NC}"
    echo -e "    提供额外服务: 音视频解码 (视频壁纸 / 音视频预览)"
    echo -e "    需要运行时库: libavformat / libavcodec / libavutil"
    echo -e "                  libswscale / libswresample / libavfilter"
    echo -e "                  (自动检测系统上可用的版本号)"
    if [ -t 0 ]; then
        read -p "    是否安装? [y/N] " ans
        if [[ "$ans" =~ ^[Yy] ]]; then
            local ff_pkgs=()
            local libs=(libavformat libavcodec libavutil libswscale libswresample libavfilter)
            for lib in "${libs[@]}"; do
                local found=""
                for ver in 60 59 58; do
                    if apt-cache show "${lib}${ver}" &>/dev/null; then
                        found="${lib}${ver}"
                        break
                    fi
                done
                if [ -n "$found" ]; then
                    ff_pkgs+=("$found")
                fi
            done
            if [ ${#ff_pkgs[@]} -gt 0 ]; then
                pkgs+=("${ff_pkgs[@]}")
                echo -e "    ${GREEN}已选定: ${ff_pkgs[*]}${NC}"
            else
                echo -e "    ${YELLOW}未找到可用的 FFmpeg 运行时包, 跳过${NC}"
            fi
        fi
    fi

    # -------- Multimedia_Loader 与 Global_Loader 无需额外库 --------
    echo
    echo -e "${BLUE}>>> Multimedia_Loader${NC}"
    echo -e "    组合了 Ffmpeg / Pulse / Alsa 三个 Loader, 无需额外安装"
    echo
    echo -e "${BLUE}>>> Global_Loader${NC}"
    echo -e "    动态加载框架本身, 无需额外安装"

    # -------- 执行安装 --------
    if [ ${#pkgs[@]} -gt 0 ]; then
        echo
        echo -e "${GREEN}================================================================${NC}"
        echo -e "${GREEN}  开始安装所选运行时依赖...${NC}"
        echo -e "${GREEN}================================================================${NC}"
        sudo apt install -y "${pkgs[@]}"
    else
        echo
        echo -e "${YELLOW}未选择任何可选依赖, 跳过。${NC}"
    fi
}

# ========================================================
# 主流程
# ========================================================
main() {
    install_required_deps
    install_loader_deps

    echo
    echo -e "${GREEN}================================================================${NC}"
    echo -e "${GREEN}  运行时依赖处理完毕${NC}"
    echo -e "${GREEN}================================================================${NC}"
}

main