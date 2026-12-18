#!/usr/bin/env bash
set -u
cd out
w() { cygpath -w "$PWD/$1"; }
MSYS_NO_PATHCONV=1 icacls "$(cygpath -w "$PWD")" /grant '*S-1-15-2-1:(OI)(CI)F' /T > /dev/null
script='x=$(echo inner); echo subst=$x; echo piped | { read y; echo pipeline=$y; }; (echo subshell); echo done'
for mode in container plain; do
  echo "== bash $mode"
  timeout 120 ./launch.exe "$mode" "$(w bash/bin/bash.exe)" -c "$script" 2>&1
  echo "(status $?)"
done
for exe in fork-probe-aslr fork-probe; do
  for mode in container reloc; do
    echo "== $exe $mode"
    timeout 300 ./launch.exe "$mode" "$(w probe/bin/$exe.exe)" 2>&1 | tail -30
    echo "(status ${PIPESTATUS[0]})"
    echo "== $exe $mode measure"
    timeout 200 ./launch.exe "$mode" "$(w probe/bin/$exe.exe)" measure 2>&1 | grep -v '^  ' | tail -12
    echo "(status ${PIPESTATUS[0]})"
  done
done
./launch.exe cleanup
