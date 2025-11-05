#!/usr/bin/env python3
"""
Generate Doxygen comment templates for undocumented functions.

This script analyzes C++ source files and generates Doxygen comment
templates for functions that lack documentation.
"""

import argparse
import re
import sys
from pathlib import Path
from typing import List, Dict, Optional, Tuple


class FunctionSignature:
    """Represents a parsed C++ function signature."""

    def __init__(self, return_type: str, name: str, params: List[Tuple[str, str]]):
        self.return_type = return_type.strip()
        self.name = name.strip()
        self.params = params  # List of (type, name) tuples

    def __repr__(self):
        param_str = ', '.join(f'{t} {n}' for t, n in self.params)
        return f'{self.return_type} {self.name}({param_str})'


def extract_functions_from_header(file_path: Path) -> List[FunctionSignature]:
    """
    Extract function signatures from a C++ header file.

    This is a simplified parser that looks for function declarations.
    For production use, consider using libclang or similar.
    """
    content = file_path.read_text(encoding='utf-8')

    # Remove comments
    content = re.sub(r'//.*$', '', content, flags=re.MULTILINE)
    content = re.sub(r'/\*.*?\*/', '', content, flags=re.DOTALL)

    functions = []

    # Simple pattern for function declarations (not perfect but workable)
    # Matches: return_type function_name(params);
    pattern = r'^\s*([a-zA-Z_][\w:<>,\s\*&]*?)\s+([a-zA-Z_]\w*)\s*\(([^)]*)\)\s*(?:const)?\s*;'

    for match in re.finditer(pattern, content, re.MULTILINE):
        return_type = match.group(1).strip()
        func_name = match.group(2).strip()
        params_str = match.group(3).strip()

        # Skip if this looks like a macro or special case
        if return_type.upper() == return_type:  # All caps = likely macro
            continue
        if 'define' in return_type.lower():
            continue

        # Parse parameters
        params = []
        if params_str and params_str != 'void':
            for param in params_str.split(','):
                param = param.strip()
                if not param:
                    continue

                # Try to split type and name
                parts = param.rsplit(None, 1)
                if len(parts) == 2:
                    param_type, param_name = parts
                    # Remove default values
                    param_name = param_name.split('=')[0].strip()
                    params.append((param_type, param_name))
                else:
                    # Just type, no name
                    params.append((param, 'param'))

        functions.append(FunctionSignature(return_type, func_name, params))

    return functions


def check_has_doxygen_comment(file_path: Path, func_name: str) -> bool:
    """
    Check if a function already has a Doxygen comment.

    Looks for /// or /** style comments above the function declaration.
    """
    content = file_path.read_text(encoding='utf-8')
    lines = content.split('\n')

    # Find the function declaration
    for i, line in enumerate(lines):
        if func_name in line and '(' in line:
            # Check previous lines for Doxygen comments
            for j in range(max(0, i - 10), i):
                if '///' in lines[j] or '/**' in lines[j] or '@brief' in lines[j]:
                    return True
            return False

    return False


def generate_doxygen_template(func: FunctionSignature) -> str:
    """Generate a Doxygen comment template for a function."""
    lines = []

    lines.append('/**')
    lines.append(f' * @brief Brief description of {func.name}')
    lines.append(' *')
    lines.append(f' * Detailed description of {func.name}.')
    lines.append(' *')

    # Add parameter documentation
    if func.params:
        for param_type, param_name in func.params:
            lines.append(f' * @param {param_name} Description of {param_name}')

    # Add return documentation if not void
    if func.return_type and func.return_type.lower() != 'void':
        lines.append(' *')
        lines.append(f' * @return Description of return value')

    lines.append(' */')

    return '\n'.join(lines)


def main():
    parser = argparse.ArgumentParser(
        description='Generate Doxygen comment templates for undocumented functions'
    )
    parser.add_argument(
        'files',
        nargs='+',
        type=Path,
        help='Header files to process'
    )
    parser.add_argument(
        '--output-dir',
        type=Path,
        help='Directory to write template files (default: print to stdout)'
    )
    parser.add_argument(
        '--verbose',
        '-v',
        action='store_true',
        help='Verbose output'
    )

    args = parser.parse_args()

    # Create output directory if specified
    if args.output_dir:
        args.output_dir.mkdir(parents=True, exist_ok=True)

    total_functions = 0
    undocumented_functions = 0

    # Process each file
    for file_path in args.files:
        if not file_path.exists():
            print(f"Error: File not found: {file_path}", file=sys.stderr)
            continue

        if args.verbose:
            print(f"\nProcessing: {file_path}")

        functions = extract_functions_from_header(file_path)
        total_functions += len(functions)

        if not functions:
            if args.verbose:
                print(f"  No functions found")
            continue

        # Check which functions lack documentation
        undocumented = []
        for func in functions:
            if not check_has_doxygen_comment(file_path, func.name):
                undocumented.append(func)

        undocumented_functions += len(undocumented)

        if args.verbose:
            print(f"  Found {len(functions)} functions, {len(undocumented)} undocumented")

        # Generate templates
        if undocumented:
            if args.output_dir:
                output_file = args.output_dir / f"{file_path.stem}_templates.txt"
                with output_file.open('w', encoding='utf-8') as f:
                    f.write(f"// Templates for: {file_path}\n")
                    f.write(f"// Generated by generate_doc_templates.py\n\n")

                    for func in undocumented:
                        f.write(f"// Function: {func}\n")
                        f.write(generate_doxygen_template(func))
                        f.write("\n\n")

                if args.verbose:
                    print(f"  Wrote templates to: {output_file}")
            else:
                # Print to stdout
                print(f"\n// Templates for: {file_path}")
                print("// " + "=" * 60)
                for func in undocumented:
                    print(f"\n// Function: {func}")
                    print(generate_doxygen_template(func))

    # Print summary
    print(f"\n{'='*60}", file=sys.stderr)
    print(f"Summary:", file=sys.stderr)
    print(f"  Total functions found:     {total_functions}", file=sys.stderr)
    print(f"  Undocumented functions:    {undocumented_functions}", file=sys.stderr)
    print(f"  Documentation coverage:    {((total_functions - undocumented_functions) / total_functions * 100):.1f}%" if total_functions > 0 else "N/A", file=sys.stderr)

    return 0


if __name__ == '__main__':
    sys.exit(main())
