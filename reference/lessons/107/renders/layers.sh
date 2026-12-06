#!/usr/bin/env bash
# Which environment variable switches the layer's debug printf on, under which layer, and whether the framework's
# synchronization checks still run beside it. Two layers: 1.4.357 (/opt/vulkan14, the course machine's) and the
# system's older 1.3.275 (its manifest, copied with its library named by its full path, in a folder of its own).
# App B as it is sets VK_KHRONOS_VALIDATION_ENABLES itself; the variant b08 sets VK_LAYER_PRINTF_ENABLE instead.
# App A's variant a13 leaves out the barrier to the check: a hazard the synchronization checks report. Last, App B
# where no layer is installed at all, and with the framework's --validation off.
#   bash layers.sh > layers.out 2>&1
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
ANSWER=$HERE/../answer
WORK=/tmp/work-0/layers107
rm -rf "$WORK"; mkdir -p "$WORK/layer275"
source /opt/vulkan14/env.sh
NEW=$VK_LAYER_PATH
sed 's|"library_path": "libVkLayer_khronos_validation.so"|"library_path": "/usr/lib/x86_64-linux-gnu/libVkLayer_khronos_validation.so"|' \
    /usr/share/vulkan/explicit_layer.d/VkLayer_khronos_validation.json.system-1.3.275 > "$WORK/layer275/VkLayer_khronos_validation.json"

build() {   # $1 folder name, $2 app, $3 patch or empty
    python3 /home/you/frgtools/unmark.py "$ANSWER/$2" "$WORK/$1" > /dev/null
    [[ -n "$3" ]] && (cd "$WORK/$1" && patch -s -p1 < "$HERE/variants/$3.patch")
    flock /tmp/work-0/app.lock bash /home/you/frgtools/refapp.sh "$WORK/$1" --build-only > /dev/null
}
run() {     # $1 words, $2 folder, $3 layer path, $4 NAME=VALUE for the environment (or NONE=1), then the options
    local words=$1 folder=$2 d=$WORK/$2 path=$3 var=$4; shift 4
    echo "==== $words"
    rm -rf "$d/Output/x"; mkdir -p "$d/Output/x"
    VK_LAYER_PATH=$path flock /tmp/work-0/app.lock env "$var" "$d/Build/app" --output_folder "$d/Output/x" "$@" > "$d/Build/x.log" 2>&1
    echo "exit code $?"
    [[ $folder == b* ]] && echo "lines of the shader's heard: $(grep -c 'the shader printed' "$d/Build/x.log")"
    grep -E "Instance created" "$d/Build/x.log" | sed -E 's/^[0-9:.]+ +INFO +Instance +/the framework: /; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -E "^[0-9:.]+ +WARNING +Fireflies" "$d/Build/x.log" | sed -E 's/^[0-9:.]+ +WARNING +Fireflies +/the app warns: /; s/ +[A-Za-z]+\.cpp:[0-9]+$//'
    grep -oE "[A-Z_]+ hazard detected|SYNC-HAZARD-[A-Z-]+" "$d/Build/x.log" | sort | uniq -c | sed -E 's/^ *([0-9]+) (.*)$/the layer, \1 times: \2/'
    grep -E "^[0-9:.]+ +WARNING +Validation" "$d/Build/x.log" | sed -E 's/^[0-9:.]+ +WARNING +Validation +/a warning through the messenger: /; s/ +[A-Za-z]+\.cpp:[0-9]+$//' | cut -c1-200
}

build b b ""
build b08 b b08-new-variable
build a13 a a13-no-barrier-to-check
OLD=VK_VALIDATION_FEATURE_ENABLE_DEBUG_PRINTF_EXT
echo "layer 1.4.357"
run "App B as it is: it sets VK_KHRONOS_VALIDATION_ENABLES" b "$NEW" NONE=1 --frames 2
run "App B setting VK_LAYER_PRINTF_ENABLE instead (variant b08)" b08 "$NEW" NONE=1 --frames 2
run "App A without its barrier to the check (variant a13)" a13 "$NEW" NONE=1 --frames 2 --mistake count
run "the same, with VK_KHRONOS_VALIDATION_ENABLES=$OLD set outside" a13 "$NEW" VK_KHRONOS_VALIDATION_ENABLES=$OLD --frames 2 --mistake count
run "the same, with VK_LAYER_ENABLES=$OLD set outside" a13 "$NEW" VK_LAYER_ENABLES=$OLD --frames 2 --mistake count
run "the same, with VK_LAYER_PRINTF_ENABLE=1 set outside" a13 "$NEW" VK_LAYER_PRINTF_ENABLE=1 --frames 2 --mistake count
echo "layer 1.3.275"
run "App B as it is: it sets VK_KHRONOS_VALIDATION_ENABLES" b "$WORK/layer275" NONE=1 --frames 2
run "App B setting VK_LAYER_PRINTF_ENABLE instead (variant b08)" b08 "$WORK/layer275" NONE=1 --frames 2
run "App A without its barrier to the check (variant a13)" a13 "$WORK/layer275" NONE=1 --frames 2 --mistake count
run "the same, with VK_KHRONOS_VALIDATION_ENABLES=$OLD set outside" a13 "$WORK/layer275" VK_KHRONOS_VALIDATION_ENABLES=$OLD --frames 2 --mistake count
echo "no validation layer installed (an empty folder of layers)"
mkdir -p "$WORK/nolayer"
run "App B as it is" b "$WORK/nolayer" NONE=1 --frames 2
run "App B with --validation off, under layer 1.4.357" b "$NEW" NONE=1 --frames 2 --validation off
rm -rf "$WORK"
