#!/usr/bin/env bash
#
# Перевірки якості коду для всього репозиторію.
#
# Використання:
#   ./quality.sh format    — автоформатування C++ через clang-format
#   ./quality.sh lint      — статичний аналіз через clang-tidy
#   ./quality.sh test      — збірка та запуск усіх тестів через CTest
#   ./quality.sh quality   — усе вище по черзі (це ж і поведінка без аргументу)


set -euo pipefail

cd "$(dirname "$0")"

: "${CLANG_FORMAT:=clang-format}"
: "${CLANG_TIDY:=clang-tidy}"
: "${CMAKE:=cmake}"
: "${CTEST:=ctest}"

: "${PRESET:=debug}"
BUILD_DIR="build/${PRESET}"

FORMAT_CONFIG=".devcontainer/.clang-format"
TIDY_CONFIG=".devcontainer/.clang-tidy"

PRUNE=(-type d \( -name build -o -name 'build-*' -o -name '_deps' -o -name '.git' \) -prune)

repo_sources() {
  find . "${PRUNE[@]}" -o -type f \
    \( -name '*.cpp' -o -name '*.hpp' -o -name '*.cc' -o -name '*.h' \) -print
}

configure() {
  "$CMAKE" --preset "$PRESET"
}

# Translation units саме з бази компіляції — лінтимо рівно те, що збирається,
# відкидаючи сторонній код (googletest у _deps).
build_tus() {
  python3 - "$BUILD_DIR/compile_commands.json" <<'PY'
import json, os, sys
root = os.path.abspath(".")
for entry in json.load(open(sys.argv[1])):
    path = os.path.abspath(os.path.join(entry.get("directory", ""), entry["file"]))
    if "/build/" in path or "/_deps/" in path:
        continue
    if path.startswith(root):
        print(path)
PY
}

format() {
  mapfile -t files < <(repo_sources)
  "$CLANG_FORMAT" --style=file:"$FORMAT_CONFIG" -i "${files[@]}"
}

lint() {
  configure
  mapfile -t files < <(build_tus)
  "$CLANG_TIDY" --config-file="$TIDY_CONFIG" -p "$BUILD_DIR" "${files[@]}"
}

test() {
  configure
  "$CMAKE" --build "$BUILD_DIR"
  "$CTEST" --test-dir "$BUILD_DIR" --output-on-failure
}

quality() {
  format
  lint
  test
}

cmd="${1:-quality}"
case "$cmd" in
  format | lint | test | quality) "$cmd" ;;
  -h | --help | help)
    grep '^#' "$0" | sed 's/^# \{0,1\}//'
    ;;
  *)
    echo "Невідома команда: $cmd" >&2
    echo "Доступні: format | lint | test | quality" >&2
    exit 2
    ;;
esac
