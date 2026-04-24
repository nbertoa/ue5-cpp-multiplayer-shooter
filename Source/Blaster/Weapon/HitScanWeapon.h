// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Weapon.h"
#include "HitScanWeapon.generated.h"

/**
 * AHitScanWeapon
 *
 * Instant-result weapon that performs a line trace each Fire() call.
 * On the server it applies damage directly if SSR is disabled.
 * On the client it calls ServerScoreRequest so the server can rewind
 * and verify the hit via ULagCompensationComponent.
 */
UCLASS()
class BLASTER_API AHitScanWeapon : public AWeapon
{
	GENERATED_BODY()

public:
	virtual void Fire(const FVector& HitTarget) override;

protected:
	/** Performs the line trace and spawns beam/impact particles. */
	void WeaponTraceHit(const FVector& TraceStart, const FVector& HitTarget, FHitResult& OutHit);

	UPROPERTY(EditAnywhere) TObjectPtr<class UParticleSystem> ImpactParticles;
	UPROPERTY(EditAnywhere) TObjectPtr<class USoundCue>       HitSound;

private:
	UPROPERTY(EditAnywhere) TObjectPtr<UParticleSystem> BeamParticles;
	UPROPERTY(EditAnywhere) TObjectPtr<UParticleSystem> MuzzleFlash;
	UPROPERTY(EditAnywhere) TObjectPtr<USoundCue>       FireSound;
};
