#!/usr/bin/env bash
# Review.sh - reads your code the way a reviewer would. clang-tidy runs on every .cpp under src/ with the checks in
# .clang-tidy, and the script prints each warning, what the checks it names mean, and a count. None of it fails your
# tests: they are suggestions, to agree or disagree with.
cd "$(dirname "${BASH_SOURCE[0]}")" || exit 1
. ./EngineEnv.sh

# clang-tidy, or the newest versioned one (Ubuntu names it clang-tidy-18 when only that package is installed).
tidy=$(command -v clang-tidy || compgen -c clang-tidy- | grep -xE 'clang-tidy-[0-9]+' | sort -Vr | head -1)
if [[ -z $tidy ]]; then
    printf '\n  clang-tidy is not installed, so the review cannot run.\n'
    printf '  It is in the package clang (Arch), clang-tidy (Ubuntu, Debian) or clang-tools-extra (Fedora).\n\n'
    exit 1
fi
frg_engine_sources src
if (( ! ${#FRG_ENGINE_SRC[@]} )); then
    printf '\n  Nothing to review yet - src/ is empty. Write an implementation first.\n\n'
    exit 0
fi
vk=()
[[ -n ${VULKAN_SDK:-} && -d $VULKAN_SDK/include ]] && vk=(-isystem "$VULKAN_SDK/include")
printf '\nReviewing src/ with %s\n\n' "$tidy"
out=$(mktemp -d); trap 'rm -r "${out:?}"' EXIT
# One run per file, side by side; each writes its own log, and the logs are read in the sources' order.
for i in "${!FRG_ENGINE_SRC[@]}"; do
    while (( $(jobs -rp | wc -l) >= $(nproc) )); do wait -n; done
    "$tidy" "${FRG_ENGINE_SRC[$i]}" --quiet -- -std=c++20 -Iinclude -isystem third_party "${vk[@]}" > "$out/$(printf %04d "$i").log" 2>/dev/null &
done
wait
cat "$out"/*.log > "$out/review.txt"

if grep -q ': error:' "$out/review.txt"; then
    printf '  clang-tidy could not read all of your code. Its errors, first:\n\n'
    grep ': error:' "$out/review.txt"
    echo
fi
count=$(grep -c ': warning:' "$out/review.txt")
if (( ! count )); then
    echo "  Nothing to suggest. That is a good sign, not an empty result -"
    printf '  the checks cover copies, moves, const, naming and initialisation.\n\n'
    exit 0
fi
grep ': warning:' "$out/review.txt"
printf '\n  What the checks named above mean:\n'
means() { grep -qF "[$1" "$out/review.txt" && echo "    $2: $3"; }
means performance-unnecessary-value-param] performance-unnecessary-value-param "a parameter copied on every call but only read. A const reference costs nothing and says the same thing."
means performance-for-range-copy] performance-for-range-copy "each loop iteration copies an element. Use const auto& unless you need your own copy."
means performance-move-const-arg] performance-move-const-arg "a move that cannot happen, usually because the source is const. Drop the move or drop the const."
means performance-no-automatic-move] performance-no-automatic-move "a move that cannot happen, usually because the source is const. Drop the move or drop the const."
means readability-identifier-naming] readability-identifier-naming "does not match STYLE.md. Consistency is worth more here than any one choice."
means cppcoreguidelines-pro-type-member-init] cppcoreguidelines-pro-type-member-init "a member with no initialiser. Default member initialisers are the cheapest bug prevention in the language."
means bugprone- bugprone-... "a pattern that is legal and usually not what was meant."
printf '\n  %s suggestion(s). None of these fail your tests.\n' "$count"
echo "  Where you disagree with one, write down why - that reasoning is worth"
printf '  more than silently following the tool.\n\n'
exit 0
