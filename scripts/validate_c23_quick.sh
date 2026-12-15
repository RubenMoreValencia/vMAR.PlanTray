#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$(mktemp -d)"
trap 'rm -rf "$build_dir"' EXIT
compiler="${PLANTRAY_CC:-cc}"
flags=(-std=c2x -Wall -Wextra -Werror -pedantic -fno-fast-math -DNDEBUG)

if [[ "${PLANTRAY_SANITIZE:-0}" == "1" ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi

"$compiler" "${flags[@]}" \
  -I"$root_dir/include" \
  "$root_dir/src/plantray.c" \
  "$root_dir/tests/test_plantray.c" \
  -lm -o "$build_dir/test_plantray"
"$build_dir/test_plantray"

"$compiler" "${flags[@]}" \
  -I"$root_dir/include" \
  "$root_dir/src/plantray.c" \
  "$root_dir/examples/quintic_reference.c" \
  -lm -o "$build_dir/plantray_quintic_example"
"$build_dir/plantray_quintic_example"

"$compiler" "${flags[@]}" \
  -I"$root_dir/include" \
  -c "$root_dir/bindings/r/plantray_r_bridge.c" \
  -o "$build_dir/plantray_r_bridge.o"
