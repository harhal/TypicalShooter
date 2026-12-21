"""Plans the move of the content outside Levels / Enemies by the layout (ContentLayout R6, Docs/ContentLayout.md):
prints 'old package,new package' lines. Run from the project root:
python -I SourceArt/ContentLayout/plan_rest.py > Saved/ContentLayoutMovesRest.csv
Shared assets go to /Game/<Domain>/<Type>/Common/Common/Common; a bought pack to /Game/ThirdParty/<Pack>/ keeping its own
folders. Fails on a name clash."""
import os, re, sys

C = 'Common/Common/Common'
# (old folder regex, name regex, domain/type); first match wins.
RULES = [
    (r'Characters/Prototypes', r'kobo_shiba_inukobo_shiba_inu_rig_', 'Enemies/Animations'),
    (r'Characters/Prototypes', r'kobo_shiba_inu', 'Enemies/Meshes'),
    (r'Characters/Prototypes', r'palette321$', 'Enemies/Materials'),
    (r'Characters/Prototypes', r'palette32$', 'Enemies/Textures'),
    (r'Characters/Mannequins/Anims', r'', 'Characters/Animations'),
    (r'Characters/Mannequins/Meshes', r'', 'Characters/Meshes'),
    (r'Characters/Mannequins/Rigs', r'PA_', 'Characters/Meshes'),
    (r'Characters/Mannequins/Rigs', r'', 'Characters/Rigs'),
    (r'Characters/Mannequins/Materials', r'', 'Characters/Materials'),
    (r'Characters/Mannequins/Textures', r'', 'Characters/Textures'),
    (r'FirstPerson/Anims', r'ABP_', 'Characters/Animations'),
    (r'FirstPerson/Anims', r'', 'Characters/Rigs'),
    (r'FirstPerson/Blueprints', r'BP_FirstPersonCharacter', 'Characters/Blueprints'),
    (r'FirstPerson/Blueprints', r'', 'Framework/Blueprints'),
    (r'FirstPerson', r'MI_', 'Characters/Materials'),
    (r'Locomotion', r'DA_AnimSet_', 'Characters/AnimSets'),
    (r'Locomotion', r'', 'Characters/Animations'),
    (r'Input', r'IA_', 'Input/Actions'),
    (r'Input', r'IMC_', 'Input/Contexts'),
    (r'Input', r'', 'Input/Blueprints'),
    (r'Inventory/Bllueprints', r'', 'Items/Blueprints'),
    (r'Inventory/Loot', r'DA_LootTable_', 'Items/LootTables'),
    (r'Inventory/Loot', r'DA_Loot_', 'Items/LootTemplates'),
    (r'Inventory/Loot', r'DA_Mod_', 'Items/LootModifiers'),
    (r'Inventory/Loot', r'DA_Rarity_', 'Items/Rarities'),
    (r'Inventory/Materials', r'', 'UI/Materials'),
    (r'Inventory/UI', r'', 'UI/Widgets'),
    (r'UI/Icons', r'', 'Items/Icons'),
    (r'UI/Fonts', r'', 'UI/Fonts'),
    (r'UI/Textures', r'', 'UI/Textures'),
    (r'LevelPrototyping/Materials', r'', 'Prototyping/Materials'),
    (r'LevelPrototyping/Meshes', r'', 'Prototyping/Meshes'),
    (r'LevelPrototyping/Textures', r'', 'Prototyping/Textures'),
    (r'Weapons/Rifle/Materials', r'', 'Weapons/Materials'),
    (r'Weapons/Rifle/Meshes', r'', 'Weapons/Meshes'),
    (r'Weapons/Rifle/Textures', r'', 'Weapons/Textures'),
]
ROOTS = ['Characters', 'FirstPerson', 'Locomotion', 'Input', 'Inventory', 'UI', 'LevelPrototyping', 'Weapons']
PACKS = ['PA_UrbanCity']

moves, taken = [], {}
for root in ROOTS:
    for d, _, names in os.walk('Content/' + root):
        folder = d[len('Content/'):].replace('\\', '/')
        for n in names:
            if not n.endswith(('.uasset', '.umap')):
                continue
            name = n.rsplit('.', 1)[0]
            target = next((t for f, r, t in RULES if re.match(f + r'(/|$)', folder) and re.match(r, name)), None)
            if not target:
                sys.exit('no rule for %s/%s' % (folder, name))
            new = '/Game/%s/%s/%s' % (target, C, name)
            if new in taken:
                sys.exit('name clash: %s and %s/%s' % (taken[new], folder, name))
            taken[new] = folder + '/' + name
            moves.append(('/Game/%s/%s' % (folder, name), new))
for pack in PACKS:
    for d, _, names in os.walk('Content/' + pack):
        folder = d[len('Content/'):].replace('\\', '/')
        for n in names:
            if n.endswith(('.uasset', '.umap')):
                name = n.rsplit('.', 1)[0]
                moves.append(('/Game/%s/%s' % (folder, name), '/Game/ThirdParty/%s/%s' % (folder, name)))
for old, new in moves:
    print('%s,%s' % (old, new))
