"""Create/update the project map + GameMode Blueprint used by StreetUI.

Run once via:
  UnrealEditor-Cmd.exe <Portfolio.uproject> -run=pythonscript -script=<this file> -EnablePlugins=PythonScriptPlugin -DDC-ForceMemoryCache -unattended -nosplash -nop4 -nosound

Creates:
  /Game/Blueprints/BP_StreetGameMode (parent: AStreetGameMode; PlayerController=AStreetPlayer, DefaultPawn=None, HUD=None)
  /Game/Maps/L_Street (World Settings -> GameMode Override = BP_StreetGameMode)
"""
import unreal


def log(*args):
    unreal.log('WORLDSETUP ' + ' '.join(str(x) for x in args))


bp_path = '/Game/Blueprints/BP_StreetGameMode'
if unreal.EditorAssetLibrary.does_asset_exist(bp_path):
    unreal.EditorAssetLibrary.delete_asset(bp_path)

factory = unreal.BlueprintFactory()
factory.set_editor_property('parent_class', unreal.StreetGameMode)
bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
    'BP_StreetGameMode', '/Game/Blueprints', unreal.Blueprint, factory)
log('created', bp)
unreal.BlueprintEditorLibrary.compile_blueprint(bp)

generated = unreal.load_class(None, bp_path + '.BP_StreetGameMode_C')
if generated:
    cdo = unreal.get_default_object(generated)
    cdo.set_editor_property('player_controller_class', unreal.StreetPlayer)
    cdo.set_editor_property('default_pawn_class', None)
    cdo.set_editor_property('hud_class', None)
    unreal.EditorAssetLibrary.save_loaded_asset(bp, False)

map_path = '/Game/Maps/L_Street'
if unreal.EditorAssetLibrary.does_asset_exist(map_path):
    unreal.EditorAssetLibrary.delete_asset(map_path)

sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
log('new_level', sub.new_level(map_path, False), map_path)
world = unreal.EditorLevelLibrary.get_editor_world()
if world:
    settings = world.get_world_settings()
    settings.set_editor_property('default_game_mode', generated)
    log('default_game_mode', settings.get_editor_property('default_game_mode'))
    log('save_current_level', sub.save_current_level())

log('done', unreal.EditorAssetLibrary.does_asset_exist(map_path), unreal.EditorAssetLibrary.does_asset_exist(bp_path))
