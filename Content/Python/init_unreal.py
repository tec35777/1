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

# Shared world-space wave field. The projected coordinates follow the sun.
waves = """
float3 p = float3(Pos.xyz);
float2 uv = (p.xy + p.z * float2(.44,.297)) / 117.;
uv += .17*sin(uv.yx*1.73+float2(T*.69,-T*.52))+.08*cos(uv*3.6-T*.47);
float2 cell = floor(uv), f = frac(uv);
float d1=9., d2=9.;
[unroll] for(int j=-1;j<=1;j++){
 [unroll] for(int i=-1;i<=1;i++){
  float2 g=float2(i,j);
  float2 seed=frac(sin(float2(dot(cell+g,float2(41.3,73.7)),dot(cell+g,float2(19.9,57.2))))*4375.);
  float2 v=g+.5+.335*sin(6.283*seed+T*.56)-f;
  float d=dot(v,v);
  d2=min(d2,max(d,d1)); d1=min(d1,d);
 }
}
float gap=sqrt(d2)-sqrt(d1);
float lightBand=(.64*exp(-gap*36.)+.31*exp(-gap*10.))*(.78+.22*sin(uv.x*3.+T));
"""
sand = waves + """
float ripple=sin(p.x*.32+2.7*sin(p.y*.053)+.02*p.y);
float grain=frac(52.982*frac(dot(floor(p.xy*1.6),float2(.06711,.00583))));
float channel=82.*sin(p.x*.0026)+37.*sin(p.x*.0051);
float bank=smoothstep(165.,430.,abs(p.y-channel)+15.*sin(p.x*.031));
float hollow=smoothstep(.63,1.,sin(p.x*.044)*cos(p.y*.029));
return lerp(float3(.51,.425,.297),float3(.18,.205,.15),bank*.79+hollow*.12)*(.84+.07*ripple+.16*grain)+lightBand*float3(.96,1.,.89);
"""
swell = """
float2 xy=float2(Pos.xy);
float a=.012*xy.x+.007*xy.y+1.12*T;
float b=.025*xy.y-.014*xy.x-1.58*T;
float c=.049*xy.x+.032*xy.y+2.14*T;
"""
ocean_offset = swell + """
return float3(3.*cos(a),2.*sin(b),10.*sin(a)+4.5*sin(b)+1.7*sin(c));
"""
water = swell + """
float2 slope=float2(.12,.07)*cos(a)+float2(-.063,.1125)*cos(b)+float2(.083,.054)*cos(c);
float2 q=xy*.088+2.4*slope;
slope+=.062*sin(q.yx+1.9*sin(q.xy*.47+T)+float2(2,-1)*T)+.027*cos(q*2.7+T*3.);
float3 up=normalize(float3(-slope,1));
float3 eye=normalize(-ViewDir.xyz);
float3 ray=reflect(eye,up);
float window=smoothstep(.62,.705,dot(eye,up));
float3 sky=lerp(float3(.016,.22,.36),float3(.24,.71,.93),saturate(eye.z));
float cloud=smoothstep(.55,1.55,sin(eye.x*29.+slope.x*6.+T*.17)+cos(eye.y*22.+slope.y*7.));
float3 sea=float3(.023,.26,.39)+float3(.07,.32,.31)*saturate(-ray.z);
float sun=saturate(dot(normalize(eye+float3(slope*.69,0)),normalize(float3(-.44,-.297,1))));
float glint=pow(saturate(dot(ray,normalize(float3(.38,.21,-1)))),57.);
return lerp(sea,sky+.32*cloud,window)+float3(1.,.85,.55)*(pow(sun,25.)*.85+pow(sun,420.)*6.+glint*1.7);
"""
bubble = """
float3 n=normalize(Nrm.xyz);
float edge=pow(1.-saturate(abs(dot(n,normalize(ViewDir.xyz)))),2.1);
float glint=pow(saturate(dot(n,normalize(float3(-.48,.31,.8)))),25.);
return float3(.49,.91,1.)*(.015+edge*1.28)+float3(1.,.93,.74)*glint*2.6;
"""
bend = """
float2 xy=float2(Pos.xy);
float w=Mask.r*Mask.r;
float a=xy.x*.012+xy.y*.007+1.12*T;
return w*float3(15.*sin(a)+5.*sin(a*2.1+xy.y*.08),8.*cos(a*.87+xy.x*.013),-2.*abs(sin(a)));
"""
garden = """
float3 base=lerp(float3(.013,.084,.047),float3(.41,.67,.094),Mask.r);
float3 soft=lerp(float3(.34,.018,.11),float3(1.,.47,.24),Mask.r);
return lerp(base,soft,Mask.g)*(.78+.36*Mask.b)+smoothstep(.88,1.,Mask.r)*.19;
"""
stone = waves + """
float strata=sin(.126*p.z+.9*sin(p.x*.055)+.54*cos(p.y*.032));
float moss=smoothstep(.35,1.4,sin(.036*p.x+.024*p.z)+cos(.052*p.y-.017*p.z)+.38*strata);
float3 coat=lerp(float3(.82,.79,.73),float3(.32,.65,.5),moss);
float pores=sin(p.x*1.24+p.z*.53)*cos(p.y*1.05-p.z*.95);
float skylight=smoothstep(102.,212.,length(p.xy-float2(-780.,899.)));
float cave=(1.-smoothstep(410.,575.,abs(p.x+780.)))*smoothstep(200.,510.,p.y)*(1.-smoothstep(315.,465.,p.z))*skylight;
float relief=(.76+.046*pores+.24*smoothstep(0.,175.,p.z)+.069*strata+.36*lightBand)*(1.-.47*cave);
return coat*relief;
"""
rays = """
float3 p=float3(Pos.xyz);
float2 uv=p.xy+p.z*float2(.44,.297);
uv.y+=31.*sin(uv.x*.012+uv.y*.007+T*1.12);
float band=.5+.5*sin(uv.y*.15+.05*uv.x+sin(T*.54+uv.x*.023)*1.6);
float soft=pow(saturate(abs(dot(normalize(Nrm.xyz),normalize(ViewDir.xyz)))),2.4);
float fade=smoothstep(0.,800.,p.z)*(1.-smoothstep(758.,840.,p.z));
return float3(.48,.91,.98)*soft*fade*(.017+.082*band*band);
"""


def import_maps():
    import os
    assets = unreal.EditorAssetLibrary
    tasks = []
    paths = {}
    for suffix in ("Color", "Normal", "Rough"):
        label = "T_Lagoon"+suffix
        paths[suffix] = "/Game/Nagi/"+label
        if assets.does_asset_exist(paths[suffix]):
            continue
        task = unreal.AssetImportTask()
        filename = os.path.join(unreal.Paths.project_dir(), "SourceArt", label+".png")
        task.set_editor_property("filename", unreal.Paths.convert_relative_path_to_full(filename))
        task.set_editor_property("destination_path", "/Game/Nagi")
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        tasks.append(task)
    if tasks:
        unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
    result = {}
    for key, path in paths.items():
        tex = assets.load_asset(path)
        if not tex:
            raise RuntimeError(path)
        if key != "Color":
            settings = unreal.TextureCompressionSettings
            tex.set_editor_property("compression_settings", settings.TC_NORMALMAP if key=="Normal" else settings.TC_MASKS)
            tex.set_editor_property("srgb", False)
            assets.save_loaded_asset(tex, False)
        result[key] = tex
    return result


def texture_rock(mat, node, shade):
    lib = unreal.MaterialEditingLibrary
    prop = unreal.MaterialProperty
    maps = import_maps()
    uv = node(unreal.MaterialExpressionTextureCoordinate, -1490, -600)
    uv.set_editor_property("u_tiling", 3.0)
    uv.set_editor_property("v_tiling", 2.0)
    sampler = unreal.MaterialSamplerType
    def sample(key, kind, y):
        tex = node(unreal.MaterialExpressionTextureSample, -1080, y)
        tex.set_editor_property("texture", maps[key])
        tex.set_editor_property("sampler_type", kind)
        if not lib.connect_material_expressions(uv, "", tex, "UVs"):
            unreal.log_warning("Nagi: default UV on "+key)
        return tex
    color = sample("Color", sampler.SAMPLERTYPE_COLOR, -880)
    mix = node(unreal.MaterialExpressionMultiply, -420, -420)
    if not (lib.connect_material_expressions(color, "", mix, "A") and
            lib.connect_material_expressions(shade, "", mix, "B") and
            lib.connect_material_property(mix, "", prop.MP_BASE_COLOR)):
        raise RuntimeError("Limestone color")
    glow = node(unreal.MaterialExpressionMultiply, -190, -350)
    glow.set_editor_property("const_b", .29)
    if lib.connect_material_expressions(mix, "", glow, "A"):
        lib.connect_material_property(glow, "", prop.MP_EMISSIVE_COLOR)
    normal = sample("Normal", sampler.SAMPLERTYPE_NORMAL, -590)
    if not lib.connect_material_property(normal, "", prop.MP_NORMAL):
        raise RuntimeError("Nagi normal")
    rough = sample("Rough", sampler.SAMPLERTYPE_MASKS, -310)
    if not lib.connect_material_property(rough, "R", prop.MP_ROUGHNESS):
        raise RuntimeError("Nagi roughness")
    unreal.log("Nagi: limestone color, normal and roughness connected")


def surface(name, code, additive=False, luminous=False, offset=None):
    if unreal.EditorAssetLibrary.does_asset_exist("/Game/Nagi/"+name):
        return
    mat = unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, "/Game/Nagi", unreal.Material, unreal.MaterialFactoryNew())
    lib = unreal.MaterialEditingLibrary
    try:
        mat.set_editor_property("used_with_instanced_static_meshes", True)
    except Exception as exc:
        unreal.log_warning(str(exc))
    if additive:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    if additive or luminous:
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)

    def node(cls, x, y):
        return lib.create_material_expression(mat, cls, x, y)

    inputs = {"Pos": unreal.MaterialExpressionWorldPosition, "T": unreal.MaterialExpressionTime}
    if additive:
        inputs.update(Nrm=unreal.MaterialExpressionPixelNormalWS, ViewDir=unreal.MaterialExpressionCameraVectorWS)
    if name.startswith("M_Water"):
        inputs["ViewDir"] = unreal.MaterialExpressionCameraVectorWS
    if code == garden:
        inputs["Mask"] = unreal.MaterialExpressionVertexColor
        mat.set_editor_property("two_sided", True)

    def expression(source, links, y):
        custom = node(unreal.MaterialExpressionCustom, -590, y)
        pins = []
        for key in links:
            pin = unreal.CustomInput()
            pin.set_editor_property("input_name", key)
            pins.append(pin)
        custom.set_editor_property("inputs", pins)
        custom.set_editor_property("code", source)
        custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
        for i, (key, cls) in enumerate(links.items()):
            if not lib.connect_material_expressions(node(cls, -970, y+i*200), "", custom, key):
                raise RuntimeError(name+" input "+key)
        return custom

    custom = expression(code, inputs, 0)
    prop = unreal.MaterialProperty
    base_node = custom
    if not (luminous or additive):
        if not lib.connect_material_property(custom, "", prop.MP_BASE_COLOR):
            raise RuntimeError(name+" base")
        rough = node(unreal.MaterialExpressionConstant, -300, 320)
        rough.set_editor_property("r", .93)
        lib.connect_material_property(rough, "", prop.MP_ROUGHNESS)
        gain = node(unreal.MaterialExpressionMultiply, -310, 140)
        gain.set_editor_property("const_b", .18)
        lib.connect_material_expressions(custom, "", gain, "A")
        custom = gain
    if not lib.connect_material_property(custom, "", prop.MP_EMISSIVE_COLOR):
        raise RuntimeError(name+" glow")
    # Optional paths never interrupt the base graph.
    if code == stone:
        spec = node(unreal.MaterialExpressionConstant, -250, 570)
        spec.set_editor_property("r", .13)
        lib.connect_material_property(spec, "", prop.MP_SPECULAR)
        try:
            texture_rock(mat, node, base_node)
        except Exception:
            import traceback
            unreal.log_warning("Nagi rock fallback: "+traceback.format_exc())
    if offset:
        try:
            links = {k:v for k,v in inputs.items() if k in ("Pos","T","Mask")}
            slot = getattr(prop, "MP_WORLD_POSITION_OFFSET", None)
            if slot is None:
                slot = getattr(prop, "MP_WORLD_POSITIONOFFSET")
            if not lib.connect_material_property(expression(offset, links, 940), "", slot):
                raise RuntimeError(name+" displacement")
        except Exception:
            import traceback
            unreal.log_warning("Nagi motion fallback: "+traceback.format_exc())
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, False)


calm = water.replace("float2 q=xy*.088+2.4*slope;", "float2 q=xy*.05;")
calm = calm[:calm.index("slope+=")] + calm[calm.index("float3 up="):]
mid = water.replace("+.027*cos(q*2.7+T*3.)", "")
for args in [("M_WaterLow051", calm, False, True, ocean_offset),
             ("M_WaterMid051", mid, False, True, ocean_offset), ("M_Sand051", sand), ("M_Rock060", stone, False, False, None),
             ("M_Water051", water, False, True, ocean_offset), ("M_Rays051", rays, True),
             ("M_Bubble051", bubble, True), ("M_Garden051", garden, False, False, bend)]:
    try:
        surface(*args)
    except Exception:
        import traceback
        unreal.log_error(traceback.format_exc())
