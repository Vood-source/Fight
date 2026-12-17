import unreal as u
e=u.MaterialEditingLibrary
m=u.load_asset('/Game/Sea')
e.delete_all_material_expressions(m)
m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
m.set_editor_property('two_sided',False)
nodes={}
for i,(key,kind) in enumerate([('Mask','VertexColor'),('Pos','LocalPosition'),('ViewDir','CameraVectorWS'),('Dist','PixelDepth'),('Slope','TextureCoordinate'),('ClockSec','ScalarParameter'),('Storm','ScalarParameter'),('CoastMap','TextureObjectParameter')]):
 nodes[key]=e.create_material_expression(m,getattr(u,'MaterialExpression'+kind),-1000,i*185)
nodes['WakeDensity']=nodes['Mask']
nodes['CoastMap'].set_editor_property('parameter_name','ShoreDistance')
nodes['CoastMap'].set_editor_property('texture',u.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
nodes['Storm'].set_editor_property('parameter_name','Weather')
nodes['ClockSec'].set_editor_property('parameter_name','SeaSeconds')
c=e.create_material_expression(m,u.MaterialExpressionCustom,-440,180)
args=[]
for key in nodes:
 a=u.CustomInput()
 a.set_editor_property('input_name',key)
 args.append(a)
c.set_editor_property('inputs',args)
c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
c.set_editor_property('code',"""
// Metric space. Geometry and long-wave derivatives come from the buoyancy field.
float2 p=Pos.xy*.01;
float t=ClockSec;
float2 d=Slope.xy;
float2 uv=p+float2(.19,-.11)*t;
float nearFade=1-smoothstep(22,145,Dist*.01);
float2 drift=float2(sin(dot(p,float2(.91,.42))-1.91*t),sin(dot(p,float2(-.37,1.3))-2.3*t));
float2 q=p+.29*drift;
float4 a=cos(q.x*float4(3.2,5.3,-4.8,9.1)+q.y*float4(2.1,-3.5,8.2,2.4)-t*float4(6.1,7.8,9.6,9.5));
d+=float2(dot(a,float4(.037,.031,-.013,.028)),dot(a,float4(.024,-.020,.024,.008)))*(.28+.72*nearFade);
// Four octaves of advected value noise break up whitecaps and wind ripples.
float foamNoise=0;
float2 r=uv*2.15+.66*drift;
float amp=.54;
[unroll] for(int j=0;j<4;j++){
 float2 f=frac(r); float2 b=floor(r);
 uint4 bits=asuint(int(b.x))+uint4(0,1,0,1)+(asuint(int(b.y))+uint4(0,0,1,1))*0x9E3779B9u;
 bits ^= bits>>16; bits*=0x7feb352du; bits^=bits>>15; bits*=0x846ca68bu; bits^=bits>>16;
 float4 h=float4(bits)*(1.0/4294967296.0);
 float2 w=f*f*(3-2*f);
 float val=lerp(lerp(h.x,h.y,w.x),lerp(h.z,h.w,w.x),w.y);
 foamNoise+=val*amp;
 d+=nearFade*(val-.5)*float2((j%2)?-.082:.061,(j<2)?.081:-.09);
 amp*=.54;
 r=mul(float2x2(1.67,-1.31,1.31,1.67),r)+float2(.43,-.21)*t;
}
d+=Storm*nearFade*(foamNoise-.5)*float2(.17*sin(7*q.x+8*q.y+t*6),.21*cos(8*q.y-6*q.x-8*t));
// The alpha field is independent of whitecaps and displacement wakes.
float churn=saturate(WakeDensity);
float chop=sin(9.3*p.x+6.6*p.y+drift.x*3.2-6.1*t);
d+=churn*float2(chop,cos(7.7*q.y-6.4*q.x+7.3*t))*.15;
float3 N=normalize(float3(-d,1));
float3 V=normalize(ViewDir.xyz);
float3 L=normalize(float3(.942,-.30,.155));
float3 R=reflect(-V,N);
float fresnel=.022+.978*pow(1-saturate(dot(V,N)),5);
float skyHeight=saturate(R.z);
float3 sky=lerp(float3(.19,.28,.36),float3(.058,.21,.42),sqrt(skyHeight));
// Broad, wave-broken island reflections, using the same bearings as Coast.cpp.
float4 banks[10]={float4(24,558,182,54),float4(-40,734,252,117),float4(-72,648,134,67),float4(79,970,392,198),float4(134,600,169,72),float4(195,750,318,124),float4(238,890,382,174),float4(2,1520,646,145),float4(166,1800,620,259),float4(-110,1490,638,320)};
float shade=0;
float2 heading=normalize(-V.xy+.001);
[unroll] for(int b=0;b<10;b++){
 float4 bank=banks[b];
 float2 offset=bank.y*float2(cos(radians(bank.x)),sin(radians(bank.x)))-p;
 float along=dot(offset,heading);
 float width=abs(dot(offset,float2(-heading.y,heading.x))+d.y*58);
 float factor=1-smoothstep(.57,1.05,width/bank.z);
 float alt=abs(V.z+.38*d.x+.16*d.y);
 float height=1-smoothstep(.2,1.2,alt*along/bank.w);
 shade=max(shade,step(0,along)*factor*height*exp(-.0008*along));
}
float aligned=saturate(dot(R,L));
sky+=float3(.59,.245,.072)*pow(aligned,12);
float light=.65+.35*saturate(dot(L,N));
float tip=saturate(Pos.z*.009+.48);
float3 sea=lerp(float3(.002,.026,.057),float3(.004,.083,.11),tip*tip)*light;
float3 water=lerp(sea,sky,min(.66,fresnel*.87))*lerp(1,.32,Mask.b);
float glint=pow(aligned,950)*8+pow(aligned,100)*.29;
water+=glint*float3(1,.55,.215)*(.22+.78*nearFade)*(1-Mask.b);
float froth=Mask.r*.84+Mask.g*.87;
float detail=sin(dot(q,float2(8.7,3.8))+drift.x*3.1-t*6.2);
froth*=.94+.14*detail;
float foam=smoothstep(.77,1.22,froth*.84+foamNoise*.91);
float3 bubbles=lerp(float3(.19,.46,.51),float3(.86,.86,.82),smoothstep(.26,.77,foamNoise))*light;
float3 greySea=lerp(float3(.003,.017,.024),float3(.035,.099,.103),tip*.7);
greySea=lerp(greySea,float3(.17,.22,.26),fresnel*.87)*(1-.68*Mask.b);
water=lerp(water,greySea,Storm*.96);
water*=1-.76*shade;
foam=saturate(foam+Storm*nearFade*smoothstep(.88,1.12,foamNoise)*.42);
// Distance to the generated coastline in metres, including offshore rocks.
float shore=Texture2DSampleLevel(CoastMap,CoastMapSampler,saturate(p/4096+.5),0).r*64;
float edge=shore+(foamNoise-.5)*4+drift.x*.95+sin(p.y*.38+t+.5*drift.x)+sin(p.x*.62+t*.4);
float coastal=1-smoothstep(2,30,edge);
float breaker=.5+.5*cos(.7*edge+1.67*t+sin(.18*p.x-.21*p.y+t*.6)+foamNoise*2.7);
float wash=(1-smoothstep(1,8+Storm*4,edge))*(.36+.7*foamNoise);
float lace=smoothstep(.62,1.08,breaker*.65+foamNoise*.67);
foam=max(foam,saturate(wash+coastal*lace*.91));
water=lerp(water,float3(.017,.144,.139)*(1-.56*Storm),.64*coastal);
// A submerged turquoise plume and a broken layer of bubbles at the surface.
float3 baseSea=lerp(water+float3(.008,.065,.081)*froth,bubbles*(1-.56*Storm),foam);
[branch] if(churn>.005){
 float2 swirlUV=uv*7.4+drift+float2(chop,detail)*.32;
 float2 cell=floor(swirlUV);
 float2 sub=frac(swirlUV);sub=sub*sub*(3-2*sub);
 float4 n=frac(sin(dot(cell,float2(53.3,96.7))+float4(0,53.3,96.7,150.0))*4375.77);
 float fizz=lerp(lerp(n.x,n.y,sub.x),lerp(n.z,n.w,sub.x),sub.y);
 float grain=saturate(foamNoise*.72+fizz*.32);
 float density=saturate(churn*(.44+grain*.89+.12*chop));
 float3 aerated=float3(.025,.19,.223)*(.32+1.1*grain);
 float3 white=lerp(float3(.28,.62,.65),float3(.94,.99,.97),smoothstep(.25,.79,grain+.095*detail));
 float turbulence=saturate((density*.82+grain*1.12+.09*detail-.78)*1.95);
 float flecks=smoothstep(.70,.96,foamNoise+.09*chop)*smoothstep(.02,.4,churn);
 float cover=max(flecks,turbulence)*smoothstep(.012,.39,churn);
 float3 plume=lerp(aerated,white*light,cover)*(1-.46*Storm);
 baseSea=lerp(baseSea,plume,saturate(max(cover,smoothstep(.006,.68,density)*.86))*(1-.25*foam));
}
return baseSea;
""")
for key,node in nodes.items():
 assert e.connect_material_expressions(node,'A' if key=='WakeDensity' else '',c,key),key
assert e.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
u.EditorAssetLibrary.save_loaded_asset(m,False)
