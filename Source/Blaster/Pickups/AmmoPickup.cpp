// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: AmmoPickup.cpp

#include "AmmoPickup.h"
#include "../BlasterComponents/CombatComponent.h"
#include "../Character/BlasterCharacter.h"

void AAmmoPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if (IsValid(BlasterCharacter))
	{
		UCombatComponent* Combat = BlasterCharacter->GetCombat();
		check(Combat);
		Combat->PickupAmmo(WeaponType, AmmoAmount);
		Destroy();
	}
}
