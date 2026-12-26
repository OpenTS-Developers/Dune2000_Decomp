"""Check the #line directives in code/. The first one in a file, above the includes, gives the path that the executable records. After it they
come in pairs: a recorded number above a Random or assert call, then the file's own number below it. All use the same path, because a
second path would change VC5's numbering. Two recorded numbers of one function must also leave room for the source between them.
--rewrite corrects the file's own numbers."""

import argparse
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
DIRECTIVE = re.compile(r'#line (\d+) "([^"]*)"$')
CALL = re.compile(r'\b__LINE__\b|\b(?:assert|ASSERT)\(')
FUNCTION = re.compile(r'^[A-Za-z_].*\)\s*(const)?$')


def check(path, rewrite):
    """The number of restores and the errors of one file."""
    data = path.read_bytes().decode('latin-1')
    lines = data.split('\n')
    relative = path.relative_to(ROOT).as_posix()
    errors, restores, name, recorded, previous, function, source = [], 0, None, None, None, '', 0
    for index, raw in enumerate(lines):
        text = raw.rstrip('\r')
        if text.lstrip().startswith('#line'):
            match = DIRECTIVE.match(text)
            if not match:
                errors.append(f'{relative}:{index + 1}: unknown form of #line')
            elif name and match[2] != name:
                errors.append(f'{relative}:{index + 1}: a second path')
            elif name and recorded is None:
                recorded, opened, called = int(match[1]), index + 1, False
            else:
                if name and not called:
                    errors.append(f'{relative}:{index + 1}: no recorded call before this #line')
                name, restores, recorded = match[2], restores + 1, None
                right = f'#line {index + 2} "{name}"'
                if text != right and rewrite:
                    lines[index] = raw.replace(text, right)
                elif text != right:
                    errors.append(f'{relative}:{index + 1}: expected {right}')
            continue
        source += 1
        if FUNCTION.match(text):
            function, previous = text, None
        if recorded is None:
            continue
        if CALL.search(text) and not text.lstrip().startswith('//'):
            called = True
            if previous:
                room, taken = recorded - previous[0], source - previous[1]
                if room < 0 or taken > room:
                    errors.append(f'{relative}:{index + 1}: {room} lines from {previous[0]} to {recorded}, ours {taken}: {function[:60]}')
            previous = recorded, source
        recorded += 1
    if recorded is not None:
        errors.append(f'{relative}:{opened}: no #line returns to the file')
    if rewrite and (updated := '\n'.join(lines)) != data:
        path.write_bytes(updated.encode('latin-1'))
    return restores, errors


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rewrite', action='store_true')
    args = parser.parse_args()
    results = [check(path, args.rewrite) for path in sorted((ROOT / 'code').rglob('*.cpp'))]
    errors = [error for _, found in results for error in found]
    print('\n'.join(errors) if errors else f'{sum(count for count, _ in results)} #line numbers of the source files checked')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
