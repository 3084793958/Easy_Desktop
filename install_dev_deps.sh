#!/bin/bash
set -e
# ============================================================
# Easy_Desktop 开发依赖安装
#
# 用法: ./install_dev_deps.sh [选项]
#   --arch=amd64|i386|armhf     目标架构 (默认 amd64)
#   --platform=x11|wayland      目标平台 (默认 x11)
#   --target=linux|windows|both 构建目标 (默认 linux)
#   --win-arch=win64|win32|both Windows 架构 (默认 win64)
#   --win-install=apt|source    MXE 安装方式 (默认 apt)
#                                 apt    = 用 pkg.mxe.cc APT 仓库 (快, Qt 5.15.2)
#                                 source = 从源码编译 (慢, 版本新)
#   --mxe-root=PATH             MXE 目录 (仅 source 模式, 默认 $HOME/mxe)
#   --mxe-codename=CODENAME     手动指定 MXE APT 仓库代号 (默认自动检测)
#
# Windows 构建完成后请把 MXE 的 bin 加入 PATH:
#   export PATH=/usr/lib/mxe/usr/bin:$PATH
# 然后即可运行: ./build_deb.sh --target=windows
# ============================================================

TARGET_ARCH="amd64"
TARGET_PLATFORM="x11"
TARGET_KIND="linux"
WIN_ARCH="win64"
WIN_INSTALL="apt"
MXE_ROOT="${MXE_ROOT:-$HOME/mxe}"
MXE_CODENAME=""

while [[ $# -gt 0 ]]; do
    case "$1" in
        --arch=*)         TARGET_ARCH="${1#--arch=}"; shift ;;
        --platform=*)     TARGET_PLATFORM="${1#--platform=}"; shift ;;
        --target=*)       TARGET_KIND="${1#--target=}"; shift ;;
        --win-arch=*)     WIN_ARCH="${1#--win-arch=}"; shift ;;
        --win-install=*)  WIN_INSTALL="${1#--win-install=}"; shift ;;
        --mxe-root=*)     MXE_ROOT="${1#--mxe-root=}"; shift ;;
        --mxe-codename=*) MXE_CODENAME="${1#--mxe-codename=}"; shift ;;
        -h|--help)        sed -n 's/^# \{0,1\}//p' "$0" | head -18; exit 0 ;;
        *) echo "未知参数: $1"; exit 1 ;;
    esac
done

case "$TARGET_ARCH" in
    amd64|x86_64) TARGET_ARCH="amd64" ;;
    i386|i686|x86) TARGET_ARCH="i386" ;;
    armhf|armv7|armv7l) TARGET_ARCH="armhf" ;;
esac

# ============================================================
# Linux 分支 (保持原样)
# ============================================================
install_linux() {
    echo "=== 安装 Linux 构建依赖 ($TARGET_ARCH/$TARGET_PLATFORM) ==="
    sudo apt update

    local pkgs=(build-essential pkg-config)
    if [[ "$TARGET_ARCH" == "i386" ]]; then
        dpkg --print-foreign-architectures | grep -q "^i386$" || {
            sudo dpkg --add-architecture i386
            sudo apt update
        }
        pkgs+=(gcc-multilib g++-multilib g++-i686-linux-gnu
               qtbase5-dev:i386 qttools5-dev-tools:i386)
    else
        pkgs+=(qtbase5-dev qttools5-dev-tools)
    fi

    if [[ "$TARGET_PLATFORM" == "wayland" ]]; then
        [[ "$TARGET_ARCH" == "i386" ]] \
            && pkgs+=(qtbase5-private-dev:i386 libwayland-dev:i386) \
            || pkgs+=(qtbase5-private-dev libwayland-dev)
    fi

    sudo apt install -y "${pkgs[@]}"

    if [[ "$TARGET_ARCH" == "amd64" && "$TARGET_PLATFORM" != "wayland" ]] && [ -t 0 ]; then
        echo
        read -p "是否安装 DTK 开发包 (仅 dtk 变体需要)? [y/N] " ans
        if [[ "$ans" =~ ^[Yy] ]]; then
            sudo apt install -y libdtkwidget-dev libdtkgui-dev libdtkcore-dev
        else
            echo "跳过 DTK (仅影响 dtk 变体)"
        fi
    fi
}

# ============================================================
# Windows: 自动检测 MXE APT 仓库代号
# ============================================================
detect_mxe_codename() {
    if [ -n "$MXE_CODENAME" ]; then
        echo "$MXE_CODENAME"
        return
    fi
    if [ ! -f /etc/os-release ]; then
        echo ""
        return
    fi
    . /etc/os-release
    case "$ID" in
        deepin)
            # Deepin 20.x 基于 Debian 10 (buster)
            # Deepin 15.x 基于 Debian 9 (stretch) — 但 MXE APT 仓库无此代号
            case "$VERSION_ID" in
                20*) echo "buster" ;;
                *)   echo "buster" ;;
            esac
            ;;
        ubuntu)
            case "$VERSION_ID" in
                14.04) echo "trusty" ;;
                16.04) echo "xenial" ;;
                18.04) echo "bionic" ;;
                20.04) echo "focal" ;;
                *)     echo "" ;;
            esac
            ;;
        debian)
            case "$VERSION_ID" in
                9|9.*)   echo "stretch" ;;
                10|10.*) echo "buster" ;;
                11|11.*) echo "bullseye" ;;
                *)       echo "" ;;
            esac
            ;;
        *) echo "" ;;
    esac
}

# ============================================================
# Windows: APT 仓库安装方式 (推荐, 快速)
# ============================================================
install_windows_apt() {
    echo "=== 通过 APT 仓库安装 MXE ($WIN_ARCH) ==="

    local codename
    codename=$(detect_mxe_codename)
    if [ -z "$codename" ]; then
        echo "错误: 无法自动检测 MXE APT 仓库代号"
        echo "  支持: Deepin 20, Ubuntu 14.04/16.04/18.04/20.04, Debian 9/10/11"
        echo "  可手动指定: ./install_dev_deps.sh --target=windows --mxe-codename=buster"
        exit 1
    fi
    echo ">>> 仓库代号: $codename"

    # 1. 添加 MXE APT 仓库 (若未添加)
    if [[ ! -f /etc/apt/sources.list.d/mxeapt.list ]]; then
        echo ">>> 添加 MXE APT 仓库"
        sudo apt install -y dirmngr
        sudo apt-key adv --keyserver keyserver.ubuntu.com --recv-keys 86B72ED9 2>/dev/null || true
        echo "deb [arch=amd64] https://pkg.mxe.cc/repos/apt $codename main" | \
            sudo tee /etc/apt/sources.list.d/mxeapt.list > /dev/null
        sudo apt update
    else
        echo ">>> MXE APT 仓库已存在"
    fi

    # 2. 组装包名
    #    注意: APT 包名用 x86-64 (中划线), 编译工具名用 x86_64 (下划线)
    local pkgs=()
    case "$WIN_ARCH" in
        win64|both)
            pkgs+=(mxe-x86-64-w64-mingw32.shared-qtbase)
            apt-cache show mxe-x86-64-w64-mingw32.shared-qtwinextras >/dev/null 2>&1 && \
                pkgs+=(mxe-x86-64-w64-mingw32.shared-qtwinextras)
            ;;
    esac
    case "$WIN_ARCH" in
        win32|both)
            pkgs+=(mxe-i686-w64-mingw32.shared-qtbase)
            apt-cache show mxe-i686-w64-mingw32.shared-qtwinextras >/dev/null 2>&1 && \
                pkgs+=(mxe-i686-w64-mingw32.shared-qtwinextras)
            ;;
    esac

    echo ">>> 安装: ${pkgs[*]}"
    echo "    体积约 250MB, 视网络情况可能耗时较长"
    sudo apt install -y "${pkgs[@]}"

    # 3. 验证
    local qmake_paths=()
    [[ "$WIN_ARCH" == "win64" || "$WIN_ARCH" == "both" ]] && \
        qmake_paths+=(/usr/lib/mxe/usr/bin/x86_64-w64-mingw32.shared-qmake-qt5)
    [[ "$WIN_ARCH" == "win32" || "$WIN_ARCH" == "both" ]] && \
        qmake_paths+=(/usr/lib/mxe/usr/bin/i686-w64-mingw32.shared-qmake-qt5)

    local missing=0
    for q in "${qmake_paths[@]}"; do
        if [[ -x "$q" ]]; then
            echo "  OK: $q"
            "$q" --version 2>/dev/null | head -1 | sed 's/^/       /'
        else
            echo "  缺失: $q"
            missing=1
        fi
    done
    [[ "$missing" == "1" ]] && exit 1

    # 4. qtwinextras 状态提示
    local win_prefix="/usr/lib/mxe/usr/x86_64-w64-mingw32.shared/qt5"
    [[ "$WIN_ARCH" == "win32" ]] && win_prefix="/usr/lib/mxe/usr/i686-w64-mingw32.shared/qt5"
    if [[ ! -f "$win_prefix/mkspecs/modules/qt_lib_winextras.pri" ]]; then
        echo
        echo "提示: 当前 MXE 仓库未提供 qtwinextras 模块"
        echo "      build_deb.sh 会自动注释 .pro 里的 QT += winextras"
        echo "      如需启用, 可改用 --win-install=source 从源码编译 (含 qtwinextras)"
    fi

    # 5. PATH 提示
    echo
    echo "=== MXE 就绪: /usr/lib/mxe ==="
    if [[ ":$PATH:" != *":/usr/lib/mxe/usr/bin:"* ]]; then
        echo "请把 MXE 的 bin 加入 PATH:"
        echo "  [当前 shell]"
        echo "    export PATH=/usr/lib/mxe/usr/bin:\$PATH"
        echo "  [永久, 写入 ~/.bashrc]"
        echo "    echo 'export PATH=/usr/lib/mxe/usr/bin:\$PATH' >> ~/.bashrc"
    else
        echo "PATH 中已包含 /usr/lib/mxe/usr/bin"
    fi
    echo
    echo "编译命令:"
    case "$WIN_ARCH" in
        win64|both) echo "  ./build_deb.sh --target=windows --win-arch=win64" ;;
    esac
    case "$WIN_ARCH" in
        win32) echo "  ./build_deb.sh --target=windows --win-arch=win32" ;;
    esac
    echo "提示: build_deb.sh 会自动把 qmake 所在目录加入 PATH"
}

# ============================================================
# Windows: 源码编译 MXE (备用, 慢, 但版本新)
# ============================================================
install_windows_source() {
    echo "=== 通过源码编译安装 MXE ($WIN_ARCH) ==="

    # 源码编译才需要 C++14, 要求 g++ >= 7
    local gcc_ver
    gcc_ver=$(g++ -dumpversion 2>/dev/null | cut -d. -f1 || echo 0)
    if (( gcc_ver < 7 )); then
        echo "错误: g++ 主版本 $gcc_ver < 7, 源码编译 MXE 需要 C++14"
        echo "  Ubuntu 14.04 请运行: ./install_dev_deps_on_ubuntu1404.sh --target=windows"
        echo "  或改用 APT 方式 (无需 g++ 7): ./install_dev_deps.sh --target=windows --win-install=apt"
        exit 1
    fi

    # 宿主机依赖
    echo ">>> 安装 MXE 宿主机依赖..."
    local host_pkgs=(
        autoconf automake autopoint bison bzip2 flex
        g++ g++-multilib gawk gettext git gperf intltool
        libc6-dev-i386 libgdk-pixbuf2.0-dev libltdl-dev
        libssl-dev libtool libtool-bin libxml-parser-perl
        lzip make openssl p7zip-full patch perl pkg-config
        python3 ruby scons sed texinfo unzip wget xz-utils
        cmake zip
    )
    if ! sudo apt install -y "${host_pkgs[@]}" 2>/dev/null; then
        for p in "${host_pkgs[@]}"; do
            sudo apt install -y "$p" 2>/dev/null || echo "    跳过: $p"
        done
    fi

    # 克隆 MXE
    if [[ ! -d "$MXE_ROOT" ]]; then
        if [[ -w "$(dirname "$MXE_ROOT")" ]]; then
            git clone --depth 1 https://github.com/mxe/mxe.git "$MXE_ROOT"
        else
            echo "错误: $(dirname "$MXE_ROOT") 不可写"
            echo "  改用: ./install_dev_deps.sh --target=windows --mxe-root=\$HOME/mxe"
            exit 1
        fi
    elif [[ ! -f "$MXE_ROOT/Makefile" ]]; then
        echo "错误: $MXE_ROOT 存在但不是 MXE 仓库"
        exit 1
    fi

    # 决定 targets
    local targets=""
    case "$WIN_ARCH" in
        win64) targets="x86_64-w64-mingw32.shared" ;;
        win32) targets="i686-w64-mingw32.shared" ;;
        both)  targets="x86_64-w64-mingw32.shared i686-w64-mingw32.shared" ;;
        *) echo "未知 Windows 架构: $WIN_ARCH"; exit 1 ;;
    esac

    # 检测缺失模块
    local qmake_paths=() need_qtbase=0 need_winextras=0
    [[ "$WIN_ARCH" == "win64" || "$WIN_ARCH" == "both" ]] && \
        qmake_paths+=("$MXE_ROOT/usr/bin/x86_64-w64-mingw32.shared-qmake-qt5")
    [[ "$WIN_ARCH" == "win32" || "$WIN_ARCH" == "both" ]] && \
        qmake_paths+=("$MXE_ROOT/usr/bin/i686-w64-mingw32.shared-qmake-qt5")

    for q in "${qmake_paths[@]}"; do
        if [[ ! -x "$q" ]]; then
            need_qtbase=1; need_winextras=1
        else
            local prefix
            prefix=$("$q" -query QT_INSTALL_PREFIX 2>/dev/null)
            if [[ -z "$prefix" || ! -f "$prefix/mkspecs/modules/qt_lib_winextras.pri" ]]; then
                need_winextras=1
            fi
        fi
    done

    local modules=()
    [[ "$need_qtbase" == "1" ]]   && modules+=("qtbase")
    [[ "$need_winextras" == "1" ]] && modules+=("qtwinextras")

    if [[ ${#modules[@]} -gt 0 ]]; then
        echo ">>> 构建: ${modules[*]}"
        echo "    qtbase 约 30-60 分钟, qtwinextras 约 5-15 分钟"
        local make_args=(-j "$(nproc)" "MXE_TARGETS=$targets" "${modules[@]}")
        if [[ -w "$MXE_ROOT" ]]; then
            (cd "$MXE_ROOT" && make "${make_args[@]}")
        else
            (cd "$MXE_ROOT" && sudo make "${make_args[@]}")
        fi
    else
        echo ">>> MXE Qt5 + qtwinextras 均已就绪"
    fi

    # 验证
    local missing=0
    for q in "${qmake_paths[@]}"; do
        [[ -x "$q" ]] && echo "  OK: $q" || { echo "  缺失: $q"; missing=1; }
    done
    [[ "$missing" == "1" ]] && exit 1

    echo
    echo "=== MXE 就绪: $MXE_ROOT ==="
    if [[ ":$PATH:" != *":$MXE_ROOT/usr/bin:"* ]]; then
        echo "请执行:"
        echo "  export PATH=$MXE_ROOT/usr/bin:\$PATH"
    fi
}

case "$TARGET_KIND" in
    linux)   install_linux ;;
    windows)
        case "$WIN_INSTALL" in
            apt)    install_windows_apt ;;
            source) install_windows_source ;;
            *) echo "未知安装方式: $WIN_INSTALL (可选: apt, source)"; exit 1 ;;
        esac
        ;;
    both)
        install_linux
        case "$WIN_INSTALL" in
            apt)    install_windows_apt ;;
            source) install_windows_source ;;
            *) echo "未知安装方式: $WIN_INSTALL (可选: apt, source)"; exit 1 ;;
        esac
        ;;
    *) echo "未知构建目标: $TARGET_KIND"; exit 1 ;;
esac

echo "=== 完成 ==="