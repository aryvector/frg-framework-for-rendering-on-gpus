#!/usr/bin/env bash
# Needs files from the course maintainers' folder, ${MAINTAINERS}, which is not part of the course: see lessons/renders/README.md.
# Lesson 54, Step 12's table, Step 8's 07978 rule and Step 11's aspect rule. The judge names, for each planted bug, only
# the first test that fails on it; JudgeTests leaves each bug's whole run in testing/54-*/build/bin/NN-this.txt (and the
# correct code's in good-this.txt). This prints the validation layer the loader finds; for the answer's tests
# (answer/MyTests.cpp), every test's outcome on each bug; then the judge's verdicts for the answer with Step 8's 07978
# check taken out (the two lines that add it), to show which test then names bug 02; then the answer with both of Step
# 11's transitions given VK_IMAGE_ASPECT_COLOR_BIT in place of the format's aspect, on the correct code.
# Judged on a course copy whose engine is the reference, as simulate_judge.py does:  perbug.sh COURSE > perbug.out
set -u
[ -f /opt/vulkan14/env.sh ] && source /opt/vulkan14/env.sh   # Vulkan 1.4.357: its loader, and VK_LAYER_PATH to its validation layer
C=$(cd "${1:-/home/you/gpud-course}" && pwd); H=${MAINTAINERS}; D=$(cd "$(dirname "$0")" && pwd); W=$(mktemp -d)
cp -r "$C" "$W/course"; cp -r "$H/engine_reference/include/." "$W/course/frg/include/"; find "$W/course/frg/src" -name '*.cpp' -delete
cp "$H/engine_reference/refimpl.cpp" "$W/course/frg/src/Reference.cpp"
export FRG_PROGRESS_DIR="$W/progress"; mkdir -p "$FRG_PROGRESS_DIR/results"
for n in $(seq 1 200); do printf '{"kind":"engine","lesson":%d,"status":"pass"}' "$n" > "$FRG_PROGRESS_DIR/results/engine-$(printf %02d "$n").json"; done
L="$W/course/testing/54-sweeps-and-edge-cases"

echo "the validation layer the loader finds (vulkaninfo --summary): $(vulkaninfo --summary 2>/dev/null | grep -m1 VK_LAYER_KHRONOS_validation | tr -s ' ')"
echo

# Each run's file, as printed below: the GPU test's failed checks (up to "Why this matters"), the lines that name a VUID
# (a validation layer report would; so does a CPU test's message), and whether a test said the layer was not installed.
report() {
    python3 - "$1" <<'PY'
import re, sys
t = open(sys.argv[1], errors='replace').read()
m = re.search(r'^  FAILED   A sample of formats[^\n]*\n(.*?)(?=^\s*Why this matters|^  \S|\Z)', t, re.S | re.M)
if m: print("    the GPU test's failed checks:\n" + '\n'.join('    ' + l[:150] for l in m.group(1).rstrip().splitlines()))
v = [l.strip() for l in t.splitlines() if 'VUID-' in l]
print(f"    lines naming a VUID in this run: {len(v)}")
for l in v[:3]: print('      ' + l[:150])
print(f"    lines saying the validation layer is not installed: {t.count('validation layer is not installed')}")
PY
}

cp "${MAINTAINERS}/lessons/54/answer/MyTests.cpp" "$L/MyTests.cpp"
(cd "$W/course" && ./JudgeTests.sh 54) > "$W/judge1.txt" 2>&1
echo "the answer's tests, judged: [4/4] as the judge prints it"
sed -n '/^\[4\/4\]/,$p' "$W/judge1.txt"
echo "the answer's tests on the correct code (build/bin/good-this.txt):"
report "$L/build/bin/good-this.txt"
echo "the answer's tests, every test's outcome on each planted bug (build/bin/NN-this.txt):"
for n in 01 02 03 04 05; do
    echo "  bug $n:"
    if [[ -f "$L/build/bin/$n-this.txt" ]]; then
        grep -E "^  (ok|FAILED|skipped|CRASHED|waiting) " "$L/build/bin/$n-this.txt" | sed 's/^  /    /'
        report "$L/build/bin/$n-this.txt"
    else
        echo "    (no $n-this.txt: the judge did not run this bug)"
    fi
done

python3 - "${MAINTAINERS}/lessons/54/answer/MyTests.cpp" "$L/MyTests.cpp" <<'EOF'
import sys
text = open(sys.argv[1]).read()
cut = ('            if (DepthOrStencil(f) && plan.regions[k].bufferOffset % 4u != 0u)\n'
       '                p.push_back("bufferOffset " + std::to_string(plan.regions[k].bufferOffset) + " is not a multiple of 4 (07978)");\n')
if text.count(cut) != 1: sys.exit('perbug.sh: the 07978 check is not in answer/MyTests.cpp exactly once')
open(sys.argv[2], 'w').write(text.replace(cut, ''))
EOF
(cd "$W/course" && ./JudgeTests.sh 54) > "$W/judge2.txt" 2>&1
echo
echo "the answer's tests without Step 8's 07978 check, judged: [4/4] as the judge prints it"
sed -n '/^\[4\/4\]/,$p' "$W/judge2.txt"

python3 - "${MAINTAINERS}/lessons/54/answer/MyTests.cpp" "$L/MyTests.cpp" <<'EOF'
import sys
text = open(sys.argv[1]).read()
for old in ('TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_UNDEFINED,',
            'TransitionImage(cb, image->Handle(), aspect, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,'):
    if text.count(old) != 1: sys.exit('perbug.sh: a transition is not in answer/MyTests.cpp exactly once')
    text = text.replace(old, old.replace('aspect', 'VK_IMAGE_ASPECT_COLOR_BIT'))
open(sys.argv[2], 'w').write(text)
EOF
(cd "$W/course" && ./JudgeTests.sh 54) > "$W/judge3.txt" 2>&1
echo
echo "the answer's tests with both transitions through VK_IMAGE_ASPECT_COLOR_BIT: [3/4] as the judge prints it"
sed -n '/^\[3\/4\]/,/^\[4\/4\]/p' "$W/judge3.txt" | sed '$d'
echo "the same, on the correct code (build/bin/good-this.txt):"
report "$L/build/bin/good-this.txt"
rm -rf "$W"
