#!/bin/bash
set -eu
cd "$(dirname "$0")"
test -x build/glas || ./setup.sh
dir="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$dir"
cat > "$dir/glas.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Глас
GenericName=Голосовой ввод
Comment=Локальная диктовка с TinyASR
Exec="$PWD/build/glas"
Icon=$PWD/glas.svg
Terminal=false
Categories=AudioVideo;Audio;
Keywords=Glas;Voice;TinyASR;Речь;Диктовка;
DESKTOP
