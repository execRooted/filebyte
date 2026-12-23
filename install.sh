#!/bin/bash

set -e
SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

if [ -z "$TERM" ]; then
    export TERM=xterm
fi

clear
echo -e "\033[34mfilebyte installer\033[0m"
echo -e "\033[34m==================\033[0m"
echo -e "\033[34mby execRooted\033[0m"
echo ""

if [ "$EUID" -ne 0 ]; then
    echo -e "\033[0;31m[ERROR]\033[0m This installer must be run as root."
    echo -e "\033[1;33m[INFO]\033[0m Please run: sudo $0"
    exit 1
fi

detect_distro() {
    if [ -f /etc/os-release ]; then
        . /etc/os-release
        echo "$ID"
    elif [ -f /etc/debian_version ]; then
        echo "debian"
    elif [ -f /etc/redhat-release ]; then
        echo "rhel"
    else
        echo "unknown"
    fi
}

install_build_deps() {
    local distro=$(detect_distro)
    echo -e "\033[1;33m[INFO]\033[0m Detected distribution: $distro"
    case "$distro" in
        ubuntu|debian|linuxmint|pop)
            echo -e "\033[1;33m[INFO]\033[0m Installing build dependencies for Debian/Ubuntu..."
            if ! apt update; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to update package list."
                exit 1
            fi
            if ! apt install -y build-essential pkg-config libssl-dev; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install build dependencies."
                exit 1
            fi
            ;;
        arch|manjaro|endeavouros)
            echo -e "\033[1;33m[INFO]\033[0m Installing build dependencies for Arch Linux..."
            if ! pacman -S --noconfirm base-devel pkg-config openssl; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install build dependencies."
                exit 1
            fi
            ;;
        fedora)
            echo -e "\033[1;33m[INFO]\033[0m Installing build dependencies for Fedora..."
            if command -v dnf5 >/dev/null 2>&1; then
                if ! dnf5 install -y @development-tools gcc gcc-c++ make pkg-config openssl-devel; then
                    echo -e "\033[0;31m[ERROR]\033[0m Failed to install Development Tools."
                    exit 1
                fi
            elif command -v dnf >/dev/null 2>&1; then
                if ! dnf group install -y "Development Tools"; then
                    echo -e "\033[0;31m[ERROR]\033[0m Failed to install Development Tools."
                    exit 1
                fi
                if ! dnf install -y pkg-config openssl-devel; then
                    echo -e "\033[0;31m[ERROR]\033[0m Failed to install additional dependencies."
                    exit 1
                fi
            else
                if ! yum groupinstall -y "Development Tools"; then
                    echo -e "\033[0;31m[ERROR]\033[0m Failed to install Development Tools."
                    exit 1
                fi
                if ! yum install -y pkgconfig openssl-devel; then
                    echo -e "\033[0;31m[ERROR]\033[0m Failed to install additional dependencies."
                    exit 1
                fi
            fi
            ;;
        centos|rhel|almalinux|rocky)
            echo -e "\033[1;33m[INFO]\033[0m Installing build dependencies for CentOS/RHEL..."
            if ! yum groupinstall -y "Development Tools"; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install Development Tools."
                exit 1
            fi
            if ! yum install -y pkgconfig openssl-devel; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install additional dependencies."
                exit 1
            fi
            ;;
        opensuse|sles)
            echo -e "\033[1;33m[INFO]\033[0m Installing build dependencies for openSUSE..."
            if ! zypper install -y -t pattern devel_basis; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install devel_basis pattern."
                exit 1
            fi
            if ! zypper install -y pkg-config libopenssl-devel; then
                echo -e "\033[0;31m[ERROR]\033[0m Failed to install additional dependencies."
                exit 1
            fi
            ;;
        *)
            echo -e "\033[1;33m[WARNING]\033[0m Unknown distribution. Please install build tools manually (build-essential or equivalent, pkg-config, libssl-dev)."
            echo -e "\033[1;33m[INFO]\033[0m Continuing with installation..."
            ;;
    esac
}

install_build_deps

install_rust() {
    local distro=$(detect_distro)
    echo -e "\033[1;33m[INFO]\033[0m Installing Rust..."
    case "$distro" in
        ubuntu|debian|linuxmint|pop)
            if apt install -y rustc cargo; then
                echo -e "\033[36m[SUCCESS]\033[0m Rust installed via apt."
                return 0
            else
                echo -e "\033[1;33m[INFO]\033[0m apt installation failed, falling back to rustup."
            fi
            ;;
        arch|manjaro|endeavouros)
            if pacman -S --noconfirm rust; then
                echo -e "\033[36m[SUCCESS]\033[0m Rust installed via pacman."
                return 0
            else
                echo -e "\033[1;33m[INFO]\033[0m pacman installation failed, falling back to rustup."
            fi
            ;;
        fedora)
            if dnf install -y rust cargo; then
                echo -e "\033[36m[SUCCESS]\033[0m Rust installed via dnf."
                return 0
            else
                echo -e "\033[1;33m[INFO]\033[0m dnf installation failed, falling back to rustup."
            fi
            ;;
        centos|rhel|almalinux|rocky)
            if yum install -y rust cargo; then
                echo -e "\033[36m[SUCCESS]\033[0m Rust installed via yum."
                return 0
            else
                echo -e "\033[1;33m[INFO]\033[0m yum installation failed, falling back to rustup."
            fi
            ;;
        opensuse|sles)
            if zypper install -y rust cargo; then
                echo -e "\033[36m[SUCCESS]\033[0m Rust installed via zypper."
                return 0
            else
                echo -e "\033[1;33m[INFO]\033[0m zypper installation failed, falling back to rustup."
            fi
            ;;
    esac
    echo -e "\033[1;33m[INFO]\033[0m Installing Rust via rustup..."
    if ! curl --proto '=https' --tlsv1.2 -sSf https://sh.rustup.rs | sh -s -- -y; then
        echo -e "\033[0;31m[ERROR]\033[0m Failed to install Rust via rustup."
        exit 1
    fi
    export PATH="$HOME/.cargo/bin:$PATH"
}

if ! command -v cargo &> /dev/null; then
    install_rust
else
    echo -e "\033[1;33m[INFO]\033[0m Rust is already installed."
fi

echo -e "\033[1;33m[INFO]\033[0m Building filebyte..."
if ! cargo build --release; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to build filebyte."
    exit 1
fi

echo -e "\033[1;33m[INFO]\033[0m Building logo animation..."
if ! command -v g++ >/dev/null 2>&1; then
    echo -e "\033[0;31m[ERROR]\033[0m g++ is required to build the logo animation."
    exit 1
fi
if ! g++ -O2 -std=c++17 "$SCRIPT_DIR/assets/show_logo/logo_anim.cpp" -o "$SCRIPT_DIR/target/release/filebyte-logo"; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to build logo animation."
    exit 1
fi

echo -e "\033[1;33m[INFO]\033[0m Installing filebyte to /usr/local/bin..."
if ! cp target/release/filebyte /usr/local/bin/filebyte; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to install filebyte."
    exit 1
fi
if ! cp target/release/fbt /usr/local/bin/fbt; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to install fbt."
    exit 1
fi
if ! install -m 755 target/release/filebyte-logo /usr/local/bin/filebyte-logo; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to install logo animation."
    exit 1
fi

# Install web interface
echo -e "\033[36m[INFO]\033[0m Installing web interface..."
mkdir -p /usr/local/share/filebyte/web/css /usr/local/share/filebyte/web/js
if [ -d "$SCRIPT_DIR/web" ]; then
    cp -r "$SCRIPT_DIR/web"/* /usr/local/share/filebyte/web/ 2>/dev/null || true
    echo -e "\033[36m[INFO]\033[0m Web interface copied from script directory."
elif [ -d "./web" ]; then
    cp -r ./web/* /usr/local/share/filebyte/web/ 2>/dev/null || true
    echo -e "\033[36m[INFO]\033[0m Web interface copied from current directory."
fi

if ! chmod +x /usr/local/bin/filebyte /usr/local/bin/fbt; then
    echo -e "\033[0;31m[ERROR]\033[0m Failed to make binaries executable."
    exit 1
fi

echo -e "\033[36m[SUCCESS]\033[0m Installation complete!"
echo -e "\033[1;33m[INFO]\033[0m You can now run 'filebyte' or 'fbt' from anywhere."
echo -e "\033[1;33m[USAGE]\033[0m To run the tool, simply type: filebyte"
echo -e "\033[1;33m[USAGE]\033[0m For help run: filebyte -h"
echo ""

# Language selection
echo -e "\033[1;33m[INFO]\033[0m Setting up language preferences..."

run_as_user() {
    if [ -n "$SUDO_USER" ]; then
        sudo -u "$SUDO_USER" "$@"
    else
        "$@"
    fi
}

if [ -t 0 ]; then
    echo -e "\033[1;33m[INFO]\033[0m Select your preferred language for filebyte."
    run_as_user /usr/local/bin/filebyte --language
else
    echo -e "\033[1;33m[INFO]\033[0m Non-interactive mode detected. Defaulting to English."
    echo -e "\033[1;33m[INFO]\033[0m Run 'filebyte --language' later to change your language."
    run_as_user /usr/local/bin/filebyte --language english
fi
