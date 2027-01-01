"""The lamp burns away with the plating: the same fire as MI_Scavenger_Burning. At Burn 0 it looks as before."""
import sys,os; sys.path.insert(0,os.environ['UEH']); from enemy import *
L=u.MaterialEditingLibrary; m=get('Materials','MI_Scavenger_Lamp'); s=get('Materials','MI_Scavenger_Burning'); L.set_material_instance_static_switch_parameter_value(m,'Burns',True)
for k in('BurnReach','BurnUpwards','BurnRim','BurnGlow','BurnChar'): L.set_material_instance_scalar_parameter_value(m,k,L.get_material_instance_scalar_parameter_value(s,k))
for k in('BurnRimColor','BurnGlowColor'): L.set_material_instance_vector_parameter_value(m,k,L.get_material_instance_vector_parameter_value(s,k))
L.update_material_instance(m); save(m); log('Burns',L.get_material_instance_static_switch_parameter_value(m,'Burns'),'glow',L.get_material_instance_scalar_parameter_value(m,'EmissiveStrength')); log('DONE lamp')
