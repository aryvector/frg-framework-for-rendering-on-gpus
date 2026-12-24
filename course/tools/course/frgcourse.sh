#!/usr/bin/env bash
# frgcourse.sh <command> ... - the course helper (server, recording, check dispatch).
# Builds it on first use, like shadertool.sh, then runs it from YOUR current directory.
tool=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
. "$tool/../../frg/EngineEnv.sh"
exe=$tool/build/frgcourse
if [[ ! -x $exe || $tool/frgcourse.cpp -nt $exe || $tool/Progress.hpp -nt $exe ]]; then
    echo "building the course helper (first run, or its source changed)..." >&2
    frg_cmake "$tool" "$tool/build" >/dev/null || exit 1
    touch "$exe"
fi
exec "$exe" "$@"
