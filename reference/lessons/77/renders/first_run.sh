#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# Lesson 77: what the first run of each format's read costs beside the runs after it. The finished App A with two more
# lines in Measure (made by the python below: the clock around the first, untimed run, and one log line a format with
# that time and every timed run's, in the order they ran), built and run with the reference framework, as RunApps
# runs it.   bash first_run.sh > first_run.out 2>&1
# The build and the run take /tmp/work-0/app.lock themselves.
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
d=/tmp/work-0/first77; rm -rf "$d"; mkdir -p "$d"
python3 /home/you/frgtools/unmark.py "$HERE/../answer/a" "$d" > /dev/null
cp /home/you/gpud-course/Apps/77a/expected.spec "$d/"
python3 - "$d/Source/Gradients.cpp" <<'P' || exit 1
import sys
p = sys.argv[1]; t = open(p).read()
def swap(old, new):
    global t
    if t.count(old) != 1: raise SystemExit(f'first_run.sh: the text to change is there {t.count(old)} times: {old[:50]}')
    t = t.replace(old, new)
swap('''        const VkBuffer sums = sums_->Handle();
''', '''        const VkBuffer sums = sums_->Handle();
        const Clock::time_point firstStart = Clock::now();
''')
swap('''        std::vector<double> times;
''', '''        const double firstMs = std::chrono::duration<double, std::milli>(Clock::now() - firstStart).count();
        std::vector<double> times;
''')
swap('''        std::sort(times.begin(), times.end());
''', '''        {
            std::string line = Text("the first run %.2f ms; the timed runs, in order:", firstMs);
            for (const double t : times) line += Text(" %.2f", t);
            LogInfo() << LogCategory() << kNames[k] << ": " << line << " ms" << End();
        }
        std::sort(times.begin(), times.end());
''')
open(p, 'w').write(t)
P
flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$d" --build-only > /dev/null 2>&1 || { echo "the app did not build"; cat "$d/Build/app.log" | head; exit 1; }
for run in 1 2 3; do
    echo "== run $run of the app; load $(cut -d' ' -f1 /proc/loadavg) on $(nproc) cores"
    flock /tmp/work-0/app.lock "$d/Build/app" --output_folder "$d/Output/run$run" > "$d/run$run.log" 2>&1
    echo "exit: $?"
    grep -hE "the first run" "$d/run$run.log" | sed -E 's/^[0-9:.]* +INFO +[A-Za-z]+ +//; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
done
rm -rf "$d"
