import unreal as u
e=u.MaterialEditingLibrary
m=u.load_asset('/Game/HullWear') if u.EditorAssetLibrary.does_asset_exist('/Game/HullWear') else u.AssetToolsHelpers.get_asset_tools().create_asset('HullWear','/Game',u.Material,u.MaterialFactoryNew())
e.delete_all_material_expressions(m)
m.set_editor_property('two_sided',True)
v=e.create_material_expression(m,u.MaterialExpressionVertexColor,-550,-200)
p=e.create_material_expression(m,u.MaterialExpressionLocalPosition,-550,100)
for i,(prop,factor) in enumerate([(u.MaterialProperty.MP_BASE_COLOR,1.),(u.MaterialProperty.MP_EMISSIVE_COLOR,.32)]):
 c=e.create_material_expression(m,u.MaterialExpressionCustom,-275,i*220)
 args=[]
 for name in ['Tint','Loc']:
  a=u.CustomInput()
  a.set_editor_property('input_name',name)
  args.append(a)
 c.set_editor_property('inputs',args)
 c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
 c.set_editor_property('code',"""
 float3 pt=floor(Loc.xyz*2.7);
 float noise=frac(dot(frac(pt*.1031),frac(pt.yzx*.0973)+33.33));
 return Tint.rgb*(.64+.65*noise)*"""+str(factor)+";")
 assert e.connect_material_expressions(v,'',c,'Tint')
 assert e.connect_material_expressions(p,'',c,'Loc')
 assert e.connect_material_property(c,'',prop)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
print("HULLWEAR_READY")
