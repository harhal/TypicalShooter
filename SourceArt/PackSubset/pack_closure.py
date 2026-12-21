"""Lists the files of a Fab pack that tracked content uses (SlumsBiome R8).

Run from the project root: python -I SourceArt/PackSubset/pack_closure.py ThirdParty/PA_UrbanCity
Follows /Game/<Pack>/... package names inside the tracked .uasset / .umap files and, recursively, inside the pack's
own files; writes the list to Saved/PackClosure.txt (input of shrink_textures.py) and prints sizes. Commit exactly
those files: `git add --pathspec-from-file=Saved/PackClosure.txt`.
"""
import os, re, subprocess, sys

pack = sys.argv[1]
pattern = re.compile(rb'/Game/' + pack.encode() + rb'/[A-Za-z0-9_/\-]+')

def refs(path):
    with open(path, 'rb') as f:
        data = f.read()
    found = set()
    for name in pattern.findall(data):
        file = 'Content' + name.decode()[len('/Game'):]
        for ext in ('.uasset', '.umap'):
            if os.path.isfile(file + ext):
                found.add(file + ext)
    return found

tracked = subprocess.run(['git', 'ls-files', 'Content'], capture_output=True, text=True).stdout.split('\n')
todo = [t for t in tracked if t.endswith(('.uasset', '.umap')) and os.path.isfile(t)]
need = set()
while todo:
    current = todo.pop()
    for ref in refs(current):
        if ref not in need:
            need.add(ref)
            todo.append(ref)
os.makedirs('Saved', exist_ok=True)
with open('Saved/PackClosure.txt', 'w', newline='\n') as f:
    f.write('\n'.join(sorted(need)))
print(len(need), 'files,', round(sum(os.path.getsize(n) for n in need) / 1e6, 1), 'MB -> Saved/PackClosure.txt')
