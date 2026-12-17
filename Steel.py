import unreal as u
e=u.MaterialEditingLibrary
m=u.load_asset('/Game/Steel')
e.delete_all_material_expressions(m)
v=e.create_material_expression(m,u.MaterialExpressionVertexColor,-950,0)
p=e.create_material_expression(m,u.MaterialExpressionLocalPosition,-950,330)
uv=e.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-950,530)
speed=e.create_material_expression(m,u.MaterialExpressionScalarParameter,-950,690)
speed.set_editor_property('parameter_name','EngineLoad')
knots=e.create_material_expression(m,u.MaterialExpressionScalarParameter,-950,810)
knots.set_editor_property('parameter_name','Knots')
def shader(y,prop,expr,scalar=False):
 c=e.create_material_expression(m,u.MaterialExpressionCustom,-480,y)
 args=[]
 for name in ['Tint','Loc','Tag','Coord','LoadRatio','Kts']:
  a=u.CustomInput()
  a.set_editor_property('input_name',name)
  args.append(a)
 c.set_editor_property('inputs',args)
 c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3)
 c.set_editor_property('code',"""
 float id=round(Tag*255);
 float glass=(id==4);
 float rubber=(id==9);
 float steel=(id==6 || id==10);
 float wood=(id==7 || id==8 || id==14 || id==19);
 struct FSurface {
  float hash3(float3 p){
   float3 q=frac(p*.1031);q+=dot(q,q.yzx+33.33);
   return frac((q.x+q.y)*q.z);
  }
  float noise3(float3 p){
   float3 i=floor(p),u=frac(p);u=u*u*(3-2*u);
   float3 a=float3(1,0,0),b=float3(0,1,0),c=float3(0,0,1);
   return lerp(lerp(lerp(hash3(i),hash3(i+a),u.x),lerp(hash3(i+b),hash3(i+a+b),u.x),u.y),
   lerp(lerp(hash3(i+c),hash3(i+c+a),u.x),lerp(hash3(i+c+b),hash3(i+a+b+c),u.x),u.y),u.z);
  }
 };
 FSurface fs;
 float3 pos=Loc.xyz;
 float grain=fs.noise3(pos*3.1);
 float broad=fs.noise3(pos*.046);
 float streak=fs.noise3(pos*float3(.36,.35,.019)+broad*.6);
 float salt=saturate(1-abs(pos.z-21+9*broad)/37)*(.32+.68*streak);
 float weather=smoothstep(.5,.93,streak)*saturate((169-pos.z)/65);
 float woodgrain=fs.noise3(pos*float3(.012,1.2,.73)+broad*.9);
 float rings=sin(woodgrain*1.7+pos.y*2.7+pos.z*.9+4*broad);
 float scuff=smoothstep(.76,.94,fs.noise3(pos*float3(.06,3.8,4.1)));
 """+expr)
 for name,node in [('Tint',v),('Loc',p),('Tag',v),('Coord',uv),('LoadRatio',speed),('Kts',knots)]:
  assert e.connect_material_expressions(node,'A' if name=='Tag' else '',c,name)
 assert e.connect_material_property(c,'',getattr(u.MaterialProperty,'MP_'+prop))
shader(-400,'BASE_COLOR','''
 float3 paint=Tint.rgb*(.9+.11*grain+.1*broad-.23*weather);
 paint=lerp(paint,float3(.135,.169,.145),salt*.37);
 if(wood) paint=Tint.rgb*(.69+.38*woodgrain+.11*rings+.16*broad);
 else if(id==18)paint=Tint.rgb*(.74+.45*grain+.06*broad);
 else if(steel)paint=Tint.rgb*(.7+.36*woodgrain+.21*grain);
 else if(id<4)paint=lerp(paint,float3(.33,.31,.26),scuff*.26);
 if(glass) paint=lerp(float3(.006,.023,.032),float3(.044,.15,.18),saturate((Loc.z-275)/170));
 return paint;''')
shader(-150,'METALLIC','return steel?.8:(glass?.52:((wood+rubber)>0?.01:.13));',True)
shader(100,'ROUGHNESS','return glass?.085:(steel?.22:rubber?.79:wood?.37:id==18?.57:.29)+grain*.13+broad*.07+scuff*.16-salt*.2;',True)
shader(350,'EMISSIVE_COLOR','''
 if(id==21){
  float2 q=Coord.xy;
  float2 a=q*float2(1.55,1);
  float2 grid=abs(frac(q*float2(8,5))-.5);
  float3 screen=float3(.006,.036,.055)+.055*step(min(grid.x,grid.y),.035);
  {
   float r=length(a);
   float angle=atan2(a.x,a.y);
   float pct=angle/4.6+.5;
   if(abs(angle)<2.3){
    screen+=float3(.08,.85,.77)*step(.66,r)*step(r,.8)*step(pct,LoadRatio);
    screen+=float3(.4,.8,.8)*step(abs(frac(pct*36)-.5),.08)*step(.72,r)*step(r,.87);
    screen+=float3(2,.42,.04)*step(abs(pct-LoadRatio),.009)*step(r,.67);
   }
   screen+=float3(.2,.82,.8)*step(abs(r-.92),.012);
   float2 led=float2(abs(a.x)-.127,a.y+.389);
   if(abs(led.x)<.115 && abs(led.y)<.19){
    int digit=(int)round(Kts);
    digit=a.x<0 ? digit/10 : digit%10;
    int mask=digit==0?63:digit==1?6:digit==2?91:digit==3?79:digit==4?102:digit==5?109:digit==6?125:digit==7?7:digit==8?127:111;
    float2 dp=float2(a.x<0?-led.x:led.x,led.y);
    int hbit=dp.y>.08?1:dp.y<-.08?8:64;
    int vbit=dp.x>0?(dp.y>0?2:4):(dp.y>0?32:16);
    bool hor=abs(dp.x)<.082 && abs(dp.y-round(dp.y/.15)*.15)<.018 && (mask&hbit)!=0;
    bool ver=abs(abs(dp.x)-.082)<.018 && abs(abs(dp.y)-.075)<.061 && (mask&vbit)!=0;
    screen=(hor||ver)?float3(.6,1.3,1.2):float3(.004,.012,.02);
   }
  }
  return screen;
 }
 return (id==5)*float3(4,1.65,.41)+(id==12)*float3(7,.04,.01)+(id==13)*float3(.02,5,.9)+glass*float3(.003,.015,.022);''')

assert u.EditorAssetLibrary.save_loaded_asset(m,False)
print('REFIT_STEEL_SAVED')
# A separate translucent section keeps the depth buffer clear behind the windscreen.
g=u.load_asset('/Game/WheelGlass') if u.EditorAssetLibrary.does_asset_exist('/Game/WheelGlass') else u.AssetToolsHelpers.get_asset_tools().create_asset('WheelGlass','/Game',u.Material,u.MaterialFactoryNew())
e.delete_all_material_expressions(g)
g.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
g.set_editor_property('two_sided',True)
g.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
f=e.create_material_expression(g,u.MaterialExpressionFresnel,-800,0)
f.set_editor_property('exponent',3.3)
for y,prop,expr,typ in [(0,'EMISSIVE_COLOR','return float3(.064,.19,.25)+Edge*float3(.33,.4,.5);',u.CustomMaterialOutputType.CMOT_FLOAT3),(300,'OPACITY','return .19+Edge*.46;',u.CustomMaterialOutputType.CMOT_FLOAT1)]:
 c=e.create_material_expression(g,u.MaterialExpressionCustom,-430,y)
 a=u.CustomInput();a.set_editor_property('input_name','Edge')
 c.set_editor_property('inputs',[a]);c.set_editor_property('code',expr);c.set_editor_property('output_type',typ)
 assert e.connect_material_expressions(f,'',c,'Edge')
 assert e.connect_material_property(c,'',getattr(u.MaterialProperty,'MP_'+prop))
assert u.EditorAssetLibrary.save_loaded_asset(g,False)

# Runtime chart has its own UVs and texture. Match sRGB transient output.
n=u.load_asset('/Game/Plotter') if u.EditorAssetLibrary.does_asset_exist('/Game/Plotter') else u.AssetToolsHelpers.get_asset_tools().create_asset('Plotter','/Game',u.Material,u.MaterialFactoryNew())
e.delete_all_material_expressions(n)
n.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
sample=e.create_material_expression(n,u.MaterialExpressionTextureSampleParameter2D,-440,0)
sample.set_editor_property('parameter_name','Navigation')
sample.set_editor_property('texture',u.load_asset('/Engine/EngineResources/Black'))
assert sample.get_editor_property('texture')
assert e.connect_material_property(sample,'RGB',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert u.EditorAssetLibrary.save_loaded_asset(n,False)

