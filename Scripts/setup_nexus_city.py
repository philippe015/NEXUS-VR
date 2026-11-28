"""Create the Nexus City district in Unreal Editor 5.9. Existing maps are preserved."""
from collections import defaultdict
import random
import unreal

MAP = "/Game/NexusVR/Maps/NexusCity"
MATERIALS = "/Game/NexusVR/City/Materials"
ASSETS = unreal.EditorAssetLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
LEVELS = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ACTORS = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
SUBOBJECTS = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
V = unreal.Vector

# Colors are specified in linear space. Window strips are opaque and emissive,
# so the skyline requires neither transparent surfaces nor per-window lights.
SURFACES = {
    "Asphalt": ((.035, .048, .065), .91, 0, 0, True),
    "Concrete": ((.30, .36, .42), .77, 0, 0, True),
    "Basalt": ((.065, .082, .11), .70, 0, 0, True),
    "Titanium": ((.29, .36, .44), .34, .72, 0, False),
    "Glazing": ((.024, .074, .115), .26, .58, 0, False),
    "Paint": ((.70, .79, .83), .73, 0, 0, False),
    "Copper": ((.55, .145, .049), .40, .65, 0, False),
    "Cyan": ((.018, .57, .79), .42, .1, 3.4, False),
    "Amber": ((.93, .43, .076), .46, .1, 2.3, False),
    "Violet": ((.35, .12, .72), .39, .1, 2.8, False),
}


def material(name, settings):
    color, roughness, metal, emission, grain = settings
    path = f"{MATERIALS}/M_City_{name}"
    if ASSETS.does_asset_exist(path):
        result = ASSETS.load_asset(path)
        if not isinstance(result, unreal.Material):
            raise RuntimeError(f"Unexpected asset at {path}")
        return result
    result = TOOLS.create_asset(f"M_City_{name}", MATERIALS, unreal.Material, unreal.MaterialFactoryNew())
    if not result:
        raise RuntimeError(f"Cannot create {path}")
    edit = unreal.MaterialEditingLibrary
    edit.set_material_usage(result, unreal.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES)
    props = unreal.MaterialProperty
    tint = edit.create_material_expression(result, unreal.MaterialExpressionConstant3Vector, -600, 0)
    tint.set_editor_property("constant", unreal.LinearColor(*color, 1))
    base = tint
    if grain:
        uv = edit.create_material_expression(result, unreal.MaterialExpressionTextureCoordinate, -900, 200)
        uv.set_editor_property("u_tiling", 10.0)
        uv.set_editor_property("v_tiling", 10.0)
        tex = edit.create_material_expression(result, unreal.MaterialExpressionTextureSample, -690, 200)
        tex.set_editor_property("texture", unreal.load_asset("/Engine/MaterialTemplates/Textures/T_Noise01"))
        tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
        edit.connect_material_expressions(uv, "", tex, "UVs")
        variation = edit.create_material_expression(result, unreal.MaterialExpressionLinearInterpolate, -390, 200)
        variation.set_editor_property("const_a", .68)
        variation.set_editor_property("const_b", 1.12)
        edit.connect_material_expressions(tex, "R", variation, "Alpha")
        base = edit.create_material_expression(result, unreal.MaterialExpressionMultiply, -190, 30)
        edit.connect_material_expressions(tint, "", base, "A")
        edit.connect_material_expressions(variation, "", base, "B")
    edit.connect_material_property(base, "", props.MP_BASE_COLOR)
    for index, (value, prop) in enumerate(((roughness, props.MP_ROUGHNESS), (metal, props.MP_METALLIC))):
        node = edit.create_material_expression(result, unreal.MaterialExpressionConstant, -200, 350 + index * 100)
        node.set_editor_property("r", value)
        edit.connect_material_property(node, "", prop)
    if emission:
        glow = edit.create_material_expression(result, unreal.MaterialExpressionMultiply, -190, -160)
        glow.set_editor_property("const_b", emission)
        edit.connect_material_expressions(tint, "", glow, "A")
        edit.connect_material_property(glow, "", props.MP_EMISSIVE_COLOR)
    edit.recompile_material(result)
    if not ASSETS.save_loaded_asset(result):
        raise RuntimeError(f"Cannot save {path}")
    return result


def spawn(cls, label, location=(0, 0, 0), rotation=None):
    actor = ACTORS.spawn_actor_from_class(cls, V(*location), rotation or unreal.Rotator())
    if not actor:
        raise RuntimeError(f"Cannot place {label}")
    actor.set_actor_label(label)
    return actor


def district_geometry():
    groups = defaultdict(list)
    rng = random.Random(2060)

    def box(zone, surface, pos, size, collision="None", yaw=0):
        groups[(zone, surface, collision)].append(unreal.Transform(
            location=V(*pos), rotation=unreal.Rotator(yaw=yaw),
            scale=V(*(dimension / 100 for dimension in size))))

    box("Transit", "Asphalt", (0, 0, -35), (10800, 4900, 70), "Walk")
    for side in (-1, 1):
        box("Transit", "Concrete", (0, side * 770, 5), (10500, 290, 10), "Walk")
        box("Transit", "Paint", (0, side * 494, 1), (10000, 7, 2))
        for x in range(-4850, 5000, 420):
            box("Transit", "Paint", (x, side * 35, 1), (145, 9, 2))
        for x in (-4200, -2700, -1200, 1000, 2550, 4100):
            box("Transit", "Basalt", (x, side * 670, 160), (28, 28, 320), "Solid")
            box("Transit", "Titanium", (x, side * 591, 320), (34, 184, 21))
            box("Transit", "Cyan", (x, side * 571, 305), (23, 140, 8))
        for x in (-2700, 0, 2850):
            for tick in range(7):
                box("Transit", "Paint", (x + tick * 32, side * 370, 1), (15, 180, 2))
    for x in (-5320, 5320):
        box("Transit", "Titanium", (x, 0, 55), (55, 4650, 110), "Solid")
    for side in (-1, 1):
        box("Transit", "Titanium", (0, side * 2370, 55), (10400, 55, 110), "Solid")

    for side in (-1, 1):
        for index, x in enumerate((-4030, -2220, -350, 1560, 3590)):
            zone = f"{'Nord' if side > 0 else 'Sud'}_{index + 1}"
            y = side * (1515 + rng.randrange(-90, 100))
            height = rng.randrange(1550, 3350, 150)
            width = rng.randrange(990, 1470, 90)
            depth = rng.randrange(760, 1120, 60)
            front = y - side * depth / 2
            accent = ("Cyan", "Amber", "Violet")[(index + (side > 0)) % 3]
            box(zone, "Basalt", (x, y, height / 2), (width, depth, height), "Solid")
            box(zone, "Concrete", (x, y, 106), (width + 84, depth + 90, 200), "Solid")
            box(zone, "Titanium", (x, y, height + 18), (width + 60, depth + 60, 65))
            box(zone, "Titanium", (x + width * .12, y, height + 220), (width * .48, depth * .56, 395))
            for dx in (-width * .44, width * .44):
                box(zone, "Titanium", (x + dx, front - side * 9, height * .51), (35, 52, height * .94))
                box(zone, accent, (x + dx, front - side * 38, height * .51), (12, 10, height * .91))
            for z in range(360, height - 100, 160):
                for column in (-.32, -.16, 0, .16, .32):
                    surface = accent if rng.random() < .28 else "Glazing"
                    box(zone, surface, (x + width * column, front - side * 8, z), (width * .125, 18, 79))
                for end in (-1, 1):
                    box(zone, "Glazing", (x + end * (width / 2 + 5), y, z), (14, depth * .68, 68))

    for x in (-1270, 2150):
        for y in (-540, 540):
            box("Passerelles", "Titanium", (x, y, 235), (78, 72, 470), "Solid")
            box("Passerelles", "Cyan", (x - 41, y, 235), (10, 20, 445))
        box("Passerelles", "Basalt", (x, 0, 478), (230, 1220, 74), "Solid")
        box("Passerelles", "Amber", (x - 116, 0, 477), (10, 1210, 14))
    for x, y in ((-3870, 0), (-3845, -150), (-3760, 185)):
        box("Atelier", "Copper", (x, y, 48), (95, 74, 96), "Solid")
        box("Atelier", "Titanium", (x, y, 101), (103, 82, 10), "Solid")
        box("Atelier", "Amber", (x - 49, y, 62), (4, 61, 10))
    for x, color in ((550, "Violet"), (650, "Cyan"), (750, "Amber")):
        box("Place", "Concrete", (x, -680, 33), (96, 135, 66), "Solid")
        box("Place", color, (x, -680, 162), (43, 43, 205), yaw=24)
    return groups


def place_geometry(groups, materials):
    cube = unreal.load_asset("/Engine/BasicShapes/Cube")
    lib = unreal.SubobjectDataBlueprintFunctionLibrary
    for (zone, surface, collision), transforms in groups.items():
        label = f"{zone} · {surface} · {collision}"
        actor = spawn(unreal.Actor, label)
        parent = SUBOBJECTS.k2_gather_subobject_data_for_instance(actor)[0]
        params = unreal.AddNewSubobjectParams(parent_handle=parent, new_class=unreal.HierarchicalInstancedStaticMeshComponent)
        handle, reason = SUBOBJECTS.add_new_subobject(params)
        component = lib.get_associated_object(SUBOBJECTS.k2_find_subobject_data_from_handle(handle))
        if not component:
            raise RuntimeError(f"{label}: {reason}")
        component.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        component.set_static_mesh(cube)
        component.set_material(0, materials[surface])
        component.set_collision_profile_name("NoCollision" if collision == "None" else "BlockAll")
        component.set_editor_property("cast_shadow", collision != "None")
        if collision == "Walk":
            component.component_tags = [unreal.Name("NexusTestFloor")]
        component.add_instances(transforms, False, False, False)
        if component.get_instance_count() != len(transforms):
            raise RuntimeError(f"Missing mesh instances in {label}")
    return sum(map(len, groups.values()))


def lighting():
    sun = spawn(unreal.DirectionalLight, "Soleil rasant", rotation=unreal.Rotator(pitch=-26, yaw=145))
    light = sun.get_component_by_class(unreal.DirectionalLightComponent)
    light.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    light.set_editor_property("intensity", 4.2)
    light.set_editor_property("light_color", unreal.Color(255, 207, 175))
    light.set_editor_property("atmosphere_sun_light", True)
    light.set_editor_property("dynamic_shadow_distance_movable_light", 7000.0)
    light.set_editor_property("dynamic_shadow_cascades", 3)
    spawn(unreal.SkyAtmosphere, "Atmosphère")
    sky = spawn(unreal.SkyLight, "Lumière diffuse du ciel")
    sky_component = sky.get_component_by_class(unreal.SkyLightComponent)
    sky_component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    sky_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
    sky_component.set_cubemap(unreal.load_asset("/Engine/MapTemplates/Sky/SunsetAmbientCubemap"))
    sky_component.set_intensity(1.0)


def signage():
    for label, message, position, size in (
        ("Panneau de l'atelier", "ATELIER 01", (-3930, 0, 230), 24),
        ("Enseigne de l'avenue", "NEXUS CITY", (-1390, 0, 548), 52),
        ("Enseigne de la place", "PLAZA 02", (2028, 0, 545), 42),
    ):
        sign = spawn(unreal.TextRenderActor, label, position, unreal.Rotator(yaw=180))
        text = sign.get_component_by_class(unreal.TextRenderComponent)
        text.set_text(message)
        text.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        text.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        text.set_world_size(float(size))
        text.set_text_render_color(unreal.Color(225, 245, 255))


def setup():
    if ASSETS.does_asset_exist(MAP):
        raise RuntimeError(f"Existing map preserved: {MAP}")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save the currently modified maps before creating Nexus City.")
    ASSETS.make_directory(MATERIALS)
    materials = {name: material(name, settings) for name, settings in SURFACES.items()}
    if not LEVELS.new_level(MAP):
        raise RuntimeError(f"Cannot create {MAP}")
    count = place_geometry(district_geometry(), materials)
    lighting()
    signage()
    spawn(unreal.PlayerStart, "Départ principal", (-4100, 0, 90))
    spawn(unreal.PlayerStart, "Départ secondaire", (-4100, 185, 90))
    prop = unreal.load_class(None, "/Script/NexusVR.NexusNetworkProp")
    for index, (x, y, size, surface) in enumerate((
        (-3870, 0, .35, "Cyan"), (-3845, -150, .30, "Violet"), (-3760, 185, .36, "Copper"),
    ), 1):
        actor = spawn(prop, f"Module physique {index}", (x, y, 134))
        actor.set_actor_scale3d(V(size, size, size))
        actor.get_component_by_class(unreal.StaticMeshComponent).set_material(0, materials[surface])
    if not LEVELS.save_current_level():
        raise RuntimeError(f"Cannot save {MAP}")
    unreal.log(f"NEXUS_CITY_CREATED {MAP} {count} instances")


if __name__ == "__main__":
    setup()
