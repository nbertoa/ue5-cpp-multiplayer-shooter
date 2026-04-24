// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: AmmoPickup.h

#pragma once
#include "CoreMinimal.h"
#include "../Weapon/WeaponTypes.h"
#include "Pickup.h"
#include "AmmoPickup.generated.h"

/** Replenishes carried ammo for a specific weapon type on overlap. */
UCLASS()
class BLASTER_API AAmmoPickup : public APickup
{
	GENERATED_BODY()
protected:
	virtual void OnSphereOverlap(UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor, UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult) override;
private:
	UPROPERTY(EditAnywhere) int32       AmmoAmount{ 30 };
	UPROPERTY(EditAnywhere) EWeaponType WeaponType;
};
