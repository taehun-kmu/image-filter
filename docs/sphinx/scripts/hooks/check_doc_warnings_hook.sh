#!/bin/bash
# Pre-commit hook for checking documentation warnings
#
# This hook runs on modified C++ header files to check for
# documentation issues before allowing the commit.

set -e

# Get list of files from arguments
FILES=("$@")

if [ ${#FILES[@]} -eq 0 ]; then
    # No files to check
    exit 0
fi

# Color codes
RED='\033[0;31m'
YELLOW='\033[1;33m'
GREEN='\033[0;32m'
NC='\033[0m'

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../../.." && pwd)"

# Only check if clang++ is available
if ! command -v clang++ &> /dev/null; then
    echo -e "${YELLOW}Warning: clang++ not found, skipping documentation check${NC}" >&2
    exit 0
fi

# Check for compile_commands.json
COMPILE_DB="${PROJECT_ROOT}/build/compile_commands.json"
if [ ! -f "$COMPILE_DB" ]; then
    # If no compile database, use basic includes
    USE_COMPILE_DB=false
else
    USE_COMPILE_DB=true
fi

# Count warnings
TOTAL_WARNINGS=0

# Check each file
for file in "${FILES[@]}"; do
    # Skip if file doesn't exist (deleted files)
    if [ ! -f "$file" ]; then
        continue
    fi

    # Run clang documentation check
    if [ "$USE_COMPILE_DB" = true ]; then
        clang_output=$(clang++ -fsyntax-only \
            -Wdocumentation \
            -Wno-error=documentation \
            "$file" \
            2>&1 || true)
    else
        clang_output=$(clang++ -fsyntax-only \
            -std=c++20 \
            -I"${PROJECT_ROOT}/include" \
            -Wdocumentation \
            -Wno-error=documentation \
            "$file" \
            2>&1 || true)
    fi

    # Filter for documentation warnings
    doc_warnings=$(echo "$clang_output" | grep -E "warning:.*documentation" || true)

    if [ -n "$doc_warnings" ]; then
        warning_count=$(echo "$doc_warnings" | wc -l)
        ((TOTAL_WARNINGS += warning_count))

        echo -e "${YELLOW}Documentation warnings in $file:${NC}" >&2
        echo "$doc_warnings" | sed 's/^/  /' >&2
        echo "" >&2
    fi
done

# Summary
if [ $TOTAL_WARNINGS -gt 0 ]; then
    echo -e "${YELLOW}Found $TOTAL_WARNINGS documentation warning(s)${NC}" >&2
    echo "" >&2
    echo "Fix these warnings or skip with: git commit --no-verify" >&2
    exit 0  # Don't fail, just warn
else
    exit 0
fi
