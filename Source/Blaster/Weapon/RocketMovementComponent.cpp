// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: RocketMovementComponent.cpp

#include "RocketMovementComponent.h"

URocketMovementComponent::EHandleBlockingHitResult
URocketMovementComponent::HandleBlockingHit(const FHitResult& Hit,
	float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining)
{
	Super::HandleBlockingHit(Hit, TimeTick, MoveDelta, SubTickTimeRemaining);
	// Keep advancing through the sub-step so thin geometry doesn't stop the rocket.
	return EHandleBlockingHitResult::AdvanceNextSubstep;
}

void URocketMovementComponent::HandleImpact(const FHitResult& Hit,
	float TimeSlice, const FVector& MoveDelta)
{
	// Intentionally empty — only the CollisionBox hit event triggers detonation.
}
