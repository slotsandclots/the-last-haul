import unreal as u
import os, random, struct, math

tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
prop=u.MaterialProperty
def material(name,lit=True):
    m=tools.create_asset(name,'/Game/Haul',u.Material,u.MaterialFactoryNew())
    m.set_editor_property('two_sided',True)
    if not lit: m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    return m

def add(m,t,x=0,y=0):
    return lib.create_material_expression(m,t,x-400,y)

def save(m,out,lit=True):
    lib.connect_material_property(out,'',prop.MP_BASE_COLOR if lit else prop.MP_EMISSIVE_COLOR)
    if lit:
        rough=add(m,u.MaterialExpressionConstant,0,250)
        rough.set_editor_property('r',0.78)
        lib.connect_material_property(rough,'',prop.MP_ROUGHNESS)
    lib.recompile_material(m)
    u.EditorAssetLibrary.save_loaded_asset(m)

for name,lit in [('M_Finish',True),('M_Lamp',False)]:
    m=material(name,lit)
    save(m,add(m,u.MaterialExpressionVertexColor),lit)

m=material('M_Mirror',False)
tex=add(m,u.MaterialExpressionTextureSampleParameter2D)
tex.set_editor_property('parameter_name','Feed')
tex.set_editor_property('texture',u.load_asset('/Engine/EngineResources/WhiteSquareTexture'))
tex.set_editor_property('sampler_type',u.MaterialSamplerType.SAMPLERTYPE_COLOR)
save(m,tex,False)

path=os.path.abspath(os.path.join(u.Paths.project_saved_dir(),'T_Aggregate.tga'))
random.seed(105)
with open(path,'wb') as f:
    f.write(struct.pack('<BBBHHBHHHHBB',0,0,2,0,0,0,0,0,512,512,24,32))
    for y in range(512):
        row=bytearray()
        for x in range(512):
            v=int(max(100,min(255,random.gauss(209,22)+6*math.sin((x+y)*math.pi/64)+5*math.cos(y*math.pi/32))))
            row.extend([v,v,v])
        f.write(row)
task=u.AssetImportTask()
for k,v in dict(filename=path,destination_path='/Game/Haul',automated=True,save=True,replace_existing=True).items(): task.set_editor_property(k,v)
tools.import_asset_tasks([task])
m=material('M_Aggregate')
tex=add(m,u.MaterialExpressionTextureSample,-400,250)
tex.set_editor_property('texture',u.load_asset('/Game/Haul/T_Aggregate'))
v=add(m,u.MaterialExpressionVertexColor,-400,0)
mix=add(m,u.MaterialExpressionMultiply)
lib.connect_material_expressions(v,'',mix,'A')
lib.connect_material_expressions(tex,'RGB',mix,'B')
save(m,mix)
u.log('HAUL_ASSETS_READY')
