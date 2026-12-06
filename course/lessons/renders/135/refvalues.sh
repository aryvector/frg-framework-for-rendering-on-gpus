#!/usr/bin/env bash
# The values RunApps reads in each check's region of the two reference captures (reference-a.png and reference-b.png,
# written by appvariants.sh's reference runs). The course's own shadertool reads them, as RunApps's stage 5 does, with
# every region's bounds set to 9 to 9, so that each region check fails and prints the value it read.
#   bash refvalues.sh > refvalues.out
set -eu
D=$(cd "$(dirname "$0")" && pwd); C=/home/you/gpud-course; T=$(mktemp -d)
for app in a b; do
    sed -E 's/^(region .* (mean|spread)) [0-9.]+ [0-9.]+$/\1 9 9/' "$C/Apps/135$app/expected.spec" > "$T/$app.spec"
    echo "==== reference-$app.png"
    (cd "$C" && ./shadertool.sh --check-image "$D/reference-$app.png" --spec "$T/$app.spec") \
        | awk '/^  (FAILED|ok) / {title = $0; next}
               /^           region / {line = $0; getline more; print title; print line " " substr(more, 12)}'
done
rm -rf "$T"
