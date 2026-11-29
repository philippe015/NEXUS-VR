"""Run in Unreal Editor 5.9 after building the C++ project.
Creates a new, dedicated test map and input assets; never overwrites a map.
"""
import unreal

ROOT = "/Game/NexusVR"
MAP = ROOT + "/Maps/VRTest"
INPUT = ROOT + "/Input"
assets = unreal.EditorAssetLibrary
tools = unreal.AssetToolsHelpers.get_asset_tools()
levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

def new_asset(name, cls, factory):
    path = INPUT + "/" + name
    if assets.does_asset_exist(path):
        asset = assets.load_asset(path)
        if not isinstance(asset, cls):
            raise RuntimeError("Unexpected asset type: " + path)
        return asset, False
    asset = tools.create_asset(name, INPUT, cls, factory)
    if not asset:
        raise RuntimeError("Cannot create: " + path)
    return asset, True

def setup():
    assets.make_directory(INPUT)
    assets.make_directory(ROOT + "/Maps")
    context, fresh = new_asset("IMC_NexusVR", unreal.InputMappingContext,
                               unreal.InputMappingContext_Factory())
    # UE OpenXR parses the profile prefix from these key names and suggests
    # separate bindings for each interaction profile. Keep Touch for Quest Link
    # and add Valve Index for SteamVR without replacing either profile.
    specs = [
        ("IA_MoveForward", ("OculusTouch_Left_Thumbstick_Y", "ValveIndex_Left_Thumbstick_Y"), True),
        ("IA_MoveRight", ("OculusTouch_Left_Thumbstick_X", "ValveIndex_Left_Thumbstick_X"), True),
        ("IA_Turn", ("OculusTouch_Right_Thumbstick_X", "ValveIndex_Right_Thumbstick_X"), True),
        ("IA_LeftGrip", ("OculusTouch_Left_Grip_Axis", "ValveIndex_Left_Grip_Axis"), True),
        ("IA_RightGrip", ("OculusTouch_Right_Grip_Axis", "ValveIndex_Right_Grip_Axis"), True),
        ("IA_Teleport", ("OculusTouch_Right_A_Click", "ValveIndex_Right_A_Click"), False),
        ("IA_Menu", ("OculusTouch_Right_B_Click", "ValveIndex_Right_B_Click"), False),
    ]
    changed = fresh
    default_mappings = context.get_editor_property("default_key_mappings")
    mappings = list(default_mappings.get_editor_property("mappings"))
    seen = set()
    unique_mappings = []
    for mapping in mappings:
        identity = (mapping.action.get_name(),
                    str(mapping.key.get_editor_property("key_name")))
        if identity in seen:
            changed = True
            continue
        seen.add(identity)
        unique_mappings.append(mapping)
    if len(unique_mappings) != len(mappings):
        default_mappings.set_editor_property("mappings", unique_mappings)
        context.set_editor_property("default_key_mappings", default_mappings)
        mappings = unique_mappings

    for name, key_names, axis in specs:
        action, created = new_asset(name, unreal.InputAction, unreal.InputAction_Factory())
        if created:
            action.set_editor_property("value_type", unreal.InputActionValueType.AXIS1D
                                       if axis else unreal.InputActionValueType.BOOLEAN)
            if not assets.save_loaded_asset(action):
                raise RuntimeError("Cannot save " + name)
        for key_name in key_names:
            key = unreal.Key()
            key.import_text(key_name)
            identity = (action.get_name(),
                        str(key.get_editor_property("key_name")))
            if identity not in seen:
                changed = True
                mappings.append(context.map_key(action, key))
                seen.add(identity)
    if changed and not assets.save_loaded_asset(context):
        raise RuntimeError("Cannot save input context")
    if assets.does_asset_exist(MAP):
        unreal.log_warning("VRTest already exists: left untouched.")
        return
    arena_class = unreal.load_class(None, "/Script/NexusVR.NexusTestArena")
    if not arena_class:
        raise RuntimeError("Compile NexusVR before creating the map")
    if not levels.new_level(MAP):
        raise RuntimeError("Cannot create level; save other work first")
    for cls, location, rotation, label in [
        (arena_class, unreal.Vector(0,0,0), unreal.Rotator(0,0,0), "Nexus Test Arena"),
        (unreal.PlayerStart, unreal.Vector(0,-110,90), unreal.Rotator(0,0,0), "VR Start"),
        (unreal.PlayerStart, unreal.Vector(0,110,90), unreal.Rotator(0,0,0), "VR Start 2"),
        (unreal.DirectionalLight, unreal.Vector(0,0,350), unreal.Rotator(pitch=-45.0), "Test Sun"),
        (unreal.SkyLight, unreal.Vector(0,0,400), unreal.Rotator(0,0,0), "Test Sky"),
    ]:
        actor = actors.spawn_actor_from_class(cls, location, rotation)
        if not actor:
            raise RuntimeError("Cannot spawn " + label)
        actor.set_actor_label(label)
        if isinstance(actor, unreal.DirectionalLight):
            light = actor.get_component_by_class(unreal.DirectionalLightComponent)
            light.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    if not levels.save_current_level():
        raise RuntimeError("Cannot save VRTest")
    unreal.log("NEXUS VR: assets and test level saved. Restart editor before VR Preview.")

setup()
