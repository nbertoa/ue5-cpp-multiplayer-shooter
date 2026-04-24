// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: PickupSpawnPoint.h

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PickupSpawnPoint.generated.h"

/**
 * APickupSpawnPoint
 *
 * Manages a randomised respawn cycle for pickup actors. On BeginPlay it starts
 * the first spawn timer. When the pickup is collected (destroyed), the pickup
 * broadcasts OnDestroyed which re-triggers StartSpawnPickupTimer, creating a
 * continuous respawn loop without any polling.
 */
UCLASS()
class BLASTER_API APickupSpawnPoint : public AActor
{
	GENERATED_BODY()

public:
	APickupSpawnPoint();
	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	/** Pool of pickup classes to randomly select from. */
	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<class APickup>> PickupClasses;

	TObjectPtr<APickup> SpawnedPickup;

	void SpawnPickup();
	void SpawnPickupTimerFinished();

	UFUNCTION()
	void StartSpawnPickupTimer(AActor* DestroyedActor);

private:
	FTimerHandle SpawnPickupTimer;

	UPROPERTY(EditAnywhere) float SpawnPickupTimeMin{ 0.0f };
	UPROPERTY(EditAnywhere) float SpawnPickupTimeMax{ 0.0f };
};
