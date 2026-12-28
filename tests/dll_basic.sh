#!/bin/bash
# Embedded DLLs (runtime/modules.c, contract runtime/modtab.h). A MinGW foo.dll imports bar.dll
# statically; it exports by name, by ordinal (.def @7 and NONAME @9), and forwards to bar.bar_value
# and kernel32.Sleep. Three exes:
#  (a) static import of foo.dll: DllMain order at process start, a THREAD_ATTACH with CreateThread,
#      DisableThreadLibraryCalls in bar, PROCESS_DETACH at exit in reverse order;
#  (b) LoadLibraryA("foo.dll") with a literal name: by name, by ordinal, forwarder, GetModuleHandle,
#      GetProcAddress miss (127), FreeLibrary detaching foo and then bar;
#  (c) the name is computed at run time: works only when bundled (--bundle foo.dll); without the
#      bundle LoadLibrary returns NULL with 126, and ANYWIN_STRICT=1 logs the name.
# Usage: tests/dll_basic.sh [build-dir]     exit 0 PASS, 77 SKIP (no mingw), else FAIL
set -u
root=$(cd "$(dirname "$0")/.." && pwd)
build=${1:-$root/build}
case $build in /*) ;; *) build=$PWD/$build ;; esac
bin=$build/anywin
rt=$build/libanywin.o
status=0

if ! command -v x86_64-w64-mingw32-gcc >/dev/null 2>&1; then echo "dll_basic: SKIP (no mingw)" >&2; exit 77; fi
if [ ! -x "$bin" ] || [ ! -f "$rt" ]; then echo "dll_basic: run make first" >&2; exit 2; fi

work=$build/dll_basic
rm -rf "$work"
mkdir -p "$work"
src=$root/tests
mingw() { x86_64-w64-mingw32-gcc -O1 "$@"; }

check() { # name, status (0 = pass)
    if [ "$2" = 0 ]; then echo "PASS $1"; else echo "FAIL $1"; status=1; fi
}
same() { # name, expected-file, actual-file
    diff -u "$2" "$3" >"$3.diff" 2>&1
    check "$1" $?
}
relink() { # exe out [extra relink flags...]
    local exe=$1 out=$2
    shift 2
    "$bin" "$exe" -o "$out" -r "$rt" --dll-path "$work" "$@" >"$out.relink.log" 2>&1
}

# ---- build the DLLs and the exes (MinGW) ----------------------------------------------------
mingw -shared -o "$work/bar.dll" "$src/dll_basic_bar.c" -Wl,--out-implib,"$work/libbar.a" \
    || { echo "dll_basic: mingw failed (bar.dll)"; exit 1; }
mingw -shared -o "$work/foo.dll" "$src/dll_basic_foo.c" "$src/dll_basic_foo.def" -L"$work" -lbar \
    -Wl,--out-implib,"$work/libfoo.a" || { echo "dll_basic: mingw failed (foo.dll)"; exit 1; }
mingw -o "$work/exe_static.exe" "$src/dll_basic_static.c" -L"$work" -lfoo || { echo "dll_basic: mingw failed (static)"; exit 1; }
mingw -o "$work/exe_dyn.exe" "$src/dll_basic_dyn.c" || { echo "dll_basic: mingw failed (dyn)"; exit 1; }
mingw -o "$work/exe_name.exe" "$src/dll_basic_name.c" || { echo "dll_basic: mingw failed (name)"; exit 1; }

# ---- (a) static import --------------------------------------------------------------------
cat >"$work/static.want" <<'EOT'
bar ATTACH reserved=1
foo ATTACH reserved=1
main start
foo THREAD_ATTACH
worker
foo THREAD_DETACH
add=5 uses_bar=43 fwd=42
main end
foo DETACH reserved=1
bar DETACH reserved=1
EOT
relink "$work/exe_static.exe" "$work/static" || { echo "dll_basic: relink (static) failed, see $work/static.relink.log"; exit 1; }
"$work/static" >"$work/static.out" 2>"$work/static.err"; rc=$?
same "static: DllMain order, thread notifications, detach at exit" "$work/static.want" "$work/static.out"
check "static: exit code 0" "$([ $rc = 0 ]; echo $?)"

# ---- (b) LoadLibraryA with a literal name ------------------------------------------------------
cat >"$work/dyn.want" <<'EOT'
bar ATTACH reserved=0
foo ATTACH reserved=0
load=1
by-name add=5
by-ordinal 7=700
by-ordinal 9=900
forwarded=42
handle by name=1
file=foo.dll
handle by address=1
forwarded to system=1
missing proc=1 err=127
foo DETACH reserved=0
bar DETACH reserved=0
free=1
main end
EOT
relink "$work/exe_dyn.exe" "$work/dyn" || { echo "dll_basic: relink (dyn) failed, see $work/dyn.relink.log"; exit 1; }
"$work/dyn" >"$work/dyn.out" 2>"$work/dyn.err"; rc=$?
same "dynamic: LoadLibrary/GetProcAddress/forwarders/FreeLibrary" "$work/dyn.want" "$work/dyn.out"
check "dynamic: exit code 0" "$([ $rc = 0 ]; echo $?)"

# ---- (c) computed name: bundled vs not ----------------------------------------------------------
check "computed name: \"foo.dll\" is not a literal in the exe" \
    "$(! grep -aq 'foo\.dll' "$work/exe_name.exe"; echo $?)"

cat >"$work/name.want" <<'EOT'
bar ATTACH reserved=0
foo ATTACH reserved=0
computed add=5
foo DETACH reserved=1
bar DETACH reserved=1
EOT
relink "$work/exe_name.exe" "$work/name" --bundle foo.dll || { echo "dll_basic: relink (name) failed, see $work/name.relink.log"; exit 1; }
"$work/name" >"$work/name.out" 2>"$work/name.err"; rc=$?
same "computed name, bundled: loads and runs" "$work/name.want" "$work/name.out"
check "computed name, bundled: exit code 0" "$([ $rc = 0 ]; echo $?)"

relink "$work/exe_name.exe" "$work/name_nob" || { echo "dll_basic: relink (name, no bundle) failed"; exit 1; }
ANYWIN_STRICT=1 "$work/name_nob" >"$work/name_nob.out" 2>"$work/name_nob.err"; rc=$?
echo "computed load failed err=126" >"$work/name_nob.want"
same "computed name, not bundled: LoadLibrary returns NULL with 126" "$work/name_nob.want" "$work/name_nob.out"
check "computed name, not bundled: STRICT logs the module name" \
    "$(grep -q '\[anywin\] LoadLibrary: module not found: foo.dll' "$work/name_nob.err"; echo $?)"
check "computed name, not bundled: exit code 0" "$([ $rc = 0 ]; echo $?)"

# Explicit bundles in sibling directories must stay distinct after moving the tree.
mkdir -p "$work/tree"/{bin,one,two}
for sub in one two; do cp "$work/bar.dll" "$work/tree/$sub/bar.dll"; done
mingw -o "$work/tree/bin/paths.exe" -x c - <<'EOF' || exit 1
#include <windows.h>
int main(void) {
    HMODULE a = LoadLibraryA("..\\one\\bar.dll"), b = LoadLibraryA("..\\two\\bar.dll");
    char name[MAX_PATH], expected[MAX_PATH];
    if (!a || !b || a == b) return 1;
    if (!GetFullPathNameA("..\\two\\bar.dll", MAX_PATH, expected, NULL) ||
        !GetModuleFileNameA(b, name, MAX_PATH) || lstrcmpiA(name, expected)) return 2;
    return GetModuleHandleA(expected) != b;
}
EOF
(cd "$work/tree/bin" && relink paths.exe paths --bundle ../one/bar.dll --bundle ../two/bar.dll) || exit 1
mv "$work/tree" "$work/moved" || exit 1
(cd "$work/moved/bin" && ./paths) >"$work/paths.out" 2>&1
check "sibling bundles resolve distinct paths after relocation" $?

# A redistributable can export more than the built-in namespace. Use the
# existing fixture under a runtime name to test static and dynamic resolution.
mingw -shared -o "$work/msvcp140.dll" "$src/dll_basic_bar.c" -Wl,--out-implib,"$work/libappcrt.a" || exit 1
mingw -o "$work/appcrt.exe" -x c - -L"$work" -lappcrt <<'EOF' || exit 1
#include <windows.h>
__declspec(dllimport) int bar_value(void);
int main(int argc, char **argv) {
    HMODULE h = LoadLibraryA("MSVCP140.dll");
    int (*lookup)(void) = (int (*)(void))GetProcAddress(h, "bar_value");
    if (argc != 2 || lstrcmpA(argv[1], "one argument")) return 2;
    return !lookup || bar_value() != 42 || lookup() != bar_value();
}
EOF
relink "$work/appcrt.exe" "$work/builtin" --bundle-all || exit 1
ANYWIN_STRICT=1 "$work/builtin" 'one argument' >"$work/builtin.out" 2>&1
rc=$?
[ "$rc" = 1 ] && grep -q 'procedure not found: msvcp140!bar_value' "$work/builtin.out"
check "implicit discovery keeps built-in DLLs" $?
relink "$work/appcrt.exe" "$work/explicit" --bundle msvcp140.dll || exit 1
ANYWIN_STRICT=1 "$work/explicit" 'one argument' >"$work/explicit.out" 2>&1
check "explicit bundle resolves both imports and GetProcAddress" $?

mingw -o "$work/parent.exe" -x c - -lshell32 <<'EOF' || exit 1
#include <windows.h>
#include <shellapi.h>
int main(void) {
    SHELLEXECUTEINFOW info = {sizeof info};
    info.fMask = SEE_MASK_NOCLOSEPROCESS;
    info.lpFile = L"appcrt.exe";
    info.lpParameters = L"\"one argument\"";
    DWORD code;
    if (!ShellExecuteExW(&info) || !info.hProcess || WaitForSingleObject(info.hProcess, 15000) != WAIT_OBJECT_0 ||
        !GetExitCodeProcess(info.hProcess, &code)) return 1;
    CloseHandle(info.hProcess);
    return code;
}
EOF
relink "$work/parent.exe" "$work/parent" --bundle msvcp140.dll --program "$work/appcrt.exe" || exit 1
(cd "$work" && ANYWIN_STRICT=1 ./parent) >"$work/parent.out" 2>&1
check "ShellExecuteEx waits for a bundled child with the same runtime override" $?

# A bundle of MinGW DLLs with interior BSS pages can exceed the Linux loader's
# one-page program-header limit. Exercise the same imports in the compact ELF.
extra=()
for i in {1..48}; do
    cp "$work/bar.dll" "$work/extra$i.dll" || exit 1
    extra+=(--bundle "$work/extra$i.dll")
done
relink "$work/exe_static.exe" "$work/many" --compact "${extra[@]}" || exit 1
headers=$(LC_ALL=C readelf -h "$work/many" | awk '/Number of program headers:/ {print $NF}')
(( headers > 0 && headers * 56 <= 4096 ))
check "compact bundle fits the one-page Linux program header limit" $?
"$work/many" >"$work/many.out" 2>"$work/many.err"
check "compact bundle runs directly" $?
same "compact bundle preserves DLL imports and notifications" "$work/static.want" "$work/many.out"

mingw -o "$work/reload.exe" -x c - <<'EOF' || exit 1
#include <windows.h>
int main(void) {
    for (int i = 0; i < 2; i++) {
        HMODULE h = LoadLibraryA("bar.dll");
        int (*value)(void) = (int (*)(void))GetProcAddress(h, "bar_value");
        MEMORY_BASIC_INFORMATION mbi;
        if (!value || value() != 42 || !VirtualQuery(value, &mbi, sizeof mbi) ||
            mbi.Protect != PAGE_EXECUTE_READ || !FreeLibrary(h)) return 1;
    }
    return 0;
}
EOF
relink "$work/reload.exe" "$work/reload" --compact || exit 1
"$work/reload" >"$work/reload.out" 2>"$work/reload.err"
check "compact DLL code is executable and not writable after reloading" $?

exit $status
