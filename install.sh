#!/usr/bin/env bash
# install.sh: builds FRG Hub and installs it for you only (no sudo). Run it again after a git pull to update.
# install.sh --uninstall: removes it. The course folder, your progress and projects stay.
set -euo pipefail
here=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
data=${XDG_DATA_HOME:-$HOME/.local/share} config=${XDG_CONFIG_HOME:-$HOME/.config}
program=$HOME/.local/bin/frg-hub
entry=$data/applications/frg-hub.desktop
icon=$data/icons/hicolor/128x128/apps/frg-hub.png

case "${1:-}" in
    '') ;;
    --uninstall)
        rm -f -- "$program" "$entry" "$icon"
        echo "FRG Hub is removed. Your course folder, progress and projects are untouched."
        echo "Its settings are still in $config/org.frg.hub and $data/org.frg.hub: delete them if you want."
        exit ;;
    *) echo "usage: ./install.sh [--uninstall]" >&2; exit 2 ;;
esac

[[ -d $HOME/.cargo/bin ]] && PATH=$PATH:$HOME/.cargo/bin   # rustup's folder, before a new terminal has it on PATH
missing=0
need() { echo "Missing: $1" >&2; missing=1; }
command -v cc >/dev/null || need "a C compiler. Step 1 of course/docs/LINUX-SETUP.md installs it."
command -v cargo >/dev/null || need "Rust. Install it from https://rustup.rs"
if ! command -v pkg-config >/dev/null || ! pkg-config --exists webkit2gtk-4.1; then
    need "WebKitGTK 4.1. Install it with the line for your system:
    Arch, CachyOS   sudo pacman -S --needed pkgconf webkit2gtk-4.1
    Ubuntu, Debian  sudo apt install pkg-config libwebkit2gtk-4.1-dev
    Fedora          sudo dnf install pkgconf-pkg-config webkit2gtk4.1-devel"
fi
if ((missing)); then echo "Then run ./install.sh again." >&2; exit 1; fi

echo "Building FRG Hub. The first time, this downloads its Rust libraries and takes a few minutes."
build=$here/hub/src-tauri/target/install   # its own folder, removed at the end: the libraries' build is over 1 GB
trap 'rm -rf -- "$build"' EXIT
cargo build --release --locked --manifest-path "$here/hub/src-tauri/Cargo.toml" --target-dir "$build"

install -Dm755 "$build/release/frg-hub" "$program"
install -Dm644 "$here/hub/src-tauri/icons/128x128.png" "$icon"
mkdir -p "$(dirname "$entry")"
cat > "$entry" <<END
[Desktop Entry]
Type=Application
Name=FRG Hub
Comment=Take the FRG course: lessons, checks and progress
Exec="$program"
Icon=frg-hub
Terminal=false
Categories=Education;
StartupWMClass=frg-hub
END

# The first install names this copy's course folder, so the Hub need not ask. A folder you chose stays.
if [[ ! -e $config/org.frg.hub/settings.json ]]; then
    course=$here/course; course=${course//\\/\\\\}; course=${course//\"/\\\"}
    mkdir -p "$config/org.frg.hub"
    printf '{\n  "course": "%s"\n}\n' "$course" > "$config/org.frg.hub/settings.json"
fi

echo "Done. Open FRG Hub from your app menu, or run $program"
