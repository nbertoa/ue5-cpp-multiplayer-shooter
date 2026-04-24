// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ProjectileGrenade.h

#pragma once
#include "CoreMinimal.h"
#include "Projectile.h"
#include "ProjectileGrenade.generated.h"

/** Bouncing grenade that explodes on its destroy timer rather than on first impact. */
UCLASS()
class BLASTER_API AProjectileGrenade : public AProjectile
{
	GENERATED_BODY()
public:
	AProjectileGrenade();
	virtual void Destroyed() override;
protected:
	virtual void BeginPlay() override;
	UFUNCTION()
	void OnBounce(const FHitResult& ImpactResult, const FVector& ImpactVelocity);
private:
	UPROPERTY(EditAnywhere) TObjectPtr<class USoundCue> BounceSound;
};
