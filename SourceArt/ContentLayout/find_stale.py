"""Lists packages under Content that still name an old package path of a move plan ('old,new' lines).
Usage: python -I SourceArt/ContentLayout/find_stale.py <plan.csv>"""
import os, re, sys
old = set(l.split(',')[0] for l in open(sys.argv[1], encoding='utf-8') if l.strip())
rx = re.compile(rb'/Game(?:/[A-Za-z0-9_\-]+)+')
hits = 0
for d, _, names in os.walk('Content'):
    for n in names:
        if n.endswith(('.uasset', '.umap')):
            p = os.path.join(d, n)
            found = sorted({m.decode() for m in rx.findall(open(p, 'rb').read())} & old)
            if found:
                hits += 1
                print(p, found[:3])
print('%d packages with stale paths' % hits, file=sys.stderr)
