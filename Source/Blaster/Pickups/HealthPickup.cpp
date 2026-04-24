// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: HealthPickup.cpp

#include "HealthPickup.h"
#include "../BlasterComponents/BuffComponent.h"
#include "../Character/BlasterCharacter.h"

AHealthPickup::AHealthPickup()
{
	bReplicates = true;
}

void AHealthPickup::OnSphereOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	Super::OnSphereOverlap(OverlappedComponent, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, SweepResult);

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(OtherActor);
	if (IsValid(BlasterCharacter))
	{
		UBuffComponent* Buff = BlasterCharacter->GetBuff();
		check(Buff);
		Buff->Heal(HealAmount, HealingTime);
		Destroy();
	}
}
