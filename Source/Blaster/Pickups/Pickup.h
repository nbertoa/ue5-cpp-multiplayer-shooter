// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Pickup.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogPickup, Log, All);

/**
 * APickup
 *
 * Base class for all world pickups. Rotates continuously via Tick,
 * plays a Niagara effect and sound on collection, and uses a short
 * timer before binding the overlap to prevent the spawning character
 * from instantly collecting the item.
 *
 * Subclasses override OnSphereOverlap to apply their specific effect
 * (heal, shield, speed, jump, ammo) and call Destroy() when consumed.
 */
UCLASS()
class BLASTER_API APickup : public AActor
{
	GENERATED_BODY()

public:
	APickup();

	virtual void Tick(float DeltaTime) override;
	virtual void Destroyed() override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** Degrees per second for the idle spin animation. */
	UPROPERTY(EditAnywhere)
	float BaseTurnRate{ 45.0f };

private:
	UPROPERTY(EditAnywhere)
	TObjectPtr<class USphereComponent> OverlapSphere;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class USoundCue> PickupSound;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UStaticMeshComponent> PickupMesh;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UNiagaraComponent> PickupEffectComponent;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UNiagaraSystem> PickupEffect;

	/** Short delay before overlap is active — prevents instant self-pickup on spawn. */
	FTimerHandle BindOverlapTimer;
	float BindOverlapTime{ 0.25f };

	void BindOverlapTimerFinished();
};
