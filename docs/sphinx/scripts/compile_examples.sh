#!/bin/bash
# Compile extracted code examples to validate documentation accuracy
#
# This script compiles C++ code examples extracted from documentation
# against the imagefilter library to ensure they remain valid.

set -e  # Exit on error

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
EXAMPLES_DIR="${1:-${SCRIPT_DIR}/../examples_temp}"
BUILD_DIR="${2:-${PROJECT_ROOT}/build}"

echo "========================================"
echo "Documentation Example Compilation Check"
echo "========================================"
echo "Project root: ${PROJECT_ROOT}"
echo "Examples dir: ${EXAMPLES_DIR}"
echo "Build dir: ${BUILD_DIR}"
echo ""

# Check if examples directory exists
if [ ! -d "${EXAMPLES_DIR}" ]; then
    echo "ERROR: Examples directory not found: ${EXAMPLES_DIR}"
    echo "Run extract_examples.py first to extract code examples."
    exit 1
fi

# Check if build directory exists
if [ ! -d "${BUILD_DIR}" ]; then
    echo "ERROR: Build directory not found: ${BUILD_DIR}"
    echo "Build the project first with: mkdir build && cd build && cmake .. && make"
    exit 1
fi

# Find compiler
CXX="${CXX:-g++}"
if ! command -v "${CXX}" &> /dev/null; then
    echo "ERROR: C++ compiler not found: ${CXX}"
    exit 1
fi

echo "Using compiler: ${CXX}"
echo ""

# Compilation flags
INCLUDE_FLAGS="-I${PROJECT_ROOT}/include"
LIBRARY_FLAGS="-L${BUILD_DIR} -limagefilter"
CXX_FLAGS="-std=c++20 -Wall -Wextra"
OPENCV_FLAGS="$(pkg-config --cflags --libs opencv4 2>/dev/null || echo '')"

# Count examples
EXAMPLE_FILES=($(find "${EXAMPLES_DIR}" -name "example_*.cpp" | sort))
TOTAL=${#EXAMPLE_FILES[@]}

if [ ${TOTAL} -eq 0 ]; then
    echo "No example files found in ${EXAMPLES_DIR}"
    exit 0
fi

echo "Found ${TOTAL} example files to compile"
echo ""

# Compilation results
PASSED=0
FAILED=0
SKIPPED=0
FAILED_FILES=()

# Compile each example
for example_file in "${EXAMPLE_FILES[@]}"; do
    basename=$(basename "${example_file}")
    output_binary="${EXAMPLES_DIR}/${basename%.cpp}.out"

    # Extract source information from comment
    source_info=$(head -n 1 "${example_file}" | sed 's|// Extracted from: ||')

    printf "Compiling %-20s (from %s) ... " "${basename}" "${source_info}"

    # Check if example is a complete program or snippet
    if grep -q "int main" "${example_file}"; then
        # Try to compile as complete program
        if ${CXX} ${CXX_FLAGS} ${INCLUDE_FLAGS} "${example_file}" ${LIBRARY_FLAGS} ${OPENCV_FLAGS} -o "${output_binary}" 2>&1 | tee "${example_file}.log" > /dev/null; then
            echo "✓ PASS"
            ((PASSED++))
            rm -f "${output_binary}" "${example_file}.log"
        else
            echo "✗ FAIL"
            ((FAILED++))
            FAILED_FILES+=("${basename} (${source_info})")
        fi
    else
        # Snippet without main() - try syntax check only
        if ${CXX} ${CXX_FLAGS} ${INCLUDE_FLAGS} -fsyntax-only "${example_file}" 2>&1 | tee "${example_file}.log" > /dev/null; then
            echo "✓ PASS (syntax)"
            ((PASSED++))
            rm -f "${example_file}.log"
        else
            # Some snippets may intentionally be partial - check for common indicators
            if grep -qE "^\s*//.*snippet|^\s*//.*partial|^\s*//.*example only" "${example_file}"; then
                echo "○ SKIP (partial snippet)"
                ((SKIPPED++))
                rm -f "${example_file}.log"
            else
                echo "✗ FAIL"
                ((FAILED++))
                FAILED_FILES+=("${basename} (${source_info})")
            fi
        fi
    fi
done

echo ""
echo "========================================"
echo "Compilation Summary"
echo "========================================"
echo "Total examples: ${TOTAL}"
echo "Passed:         ${PASSED}"
echo "Failed:         ${FAILED}"
echo "Skipped:        ${SKIPPED}"
echo ""

if [ ${FAILED} -gt 0 ]; then
    echo "Failed examples:"
    for failed_file in "${FAILED_FILES[@]}"; do
        echo "  - ${failed_file}"
    done
    echo ""
    echo "Check *.log files in ${EXAMPLES_DIR} for error details"
    exit 1
fi

echo "All documentation examples compile successfully!"
exit 0
