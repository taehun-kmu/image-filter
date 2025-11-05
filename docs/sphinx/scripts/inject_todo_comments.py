#!/usr/bin/env python3
"""
Inject TODO comments for undocumented functions.

This script adds TODO comments to C++ source files for functions
that lack documentation, creating trackable technical debt items.
"""

import argparse
import re
import sys
from pathlib import Path
from typing import List, Tuple


def find_function_declaration(lines: List[str], func_name: str, start_line: int) -> int:
    """
    Find the line number where a function is declared.

    Returns the line number, or -1 if not found.
    """
    # Start searching from start_line (convert from 1-indexed to 0-indexed)
    search_start = max(0, start_line - 1)

    for i in range(search_start, len(lines)):
        if func_name in lines[i] and '(' in lines[i]:
            return i
    return -1


def has_comment_above(lines: List[str], line_num: int) -> bool:
    """Check if there's already a comment above the given line."""
    if line_num == 0:
        return False

    # Check a few lines above
    for i in range(max(0, line_num - 5), line_num):
        line = lines[i].strip()
        if line.startswith('//') or line.startswith('/*') or line.startswith('*'):
            return True

    return False


def inject_todo(file_path: Path, func_name: str, line_num: int, issue: str, dry_run: bool = False) -> bool:
    """
    Inject a TODO comment for an undocumented function.

    Returns True if comment was injected, False otherwise.
    """
    if not file_path.exists():
        print(f"Warning: File not found: {file_path}", file=sys.stderr)
        return False

    # Read file
    content = file_path.read_text(encoding='utf-8')
    lines = content.split('\n')

    # Find the function declaration
    func_line = find_function_declaration(lines, func_name, line_num)
    if func_line == -1:
        print(f"Warning: Could not find function '{func_name}' in {file_path}", file=sys.stderr)
        return False

    # Check if there's already a comment
    if has_comment_above(lines, func_line):
        return False

    # Get indentation of function line
    func_line_text = lines[func_line]
    indent = len(func_line_text) - len(func_line_text.lstrip())
    indent_str = ' ' * indent

    # Create TODO comment
    todo_lines = [
        f"{indent_str}// TODO(documentation): Add Doxygen comment",
        f"{indent_str}// Missing: {issue}",
    ]

    # Insert comment lines
    for i, todo_line in enumerate(todo_lines):
        lines.insert(func_line + i, todo_line)

    if dry_run:
        print(f"Would inject TODO at {file_path}:{func_line + 1}")
        return True

    # Write back to file
    new_content = '\n'.join(lines)
    file_path.write_text(new_content, encoding='utf-8')

    print(f"✓ Injected TODO at {file_path}:{func_line + 1}")
    return True


def parse_undocumented_report(report_file: Path) -> List[Tuple[str, str, int, str]]:
    """
    Parse undocumented members report.

    Returns list of (file, function, line, issue) tuples.
    """
    if not report_file.exists():
        return []

    content = report_file.read_text(encoding='utf-8')
    undocumented = []

    # Parse markdown table format
    for line in content.split('\n'):
        line = line.strip()
        if not line.startswith('|') or 'File:Line' in line or '---' in line:
            continue

        # Parse: | file:line | kind | name | issue |
        parts = [p.strip() for p in line.split('|')]
        if len(parts) < 5:
            continue

        # Extract file and line
        file_line = parts[1]
        if ':' not in file_line:
            continue

        file_path, line_num = file_line.rsplit(':', 1)
        try:
            line_num = int(line_num)
        except ValueError:
            continue

        # Extract function name (remove backticks and namespace)
        func_name = parts[3].strip('`')
        if '::' in func_name:
            func_name = func_name.split('::')[-1]

        # Extract issue
        issue = parts[4]

        undocumented.append((file_path, func_name, line_num, issue))

    return undocumented


def main():
    parser = argparse.ArgumentParser(
        description='Inject TODO comments for undocumented functions'
    )
    parser.add_argument(
        '--report',
        type=Path,
        required=True,
        help='Undocumented members report (markdown format)'
    )
    parser.add_argument(
        '--dry-run',
        action='store_true',
        help='Show what would be done without modifying files'
    )
    parser.add_argument(
        '--max-todos',
        type=int,
        default=50,
        help='Maximum number of TODOs to inject (default: 50)'
    )

    args = parser.parse_args()

    if not args.report.exists():
        print(f"Error: Report file not found: {args.report}", file=sys.stderr)
        return 1

    # Parse report
    undocumented = parse_undocumented_report(args.report)

    if not undocumented:
        print("No undocumented members found in report")
        return 0

    print(f"Found {len(undocumented)} undocumented members")
    print(f"Will inject up to {args.max_todos} TODO comments")
    if args.dry_run:
        print("(Dry run mode - no files will be modified)")
    print("")

    # Inject TODOs
    injected_count = 0

    for file_path_str, func_name, line_num, issue in undocumented[:args.max_todos]:
        file_path = Path(file_path_str)

        if inject_todo(file_path, func_name, line_num, issue, args.dry_run):
            injected_count += 1

    print("")
    print(f"Summary: {injected_count} TODO comments {'would be ' if args.dry_run else ''}injected")

    return 0


if __name__ == '__main__':
    sys.exit(main())
