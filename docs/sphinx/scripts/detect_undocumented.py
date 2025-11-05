#!/usr/bin/env python3
"""
Detect undocumented public API members using Doxygen XML output.

This script analyzes Doxygen XML to find public classes, functions,
and methods that lack documentation.
"""

import argparse
import sys
import xml.etree.ElementTree as ET
from pathlib import Path
from typing import List, Dict, Set


class UndocumentedMember:
    """Represents an undocumented API member."""

    def __init__(self, kind: str, name: str, file: str, line: int, reason: str):
        self.kind = kind
        self.name = name
        self.file = file
        self.line = line
        self.reason = reason

    def __repr__(self):
        return f"{self.file}:{self.line} - {self.kind} '{self.name}': {self.reason}"


def parse_doxygen_xml(xml_dir: Path) -> List[UndocumentedMember]:
    """Parse Doxygen XML and find undocumented members."""
    undocumented = []

    index_file = xml_dir / "index.xml"
    if not index_file.exists():
        print(f"Error: Doxygen index.xml not found at {index_file}", file=sys.stderr)
        return undocumented

    # Parse index to get all compound files
    tree = ET.parse(index_file)
    root = tree.getroot()

    for compound in root.findall('.//compound'):
        kind = compound.get('kind')
        refid = compound.get('refid')

        # Only check public API (classes, namespaces, files)
        if kind not in ['class', 'struct', 'namespace', 'file']:
            continue

        # Parse the compound XML file
        compound_file = xml_dir / f"{refid}.xml"
        if not compound_file.exists():
            continue

        try:
            compound_tree = ET.parse(compound_file)
            compound_root = compound_tree.getroot()

            # Check compound documentation
            compound_def = compound_root.find('.//compounddef')
            if compound_def is None:
                continue

            compound_name = compound_def.find('compoundname')
            if compound_name is None:
                continue

            compound_name_text = compound_name.text

            # Get location info
            location = compound_def.find('location')
            file_path = location.get('file', 'unknown') if location is not None else 'unknown'
            line_num = int(location.get('line', 0)) if location is not None else 0

            # Check if compound has brief description
            brief = compound_def.find('briefdescription')
            detailed = compound_def.find('detaileddescription')

            brief_empty = brief is None or not brief.text or brief.text.strip() == ''
            detailed_empty = detailed is None or len(detailed.findall('.//para')) == 0

            if brief_empty and detailed_empty:
                undocumented.append(UndocumentedMember(
                    kind=kind,
                    name=compound_name_text,
                    file=file_path,
                    line=line_num,
                    reason="Missing brief and detailed description"
                ))

            # Check member functions/variables
            for section_def in compound_def.findall('.//sectiondef'):
                section_kind = section_def.get('kind')

                # Only check public members
                if not section_kind.startswith('public'):
                    continue

                for member_def in section_def.findall('memberdef'):
                    member_kind = member_def.get('kind')
                    member_prot = member_def.get('prot', 'public')

                    # Skip non-public members
                    if member_prot != 'public':
                        continue

                    member_name_elem = member_def.find('name')
                    if member_name_elem is None:
                        continue

                    member_name = member_name_elem.text

                    # Get location
                    member_location = member_def.find('location')
                    member_file = member_location.get('file', file_path) if member_location is not None else file_path
                    member_line = int(member_location.get('line', 0)) if member_location is not None else 0

                    # Check documentation
                    member_brief = member_def.find('briefdescription')
                    member_detailed = member_def.find('detaileddescription')

                    member_brief_empty = member_brief is None or not member_brief.text or member_brief.text.strip() == ''
                    member_detailed_empty = member_detailed is None or len(member_detailed.findall('.//para')) == 0

                    issues = []

                    # Check brief description
                    if member_brief_empty:
                        issues.append("missing brief description")

                    # For functions, check parameters and return
                    if member_kind == 'function':
                        # Check parameters
                        params = member_def.findall('.//param')
                        param_docs = member_detailed.findall('.//parameterlist[@kind="param"]/parameteritem') if member_detailed is not None else []

                        if len(params) > 0 and len(param_docs) < len(params):
                            issues.append(f"missing parameter documentation ({len(param_docs)}/{len(params)} documented)")

                        # Check return type
                        return_type = member_def.find('type')
                        if return_type is not None and return_type.text and return_type.text.strip() not in ['void', '']:
                            return_doc = member_detailed.find('.//simplesect[@kind="return"]') if member_detailed is not None else None
                            if return_doc is None:
                                issues.append("missing return value documentation")

                    if issues:
                        undocumented.append(UndocumentedMember(
                            kind=member_kind,
                            name=f"{compound_name_text}::{member_name}",
                            file=member_file,
                            line=member_line,
                            reason=", ".join(issues)
                        ))

        except ET.ParseError as e:
            print(f"Warning: Failed to parse {compound_file}: {e}", file=sys.stderr)
            continue

    return undocumented


def main():
    parser = argparse.ArgumentParser(
        description='Detect undocumented public API members from Doxygen XML'
    )
    parser.add_argument(
        '--xml-dir',
        type=Path,
        required=True,
        help='Directory containing Doxygen XML output'
    )
    parser.add_argument(
        '--output',
        type=Path,
        help='Output file for undocumented list (default: stdout)'
    )
    parser.add_argument(
        '--format',
        choices=['text', 'json', 'markdown'],
        default='text',
        help='Output format'
    )
    parser.add_argument(
        '--fail-threshold',
        type=int,
        default=0,
        help='Exit with error if undocumented count exceeds threshold'
    )

    args = parser.parse_args()

    if not args.xml_dir.exists():
        print(f"Error: XML directory not found: {args.xml_dir}", file=sys.stderr)
        return 1

    # Detect undocumented members
    undocumented = parse_doxygen_xml(args.xml_dir)

    # Sort by file and line
    undocumented.sort(key=lambda x: (x.file, x.line))

    # Format output
    if args.format == 'text':
        output_lines = []
        output_lines.append(f"Found {len(undocumented)} undocumented API members:\n")

        for member in undocumented:
            output_lines.append(f"  {member.file}:{member.line}")
            output_lines.append(f"    {member.kind}: {member.name}")
            output_lines.append(f"    Issue: {member.reason}\n")

        output = '\n'.join(output_lines)

    elif args.format == 'json':
        import json
        data = {
            'total': len(undocumented),
            'members': [
                {
                    'kind': m.kind,
                    'name': m.name,
                    'file': m.file,
                    'line': m.line,
                    'reason': m.reason
                }
                for m in undocumented
            ]
        }
        output = json.dumps(data, indent=2)

    elif args.format == 'markdown':
        output_lines = []
        output_lines.append(f"# Undocumented API Members ({len(undocumented)} found)\n")
        output_lines.append("| File:Line | Kind | Name | Issue |")
        output_lines.append("|-----------|------|------|-------|")

        for member in undocumented:
            output_lines.append(f"| {member.file}:{member.line} | {member.kind} | `{member.name}` | {member.reason} |")

        output = '\n'.join(output_lines)

    # Write output
    if args.output:
        args.output.write_text(output, encoding='utf-8')
        print(f"Wrote report to: {args.output}", file=sys.stderr)
    else:
        print(output)

    # Check threshold
    if len(undocumented) > args.fail_threshold:
        print(f"\nError: Found {len(undocumented)} undocumented members (threshold: {args.fail_threshold})", file=sys.stderr)
        return 1

    return 0


if __name__ == '__main__':
    sys.exit(main())
