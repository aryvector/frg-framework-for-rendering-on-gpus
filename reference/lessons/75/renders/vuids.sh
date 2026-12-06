#!/usr/bin/env bash
[ -z "${VK_LAYER_PATH:-}" ] && [ -f /opt/vulkan14/env.sh ] && . /opt/vulkan14/env.sh   # validation layer 1.4.357 on the maintainer machine, unless the caller chose a layer
# What the validation layer named in each run of appvariants.sh: every VUID and hazard in the run's own log (the lines
# of appvariants.out are cut at the terminal's width), with how many times, run by run.  bash vuids.sh > vuids.out
# Reads the runs' folders, /tmp/work-0/appvariants75/<run>/Build/run.log, as the last appvariants.sh left them.
W=/tmp/work-0/appvariants75
for d in "$W"/*/; do
    name=$(basename "$d")
    ids=$(grep -o "VUID-[A-Za-z0-9_-]*\|SYNC-HAZARD-[A-Z_-]*" "$d/Build/run.log" 2>/dev/null | sort | uniq -c | sed 's/^ */    /')
    [[ -n "$ids" ]] && { echo "$name"; echo "$ids"; }
done
exit 0
