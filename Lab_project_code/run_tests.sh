#!/bin/sh
# Runs every tests/*.cht program and compares its output with the .out file.
# Programs that read input use a .in file. Files named err_* must exit with
# code 1 (a Chatty error); all others must exit with code 0.
pass=0; fail=0
for t in tests/*.cht; do
  base=${t%.cht}
  if [ -f "$base.in" ]; then input="$base.in"; else input=/dev/null; fi
  actual=$(./chatty "$t" < "$input" 2>&1); code=$?
  expected=$(cat "$base.out")
  case $(basename "$t") in err_*) want=1 ;; *) want=0 ;; esac
  if [ "$actual" = "$expected" ] && [ "$code" -eq "$want" ]; then
    pass=$((pass + 1)); echo "PASS  $t"
  else
    fail=$((fail + 1)); echo "FAIL  $t (exit $code)"
    echo "  expected: $expected"
    echo "  actual:   $actual"
  fi
done
echo "$pass passed, $fail failed"
[ "$fail" -eq 0 ]
