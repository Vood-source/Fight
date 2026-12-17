import unreal as u
e=u.MaterialEditingLibrary
def new(name):
 m=u.load_asset('/Game/'+name) if u.EditorAssetLibrary.does_asset_exist('/Game/'+name) else u.AssetToolsHelpers.get_asset_tools().create_asset(name,'/Game',u.Material,u.MaterialFactoryNew())
 e.delete_all_material_expressions(m)
 m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
 m.set_editor_property('two_sided',True)
 return m
def node(kind,y):
 return e.create_material_expression(m,getattr(u,'MaterialExpression'+kind),-900,y)
def custom(inputs,code,prop,scalar=False):
 c=e.create_material_expression(m,u.MaterialExpressionCustom,-440,180)
 args=[]
 for key in inputs:
  a=u.CustomInput()
  a.set_editor_property('input_name',key)
  args.append(a)
 c.set_editor_property('inputs',args)
 c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3)
 c.set_editor_property('code',code)
 for key,v in inputs.items():assert e.connect_material_expressions(v,'',c,key),key
 assert e.connect_material_property(c,'',prop)
m=new('Ember')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
v=node('VertexColor',0)
uv=node('TextureCoordinate',240)
custom({'Tint':v,'Coord':uv},'''
float r=dot(Coord.xy*2-1,Coord.xy*2-1);
return Tint.rgb*(Tint.r>.5? (2.1+4.4*saturate(1-r)):1);
''',u.MaterialProperty.MP_EMISSIVE_COLOR)
custom({'Coord':uv,'Point':node('LocalPosition',490),'Tint':v,'Timer':node('Time',720)},'''
float2 r=Coord.xy*2-1;
float fire=step(.51,Tint.r);
float2 p=(Point.xy*.53+float2(Point.z*.92,Point.z*.45))*.028;
p.y-=Timer*(2+3*fire);
float n=0,amp=.58;
[unroll] for(int j=0;j<3;j++){
 float2 b=floor(p),f=frac(p);
 float4 h=b.x+float4(0,1,0,1)+(b.y+float4(0,0,1,1))*113;
 h=frac(h*.1031);h*=h+33.33;h=frac((h+h)*h);
 float2 w=f*f*(3-2*f);
 n+=amp*lerp(lerp(h.x,h.y,w.x),lerp(h.z,h.w,w.x),w.y);
 amp*=.52;p=mul(float2x2(1.81,-1.23,1.23,1.81),p);
}
float edge=saturate(1-dot(r,r));
return Parameters.VertexColor.a*saturate(edge*1.65+n*1.28-.99)*edge;
''',u.MaterialProperty.MP_OPACITY,True)
u.EditorAssetLibrary.save_loaded_asset(m,False)
