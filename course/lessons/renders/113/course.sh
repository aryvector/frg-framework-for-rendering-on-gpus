# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Sourced: a copy of the course in $W/course whose engine is the reference, every engine lesson recorded as passed.
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; W=$(mktemp -d)
cp -r "$C" "$W/course"; cp -r "$H/engine_reference/include/." "$W/course/frg/include/"; find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d "$n").json"; done
