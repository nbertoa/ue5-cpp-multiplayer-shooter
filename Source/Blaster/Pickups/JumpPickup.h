// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: JumpPickup.h

#pragma once
#include "CoreMinimal.h"
#include "Pickup.h"
#include "JumpPickup.generated.h"

/** Temporarily boosts jump Z velocity via UBuffComponent. */
UCLASS()
class BLASTER_API AJumpPickup : public APickup
{
	GENERATED_BODY()
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	UPROPERTY(EditAnywhere) float JumpZVelocityBuff{ 4000.0f };
	UPROPERTY(EditAnywhere) float JumpBuffTime{ 30.0f };
};
