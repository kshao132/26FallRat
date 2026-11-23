#!/bin/bash
set -euo pipefail

action=${1:-Build}
case "$action" in
    Build|Flash|List) ;;
    *) echo "Usage: $0 [Build|Flash|List]" >&2; exit 2 ;;
esac

cd "$(dirname "$0")/.."

cube=${CUBE_CLI:-$(command -v cube || true)}
if [[ -z "$cube" ]]; then
    shopt -s nullglob
    for candidate in "$HOME"/.vscode/extensions/stmicroelectronics.stm32cube-ide-core-*/resources/binaries/darwin/*/cube; do
        if [[ -x "$candidate" && ( -z "$cube" || "$candidate" -nt "$cube" ) ]]; then
            cube=$candidate
        fi
    done
fi
if [[ -z "$cube" ]]; then
    echo "Install STM32CubeIDE for Visual Studio Code or set CUBE_CLI to the Cube CLI path." >&2
    exit 1
fi

if [[ "$action" == List ]]; then
    exec "$cube" programmer -l usb
fi

if ! command -v starm-clang >/dev/null; then
    bundle_root=${CUBE_BUNDLE_PATH:-"$HOME/Library/Application Support/stm32cube/bundles"}
    compiler=
    shopt -s nullglob
    for candidate in "$bundle_root"/st-arm-clang/*/bin/starm-clang; do
        if [[ -x "$candidate" && ( -z "$compiler" || "$candidate" -nt "$compiler" ) ]]; then
            compiler=$candidate
        fi
    done
    if [[ -z "$compiler" ]]; then
        echo "Install the ST Arm Clang toolchain in STM32CubeIDE or add starm-clang to PATH." >&2
        exit 1
    fi
    export PATH="${compiler%/*}:$PATH"
fi

preset=macos-clang-debug
"$cube" cmake --preset "$preset"
"$cube" cmake --build --preset "$preset"

if [[ "$action" == Flash ]]; then
    "$cube" programmer -c port=USB1 -w "build/$preset/26Fall_Rat.elf" -v -g
fi
