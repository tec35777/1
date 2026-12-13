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
return float3(.52,.45,.32)*(.84+.07*ripple+.16*grain)+lightBand*float3(.96,1.,.89);
"""
water = waves + """
float wave=sin(uv.x*4.2+T+2.*sin(uv.y*6.-T))*.5+.5;
float sunPatch=exp(-length((p.xy-float2(-940,-170))*.0018));
return float3(.008,.22,.37)+float3(.045,.32,.34)*wave+
 (lightBand+.85*pow(wave,13.))*(.35+sunPatch*2.)+sunPatch*float3(.33,.76,.84);
"""
stone = waves + """
float3 q=p*float3(.026,.026,.047);
float n=0., weight=.52;
[unroll] for(int k=0;k<5;k++){
 float3 a=floor(q), b=frac(q);
 b=b*b*(3.-2.*b);
 float h=dot(a,float3(1.,57.,113.));
 float4 v=float4(0.,1.,57.,58.)+h;
 float4 z=lerp(frac(sin(v)*4375.3),frac(sin(v+113.)*4375.3),b.z);
 n+=weight*lerp(lerp(z.x,z.y,b.x),lerp(z.z,z.w,b.x),b.y);
 weight*=.51; q=q*2.12+7.4;
}
float3 rock=lerp(float3(.026,.054,.074),float3(.34,.28,.21),smoothstep(.28,.72,n));
rock=lerp(rock,float3(.06,.21,.128),.76*smoothstep(.53,.69,n+.08*sin(p.z*.18)));
return rock*(.82+.58*n+.94*lightBand);
"""
rays = """
float3 p=float3(Pos.xyz);
float2 uv=p.xy+p.z*float2(.44,.297);
float band=.5+.5*sin(uv.y*.15+.05*uv.x+sin(T*.54+uv.x*.023)*1.6);
float soft=pow(saturate(abs(dot(normalize(Nrm.xyz),normalize(ViewDir.xyz)))),2.4);
float fade=smoothstep(0.,800.,p.z)*(1.-smoothstep(758.,840.,p.z));
return float3(.48,.91,.98)*soft*fade*(.035+.106*band*band);
"""


def surface(name, code, additive=False, luminous=False):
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
    custom = node(unreal.MaterialExpressionCustom, -590, 0)
    pins = []
    for key in inputs:
        pin = unreal.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    custom.set_editor_property("inputs", pins)
    custom.set_editor_property("code", code)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    for i, (key, cls) in enumerate(inputs.items()):
        if not lib.connect_material_expressions(node(cls, -970, i*200), "", custom, key):
            raise RuntimeError(name+" input "+key)
    prop = unreal.MaterialProperty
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
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, False)


for args in [("M_Sand03", sand), ("M_Rock03", stone), ("M_Water03", water, False, True),
             ("M_Rays03", rays, True)]:
    try:
        surface(*args)
    except Exception:
        import traceback
        unreal.log_error(traceback.format_exc())
