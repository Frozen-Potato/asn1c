#!/bin/sh
# Decide which CI jobs a change needs. Prints "c=<true|false>" and
# "go=<true|false>" lines (the format of $GITHUB_OUTPUT).
# usage: scope.sh <base commit>   (changed files: git diff base..HEAD)
#        scope.sh --files         (changed files, one per line, on stdin)
# Only two things are skipped, and only when EVERY changed file is covered:
#   all files under libasn1compiler_go/tests/ -> the C jobs and the Windows C
#     job are skipped (those tests are scripts and fixtures of the Go backend;
#     the .c files of libasn1compiler_go/ and libasn1compiler_go/rt/go/rt/
#     compile into asn1c, so any change outside tests/ must run the C jobs);
#   all files under the top-level tests/ -> the Go jobs are skipped (the Go
#     tests build the whole of asn1c and skeletons/, but their scripts never
#     read the top-level tests/).
# Anything else, an empty list, a missing, all-zero or unreachable base, or no
# base at all (workflow_dispatch) runs everything.
set -u

all() { printf 'c=true\ngo=true\n'; }

if [ "${1:-}" = --files ]; then
    files=$(cat)
else
    base=${1:-}
    case $base in
    ''|*[!0]*) ;;
    *) all; exit 0 ;;           # all zeros: a new branch
    esac
    [ -n "$base" ] || { all; exit 0; }
    git cat-file -e "$base^{commit}" 2>/dev/null || { all; exit 0; }
    files=$(git diff --name-only --no-renames "$base" HEAD) || { all; exit 0; }
fi

[ -n "$files" ] || { all; exit 0; }

c=true go=true
if ! printf '%s\n' "$files" | grep -qv '^libasn1compiler_go/tests/'; then c=false; fi
if ! printf '%s\n' "$files" | grep -qv '^tests/'; then go=false; fi
printf 'c=%s\ngo=%s\n' "$c" "$go"
