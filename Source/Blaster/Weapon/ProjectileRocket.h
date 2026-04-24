// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ProjectileRocket.h

#pragma once
#include "CoreMinimal.h"
#include "Projectile.h"
#include "ProjectileRocket.generated.h"

/**
 * AProjectileRocket
 *
 * Uses a custom URocketMovementComponent that overrides HandleImpact so the
 * rocket keeps flying through thin geometry. Actual detonation happens when
 * the CollisionBox registers a hit, not when the movement component does.
 */
UCLASS()
class BLASTER_API AProjectileRocket : public AProjectile
{
	GENERATED_BODY()
public:
	AProjectileRocket();
	virtual void Destroyed() override;
protected:
	virtual void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere) TObjectPtr<class USoundCue>           ProjectileLoop;
	                        TObjectPtr<class UAudioComponent>     ProjectileLoopComponent;
	UPROPERTY(EditAnywhere) TObjectPtr<class USoundAttenuation>   LoopingSoundAttenuation;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class URocketMovementComponent> RocketMovementComponent;
};
