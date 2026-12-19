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
one() { find "$1" -iname "$2" | head -1; }
bb=$(one busybox busybox.exe); tc=$(one tcc tcc.exe)
echo "busybox: $bb tcc: $tc"
for mode in container plain; do
  echo "== busybox $mode"
  timeout 60 ./launch.exe "$mode" "$(w "$bb")" sh -c 'echo busybox-ran; ls / > /dev/null && echo listed' 2>&1
  echo "(status $?)"
  echo "== tcc $mode"
  timeout 60 ./launch.exe "$mode" "$(w "$tc")" -v 2>&1
  echo "(status $?)"
done
printf '#include <stdio.h>\nint main(void){puts("compiled-ran");return 0;}\n' > hello.c
"$tc" -o hello.exe hello.c 2>&1 && { echo "== tcc-compiled container"; timeout 60 ./launch.exe container "$(w hello.exe)" 2>&1; echo "(status $?)"; }
for exe in $(cd probe/bin && ls *.exe | sed 's/\.exe$//'); do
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
