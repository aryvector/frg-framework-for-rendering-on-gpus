#!/usr/bin/env bash
# GetNewLessons.sh - take the course's new lessons with git, keeping your work.
#
#   ./GetNewLessons.sh
#
# Runs "git pull --ff-only" in your clone, then brings your copies of the fixits and MyTests.cpp files up to date
# (tools/course/MyCopies.sh): a copy you have not changed takes the course's new version; one you have changed is kept, and
# you are told how to take the new one. Your engine, apps, shaders, notes and progress are files git does not track, so the
# pull leaves them alone.
#
# The whole script is read before any of it runs: the pull may change this file.
main() {
    cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
    if ! command -v git >/dev/null; then
        echo "  GetNewLessons.sh needs git: install your system's git package."
        exit 1
    fi
    if ! git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
        echo "  This course folder is not a git clone, so there is nothing to pull. New lessons come with a new download."
        exit 1
    fi
    echo "  git pull --ff-only"
    if ! git pull --ff-only; then
        printf '\n  The pull did not finish: git'"'"'s message above says why. Your files are as they were.\n'
        echo "  \"Not possible to fast-forward\" means your clone has commits of its own: merge them with git yourself."
        exit 1
    fi
    echo
    tools/course/MyCopies.sh all || exit 1
    printf '\n  Up to date. Your work is where it was.\n'
    exit 0
}
main "$@"
