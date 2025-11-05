#!/bin/bash
# Check for documentation warnings using Clang
#
# This script uses Clang's -Wdocumentation flag to detect issues with
# Doxygen comments in C++ source files.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"

# Color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Default values
COMPILE_DB="${PROJECT_ROOT}/build/compile_commands.json"
FILES=()
FIX_MODE=false
STRICT_MODE=false

# Usage function
usage() {
    cat << EOF
Usage: $0 [OPTIONS] [FILES...]

Check C++ files for documentation warnings using Clang.

OPTIONS:
    -h, --help              Show this help message
    -d, --compile-db PATH   Path to compile_commands.json (default: build/compile_commands.json)
    -s, --strict            Enable strict mode (fail on any warning)
    --all                   Check all header files in include/

EXAMPLES:
    $0 --all                                    # Check all headers
    $0 include/imagefilter/core/image.hpp      # Check specific file
    $0 -s --all                                 # Strict mode on all files

EOF
    exit 1
}

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            usage
            ;;
        -d|--compile-db)
            COMPILE_DB="$2"
            shift 2
            ;;
        -s|--strict)
            STRICT_MODE=true
            shift
            ;;
        --all)
            # Find all header files
            while IFS= read -r -d '' file; do
                FILES+=("$file")
            done < <(find "${PROJECT_ROOT}/include" -name "*.hpp" -print0)
            shift
            ;;
        -*)
            echo "Unknown option: $1"
            usage
            ;;
        *)
            FILES+=("$1")
            shift
            ;;
    esac
done

# Check if files specified
if [ ${#FILES[@]} -eq 0 ]; then
    echo -e "${RED}Error: No files specified${NC}"
    echo "Use --all to check all files, or specify file paths"
    usage
fi

# Check if clang is available
if ! command -v clang++ &> /dev/null; then
    echo -e "${RED}Error: clang++ not found${NC}"
    echo "Install clang: sudo apt-get install clang"
    exit 1
fi

# Check if compile_commands.json exists
if [ ! -f "${COMPILE_DB}" ]; then
    echo -e "${YELLOW}Warning: compile_commands.json not found at ${COMPILE_DB}${NC}"
    echo "Building without compile database (may have incorrect includes)"
    USE_COMPILE_DB=false
else
    USE_COMPILE_DB=true
    echo "Using compile database: ${COMPILE_DB}"
fi

echo ""
echo "========================================"
echo "Clang Documentation Warning Check"
echo "========================================"
echo "Checking ${#FILES[@]} files"
echo ""

# Counters
TOTAL_FILES=0
FILES_WITH_WARNINGS=0
TOTAL_WARNINGS=0
FILES_WITH_ERRORS=0

# Temporary file for warnings
WARNINGS_FILE=$(mktemp)

# Check each file
for file in "${FILES[@]}"; do
    ((TOTAL_FILES++))

    rel_path="${file#${PROJECT_ROOT}/}"
    printf "Checking %-60s ... " "${rel_path}"

    # Build clang command
    if [ "$USE_COMPILE_DB" = true ]; then
        # Use compile database
        clang_output=$(clang++ -fsyntax-only \
            -Wdocumentation \
            -Wdocumentation-pedantic \
            -Wno-error=documentation \
            "$file" \
            2>&1 || true)
    else
        # Without compile database, use basic includes
        clang_output=$(clang++ -fsyntax-only \
            -std=c++20 \
            -I"${PROJECT_ROOT}/include" \
            -Wdocumentation \
            -Wdocumentation-pedantic \
            -Wno-error=documentation \
            "$file" \
            2>&1 || true)
    fi

    # Filter for documentation warnings only
    doc_warnings=$(echo "$clang_output" | grep -E "warning:.*documentation" || true)

    if [ -z "$doc_warnings" ]; then
        echo -e "${GREEN}✓ OK${NC}"
    else
        # Count warnings
        warning_count=$(echo "$doc_warnings" | wc -l)
        ((TOTAL_WARNINGS += warning_count))
        ((FILES_WITH_WARNINGS++))

        echo -e "${YELLOW}⚠ ${warning_count} warnings${NC}"
        echo "$doc_warnings" | sed 's/^/  /' >> "$WARNINGS_FILE"
        echo "" >> "$WARNINGS_FILE"
    fi
done

echo ""
echo "========================================"
echo "Summary"
echo "========================================"
echo "Total files checked:    ${TOTAL_FILES}"
echo "Files with warnings:    ${FILES_WITH_WARNINGS}"
echo "Total warnings:         ${TOTAL_WARNINGS}"
echo ""

# Show warnings if any
if [ $TOTAL_WARNINGS -gt 0 ]; then
    echo "Documentation Warnings:"
    echo "========================================"
    cat "$WARNINGS_FILE"
    echo ""
fi

# Cleanup
rm -f "$WARNINGS_FILE"

# Exit based on mode
if [ "$STRICT_MODE" = true ] && [ $TOTAL_WARNINGS -gt 0 ]; then
    echo -e "${RED}Strict mode: Failing due to documentation warnings${NC}"
    exit 1
elif [ $TOTAL_WARNINGS -gt 0 ]; then
    echo -e "${YELLOW}Documentation warnings found (not failing in non-strict mode)${NC}"
    exit 0
else
    echo -e "${GREEN}All files have clean documentation!${NC}"
    exit 0
fi
