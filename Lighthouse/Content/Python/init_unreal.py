"""Generate the actual cooked surface material once when the editor starts."""
import os
import unreal as u

OUT = "/Game/Generated"
ASSET = OUT + "/M_Watch"

def prepare():
    library = u.EditorAssetLibrary
    if library.does_asset_exist(ASSET):
        return
    library.make_directory(OUT)
    tools = u.AssetToolsHelpers.get_asset_tools()
    if not library.does_asset_exist(OUT + "/grain"):
        task = u.AssetImportTask()
        task.set_editor_property("filename", os.path.join(u.Paths.project_content_dir(), "Field", "grain.png"))
        task.set_editor_property("destination_path", OUT)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tools.import_asset_tasks([task])
    texture = library.load_asset(OUT + "/grain")
    if not texture:
        raise RuntimeError("Unable to import the field texture")
    texture.set_editor_property("srgb", False)
    library.save_loaded_asset(texture, False)
    mat = tools.create_asset("M_Watch", OUT, u.Material, u.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    edit = u.MaterialEditingLibrary

    def expr(node, x, y, **params):
        obj = edit.create_material_expression(mat, node, x, y)
        for key, value in params.items():
            obj.set_editor_property(key, value)
        return obj

    def wire(src, channel, dest, name):
        if not edit.connect_material_expressions(src, channel, dest, name):
            raise RuntimeError("Cannot connect " + channel + " to " + name)

    pigment = expr(u.MaterialExpressionVertexColor, -960, 0)
    sample = expr(u.MaterialExpressionTextureSample, -960, -415,
                  texture=texture, sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    scale = expr(u.MaterialExpressionAdd, -670, -330, const_b=0.49)
    wire(sample, "G", scale, "A")
    paint = expr(u.MaterialExpressionMultiply, -380, -180)
    wire(pigment, "", paint, "A")
    wire(scale, "", paint, "B")
    bulb = expr(u.MaterialExpressionMultiply, -640, 140)
    wire(pigment, "", bulb, "A")
    wire(pigment, "A", bulb, "B")
    glow = expr(u.MaterialExpressionMultiply, -360, 125, const_b=8.0)
    wire(bulb, "", glow, "A")
    rough = expr(u.MaterialExpressionConstant, -350, 350, r=0.54)
    for expression, prop in [(paint, u.MaterialProperty.MP_BASE_COLOR),
                             (glow, u.MaterialProperty.MP_EMISSIVE_COLOR),
                             (rough, u.MaterialProperty.MP_ROUGHNESS)]:
        if not edit.connect_material_property(expression, "", prop):
            raise RuntimeError("Unable to bind field material output")
    edit.recompile_material(mat)
    library.save_loaded_asset(mat, False)
    u.log("Cipher Cove field material is ready.")

if __name__ == "__main__" or not u.EditorAssetLibrary.does_asset_exist(ASSET):
    prepare()
