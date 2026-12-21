"""Rewrites package paths in text files by a move plan ('old,new' lines): /Game/Old/Pkg[.Pkg[_C]] -> /Game/New/Pkg...
Usage: python -I SourceArt/ContentLayout/rewrite_paths.py <plan.csv> <file or folder>..."""
import os, re, sys

EXTENSIONS = ('.h', '.cpp', '.cs', '.ini', '.md', '.py', '.json')

def load(plan):
    with open(plan, encoding='utf-8') as f:
        return dict(line.strip().split(',') for line in f if line.strip())

def files(roots):
    for root in roots:
        if os.path.isfile(root):
            yield root
        for d, _, names in os.walk(root):
            for n in names:
                if n.endswith(EXTENSIONS):
                    yield os.path.join(d, n)

def main():
    moves = load(sys.argv[1])
    rx = re.compile(r'/Game(?:/[A-Za-z0-9_\-]+)+')
    changed = 0
    for path in files(sys.argv[2:]):
        text = open(path, encoding='utf-8', errors='surrogateescape', newline='').read()
        new = rx.sub(lambda m: moves.get(m.group(0), m.group(0)), text)
        if new != text:
            open(path, 'w', encoding='utf-8', errors='surrogateescape', newline='').write(new)
            changed += 1
            print(path)
    print('%d files changed' % changed, file=sys.stderr)

main()
