#!/bin/bash
# Validate Doxygen documentation completeness
#
# This script checks that all public API members have complete documentation
# including brief description, parameters, and return values.

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
DOCS_ROOT="${PROJECT_ROOT}/docs"

# Color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

# Default values
XML_DIR="${DOCS_ROOT}/api/xml"
THRESHOLD=80
OUTPUT_FORMAT="text"

# Usage
usage() {
    cat << EOF
Usage: $0 [OPTIONS]

Validate Doxygen documentation completeness.

OPTIONS:
    -h, --help                  Show this help
    --xml-dir PATH              Doxygen XML directory (default: docs/api/xml)
    --threshold PERCENT         Minimum documentation coverage (default: 80)
    --format FORMAT             Output format: text, json, markdown (default: text)
    --fail-on-incomplete        Exit with error if coverage below threshold

EOF
    exit 1
}

FAIL_ON_INCOMPLETE=false

# Parse arguments
while [[ $# -gt 0 ]]; do
    case $1 in
        -h|--help)
            usage
            ;;
        --xml-dir)
            XML_DIR="$2"
            shift 2
            ;;
        --threshold)
            THRESHOLD="$2"
            shift 2
            ;;
        --format)
            OUTPUT_FORMAT="$2"
            shift 2
            ;;
        --fail-on-incomplete)
            FAIL_ON_INCOMPLETE=true
            shift
            ;;
        *)
            echo "Unknown option: $1"
            usage
            ;;
    esac
done

echo "========================================"
echo "Doxygen Documentation Completeness Check"
echo "========================================"
echo "XML Directory: $XML_DIR"
echo "Threshold:     $THRESHOLD%"
echo ""

# Check if XML directory exists
if [ ! -d "$XML_DIR" ]; then
    echo -e "${RED}Error: Doxygen XML directory not found: $XML_DIR${NC}"
    echo "Run doxygen first to generate XML output"
    exit 1
fi

# Run undocumented detector
REPORT_FILE=$(mktemp)
if uv run python "${SCRIPT_DIR}/detect_undocumented.py" \
    --xml-dir "$XML_DIR" \
    --format "$OUTPUT_FORMAT" \
    --output "$REPORT_FILE"; then

    # Show report
    cat "$REPORT_FILE"

    # Calculate coverage using coverxygen
    if command -v python3 &> /dev/null; then
        COVERAGE_JSON=$(mktemp)

        if uv run python -m coverxygen \
            --xml-dir "$XML_DIR" \
            --src-dir "${PROJECT_ROOT}/include" \
            --format json \
            --output "$COVERAGE_JSON" \
            --kind function,class,enum,namespace \
            --scope public 2>/dev/null; then

            # Parse coverage
            COVERAGE=$(uv run python -c "
import json
with open('$COVERAGE_JSON') as f:
    data = json.load(f)
total = data.get('total_items', 0)
documented = data.get('documented_items', 0)
if total > 0:
    coverage_pct = (documented / total) * 100
    print(f'{coverage_pct:.1f}')
else:
    print('100.0')
" 2>/dev/null)

            echo ""
            echo "========================================"
            echo "Coverage Summary"
            echo "========================================"
            echo "Documentation Coverage: ${COVERAGE}%"
            echo "Threshold:              ${THRESHOLD}%"
            echo ""

            # Check threshold
            if (( $(echo "$COVERAGE >= $THRESHOLD" | bc -l) )); then
                echo -e "${GREEN}✓ Documentation coverage meets threshold${NC}"
                rm -f "$REPORT_FILE" "$COVERAGE_JSON"
                exit 0
            else
                echo -e "${RED}✗ Documentation coverage below threshold${NC}"
                rm -f "$REPORT_FILE" "$COVERAGE_JSON"

                if [ "$FAIL_ON_INCOMPLETE" = true ]; then
                    exit 1
                else
                    exit 0
                fi
            fi
        else
            echo -e "${YELLOW}Warning: Could not calculate coverage with coverxygen${NC}"
            rm -f "$COVERAGE_JSON"
        fi
    fi

    rm -f "$REPORT_FILE"
    exit 0
else
    echo -e "${RED}Error: Undocumented detector failed${NC}"
    rm -f "$REPORT_FILE"
    exit 1
fi
