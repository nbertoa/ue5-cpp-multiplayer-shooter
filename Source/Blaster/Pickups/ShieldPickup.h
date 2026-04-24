// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ShieldPickup.h

#pragma once
#include "CoreMinimal.h"
#include "Pickup.h"
#include "ShieldPickup.generated.h"

/** Replenishes shield over ShieldReplenishTime seconds via UBuffComponent. */
UCLASS()
class BLASTER_API AShieldPickup : public APickup
{
	GENERATED_BODY()
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	UPROPERTY(EditAnywhere) float ShieldReplenishAmount{ 100.0f };
	UPROPERTY(EditAnywhere) float ShieldReplenishTime{ 5.0f };
};
