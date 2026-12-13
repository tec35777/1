"""Build the shared instanced-mesh material once in the Unreal editor."""
import unreal


def create_reef_material():
    assets = unreal.EditorAssetLibrary
    path = "/Game/Nagi/M_ReefTint"
    if assets.does_asset_exist(path):
        return
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_ReefTint", "/Game/Nagi", unreal.Material, unreal.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Cannot create M_ReefTint")
    lib = unreal.MaterialEditingLibrary
    try:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception as exc:
        unreal.log_warning("Nagi: using automatic material usage: " + str(exc))
    tint = lib.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, -50)
    tint.set_editor_property("parameter_name", "ReefTint")
    tint.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
    glow = lib.create_material_expression(mat, unreal.MaterialExpressionMultiply, -300, 220)
    glow.set_editor_property("const_b", 0.19)
    if not all([
        lib.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR),
        lib.connect_material_expressions(tint, "", glow, "A"),
        lib.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ]):
        raise RuntimeError("ReefTint wiring failed")
    lib.recompile_material(mat)
    assets.save_loaded_asset(mat, False)


create_reef_material()
