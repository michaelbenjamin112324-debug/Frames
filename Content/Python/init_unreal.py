# Unreal runs this file by itself when the project opens (Python Editor Script Plugin).
# It builds the look once. If anything here fails, the game still runs with plain colours.
import unreal

_state = {"handle": None, "ticks": 0}


def _playing():
    """Models cannot be imported while the game is being played in the editor."""
    try:
        return unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor()
    except Exception:
        return False


def _later(_delta):
    _state["ticks"] += 1
    registry = unreal.AssetRegistryHelpers.get_asset_registry()
    if _state["ticks"] < 30 or registry.is_loading_assets() or _playing():
        return
    unreal.unregister_slate_post_tick_callback(_state["handle"])
    try:
        import frames_look
        frames_look.build()
    except Exception as error:  # never block the editor
        unreal.log_error("Frames look: {}".format(error))


_state["handle"] = unreal.register_slate_post_tick_callback(_later)
