from pathlib import Path
import bpy as b
from mathutils import Vector
path=Path(__file__).parent.resolve()
for title in ['Vega','Strizh','Nord']:
 b.ops.wm.open_mainfile(filepath=str(path/(title+'.blend')))
 sc=b.context.scene
 part=b.data.objects['21 Corsair']
 for o in list(sc.objects):
  if o!=part:b.data.objects.remove(o,do_unlink=True)
 center=Vector((sum(v[0] for v in part.bound_box)/8,0,min(v[2] for v in part.bound_box)))
 for v in part.data.vertices:v.co=(v.co-center)*.01
 sc.unit_settings.scale_length=1
 sc.world=b.data.worlds.new("Twilight")
 sc.world.use_nodes=True
 sc.world.node_tree.nodes.get('Background').inputs[0].default_value=(.24,.32,.45,1)
 for mat in part.data.materials:
  if mat.name in ['Rubber','Maple']:
   shader=mat.node_tree.nodes.get('Principled BSDF')
   shader.inputs['Metallic'].default_value=.77
   shader.inputs['Roughness'].default_value=.32
  if mat.name in ['Port','Starboard','Lamp']:
   bs=mat.node_tree.nodes.get('Principled BSDF')
   bs.inputs['Emission Color'].default_value={'Port':(1,.033,.004,1),'Starboard':(.01,.95,.6,1),'Lamp':(1,.44,.03,1)}[mat.name]
   bs.inputs['Emission Strength'].default_value=4.5
 bevel=part.modifiers.new('Soft highlights','BEVEL');bevel.width=.006;bevel.segments=2
 b.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.005))
 mat=b.data.materials.new('Studio');mat.diffuse_color=(.027,.049,.075,1)
 mat.roughness=.38
 b.context.object.data.materials.append(mat)
 target=Vector((0,0,.49 if title!='Nord' else .58))
 def face(obj):obj.rotation_euler=(target-obj.location).to_track_quat('-Z','Y').to_euler()
 for pos,energy,color in [((2,-3,4),450,(1,.91,.79)),((-3,2,2),540,(.45,.76,1)),((2,2,3),220,(.8,.89,1))]:
  b.ops.object.light_add(type='AREA',location=pos)
  lamp=b.context.object;lamp.data.energy=energy;lamp.data.size=3;lamp.data.color=color;face(lamp)
 b.ops.object.camera_add(location=(3.1,-3.6,2.25))
 sc.camera=b.context.object;face(sc.camera);sc.camera.data.type='ORTHO';sc.camera.data.ortho_scale=3.65
 sc.render.engine='CYCLES';sc.cycles.samples=6;sc.cycles.use_denoising=True
 sc.render.resolution_x=1080;sc.render.resolution_y=720;sc.render.resolution_percentage=100
 sc.render.image_settings.file_format='PNG';sc.render.filepath=str(path.parent/('Corsair-'+title+'.png'))
 b.context.preferences.filepaths.save_version=0
 b.ops.wm.save_as_mainfile(filepath=str(path.parent/('Corsair-'+title+'.blend')))
 b.ops.render.render(write_still=True)
