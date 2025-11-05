#!/bin/bash
# Unified Doxygen Documentation Automation
#
# This script provides a complete workflow for Doxygen documentation:
# 1. Check for undocumented APIs
# 2. Generate documentation templates
# 3. Optionally inject TODO comments
# 4. Validate completeness

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
DOCS_ROOT="${PROJECT_ROOT}/docs"

# Color codes
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m'

print_header() {
    echo ""
    echo -e "${BLUE}========================================"
    echo "$1"
    echo -e "========================================${NC}"
    echo ""
}

# Parse command
COMMAND="${1:-check}"

case $COMMAND in
    check)
        print_header "Checking for Undocumented APIs"

        if [ ! -d "${DOCS_ROOT}/api/xml" ]; then
            echo -e "${RED}Error: Doxygen XML not found${NC}"
            echo "Run: doxygen Doxyfile"
            exit 1
        fi

        uv run python "${SCRIPT_DIR}/detect_undocumented.py" \
            --xml-dir "${DOCS_ROOT}/api/xml" \
            --format markdown \
            --output "${DOCS_ROOT}/undocumented.md"

        echo ""
        echo "Report saved to: ${DOCS_ROOT}/undocumented.md"
        ;;

    generate)
        print_header "Generating Documentation Templates"

        HEADERS=()
        while IFS= read -r -d '' file; do
            HEADERS+=("$file")
        done < <(find "${PROJECT_ROOT}/include" -name "*.hpp" -print0)

        if [ ${#HEADERS[@]} -eq 0 ]; then
            echo "No header files found"
            exit 0
        fi

        OUTPUT_DIR="${DOCS_ROOT}/doc_templates"
        mkdir -p "$OUTPUT_DIR"

        uv run python "${SCRIPT_DIR}/generate_doc_templates.py" \
            "${HEADERS[@]}" \
            --output-dir "$OUTPUT_DIR" \
            --verbose

        echo ""
        echo "Templates saved to: $OUTPUT_DIR"
        ;;

    inject-todos)
        print_header "Injecting TODO Comments"

        REPORT_FILE="${DOCS_ROOT}/undocumented.md"
        if [ ! -f "$REPORT_FILE" ]; then
            echo -e "${YELLOW}No undocumented report found${NC}"
            echo "Run: $0 check"
            exit 1
        fi

        uv run python "${SCRIPT_DIR}/inject_todo_comments.py" \
            --report "$REPORT_FILE" \
            --max-todos 20 \
            --dry-run

        echo ""
        read -p "Proceed with injection? (y/N): " -n 1 -r
        echo

        if [[ $REPLY =~ ^[Yy]$ ]]; then
            uv run python "${SCRIPT_DIR}/inject_todo_comments.py" \
                --report "$REPORT_FILE" \
                --max-todos 20
        else
            echo "Cancelled"
        fi
        ;;

    validate)
        print_header "Validating Documentation Completeness"

        "${SCRIPT_DIR}/validate_doxygen_completeness.sh" \
            --xml-dir "${DOCS_ROOT}/api/xml" \
            --threshold 80 \
            --format text
        ;;

    full)
        print_header "Full Documentation Automation Workflow"

        echo "Step 1/4: Checking for undocumented APIs..."
        $0 check

        echo ""
        echo "Step 2/4: Generating templates..."
        $0 generate

        echo ""
        echo "Step 3/4: Validating completeness..."
        $0 validate

        echo ""
        echo -e "${GREEN}Workflow complete!${NC}"
        echo ""
        echo "Next steps:"
        echo "  1. Review: ${DOCS_ROOT}/undocumented.md"
        echo "  2. Use templates: ${DOCS_ROOT}/doc_templates/"
        echo "  3. Optionally inject TODOs: $0 inject-todos"
        ;;

    *)
        cat << EOF
Usage: $0 COMMAND

Automate Doxygen documentation tasks.

COMMANDS:
    check               Check for undocumented APIs
    generate            Generate documentation templates
    inject-todos        Inject TODO comments (interactive)
    validate            Validate documentation completeness
    full                Run complete workflow (check + generate + validate)

EXAMPLES:
    $0 check                    # Find undocumented APIs
    $0 generate                 # Generate templates for all headers
    $0 full                     # Run complete workflow

EOF
        exit 1
        ;;
esac
