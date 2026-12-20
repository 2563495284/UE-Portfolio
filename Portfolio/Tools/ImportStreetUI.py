"""Run once via UnrealEditor-Cmd -run=pythonscript -script=... to rebuild the UI textures."""
import csv
import hashlib
from pathlib import Path
import unreal as ue

SOURCE = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).parent / 'output/ZZZ-UI'
TARGET = '/Game/StreetUI'
TEXTURES = {
    67: 'SixthStreet', 38: 'Sunny', 26: 'Track', 27: 'Clock', 324: 'Menu',
    310: 'MainAtlas', 2895: 'Wordmark',
    1367: 'Orange', 1431: 'Agent', 2890: 'Pattern', 1318: 'Staff',
    1182: 'Concert', 1180: 'Summer', 1297: 'Fireworks', 1285: 'Sunset', 1241: 'Pinball',
    414: 'Ticket',
}
with (SOURCE / 'extraction_manifest.csv').open(encoding='utf-8-sig') as data:
    entries = {int(row['id'][6:]): row for row in csv.DictReader(data)}
tools = ue.AssetToolsHelpers.get_asset_tools()
for number, key in TEXTURES.items():
    item = entries[number]
    png = SOURCE / item['output_path']
    assert hashlib.sha256(png.read_bytes()).hexdigest() == item['sha256'], key
    task = ue.AssetImportTask()
    for prop, value in dict(filename=str(png), destination_path=TARGET,
                            destination_name='T_'+key, automated=True, save=False,
                            replace_existing=True, replace_existing_settings=True).items():
        task.set_editor_property(prop, value)
    tools.import_asset_tasks([task])
    tex = task.get_objects()[0]
    assert tex.get_name() == 'T_'+key, tex.get_name()
    tex.set_editor_property('lod_group', ue.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property('compression_settings', ue.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings', ue.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('srgb', True)
    assert ue.EditorAssetLibrary.save_loaded_asset(tex, False), key
    ue.log('StreetUI imported ' + key)
