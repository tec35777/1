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
float3 sea=float3(.007,.12,.21)+float3(.07,.32,.31)*saturate(-ray.z);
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
crag = """
float3 p=float3(Pos.xyz);
float3 d=sin(p.yzx*.038+p.zxy*.027)+.46*sin(p.zxy*.084-p.xyz*.051);
return d*float3(11.,9.,7.);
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
return rock*lerp(float3(.47,.61,.67),float3(.87,.92,.98),smoothstep(0.,264.,p.z))*(.82+.58*n+.94*lightBand);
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
    if offset:
        links = {k:v for k,v in inputs.items() if k in ("Pos","T","Mask")}
        if not lib.connect_material_property(expression(offset, links, 940), "", prop.MP_WORLD_POSITION_OFFSET):
            raise RuntimeError(name+" displacement")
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


calm = water.replace("float2 q=xy*.088+2.4*slope;", "float2 q=xy*.05;")
calm = calm[:calm.index("slope+=")] + calm[calm.index("float3 up="):]
mid = water.replace("+.027*cos(q*2.7+T*3.)", "")
for args in [("M_WaterLow05", calm, False, True, ocean_offset),
             ("M_WaterMid05", mid, False, True, ocean_offset), ("M_Sand05", sand), ("M_Rock05", stone, False, False, crag),
             ("M_Water05", water, False, True, ocean_offset), ("M_Rays05", rays, True),
             ("M_Bubble05", bubble, True), ("M_Garden05", garden, False, False, bend)]:
    try:
        surface(*args)
    except Exception:
        import traceback
        unreal.log_error(traceback.format_exc())
