"""Check the #line directives in code/. The first one in a file, above the includes, gives the path that the executable records. After it they
come in pairs: a recorded number above a Random or assert call, then the file's own number below it. The game files name the path with
SOURCE_FILE and give the numbers of 1.02, 1.03 and 1.06 with SOURCE_LINE where they differ. The movie files write the path out. A file uses
one path, because a second path would change VC5's numbering. Two recorded numbers of one function must also leave room for the source
between them. --rewrite corrects the file's own numbers."""

import argparse
import operator
from pathlib import Path
import re
import sys

ROOT = Path(__file__).resolve().parents[1]
DIRECTIVE = re.compile(r'#line (?:(\d+)|SOURCE_LINE\((\d+), (\d+), (\d+)\)) (SOURCE_FILE\([\w.]+\)|"[^"]*")$')
OPENING = re.compile(r'#line (\d+) "C:\\\\MsDev\\\\Projects\\\\July2000\\\\(code|MovieCode)\\\\([\w.]+)"$')
GUARD = re.compile(r'DUNE_PATCH (<=|==|>) (\d+)')
COMPARE = {'<=': operator.le, '==': operator.eq, '>': operator.gt}
CALL = re.compile(r'\b__LINE__\b|\b(?:assert|ASSERT)\(')
FUNCTION = re.compile(r'^[A-Za-z_].*\)\s*(const)?$')


def selected_lines(lines, patch):
    """Select the recorded call for one release, retaining physical indices for restores."""
    stack = []
    active = True
    for index, raw in enumerate(lines):
        text = raw.strip()
        if text.startswith(('#if', '#elif')):
            guard = GUARD.fullmatch(text.partition(' ')[2])
            select = COMPARE[guard[1]](patch, int(guard[2])) if guard else None
            if text.startswith('#elif'):
                parent, taken = stack.pop()
                active = parent and not taken
                stack.append((parent, taken or select))
            else:
                stack.append((active, select))
            if select is not None:
                active = active and select
                continue
        elif text == '#else' and stack and stack[-1][1] is not None:
            parent, select = stack[-1]
            active = parent and not select
            continue
        elif text.startswith('#endif') and stack:
            active, select = stack.pop()
            if select is not None:
                continue
        if active:
            yield index, raw


def check(path, rewrite, patch=106):
    """The number of restores and the errors of one file."""
    data = path.read_bytes().decode('latin-1')
    lines = data.split('\n')
    relative = path.relative_to(ROOT).as_posix()
    errors, restores, name, recorded, previous, function, source = [], 0, None, None, None, '', 0
    for index, raw in selected_lines(lines, patch):
        text = raw.rstrip('\r')
        if text.lstrip().startswith('#line'):
            match = DIRECTIVE.match(text) if name else OPENING.match(text)
            if match and not name:
                restores += 1
                name = text.partition(match[1] + ' ')[2] if match[2] == 'MovieCode' else f'SOURCE_FILE({match[3]})'
                right = text.replace(f'#line {match[1]} ', f'#line {index + 2} ')
                if text != right and rewrite:
                    lines[index] = raw.replace(text, right)
                elif text != right:
                    errors.append(f'{relative}:{index + 1}: expected {right}')
            elif not match:
                errors.append(f'{relative}:{index + 1}: unknown form of #line')
            elif match[5] != name:
                errors.append(f'{relative}:{index + 1}: a second path')
            elif recorded is None:
                recorded = int(match[1] or match[{102: 2, 103: 3, 106: 4}[patch]])
                opened, called = index + 1, False
                if index + 1 < len(lines) and lines[index + 1].lstrip().startswith('#'):
                    errors.append(f'{relative}:{opened}: directive between the recorded number and its source line')
            else:
                if not called:
                    errors.append(f'{relative}:{index + 1}: no recorded call before this #line')
                restores, recorded = restores + 1, None
                right = f'#line {index + 2} {name}'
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
    paths = sorted((ROOT / 'code').rglob('*.cpp'))
    results = [check(path, args.rewrite) for path in paths]
    results.extend(check(path, args.rewrite, patch) for patch in (103, 102) for path in paths if re.search(rb'DUNE_PATCH|SOURCE_LINE', path.read_bytes()))
    errors = [error for _, found in results for error in found]
    print('\n'.join(errors) if errors else f'{sum(count for count, _ in results)} #line numbers of the source files checked')
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main())
