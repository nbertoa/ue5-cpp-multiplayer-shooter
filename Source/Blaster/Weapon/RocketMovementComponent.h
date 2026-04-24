// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: RocketMovementComponent.h

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "RocketMovementComponent.generated.h"

/**
 * URocketMovementComponent
 *
 * Overrides HandleBlockingHit to return AdvanceNextSubstep, allowing the rocket
 * to pass through thin geometry without stopping. HandleImpact is a no-op because
 * the rocket's CollisionBox delegates destruction to the parent AProjectileRocket.
 */
UCLASS()
class BLASTER_API URocketMovementComponent : public UProjectileMovementComponent
{
	GENERATED_BODY()
protected:
	virtual EHandleBlockingHitResult HandleBlockingHit(const FHitResult& Hit,
		float TimeTick, const FVector& MoveDelta, float& SubTickTimeRemaining) override;

	virtual void HandleImpact(const FHitResult& Hit,
		float TimeSlice = 0.0f, const FVector& MoveDelta = FVector::ZeroVector) override;
};
