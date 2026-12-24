#!/usr/bin/env bash
# MyCopies.sh - your copies of the course's fixits and MyTests.cpp files. The Linux twin of MyCopies.ps1.
#
#   MyCopies.sh fixit 11a-the-name [--fresh]     fixit/11a-the-name, from originals/fixit/11a-the-name
#   MyCopies.sh testing 52-the-name [--fresh]    testing/52-the-name/MyTests.cpp, from originals/testing/52-the-name
#   MyCopies.sh all                              every fixit and every MyTests.cpp
#
# The course keeps its own versions in originals/, which git updates; you work in fixit/ and testing/, which git never
# touches, so a git pull cannot collide with your work. Each copy is made the first time it is needed. A stamp in
# fixit/.course/ or testing/.course/ holds the hashes of the course's files when your copy was made, so later runs can
# tell who changed what:
#   - the course changed it and you did not: your copy takes the new version, and this says so;
#   - the course changed it and so did you: yours is kept and used, and this says how to take the new one (--fresh, which
#     first moves yours to fixit/.old/ or testing/.old/);
#   - only you changed it: nothing to say.
# FixIt.sh, JudgeTests.sh, OpenCourse.sh and GetNewLessons.sh call this; you do not need to.
export LC_ALL=C.UTF-8
cd "$(dirname "${BASH_SOURCE[0]}")/../.." || exit 1
die() { echo "  MyCopies: $1"; exit 1; }

# "relative path <TAB> SHA-256" for each file under $1 (only the file $2, if given), sorted. A build folder and the picture
# a shader check leaves are outputs, never your work or the course's. Written as MyCopies.ps1 writes it, so a course
# folder that moves between Windows and Linux keeps its stamps.
stamp() {
    [[ -d $1 ]] || return 0
    ( cd "$1" && find . \( -path ./build -o -path ./.frg_check.png \) -prune -o -type f -print0 |
        while IFS= read -r -d '' f; do
            f=${f#./}
            [[ -n ${2:-} && $f != "$2" ]] && continue
            hash=$(sha256sum < "$f"); hash=${hash%% *}
            printf '%s\t%s\n' "${f//\//\\}" "${hash^^}"
        done ) | sort -f
}
read_stamp() { tr -d '\r' < "$1" | grep . | sort -f; }

# One copy. fixit: the whole folder is yours. testing: only MyTests.cpp is; the rest of the folder (judge.txt, subject/,
# planted/) is the course's and stays tracked.
sync_one() {
    local kind=$1 name=$2 fresh=$3 number=${2%%-*} src work stamp_file label shown only= tool mine old n course yours then
    src=originals/$kind/$name work=$kind/$name stamp_file=$kind/.course/$name.txt
    [[ -n $name && -d $src ]] || die "There is no $src."
    if [[ $kind == fixit ]]; then
        label="fixit $number" shown=$work mine=$work tool="./FixIt.sh $number"
    else
        label="the tests of Lesson $number" shown=$work/MyTests.cpp mine=$work/MyTests.cpp only=MyTests.cpp tool="./JudgeTests.sh $((10#$number))"
    fi
    if [[ -n $fresh && -e $mine ]]; then
        n=1; while [[ -e $kind/.old/$name-$n ]]; do ((n++)); done
        old=$kind/.old/$name-$n
        mkdir -p "$kind/.old"
        if [[ $kind == fixit ]]; then mv "$work" "$old"; else mkdir "$old" && mv "$mine" "$old/"; fi || die "could not move $mine to $old"
        echo "  Your copy of $label is now in $old; the course's version takes its place."
    fi

    course=$(stamp "$src" "$only")
    take() {
        mkdir -p "$work" "$kind/.course"
        if [[ $kind == fixit ]]; then cp -r "$src/." "$work/"; else cp "$src/MyTests.cpp" "$mine"; fi || die "could not copy $src"
        printf '%s' "$course" > "$stamp_file"
    }
    # No copy yet, or a fixit folder holding only outputs (build/ left by a run, its sources gone with a pull).
    if [[ ! -e $mine ]] || [[ $kind == fixit && -z $(stamp "$work") ]]; then take; return; fi
    yours=$(stamp "$work" "$only")
    if [[ ! -f $stamp_file ]]; then
        # A copy from before the course kept its own versions in originals/: from now on it counts as yours.
        mkdir -p "$kind/.course"
        printf '%s' "$course" > "$stamp_file"
        if [[ $yours != "$course" ]]; then
            echo "  $shown is yours from before; it differs from the course's current version. If it does not build,"
            echo "  $tool --fresh takes the course's version (yours is kept in $kind/.old/)."
        fi
        return
    fi
    then=$(read_stamp "$stamp_file")
    [[ $course == "$then" ]] && return                          # the course has not changed it
    if [[ $yours == "$then" ]]; then                            # it has, and you had not touched yours
        [[ $kind == fixit ]] && find "$work" -mindepth 1 -maxdepth 1 ! -name build ! -name .frg_check.png -exec rm -r {} +
        take
        echo "  The course has updated $label. You had not changed your copy, so it now has the new version."
        return
    fi
    if [[ $yours == "$course" ]]; then printf '%s' "$course" > "$stamp_file"; return; fi   # you made the same change
    echo "  The course has updated $label since your copy was made, and you have changed your copy: yours is used."
    echo "  To take the course's new version instead: $tool --fresh (your copy moves to $kind/.old/)."
}

fresh=
[[ ${3:-} == --fresh ]] && fresh=yes
case ${1:-all} in
fixit | testing) sync_one "$1" "${2:-}" "$fresh" ;;
all)
    for kind in fixit testing; do
        for d in originals/$kind/*/; do [[ -d $d ]] && sync_one $kind "$(basename "$d")" ""; done
    done ;;
*) echo "  Usage: MyCopies.sh fixit NAME [--fresh] | testing NAME [--fresh] | all"; exit 2 ;;
esac
exit 0
