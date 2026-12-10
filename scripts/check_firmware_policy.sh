#!/usr/bin/env bash
set -euo pipefail

# Lightweight firmware policy check (shared by .githooks/pre-commit and GitHub Actions CI)
# Usage:
#   scripts/check_firmware_policy.sh [--strict-mentor-tags] <file1> [file2 ...]

STRICT_MENTOR_TAGS=0
FILES=()

for arg in "$@"; do
    case "$arg" in
        --strict-mentor-tags)
            STRICT_MENTOR_TAGS=1
            ;;
        *)
            FILES+=("$arg")
            ;;
    esac
done

if [ "${#FILES[@]}" -eq 0 ]; then
    exit 0
fi

ERRORS=0

is_vendored_path() {
    case "$1" in
        targets/*/cmsis/*|targets/*/startup/*|targets/*/linker/*|third_party/*|out/*|build/*)
            return 0
            ;;
    esac
    return 1
}

is_firmware_src() {
    if is_vendored_path "$1"; then
        return 1
    fi
    case "$1" in
        app/*|interfaces/*|targets/*)
            case "$1" in
                *.cpp|*.hpp|*.h|*.c) return 0 ;;
            esac
            ;;
    esac
    return 1
}

is_checked_text_file() {
    if is_vendored_path "$1"; then
        return 1
    fi
    case "$1" in
        *.cpp|*.hpp|*.h|*.c|*.cmake|*.md|*.yml|*.yaml|*.json|*.sh|CMakeLists.txt|Doxyfile|.githooks/*|.devcontainer/*)
            return 0
            ;;
    esac
    return 1
}

for f in "${FILES[@]}"; do
    [ -f "$f" ] || continue

    if is_firmware_src "$f"; then
        # 1. Disallow heap-allocating STL headers
        if grep -nE '^[[:space:]]*#[[:space:]]*include[[:space:]]*<(iostream|vector|string|map|unordered_map|set|unordered_set|list|deque|sstream|fstream|memory)>' "$f"; then
            echo "ERROR [$f]: Disallowed heap-allocating STL header in firmware code (use freestanding STL or ETL)." >&2
            ERRORS=1
        fi

        # 2. Disallow dynamic allocation calls (ignore single-line // comments and block * lines)
        if grep -nE '(^|[^a-zA-Z0-9_])(malloc|calloc|realloc|free)[[:space:]]*\(' "$f" | grep -vE '^[0-9]+:[[:space:]]*(//|\*)'; then
            echo "ERROR [$f]: Disallowed dynamic memory allocation (malloc/calloc/realloc/free) in firmware code." >&2
            ERRORS=1
        fi

        # 3. Disallow operator new / delete (allow '= delete' for non-copyable classes)
        if grep -nE '(^|[^a-zA-Z0-9_])(new|delete)[[:space:]]+' "$f" \
            | grep -vE '^[0-9]+:[[:space:]]*(//|\*)' \
            | grep -vE '=[[:space:]]*delete\b'; then
            echo "ERROR [$f]: Disallowed heap operator new/delete in firmware code." >&2
            ERRORS=1
        fi

        # 4. Disallow leftover mentor markers when strict mode is enabled (e.g. main branch / CI)
        if [ "$STRICT_MENTOR_TAGS" -eq 1 ]; then
            if grep -nE '//[[:space:]]*(TODO\(mentor\)|HINT|REVIEW):' "$f"; then
                echo "ERROR [$f]: Leftover mentor marker (TODO(mentor)/HINT/REVIEW) found on protected branch." >&2
                ERRORS=1
            fi
        fi
    fi

    if is_checked_text_file "$f"; then
        # 5. Trailing whitespace check
        if grep -nE '[[:blank:]]+$' "$f" >/dev/null; then
            echo "ERROR [$f]: Trailing whitespace detected." >&2
            ERRORS=1
        fi

        # 6. Single trailing newline at EOF (non-empty files)
        if [ -s "$f" ]; then
            last_byte=$(tail -c 1 "$f" | od -An -tx1 | tr -d ' \n')
            if [ "$last_byte" != "0a" ]; then
                echo "ERROR [$f]: File must end with a single LF newline." >&2
                ERRORS=1
            fi
        fi
    fi
done

exit "$ERRORS"
