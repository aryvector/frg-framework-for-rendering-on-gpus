#!/usr/bin/env bash
# run.sh - build your app and run it.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
./build.sh || exit 1
echo
build/FrgApp "$@"
