#!/usr/bin/env bash
# Build Live from the official Windows Suite download. Run as the desktop user.
set -euo pipefail
die() { echo "live-suite: $*" >&2; exit 1; }
[[ $# == 1 || $# == 2 ]] || die 'usage: bash tools/live-suite.sh INSTALLER.zip|INSTALLER.exe [NEW_DIRECTORY]'
[[ $(uname -sm) == 'Linux x86_64' ]] || die 'requires x86-64 Linux'
[[ -f $1 && -r $1 ]] || die "cannot read $1"
for cmd in git gcc make ld objcopy readelf curl sha256sum tar cabextract realpath; do
    command -v "$cmd" >/dev/null || die "missing command: $cmd"
done
root=$(realpath "$(dirname "$0")/..")
input=$(realpath "$1")
# Live's indexer skips the Core Library under hidden directories.
dest=${2:-$HOME/live-12-suite}
[[ ! -e $dest && ! -L $dest ]] || die "destination already exists: $dest"
mkdir -p -- "$(dirname "$dest")"
dest=$(realpath -m -- "$dest")
work=$(mktemp -d "$(dirname "$dest")/.live-build.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
cd "$work"
name='Ableton Live 12 Suite Installer'
case ${input,,} in
    *.zip)
        command -v unzip >/dev/null || die 'install unzip first'
        unzip -q "$input" "$name.exe" "$name-*.bin" -d media
        input=$work/media/$name.exe ;;
    *.exe) ;;
    *) die 'use the original ZIP, or the installer EXE with its BIN files beside it' ;;
esac
[[ -f ${input%.*}-1.bin ]] || die 'missing installer BIN files'

echo 'Preparing the patched runtime...'
bash "$root/tools/prepare-runtime.sh" "$work/src"

# The stock innoextract 1.9 cannot read this installer. Pin the extractor and
# DXVK and verify both downloads before executing or unpacking either one.
curl -fsSL --proto '=https' --retry 2 -o innoextract \
    https://raw.githubusercontent.com/velkajelka/linux-native-ableton/3591ecafe3c30e29f935cd5544778c2590bd4982/tools/bundled/innoextract
curl -fsSL --proto '=https' --retry 2 -o dxvk.tar.gz \
    https://github.com/doitsujin/dxvk/releases/download/v3.2.1/dxvk-3.2.1.tar.gz
sha256sum -c <<'HASHES'
b0d2b67fe7e63c07cc22813fdb03095a1ec621784a3debdbb27c7ce5f28c7c91  innoextract
18798917339c189a6b310f7f72a52fb85bbffc3b2c947b7934b5d271e522405c  dxvk.tar.gz
HASHES
chmod +x innoextract
echo 'Extracting Live, its library and the Microsoft runtime...'
./innoextract -q -s -I /app/Program -I /app/Resources -I /app/Redist/vc_redist.exe "$input"
tar -xzf dxvk.tar.gz --strip-components=2 -C app/Program dxvk-3.2.1/x64/{d3d11,dxgi}.dll
cabextract -q -F 'a*' app/Redist/vc_redist.exe
for cab in a[0-9]*; do
    if cabextract -l "$cab" 2>/dev/null | grep 'msvcp140.dll_amd64' >/dev/null; then
        cabextract -q -F 'msvcp*.dll_amd64' "$cab"
        break
    fi
done
for dll in msvcp140.dll msvcp140_1.dll; do
    [[ -f ${dll}_amd64 ]] || die "installer does not contain $dll"
    mv "${dll}_amd64" "app/Program/$dll"
done
mv app/Redist extracted-redist
echo 'Building the x86-64 relinker and runtime...'
make -s -C "$work/src" -j"$(nproc)" BUILD="$work/build" "$work/build/anywin" "$work/build/libanywin.o"
cd app/Program
max=../Resources/Max/resources
args=()
for dll in ../Resources/Devices/Pc/*_64.dll "$max"/{externals,jsextensions}/*/*.mxe64 \
           "$max"/packages/maxforlive-elements/externals/*.mxe64 \
           "$max"/extensions/{max/sqlite,m4l/live.guilib}.mxe64; do
    args+=(--bundle "$dll")
done
for exe in ../Resources/Extensions/{Index,AddOns,PluginScanner}/*.exe \
           '../Resources/Extensions/WebConnector/Ableton Web Connector.exe'; do
    args+=(--program "$exe")
done
# The indexer also needs the main program's DLL search path for soxr.dll.
"$work/build/anywin" --compact --bundle msvcp140.dll --dll-path . \
    --dll-path "$max/support" --bundle "$max/support/patcher.dll" --bundle "$max/support/MaxPlug.dll" "${args[@]}" \
    'Ableton Live 12 Suite.exe' -o Live 2>../relink.log || { tail -20 ../relink.log >&2; exit 1; }
tail -1 ../relink.log
# Older x86-64 kernels reject ELF64 program header tables larger than one page.
headers=$(LC_ALL=C readelf -h Live | awk '/Number of program headers:/ {print $NF}')
(( headers > 0 && headers * 56 <= 4096 )) || die "unsupported ELF header count: $headers"
cd ..
cat >live <<'LAUNCH'
#!/usr/bin/env bash
set -eu
# Resolve Linux filenames before changing directory. AnyWin maps / to Z:\.
args=()
for arg in "$@"; do
    if [[ -f $arg ]]; then
        arg=$(realpath -- "$arg")
        arg="Z:${arg//\//\\}"
    fi
    args+=("$arg")
done
cd "$(dirname "$(realpath "$0")")/Program"
export ANYWIN_MENUBAR_HEIGHT=24
exec ./Live "${args[@]}"
LAUNCH
chmod +x live
cd "$work"
mv -T --no-clobber app "$dest"
[[ ! -e app ]] || die "destination now exists: $dest"
printf 'Start Live: %q\n' "$dest/live"
