"""Add the transit pavilion to the existing Nexus City map in Unreal Editor."""
from collections import defaultdict
from pathlib import Path
import runpy
import unreal

city = runpy.run_path(str(Path(__file__).with_name("setup_nexus_city.py")))
ZONE = "Pavillon 03"


def pavilion_geometry():
    groups = defaultdict(list)

    def box(surface, position, dimensions, collision="None"):
        groups[ZONE, surface, collision].append(unreal.Transform(
            location=unreal.Vector(*position),
            scale=unreal.Vector(*(size / 100 for size in dimensions))))

    # The avenue faces the open entrance at Y=1060.
    box("Concrete", (620, 1435, 5), (500, 750, 10), "Walk")
    box("Wood", (620, 1440, 11), (451, 690, 2))
    box("Concrete", (620, 1796, 151), (500, 24, 302), "Solid")
    for x in (384, 856):
        box("Titanium", (x, 1430, 151), (20, 750, 302), "Solid")
        box("Basalt", (x, 1070, 135), (27, 32, 270), "Solid")
    for x in (410, 830):
        box("Concrete", (x, 1070, 133), (84, 32, 266), "Solid")
    box("Concrete", (620, 1438, 303), (536, 784, 27), "Solid")
    for y in (1190, 1430, 1665):
        box("Amber", (620, y, 285), (250, 10, 4))
    for x in (472, 766):
        box("Wood", (x, 1610, 49), (115, 49, 13), "Solid")
        for dx in (-40, 40):
            box("Titanium", (x + dx, 1610, 23), (12, 44, 46), "Solid")
    box("Wood", (620, 1745, 44), (235, 60, 88), "Solid")
    box("Cyan", (620, 1714, 70), (189, 4, 6))
    return groups


def add_pavilion():
    levels = city["LEVELS"]
    editor = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    assert editor.get_editor_world().get_path_name() == f"{city['MAP']}.NexusCity"
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save the open maps before placing the pavilion.")
    if any(a.get_actor_label().startswith(ZONE) for a in city["ACTORS"].get_all_level_actors()):
        raise RuntimeError("An existing pavilion is already present.")

    surfaces = {name: city["material"](name, city["SURFACES"][name])
                for name in ("Concrete", "Titanium", "Basalt", "Amber", "Cyan")}
    surfaces["Wood"] = city["material"]("Wood", ((.32, .15, .064), .64, 0, 0, True))
    spawn = city["spawn"]
    with unreal.ScopedEditorTransaction("Add the Nexus City transit pavilion"):
        count = city["place_geometry"](pavilion_geometry(), surfaces)
        sign = spawn(unreal.TextRenderActor, f"{ZONE} · Enseigne", (620, 1046, 284),
                     unreal.Rotator(yaw=-90))
        text = sign.get_component_by_class(unreal.TextRenderComponent)
        text.set_text("PAVILLON 03")
        text.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        text.set_vertical_alignment(unreal.VerticalTextAligment.EVRTA_TEXT_CENTER)
        text.set_world_size(24.0)
        text.set_text_render_color(unreal.Color(218, 248, 255))
        light = spawn(unreal.PointLight, f"{ZONE} · Éclairage intérieur", (620, 1440, 252))
        component = light.get_component_by_class(unreal.PointLightComponent)
        component.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
        component.set_editor_property("attenuation_radius", 475.0)
        component.set_editor_property("cast_shadows", False)
        component.set_intensity(190.0)
        component.set_light_color(unreal.LinearColor(1.0, .73, .45))
    if not levels.save_current_level():
        raise RuntimeError("Cannot save Nexus City.")
    unreal.log(f"NEXUS_016_PAVILION_SAVED {count} instances")


if __name__ == "__main__":
    add_pavilion()
