#!/usr/bin/env bash
set -u
cd out
w() { cygpath -w "$PWD/$1"; }
# AppContainers reach only what grants ALL APPLICATION PACKAGES or their SID.
MSYS_NO_PATHCONV=1 icacls "$(cygpath -w "$PWD")" /grant '*S-1-15-2-1:(OI)(CI)F' /T > /dev/null
echo "== headers"
./launch.exe info *.exe probe/bin/*.exe bash/bin/bash.exe busybox/bin/busybox.exe tcc/bin/tcc.exe
for exe in g-dyn g-fixed g-fixed-reloc g-strip t32-strip t32-dyn t32-dyn2 t64-strip t64-dyn; do
  for mode in plain container reloc; do
    echo "== $exe $mode"
    ./launch.exe "$mode" "$(w $exe.exe)" 2>&1
  done
done
for mode in plain container reloc; do
  echo "== tcc $mode"
  ./launch.exe "$mode" "$(w tcc/bin/tcc.exe)" -v 2>&1
  echo "== busybox $mode"
  ./launch.exe "$mode" "$(w busybox/bin/busybox.exe)" sh -c 'echo hello from busybox; echo "subst $(echo inner)"; echo piped | cat' 2>&1
  echo "== bash $mode"
  ./launch.exe "$mode" "$(w bash/bin/bash.exe)" -c 'echo "base check"; x=$(echo inner); echo "subst $x"; echo piped | { read y; echo "pipeline $y"; }; (echo subshell); echo done' 2>&1
  for exe in fork-probe fork-probe-aslr; do
    echo "== $exe $mode"
    ./launch.exe "$mode" "$(w probe/bin/$exe.exe)" 2>&1 | tail -30
    echo "== $exe $mode measure"
    ./launch.exe "$mode" "$(w probe/bin/$exe.exe)" measure 2>&1 | grep -v '^measured:   ' | tail -12
  done
done
./launch.exe cleanup
