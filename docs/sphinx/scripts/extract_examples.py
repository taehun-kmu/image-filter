#!/usr/bin/env python3
"""
Extract code examples from Sphinx documentation for validation.

This script extracts C++ code blocks from reStructuredText and Markdown
documentation files and saves them to temporary files for compilation testing.
"""

import argparse
import re
import sys
from pathlib import Path
from typing import List, Tuple


def extract_rst_code_blocks(file_path: Path) -> List[Tuple[int, str]]:
    """
    Extract C++ code blocks from reStructuredText files.

    Returns:
        List of (line_number, code) tuples
    """
    content = file_path.read_text(encoding='utf-8')
    examples = []

    # Pattern for .. code-block:: cpp or c++
    pattern = r'^\.\.\s+code-block::\s+(cpp|c\+\+)\s*$'
    lines = content.split('\n')

    i = 0
    while i < len(lines):
        match = re.match(pattern, lines[i].strip())
        if match:
            start_line = i + 1
            # Skip any options like :linenos:
            while i + 1 < len(lines) and lines[i + 1].strip().startswith(':'):
                i += 1

            # Skip blank line after options
            if i + 1 < len(lines) and not lines[i + 1].strip():
                i += 1

            # Extract indented code
            code_lines = []
            base_indent = None
            i += 1

            while i < len(lines):
                line = lines[i]
                if not line.strip():  # Keep blank lines in code
                    if code_lines:  # Only if we've started collecting code
                        code_lines.append('')
                    i += 1
                    continue

                # Detect indentation
                stripped = line.lstrip()
                indent = len(line) - len(stripped)

                if base_indent is None and stripped:
                    base_indent = indent

                # If dedented below code block level, we're done
                if base_indent is not None and indent < base_indent and stripped:
                    break

                # Add line with relative indentation
                if base_indent is not None:
                    relative_line = ' ' * (indent - base_indent) + stripped
                    code_lines.append(relative_line)

                i += 1

            if code_lines:
                code = '\n'.join(code_lines)
                examples.append((start_line, code))
        else:
            i += 1

    return examples


def extract_md_code_blocks(file_path: Path) -> List[Tuple[int, str]]:
    """
    Extract C++ code blocks from Markdown files.

    Returns:
        List of (line_number, code) tuples
    """
    content = file_path.read_text(encoding='utf-8')
    examples = []

    # Pattern for ```cpp or ```c++
    lines = content.split('\n')

    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if line.startswith('```cpp') or line.startswith('```c++'):
            start_line = i + 1
            code_lines = []
            i += 1

            # Extract code until closing ```
            while i < len(lines):
                if lines[i].strip() == '```':
                    break
                code_lines.append(lines[i])
                i += 1

            if code_lines:
                code = '\n'.join(code_lines)
                examples.append((start_line, code))

        i += 1

    return examples


def extract_examples_from_file(file_path: Path) -> List[Tuple[int, str]]:
    """Extract code examples from a documentation file."""
    if file_path.suffix == '.rst':
        return extract_rst_code_blocks(file_path)
    elif file_path.suffix == '.md':
        return extract_md_code_blocks(file_path)
    else:
        return []


def main():
    parser = argparse.ArgumentParser(
        description='Extract C++ code examples from documentation'
    )
    parser.add_argument(
        'source_dir',
        type=Path,
        help='Documentation source directory'
    )
    parser.add_argument(
        'output_dir',
        type=Path,
        help='Output directory for extracted examples'
    )
    parser.add_argument(
        '--verbose',
        '-v',
        action='store_true',
        help='Verbose output'
    )

    args = parser.parse_args()

    # Create output directory
    args.output_dir.mkdir(parents=True, exist_ok=True)

    # Find all documentation files
    doc_files = []
    doc_files.extend(args.source_dir.rglob('*.rst'))
    doc_files.extend(args.source_dir.rglob('*.md'))

    total_examples = 0
    example_id = 1

    # Extract examples from each file
    for doc_file in sorted(doc_files):
        examples = extract_examples_from_file(doc_file)

        if not examples:
            continue

        rel_path = doc_file.relative_to(args.source_dir)

        for line_num, code in examples:
            # Create output filename
            output_file = args.output_dir / f"example_{example_id:03d}.cpp"

            # Add comment with source information
            header = f"// Extracted from: {rel_path}:{line_num}\n\n"
            output_file.write_text(header + code, encoding='utf-8')

            if args.verbose:
                print(f"Extracted example {example_id} from {rel_path}:{line_num}")

            example_id += 1
            total_examples += 1

    print(f"Extracted {total_examples} code examples to {args.output_dir}")
    return 0


if __name__ == '__main__':
    sys.exit(main())
