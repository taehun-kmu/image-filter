#!/bin/bash

# Script to add MIT license headers to source files
# Usage: ./add_license_headers.sh

LICENSE_HEADER_CPP="// SPDX-License-Identifier: MIT
// Copyright (c) 2024 image-filter contributors
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the \"Software\"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

"

LICENSE_HEADER_CMAKE="# SPDX-License-Identifier: MIT
# Copyright (c) 2024 image-filter contributors

"

add_license_to_file() {
    local file="$1"
    local header="$2"

    # Check if file already has license header
    if head -n 3 "$file" | grep -q "SPDX-License-Identifier: MIT"; then
        echo "Skipping $file (already has license header)"
        return 0
    fi

    # Create temporary file with header + original content
    {
        echo -n "$header"
        cat "$file"
    } > "$file.tmp"

    # Replace original file
    mv "$file.tmp" "$file"
    echo "Added license header to $file"
}

echo "Adding MIT license headers to source files..."

# Process all .hpp files
find library/include -name "*.hpp" -type f | while read -r file; do
    add_license_to_file "$file" "$LICENSE_HEADER_CPP"
done

# Process all .cpp files in library/source and library/src
find library/source library/src -name "*.cpp" -type f 2>/dev/null | while read -r file; do
    add_license_to_file "$file" "$LICENSE_HEADER_CPP"
done

# Process test files
find test -name "*.cpp" -type f 2>/dev/null | while read -r file; do
    add_license_to_file "$file" "$LICENSE_HEADER_CPP"
done

# Process example files
find examples -name "*.cpp" -type f 2>/dev/null | while read -r file; do
    add_license_to_file "$file" "$LICENSE_HEADER_CPP"
done

# Process CMakeLists.txt files (only project-specific ones)
for cmakefile in CMakeLists.txt examples/CMakeLists.txt; do
    if [ -f "$cmakefile" ]; then
        add_license_to_file "$cmakefile" "$LICENSE_HEADER_CMAKE"
    fi
done

echo "Done! License headers added to all source files."
