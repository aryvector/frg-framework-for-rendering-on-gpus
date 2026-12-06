#!/usr/bin/env bash
# The value each check of Apps/131a and 131b reads in the reference captures (reference-a.png and reference-b.png, kept
# by appvariants.sh's reference runs), as the course's checker measures it. The checker prints a value only for a
# check that fails, so each check is run with its expected value made one no picture has (a region's range 2 to 3, a
# pixel's colour (0, 0, 1) within 0): every check then fails and prints what it read.
#   bash refvalues.sh > refvalues.out
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
COURSE=/home/you/gpud-course
T=$(mktemp -d)
for x in a b; do
    sed -E 's/^(region .*) (mean|spread) [0-9.]+ [0-9.]+$/\1 \2 2 3/; s/^(pixel [0-9]+ [0-9]+) rgb [0-9]+ [0-9]+ [0-9]+ tol [0-9]+$/\1 rgb 0 0 1 tol 0/' \
        "$COURSE/Apps/131$x/expected.spec" > "$T/131$x.spec"
    echo "==== reference-$x.png, Apps/131$x/expected.spec's picture checks"
    (cd "$COURSE" && ./shadertool.sh --check-image "$HERE/reference-$x.png" --spec "$T/131$x.spec") 2>&1 \
        | awk '/^ +(Why this matters|Hint)$/ {skip = 1; next} skip && /^             / {next} {skip = 0; print}' \
        | grep -v -e '^$' -e 'passing\.'
done
rm -rf "$T"
