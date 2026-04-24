// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Weapon.h"
#include "ProjectileWeapon.generated.h"

/**
 * AProjectileWeapon
 *
 * Spawns AProjectile actors on Fire(). Handles four spawn paths depending on
 * authority and SSR flag:
 *
 *   Server + locally controlled  → replicated projectile, SSR off (host)
 *   Server + not local           → non-replicated projectile, SSR on (dedicated server for remote client)
 *   Client + locally controlled  → non-replicated projectile, SSR on (predicts own shot visually)
 *   Client + not local           → non-replicated projectile, SSR off (simulated proxy, cosmetic only)
 *
 * Two projectile classes are needed: ProjectileClass (replicated, authoritative damage)
 * and ServerSideRewindProjectileClass (non-replicated, client-prediction only).
 */
UCLASS()
class BLASTER_API AProjectileWeapon : public AWeapon
{
	GENERATED_BODY()

public:
	virtual void Fire(const FVector& HitTarget) override;

private:
	/** Replicated projectile — spawned by server, carries authoritative damage. */
	UPROPERTY(EditAnywhere)
	TSubclassOf<class AProjectile> ProjectileClass;

	/** Non-replicated projectile — spawned client-side for visual prediction when SSR is active. */
	UPROPERTY(EditAnywhere)
	TSubclassOf<AProjectile> ServerSideRewindProjectileClass;
};
