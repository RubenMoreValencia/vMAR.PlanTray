#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root_dir"
if [[ "$#" -gt 1 ]]; then
  echo "Usage: $0 [VALIDATION_DIR]" >&2
  exit 2
fi
host_os="$(uname -s)"
if [[ "$host_os" != "Linux" && "$host_os" != "Darwin" ]]; then
  echo "Unsupported host: $host_os (Linux or macOS required)." >&2
  exit 2
fi

for tool in cmake ctest nm; do
  if ! command -v "$tool" >/dev/null 2>&1; then
    echo "Required tool not found: $tool" >&2
    exit 2
  fi
done
if [[ "$host_os" == "Linux" ]]; then
  checksum_tool=sha256sum
else
  checksum_tool=shasum
fi
if ! command -v "$checksum_tool" >/dev/null 2>&1; then
  echo "Required checksum utility not found: $checksum_tool" >&2
  exit 2
fi
compiler="${PLANTRAY_CC:-cc}"
if ! command -v "$compiler" >/dev/null 2>&1; then
  echo "C compiler not found: $compiler" >&2
  exit 2
fi

stamp="$(date +%Y%m%dT%H%M%S)"
if [[ "$#" -eq 1 ]]; then
  evidence_dir=$1
else
  evidence_dir="${PLANTRAY_EVIDENCE_DIR:-$root_dir/build/acceptance_${host_os}_${stamp}}"
fi
if [[ -e "$evidence_dir" ]]; then
  echo "Validation directory already exists; it was not changed: $evidence_dir" >&2
  exit 2
fi
mkdir -p "$evidence_dir"
release_dir="$evidence_dir/build-release"
san_dir="$evidence_dir/build-asan-ubsan"
install_prefix="$evidence_dir/install"
consumer_dir="$evidence_dir/build-consumer"
summary_file="$evidence_dir/RESULTADO.txt"
printf 'vMAR.PlanTray local acceptance\nHost: %s\nStarted: %s\nNative C sequence: RUNNING\nR consumer: PENDING\n' \
  "$host_os" "$stamp" > "$summary_file"

finish_sequence() {
  result=$?
  if [[ $result -eq 0 ]]; then
    printf 'Native C sequence: PASS\n' >> "$summary_file"
    echo "Native C sequence PASS. Evidence: $evidence_dir"
    echo "Installed prefix: $install_prefix"
  else
    printf 'Native C sequence: FAIL (exit %s)\n' "$result" >> "$summary_file"
    echo "Native C sequence stopped at failure (exit $result). Evidence: $evidence_dir" >&2
  fi
}
trap finish_sequence EXIT

run_logged() {
  log_name=$1
  shift
  echo "== $log_name =="
  "$@" 2>&1 | tee "$evidence_dir/$log_name.log"
  printf '%s: PASS\n' "$log_name" >> "$summary_file"
}

{
  uname -a
  "$compiler" --version | sed -n '1,2p'
  cmake --version | sed -n '1p'
  if command -v R >/dev/null 2>&1; then R --version | sed -n '1p'; else echo 'R: not installed'; fi
  grep '^compile_dependencies=' "$root_dir/docs/dependencies.lock"
  if grep -Eq '^[[:space:]]*find_package\(' "$root_dir/CMakeLists.txt"; then
    echo 'Unexpected external package lookup in the H01 CMake project.'
    exit 2
  fi
  echo 'Main CMake has no external find_package dependency.'
} 2>&1 | tee "$evidence_dir/00_environment.log"

if [[ "$host_os" == "Linux" ]]; then
  run_logged 00_source_integrity sha256sum -c "$root_dir/SHA256SUMS"
else
  run_logged 00_source_integrity shasum -a 256 -c "$root_dir/SHA256SUMS"
fi

run_logged 01_configure_release cmake -S "$root_dir" -B "$release_dir" \
  -DCMAKE_BUILD_TYPE=Release -DBUILD_SHARED_LIBS=ON \
  -DPLANTRAY_BUILD_TESTS=ON -DPLANTRAY_BUILD_EXAMPLES=ON
run_logged 02_build_release cmake --build "$release_dir" --parallel
run_logged 03_ctest_release ctest --test-dir "$release_dir" --output-on-failure
run_logged 04_install cmake --install "$release_dir" --prefix "$install_prefix"
printf '%s\n' "$install_prefix" > "$evidence_dir/install_prefix.txt"

run_logged 05_configure_installed_consumer cmake \
  -S "$root_dir/examples/installed_consumer" -B "$consumer_dir" \
  -DCMAKE_PREFIX_PATH="$install_prefix" -DCMAKE_BUILD_TYPE=Release
run_logged 06_build_installed_consumer cmake --build "$consumer_dir" --parallel
run_logged 07_run_installed_consumer "$consumer_dir/plantray_external_consumer"

if [[ "$host_os" == "Linux" ]]; then
  library_path="$(find "$install_prefix" -type f -name 'libvmar_plantray.so' -print -quit)"
  if [[ -n "$library_path" ]]; then
    nm -D --defined-only "$library_path" > "$evidence_dir/08_public_symbols.log"
  fi
else
  library_path="$(find "$install_prefix" -type f -name 'libvmar_plantray.dylib' -print -quit)"
  if [[ -n "$library_path" ]]; then
    nm -gU "$library_path" > "$evidence_dir/08_public_symbols.log"
  fi
fi
if [[ -z "${library_path:-}" || ! -f "$library_path" ]]; then
  echo "Installed shared library not found under $install_prefix" >&2
  exit 1
fi
for symbol in vmar_plantray_quintic_evaluate \
              vmar_plantray_quintic_check_sampled \
              vmar_plantray_quintic_check_interval; do
  if ! grep -q "$symbol" "$evidence_dir/08_public_symbols.log"; then
    echo "Public symbol missing: $symbol" >&2
    exit 1
  fi
done
printf 'Library: %s\nPublic API symbols: PASS\n' "$library_path" \
  | tee -a "$evidence_dir/08_public_symbols.log"
printf '08_public_symbols: PASS\n' >> "$summary_file"

run_logged 09_configure_asan_ubsan cmake -S "$root_dir" -B "$san_dir" \
  -DCMAKE_BUILD_TYPE=Debug -DBUILD_SHARED_LIBS=ON \
  -DPLANTRAY_BUILD_TESTS=ON -DPLANTRAY_BUILD_EXAMPLES=ON \
  '-DCMAKE_C_FLAGS=-fsanitize=address,undefined -fno-omit-frame-pointer' \
  -DCMAKE_EXE_LINKER_FLAGS=-fsanitize=address,undefined \
  -DCMAKE_SHARED_LINKER_FLAGS=-fsanitize=address,undefined
run_logged 10_build_asan_ubsan cmake --build "$san_dir" --parallel
run_logged 11_ctest_asan_ubsan ctest --test-dir "$san_dir" --output-on-failure

if [[ "$host_os" == "Linux" ]]; then
  run_logged 12_source_checksums sha256sum -c "$root_dir/SHA256SUMS"
else
  run_logged 12_source_checksums shasum -a 256 -c "$root_dir/SHA256SUMS"
fi

printf 'Installed prefix: %s\n' "$install_prefix" \
  | tee "$evidence_dir/NEXT_R_CONSUMER.txt"
