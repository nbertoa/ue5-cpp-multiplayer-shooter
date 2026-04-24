// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: HealthPickup.h

#pragma once
#include "CoreMinimal.h"
#include "Pickup.h"
#include "HealthPickup.generated.h"

/** Heals the character over HealingTime seconds via UBuffComponent. */
UCLASS()
class BLASTER_API AHealthPickup : public APickup
{
	GENERATED_BODY()
public:
	AHealthPickup();
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	UPROPERTY(EditAnywhere) float HealAmount{ 100.0f };
	UPROPERTY(EditAnywhere) float HealingTime{ 5.0f };
};
