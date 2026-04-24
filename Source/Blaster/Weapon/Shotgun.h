// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "HitScanWeapon.h"
#include "Shotgun.generated.h"

/**
 * AShotgun
 *
 * Fires NumberOfPellets traces simultaneously, accumulates per-character hit
 * counts (body and head separately), then applies a single combined damage call.
 * This avoids saturating the server with one ApplyDamage call per pellet.
 */
UCLASS()
class BLASTER_API AShotgun : public AHitScanWeapon
{
	GENERATED_BODY()

public:
	/** Main fire entry point — receives pre-computed scatter end-points from CombatComponent. */
	void FireShotgun(const TArray<FVector_NetQuantize>& HitTargets);

	/** Generates NumberOfPellets scatter end-points around a sphere centered on HitTarget. */
	void ShotgunTraceEndWithScatter(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets);

private:
	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	uint32 NumberOfPellets{ 10 };
};
