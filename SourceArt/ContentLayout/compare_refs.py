"""Compares the package references of moved assets with their originals in git (HEAD, Git LFS objects), mapped through
the move plan: lists assets that lost a reference (ContentLayout). Usage: python -I compare_refs.py <plan.csv>"""
import os, re, subprocess, sys
plan = dict(l.strip().split(',') for l in open(sys.argv[1], encoding='utf-8') if l.strip())
rx = re.compile(rb'/Game(?:/[A-Za-z0-9_\-]+)+')
refs = lambda data: {m.decode() for m in rx.findall(data)}
lost = 0
for old, new in plan.items():
    for ext in ('.uasset', '.umap'):
        nf = 'Content/' + new[6:] + ext
        if os.path.exists(nf): break
    pointer = subprocess.run(['git', 'cat-file', '-p', 'HEAD:Content/' + old[6:] + ext], capture_output=True).stdout
    oid = re.search(rb'oid sha256:([0-9a-f]+)', pointer)
    if not oid: continue
    oid = oid.group(1).decode()
    blob = os.path.join('.git', 'lfs', 'objects', oid[:2], oid[2:4], oid)
    if not os.path.exists(blob): print('no lfs object', old); continue
    want = {plan.get(r, r) for r in refs(open(blob, 'rb').read())}
    missing = sorted(r for r in want - refs(open(nf, 'rb').read()) if not r.startswith(new))
    if missing:
        lost += 1
        print(new, missing[:4])
print('%d assets lost references' % lost, file=sys.stderr)
