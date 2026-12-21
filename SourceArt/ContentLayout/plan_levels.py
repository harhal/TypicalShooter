"""Writes the move plan (old package -> new package) of level / enemy content for ContentLayout (Docs/ContentLayout.md).
Run from the project root: python -I SourceArt/ContentLayout/plan_levels.py > Saved/ContentLayoutMoves.csv"""
import os, re, subprocess, sys

CATALOGUE = 'Source/TypicalShooter/Private/Run/RunBiomeCatalogueData.cpp'
KIND_DIRS = {'Arenas': 'Arena', 'Corridors': 'Corridor', 'Shops': 'Shop', 'RewardRooms': 'RewardRoom', 'Elevators': 'Elevator'}
FINALE = 4

def tier_folder(tier):
    return 'Finale' if tier == FINALE else 'Tier%d' % tier

def read_catalogue():
    """style name -> (tier, owner biome or None); biome name -> tier."""
    text = open(CATALOGUE, encoding='utf-8').read()
    styles, biomes = {}, {}
    for name, tier, sig in re.findall(r'(?:Big|Small)\(TEXT\("(\w+)"\), (\w+), (true|false)', text):
        styles[name] = (FINALE if tier == 'FinaleTier' else int(tier), sig == 'true')
    for tier, shop, reward, lift in re.findall(r'AddTierRooms\(Styles, (\d), TEXT\("(\w+)"\), TEXT\("(\w+)"\), TEXT\("(\w+)"\)\)', text):
        for name in (shop, reward, lift):
            styles[name] = (int(tier), False)
    styles['ExecutiveLift'] = (FINALE, True)
    owner = {'ExecutiveLift': 'Boardroom', 'Boardroom': 'Boardroom'}
    for m in re.finditer(r'Biome\(TEXT\("(\w+)"\), TEXT\("[^"]*"\), (\d|FinaleTier),[^{]*\{([^}]*)\}, TEXT\("(\w*)"\)\)', text):
        name, tier, bigs, small = m.groups()
        biomes[name] = FINALE if tier == 'FinaleTier' else int(tier)
        if name != 'Boardroom':
            styles[name] = (biomes[name], True)  # its corridor
            owner[name] = name
        for big in re.findall(r'"(\w+)"', bigs):
            owner[big] = name
        if small:
            owner[small] = name
    return {n: (t, owner.get(n) if s else None) for n, (t, s) in styles.items()}, biomes

def levels_type(name):
    if name.startswith('DA_') and 'Style_' in name and not name.startswith('DA_TileSet_'):
        return 'Styles'
    for prefix, kind in [('DA_TileSet_', 'TileSets'), ('DA_Tile_', 'Tiles'), ('DA_Core_', 'Tiles'), ('DA_Structure_', 'Tiles'),
                         ('DA_Slot_', 'SlotObjects'), ('DA_Encounter_', 'Encounters'), ('DA_Biome_', 'Biomes'), ('DA_Theme_', 'Biomes'),
                         ('DA_Run_', 'Runs'), ('DA_Layout_', 'Runs'), ('BP_', 'Prefabs'), ('MI_', 'Materials'), ('MF_', 'Materials'),
                         ('M_', 'Materials'), ('Lvl_', 'Maps')]:
        if name.startswith(prefix):
            return kind
    raise ValueError('no levels type for ' + name)

def levels(scope, name):
    return '/Game/Levels/%s/%s/%s/%s/%s' % ((levels_type(name),) + scope + (name,))

COMMON = ('Common', 'Common', 'Common')

def grey_room(name):
    """DA_ArenaStyle_Hellfire / DA_TileSet_ArenaStyle_Hellfire / DA_TileSet_Elevator_Grey -> its grey room scope."""
    m = re.match(r'DA_(?:TileSet_)?(Arena|Corridor|Shop|RewardRoom|Elevator)(?:Style)?_(\w+)$', name)
    return ('Common', 'Common', '%s_%s' % m.groups()) if m else COMMON

def plan(packages):
    styles, biomes = read_catalogue()
    for pkg in packages:
        parts = pkg.split('/')[2:]
        name = parts[-1]
        top = parts[0]
        if top == 'RoomStyles':
            kind, style = KIND_DIRS[parts[1]], parts[2]
            tier, owner = styles[style]
            yield pkg, levels((tier_folder(tier), owner or 'Common', '%s_%s' % (kind, style)), name)
        elif top == 'Biomes':
            biome = parts[1]
            if name.startswith('BP_Boss'):
                yield pkg, '/Game/Enemies/Blueprints/%s/%s/Common/%s' % (tier_folder(biomes[biome]), biome, name)
            else:
                yield pkg, levels((tier_folder(biomes[biome]), biome, 'Common'), name)
        elif top == 'LevelGen':
            if name == 'BP_Boss':
                yield pkg, '/Game/Enemies/Blueprints/Common/Test/Common/' + name
            elif name in ('DA_Biome_Test', 'DA_Theme_TestHalls'):
                yield pkg, levels(('Common', 'Test', 'Common'), name)
            else:
                yield pkg, levels(grey_room(name), name)
        elif top in ('GameLoop', 'FirstPerson') and name.startswith('Lvl_'):
            yield pkg, levels(COMMON, name)
        elif top == 'Enemies':
            yield pkg, '/Game/Enemies/%s/Common/Common/Common/%s' % (parts[1], name)

def main():
    files = subprocess.run(['git', 'ls-files', 'Content'], capture_output=True, text=True).stdout.splitlines()
    packages = sorted('/Game/' + f[len('Content/'):].rsplit('.', 1)[0] for f in files
                      if f.endswith(('.uasset', '.umap')) and '__External' not in f)
    moves = list(plan(packages))
    targets = [new for _, new in moves]
    dupes = {t for t in targets if targets.count(t) > 1}
    if dupes:
        sys.exit('name clashes: %s' % sorted(dupes))
    for old, new in moves:
        if old != new:
            print('%s,%s' % (old, new))

if __name__ == '__main__':
    main()
