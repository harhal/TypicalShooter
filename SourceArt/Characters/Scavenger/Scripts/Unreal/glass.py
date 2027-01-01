"""The glass of the tank appears and vanishes by cells like the body: MF_Materialize before the outputs of M_Scavenger_Glass."""
import sys,os; sys.path.insert(0,os.environ['UEH']); from enemy import *
L=u.MaterialEditingLibrary; P=u.MaterialProperty; m=get('Materials','M_Scavenger_Glass'); f=u.load_asset('/Game/Materialization/Materials/Common/Common/Common/MF_Materialize')
if 'MaterializeCell' not in [str(x) for x in L.get_scalar_parameter_names(m)]:
    col=L.get_material_property_input_node(m,P.MP_BASE_COLOR); op=L.get_material_property_input_node(m,P.MP_OPACITY)
    c=L.create_material_expression(m,u.MaterialExpressionMaterialFunctionCall,-200,200); log('fn',c.set_material_function(f))
    k=L.create_material_expression(m,u.MaterialExpressionConstant3Vector,-500,300); x=L.create_material_expression(m,u.MaterialExpressionMultiply,50,300)
    log([L.connect_material_expressions(col,'',c,'BaseColor'),L.connect_material_expressions(k,'',c,'Emissive'),L.connect_material_expressions(op,'',x,'A'),L.connect_material_expressions(c,'Mask',x,'B'),
      L.connect_material_property(c,'BaseColor',P.MP_BASE_COLOR),L.connect_material_property(c,'Emissive',P.MP_EMISSIVE_COLOR),L.connect_material_property(x,'',P.MP_OPACITY)])
    L.recompile_material(m); save(m)
log('params',[str(x) for x in L.get_scalar_parameter_names(m)])
for n in ('MI_Scavenger','MI_Scavenger_Lamp','MI_Scavenger_Fill','MI_Scavenger_Burning'): i=get('Materials',n); log(n,'cell',L.get_material_instance_scalar_parameter_value(i,'MaterializeCell'),i.get_blend_mode() if hasattr(i,'get_blend_mode') else '')
log('DONE glass')
