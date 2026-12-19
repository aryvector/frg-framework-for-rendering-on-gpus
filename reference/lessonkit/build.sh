#!/usr/bin/env bash
# Builds one lesson page and runs every page check, in the order that keeps them true.
#   bash build.sh NN        (NN as in reference/lessons/NN)
set -eu
N=$1; K=$(cd "$(dirname "$0")" && pwd); C=$(cd "$K/../../course" && pwd); L=$K/../lessons/$N
python3 "$K/lesson.py" "$L" "$C"
cd "$C"
python3 tools/navigation.py --write | tail -1
python3 tools/make_terms.py | tail -1
python3 tools/make_terms.py --check | tail -1
python3 tools/make_site_index.py | tail -1
python3 tools/check_diagrams.py | tail -1
python3 tools/check_prose.py | tail -1
python3 tools/check_api_names.py | grep -E "bare|flagged" || true
python3 tools/make_headers_md.py --check | tail -1
python3 tools/sync_test_titles.py --check | tail -1
python3 "$K/check_sigs.py" "$C" "$L"
PAGE=$(ls lessons/$N-*.html)
echo "term links on $PAGE (check each is used in the term's sense):"
python3 tools/term_links.py "$PAGE" | tail -n +2
