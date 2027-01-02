#include "Enemies/Abilities/GrippedEffect.h"

#include "Movement/MovementAttributeSet.h"

UGrippedEffect::UGrippedEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	for (const FGameplayAttribute& Attribute : {UMovementAttributeSet::GetMaxWalkSpeedAttribute(), UMovementAttributeSet::GetJumpVelocityAttribute()})
	{
		FGameplayModifierInfo& Modifier = Modifiers.AddDefaulted_GetRef();
		Modifier.Attribute = Attribute;
		Modifier.ModifierOp = EGameplayModOp::Override;
		Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(FScalableFloat(0.f));
	}
}
