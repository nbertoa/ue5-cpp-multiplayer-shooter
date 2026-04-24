// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: Projectile.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Projectile.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogProjectile, Log, All);

/**
 * AProjectile
 *
 * Base class for all projectile actors. Handles:
 *   - Box collision setup with custom ECC_SkeletalMesh response
 *   - Tracer particle attachment
 *   - Niagara trail system
 *   - Timed self-destruction
 *   - Radial damage on explosion (grenades, rockets)
 *
 * Hit detection is registered only on the server (HasAuthority) to keep
 * damage application authoritative. Clients see the visual tracer only.
 */
UCLASS()
class BLASTER_API AProjectile : public AActor
{
	GENERATED_BODY()

public:
	AProjectile();

	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;

	//~ Server-side rewind data — set by ProjectileWeapon before spawning

	bool bUseServerSideRewind{ false };
	FVector_NetQuantize    TraceStart;
	FVector_NetQuantize100 InitialVelocity;

	UPROPERTY(EditAnywhere) float InitialSpeed{ 15000.0f };
	UPROPERTY(EditAnywhere) float Damage{ 20.0f };
	UPROPERTY(EditAnywhere) float HeadShotDamage{ 40.0f };

protected:
	virtual void BeginPlay() override;

	void StartDestroyTimer();
	void DestroyTimerFinished();
	void SpawnTrailSystem();
	void ExplodeDamage();

	UFUNCTION()
	virtual void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UPROPERTY(EditAnywhere) TObjectPtr<class UParticleSystem>           ImpactParticles;
	UPROPERTY(EditAnywhere) TObjectPtr<class USoundCue>                 ImpactSound;
	UPROPERTY(EditAnywhere) TObjectPtr<class UBoxComponent>             CollisionBox;
	UPROPERTY(EditAnywhere) TObjectPtr<class UNiagaraSystem>            TrailSystem;
	UPROPERTY()             TObjectPtr<class UNiagaraComponent>         TrailSystemComponent;
	UPROPERTY(VisibleAnywhere) TObjectPtr<class UProjectileMovementComponent> ProjectileMovementComponent;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent>         ProjectileMesh;

	UPROPERTY(EditAnywhere) float DamageInnerRadius{ 200.0f };
	UPROPERTY(EditAnywhere) float DamageOuterRadius{ 500.0f };

private:
	UPROPERTY(EditAnywhere) TObjectPtr<UParticleSystem>            Tracer;
	UPROPERTY()             TObjectPtr<class UParticleSystemComponent> TracerComponent;

	FTimerHandle DestroyTimer;
	UPROPERTY(EditAnywhere) float DestroyTime{ 3.0f };
};
