#!/usr/bin/env bash
TOOLS_DIR="$(cd "$(dirname "$0")" && pwd)"   # absolute, before anything below changes directory
python3 "$(dirname "$0")/sync_test_titles.py" --check || exit 1
# The engine tests, built exactly as a learner on day one builds them: the course's own
# headers and frg/src as shipped, its module folders holding only Pch.hpp and no .cpp. It must
# reach "Not implemented yet" — a compile error here means some test cannot compile until a
# later lesson is written, which blocks every lesson.
# And TestEngine must list every lesson that has a test file.
set -u
cd "$(dirname "$0")/../frg"
export FRG_NO_RECORD=1
T=$(mktemp -d); mv src "$T/src" && cp -r "$T/src" src && find src -name '*.cpp' -delete
trap 'rm -rf src build; mv "$T/src" src; rm -rf "$T"' EXIT
listed=$(./TestEngine.sh list | sed -n 's/^Tests written so far: //p' | tr ' ' '\n' | sort)
files=$(ls tests/Test[0-9][0-9]*.cpp | sed 's/.*Test\([0-9]*\).*/\1/' | sort -u)   # one entry per lesson, however many files
missing=$(comm -13 <(echo "$listed") <(echo "$files") | tr '\n' ' ')
# every test file's suite must be named for its lesson, or TestEngine N selects nothing
misnamed=$(for f in tests/Test[0-9][0-9]*.cpp; do n=$(basename "$f"); n=${n#Test}; n=${n%%[!0-9]*}
    grep -q "TEST_SUITE(\"L$n\")" "$f" || echo -n "$(basename "$f") "; done)
[[ -n "$misnamed" ]] && { echo "  learner build: suites not named for their lesson (TestEngine N would run nothing): $misnamed"; exit 1; }
out=$(timeout 1200 ./TestEngine.sh 2>&1)
if ! grep -q "Not implemented yet" <<< "$out"; then
    echo "  learner build: FAILS before the tests can run"; grep -m3 "error" <<< "$out" | sed 's/^/    /'; exit 1
fi
[[ -n "$missing" ]] && { echo "  learner build: TestEngine does not list lessons $missing"; exit 1; }
echo "  learner build: reaches \"Not implemented yet\" from an empty frg/src; TestEngine lists all $(echo "$files" | wc -l) lessons with tests"

# The course taken in order: each lesson links with its own functions and earlier ones, never a later lesson's.
python3 "$TOOLS_DIR/check_lesson_order.py" || exit 1
