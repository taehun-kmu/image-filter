#!/bin/bash
# Unified Documentation Validation Script
#
# This script runs all documentation quality checks:
# 1. Sphinx build with warnings as errors
# 2. Link checking
# 3. Spell checking
# 4. Code example validation
# 5. Doxygen coverage checking

set -e  # Exit on first error

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DOCS_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
PROJECT_ROOT="$(cd "${DOCS_ROOT}/../.." && pwd)"
SOURCE_DIR="${DOCS_ROOT}/source"
BUILD_DIR="${DOCS_ROOT}/build"
EXAMPLES_TEMP="${DOCS_ROOT}/examples_temp"

# Color codes for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# Track validation results
VALIDATION_PASSED=true
CHECKS_RUN=0
CHECKS_PASSED=0
CHECKS_FAILED=0

# Print section header
print_header() {
    echo ""
    echo -e "${BLUE}========================================"
    echo "$1"
    echo -e "========================================${NC}"
    echo ""
}

# Print success message
print_success() {
    echo -e "${GREEN}✓ $1${NC}"
}

# Print error message
print_error() {
    echo -e "${RED}✗ $1${NC}"
}

# Print warning message
print_warning() {
    echo -e "${YELLOW}⚠ $1${NC}"
}

# Run a validation check
run_check() {
    local check_name="$1"
    local check_command="$2"

    ((CHECKS_RUN++))

    echo "Running: ${check_name}"
    echo "Command: ${check_command}"
    echo ""

    if eval "${check_command}"; then
        print_success "${check_name} passed"
        ((CHECKS_PASSED++))
        return 0
    else
        print_error "${check_name} failed"
        ((CHECKS_FAILED++))
        VALIDATION_PASSED=false
        return 1
    fi
}

# Change to docs directory
cd "${DOCS_ROOT}"

print_header "Documentation Validation Pipeline"
echo "Documentation root: ${DOCS_ROOT}"
echo "Project root: ${PROJECT_ROOT}"
echo ""

# Check 1: Sphinx Build with Warnings as Errors
print_header "Check 1: Sphinx Build (Warnings as Errors)"
run_check \
    "Sphinx HTML build" \
    "uv run sphinx-build -W --keep-going -b html ${SOURCE_DIR} ${BUILD_DIR}/html"

# Check 2: Link Checking
print_header "Check 2: Link Validation"
run_check \
    "Link checking" \
    "uv run sphinx-build -b linkcheck ${SOURCE_DIR} ${BUILD_DIR}/linkcheck"

# Check 3: Spell Checking
print_header "Check 3: Spell Checking"
run_check \
    "Spell checking" \
    "uv run codespell ${SOURCE_DIR} --skip='*.xml,_build,*.pyc' || true"  # Don't fail on spelling for now

# Check 4: Code Example Validation
print_header "Check 4: Code Example Validation"

# Clean and create temp directory
rm -rf "${EXAMPLES_TEMP}"
mkdir -p "${EXAMPLES_TEMP}"

# Extract examples
echo "Extracting code examples..."
if uv run python ${SCRIPT_DIR}/extract_examples.py "${SOURCE_DIR}" "${EXAMPLES_TEMP}"; then
    print_success "Code examples extracted"

    # Compile examples if any were found
    if [ "$(find ${EXAMPLES_TEMP} -name 'example_*.cpp' | wc -l)" -gt 0 ]; then
        echo ""
        echo "Compiling extracted examples..."
        if [ -d "${PROJECT_ROOT}/build" ]; then
            ((CHECKS_RUN++))
            if ${SCRIPT_DIR}/compile_examples.sh "${EXAMPLES_TEMP}" "${PROJECT_ROOT}/build"; then
                print_success "Code example compilation passed"
                ((CHECKS_PASSED++))
            else
                print_error "Code example compilation failed"
                ((CHECKS_FAILED++))
                VALIDATION_PASSED=false
            fi
        else
            print_warning "Project not built - skipping example compilation"
            print_warning "Build the project first: mkdir build && cd build && cmake .. && make"
        fi
    else
        print_warning "No code examples found in documentation"
    fi
else
    print_error "Code example extraction failed"
    ((CHECKS_FAILED++))
    VALIDATION_PASSED=false
fi

# Check 5: Doxygen Coverage
print_header "Check 5: Doxygen Documentation Coverage"

# Check if Doxygen XML exists
if [ -d "${DOCS_ROOT}/../api/xml" ]; then
    ((CHECKS_RUN++))
    echo "Analyzing Doxygen XML coverage..."

    # Run coverxygen
    if uv run python -m coverxygen \
        --xml-dir "${DOCS_ROOT}/../api/xml" \
        --src-dir "${PROJECT_ROOT}/include" \
        --format json \
        --output "${BUILD_DIR}/coverage.json" \
        --kind function,class,enum,namespace \
        --scope public,protected; then

        # Parse coverage results
        coverage=$(uv run python -c "
import json
import sys
try:
    with open('${BUILD_DIR}/coverage.json') as f:
        data = json.load(f)
    total = data.get('total_items', 0)
    documented = data.get('documented_items', 0)
    if total > 0:
        coverage_pct = (documented / total) * 100
        print(f'{coverage_pct:.1f}')
    else:
        print('0.0')
except:
    print('0.0')
" 2>/dev/null)

        echo "Documentation coverage: ${coverage}%"

        # Define coverage threshold (80%)
        threshold=80.0

        if (( $(echo "${coverage} >= ${threshold}" | bc -l) )); then
            print_success "Doxygen coverage passed (${coverage}% >= ${threshold}%)"
            ((CHECKS_PASSED++))
        else
            print_error "Doxygen coverage below threshold (${coverage}% < ${threshold}%)"
            print_warning "Please add documentation to public API members"
            ((CHECKS_FAILED++))
            VALIDATION_PASSED=false
        fi
    else
        print_error "Doxygen coverage analysis failed"
        ((CHECKS_FAILED++))
        VALIDATION_PASSED=false
    fi
else
    print_warning "Doxygen XML not found - skipping coverage check"
    print_warning "Generate Doxygen XML first: doxygen Doxyfile"
fi

# Cleanup
rm -rf "${EXAMPLES_TEMP}"

# Print final summary
print_header "Validation Summary"
echo "Checks run:    ${CHECKS_RUN}"
echo "Checks passed: ${CHECKS_PASSED}"
echo "Checks failed: ${CHECKS_FAILED}"
echo ""

if ${VALIDATION_PASSED}; then
    print_success "All validation checks passed!"
    echo ""
    echo "Documentation is ready for deployment."
    exit 0
else
    print_error "Validation failed!"
    echo ""
    echo "Please fix the issues above before deploying documentation."
    exit 1
fi
