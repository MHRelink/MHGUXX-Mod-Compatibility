#!/usr/bin/env bash
# Run the plugin on a private launcher copy. No game/login, network or host prefix.
set -euo pipefail
tool=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$tool/../.." && pwd)
if [[ $# != 2 ]]; then
    echo "Usage: $0 CLIENT_DIRECTORY NEW_OUTPUT_DIRECTORY" >&2
    exit 2
fi
src=$(realpath "$1")/mhf-launcher.exe
out=$(realpath -m "$2")
: "${WINE_SDK:=$HOME/.local/opt/wine-11.0-amd64-wow64}"
: "${DUMP_DECODED:=$root/local/逍遥服/bin/dump_decoded}"
if [[ ! -x "$DUMP_DECODED" || ! -x "$WINE_SDK/bin/wine" ]]; then
    echo 'Set DUMP_DECODED (mhfz-resource example) and WINE_SDK (Wine with WoW64).' >&2
    exit 1
fi
if [[ -e "$out" || -L "$out" ]]; then echo "Output exists: $out" >&2; exit 1; fi
if [[ $(sha256sum "$src" | cut -d' ' -f1) != a201ebdc36790852b24abac20982b32e1ff7459394c2e1598f628697b768e03d ]]; then
    echo 'The launcher differs from the tested 32-bit v2 host.' >&2; exit 1
fi
mkdir -p "$(dirname "$out")"
tmp=$(mktemp -d "$(dirname "$out")/.fz-read.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/client/dat" "$tmp/result"
cp --reflink=auto "$src" "$tmp/client/"
cp -R "$tool/mods" "$tool/extract.toml" "$tmp/client/"
args=()
for x in /usr /bin /lib /lib64 /sbin /etc; do
    [[ ! -e "$x" ]] || args+=(--ro-bind "$x" "$x")
done
timeout 90 bwrap --unshare-all --die-with-parent --new-session --clearenv "${args[@]}" \
    --proc /proc --dev /dev --tmpfs /tmp --tmpfs /run --tmpfs /sandbox-home \
    --ro-bind "$WINE_SDK" /opt/wine --bind "$tmp/client" /client --chdir /client \
    --setenv PATH /opt/wine/bin:/usr/bin:/bin --setenv HOME /sandbox-home --setenv USER export \
    --setenv LANG C.UTF-8 --setenv WINEDEBUG -all --setenv WINEPREFIX /sandbox-home/prefix \
    --setenv WINEDLLOVERRIDES 'mscoree,mshtml=;winemenubuilder.exe=d' \
    bash -ec 'wine mhf-launcher.exe -c extract.toml --list-mods
              wine mhf-launcher.exe -c extract.toml'
cd "$tmp/result"
mv ../client/item-export original
"$DUMP_DECODED" original/*.bin
mv research/dat-plain plain
rmdir research
python3 -B "$tool/decode_dat.py" --dat plain/mhfdat.bin --pac plain/mhfpac.bin --out decoded
python3 -B "$tool/scan_pac_text.py" --input plain/mhfpac.bin \
    --json decoded/mhfpac_all_strings_heuristic.json --text decoded/mhfpac_all_strings_heuristic.txt
if python3 -c "import opencc" 2>/dev/null; then
    python3 -B "$tool/simplify_names.py" --input decoded/物品名称表.json --output decoded/物品名称表_简体.txt
fi
python3 -B "$tool/catalog.py" --root . --client "$(dirname "$src")"
mv -T --no-clobber "$tmp/result" "$out"
[[ ! -d "$tmp/result" ]]
echo "Verified export: $out"
