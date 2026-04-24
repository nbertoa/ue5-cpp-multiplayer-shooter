// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ShieldPickup.cpp

#include "ShieldPickup.h"
#include "../BlasterComponents/BuffComponent.h"
#include "../Character/BlasterCharacter.h"

void AShieldPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if (IsValid(BlasterCharacter))
	{
		UBuffComponent* Buff = BlasterCharacter->GetBuff();
		check(Buff);
		Buff->ReplenishShield(ShieldReplenishAmount, ShieldReplenishTime);
		Destroy();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
// FILE: SpeedPickup.h
// ─────────────────────────────────────────────────────────────────────────────
