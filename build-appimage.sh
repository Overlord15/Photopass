#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$(readlink -f "$0")")"

APP=Photopass
VERSION=1.0

# ---- build settings ----
export NO_STRIP=1
export APPIMAGE_EXTRACT_AND_RUN=1
export QMAKE="$(command -v qmake6 || true)"
export EXTRA_PLATFORM_PLUGINS="libqwayland.so"
export EXTRA_QT_MODULES="svg;waylandcompositor"
export LINUXDEPLOY_OUTPUT_VERSION="$VERSION"

# update info for Gear Lever / AppImageUpdate (uses your GitHub repo)
repo=$(git remote get-url origin 2>/dev/null | sed -E 's#.*github\.com[:/]##; s#\.git$##' || true)
repo="${GITHUB_REPOSITORY:-$repo}"
if [[ "$repo" == */* ]]; then
    export LDAI_UPDATE_INFORMATION="gh-releases-zsync|${repo%/*}|${repo#*/}|latest|$APP-*x86_64.AppImage.zsync"
fi

# ---- install missing packages (Arch) ----
if [ -z "${CI:-}" ] && command -v pacman &>/dev/null; then
    pkgs=(zsync cmake gcc make wget qt6-base qt6-svg qt6-wayland jxrlib)
    if ! pacman -Q "${pkgs[@]}" &>/dev/null; then
        sudo pacman -S --needed "${pkgs[@]}"
    fi
fi

# ---- logo: Photopass.svg in the project root ----
if [ ! -f "$APP.svg" ]; then
    echo "WARNING: $APP.svg not found - creating a placeholder. Replace it with your logo."
    cat > "$APP.svg" <<'SVG'
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 128 128">
  <rect width="128" height="128" rx="24" fill="#2b6cb0"/>
  <rect x="34" y="24" width="60" height="80" rx="6" fill="#fff"/>
  <circle cx="64" cy="54" r="14" fill="#2b6cb0"/>
  <path d="M40 98c0-15 11-24 24-24s24 9 24 24z" fill="#2b6cb0"/>
</svg>
SVG
fi

# ---- download packaging tools once ----
for tool in linuxdeploy linuxdeploy-plugin-qt; do
    file="$tool-x86_64.AppImage"
    [ -f "$file" ] || { wget -O "$file.part" "https://github.com/linuxdeploy/$tool/releases/download/continuous/$file" && mv "$file.part" "$file"; }
    chmod +x "$file"
done

# ---- clean previous builds ----
rm -rf AppDir build-appimage squashfs-root "$APP"-*.AppImage "$APP"-*.AppImage.zsync

# ---- build and install into AppDir ----
cmake -S . -B build-appimage -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build-appimage -j"$(nproc)"
DESTDIR="$PWD/AppDir" cmake --install build-appimage

# ---- package ----
./linuxdeploy-x86_64.AppImage --appdir AppDir --plugin qt --output appimage
echo "Done: ./$APP-$VERSION-x86_64.AppImage"

# ---- clean normal build ----
rm -rf build
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j"$(nproc)"
echo "Done: ./build/$APP"

# ---- install launcher and icon for this user (skipped in CI) ----
if [ -z "${CI:-}" ]; then
    mkdir -p ~/.local/share/applications ~/.local/share/icons/hicolor/scalable/apps
    cp "$APP.svg" ~/.local/share/icons/hicolor/scalable/apps/
    sed -e "s|^Exec=.*|Exec=\"$PWD/$APP-$VERSION-x86_64.AppImage\"|" \
        -e "s|^Icon=.*|Icon=$PWD/$APP.svg|" \
        "$APP.desktop" > ~/.local/share/applications/"$APP.desktop"
    update-desktop-database ~/.local/share/applications &>/dev/null || true
    kbuildsycoca6 &>/dev/null || true
fi
