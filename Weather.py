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
m=new('Mist')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
v=node('VertexColor',0)
assert e.connect_material_property(v,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
custom({'Coord':node('TextureCoordinate',250)},'''
float2 r=Coord.xy*2-1;
float a=saturate(1-dot(r,r));
return a*a*Parameters.VertexColor.a;
''',u.MaterialProperty.MP_OPACITY,True)
u.EditorAssetLibrary.save_loaded_asset(m,False)
m=new('CloudBank')
m.set_editor_property('is_sky',True)
params={'Ray':node('CameraVectorWS',0),'Storm':node('ScalarParameter',180),'ClockSec':node('ScalarParameter',370)}
params['Storm'].set_editor_property('parameter_name','Weather')
params['ClockSec'].set_editor_property('parameter_name','SeaSeconds')
custom(params,"""
float3 dir=-normalize(Ray.xyz);
float z=max(0,dir.z);
float2 p=dir.xy/(z+.19)*1.14-float2(.024,.012)*ClockSec;
float n=0,amp=.52;
[unroll] for(int i=0;i<6;i++){
 float2 f=frac(p),b=floor(p);
 uint4 bits=asuint(int(b.x))+uint4(0,1,0,1)+(asuint(int(b.y))+uint4(0,0,1,1))*0x9E3779B9u;
 bits ^= bits>>16; bits*=0x7feb352du; bits^=bits>>15; bits*=0x846ca68bu; bits^=bits>>16;
 float4 h=float4(bits)*(1.0/4294967296.0);
 float2 w=f*f*(3-2*f);
 n+=amp*lerp(lerp(h.x,h.y,w.x),lerp(h.z,h.w,w.x),w.y);
 p=mul(float2x2(1.69,1.18,-1.18,1.69),p)+float2(12.1,3.8);
 amp*=.51;
}
float sun=saturate(dot(dir,normalize(float3(.942,-.30,.155))));
float3 glow=float3(1,.46,.17);
float3 day=lerp(float3(.82,.56,.37),float3(.042,.185,.355),smoothstep(.0,.68,sqrt(z)));
day+=glow*(.46*pow(sun,8)+1.85*pow(sun,72)+6*pow(sun,1000));
float cover=smoothstep(.48-.15*Storm,.69-.15*Storm,n);
float3 cloud=lerp(float3(1,.81,.62),float3(.19,.235,.32),smoothstep(.45,.78,n));
cloud+=glow*pow(sun,6)*(.25+1.6*(1-cover));
float3 dark=lerp(float3(.225,.285,.35),float3(.012,.02,.036),smoothstep(.18,.79,n));
float3 sky=lerp(lerp(day,cloud,cover),dark,Storm);
sky+=float3(14,8,3)*smoothstep(.99980,.99991,sun)*(1-Storm)*(1-cover*.91);
float3 horizon=lerp(float3(.65,.46,.345),float3(.095,.135,.17),Storm);
return lerp(horizon,sky,smoothstep(.0,.105,z));
""",u.MaterialProperty.MP_EMISSIVE_COLOR)
u.EditorAssetLibrary.save_loaded_asset(m,False)

m=new('Basalt')
m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
custom({'Zone':node('TextureCoordinate',900),'Pt':node('LocalPosition',1150)},'''
 if(Zone.x<1.5)return 1;
 float3 ip=Pt.xyz*.01;
 float3 c=floor(ip*float3(9,9,13));
 float f=frac(sin(dot(c,float3(12.1,78.2,45.3)))*4571.13);
 float2 p=ip.xy*3;
 float gaps=.13*sin(ip.z*11+sin(p.x)+sin(p.y))+.09*cos(ip.z*19+p.y);
 return saturate((1-Zone.y*.94+gaps+.5*(f-.5))*1.5);
''',u.MaterialProperty.MP_OPACITY_MASK,True)
custom({'Pigment':node('VertexColor',0),'Loc':node('LocalPosition',200),'ClockSec':node('Time',400),'Biome':node('TextureCoordinate',600)},'''
float3 p=Loc.xyz*.01;
// Local 3D noise follows cliff faces and overhangs without UV seams.
float3 base=Pigment.rgb;
if(Biome.x>1.5){
 float3 v=floor(p*8);
 float g=frac(sin(dot(v,float3(77.39,23.41,49.19)))*8291.1);
 return base*(.48+.92*g+.18*sin(14*p.z+p.x));
}
if(Biome.x>.5){
 float3 v=p*float3(.39,.39,.66);
 float n=0, weight=.51,fracture=1;
 [unroll] for(int i=0;i<5;i++){
  float3 f=frac(v),cell=floor(v);
  float4 index=cell.x+cell.y*157+cell.z*419+float4(0,1,157,158);
  float4 a=frac(index*.1031);a*=a+33.33;a=frac(2*a*a);
  float4 b=frac((index+419)*.1031);b*=b+33.33;b=frac(2*b*b);
  float3 w=f*f*(3-2*f);
  float4 h=lerp(a,b,w.z);
  float x=lerp(lerp(h.x,h.y,w.x),lerp(h.z,h.w,w.x),w.y);
  n+=x*weight;
  if(i==1)fracture=smoothstep(.005,.08,abs(x-.49));
  weight*=.53; v=v.yzx*2.09+13.8;
 }
 float strata=p.z*.93+p.x*.15-p.y*.09+1.1*n+sin(p.y*.29)*.32;
 float seam=smoothstep(.01,.08,abs(frac(strata)-.5));
 float moss=smoothstep(.47,.74,n+Biome.y*.38-.2)*smoothstep(3,9,p.z);
 float3 basalt=lerp(float3(.41,.44,.49),float3(1.59,1.37,1.14),smoothstep(.24,.76,n));
 base*=basalt*(.76+.24*seam)*(.72+.28*fracture);
 base=lerp(base,base*float3(.87,.91,.64),moss);
 base*=lerp(.4,1,smoothstep(.8,3.8,p.z+n));
}
if(Pigment.r>.93 && Pigment.g>.56 && Pigment.b<.13)
 return float3(1,.47,.12)*(2+24*pow(saturate(cos(ClockSec*1.65)),14));
return base;
''',u.MaterialProperty.MP_EMISSIVE_COLOR)
u.EditorAssetLibrary.save_loaded_asset(m,False)


