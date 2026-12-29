#!/usr/bin/env bash
# Builds and runs all PC tests. Optional argument: only tests whose name contains it.
#   tests/run.sh
#   tests/run.sh star
set -u
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
lib=libraries/BlinkyLeds/src
flags="-std=c++20 -O1 -g -Wall -Wextra -fsanitize=address,undefined -fno-sanitize-recover=all -I$lib"

suite() {  # name, extra flags and sources
  local name=$1; shift
  { ${CXX:-g++} $flags "$@" "tests/test_$name.cpp" $lib/LedMatrix.cpp $lib/Drawing.cpp -o "$out/$name" \
      && "$out/$name" $filter; } > "$out/$name.log" 2>&1
}
filter=${1:-}

suite library & p1=$!
suite rmt -DESP_PLATFORM -Itests/stubs $lib/Ws2812Rmt.cpp & p2=$!
suite show -I08_D1Mini_1GPIO 08_D1Mini_1GPIO/show.cpp & p3=$!
failed=0
for job in "library $p1" "rmt $p2" "show $p3"; do
  set -- $job
  wait "$2" || failed=1
  echo "== $1"; cat "$out/$1.log"
done
exit $failed
