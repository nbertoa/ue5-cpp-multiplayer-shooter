// Copyright Nicolás Bertoa - All Rights Reserved

#include "Shotgun.h"

#include "../BlasterComponents/LagCompensationComponent.h"
#include "../Character/BlasterCharacter.h"
#include "../PlayerController/BlasterPlayerController.h"
#include "Engine/SkeletalMeshSocket.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"

void AShotgun::FireShotgun(const TArray<FVector_NetQuantize>& HitTargets)
{
	AWeapon::Fire(FVector());

	APawn* OwnerPawn = Cast<APawn>(GetOwner());
	check(OwnerPawn);

	AController* InstigatorController = OwnerPawn->GetController();

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	check(MuzzleFlashSocket);

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector Start = SocketTransform.GetLocation();

	// Accumulate per-character hit counts to combine into a single damage call.
	TMap<ABlasterCharacter*, uint32> HitMap;
	TMap<ABlasterCharacter*, uint32> HeadShotHitMap;

	for (const FVector_NetQuantize& HitTarget : HitTargets)
	{
		FHitResult FireHit;
		WeaponTraceHit(Start, HitTarget, FireHit);

		ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(FireHit.GetActor());
		if (IsValid(BlasterCharacter))
		{
			const bool bHeadShot = FireHit.BoneName.ToString() == FString("head");

			if (bHeadShot)
			{
				HeadShotHitMap.Contains(BlasterCharacter) ? HeadShotHitMap[BlasterCharacter]++ : HeadShotHitMap.Emplace(BlasterCharacter, 1);
			}
			else
			{
				HitMap.Contains(BlasterCharacter) ? HitMap[BlasterCharacter]++ : HitMap.Emplace(BlasterCharacter, 1);
			}

			if (IsValid(ImpactParticles))
			{
				UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ImpactParticles, FireHit.ImpactPoint, FireHit.ImpactNormal.Rotation());
			}

			if (IsValid(HitSound))
			{
				UGameplayStatics::PlaySoundAtLocation(this, HitSound, FireHit.ImpactPoint, 0.5f, FMath::FRandRange(-0.5f, 0.5f));
			}
		}
	}

	TArray<ABlasterCharacter*> HitCharacters;
	TMap<ABlasterCharacter*, float> DamageMap;

	for (auto& HitPair : HitMap)
	{
		if (IsValid(HitPair.Key))
		{
			DamageMap.Emplace(HitPair.Key, HitPair.Value * Damage);
			HitCharacters.AddUnique(HitPair.Key);
		}
	}

	for (auto& HeadShotHitPair : HeadShotHitMap)
	{
		if (IsValid(HeadShotHitPair.Key))
		{
			if (DamageMap.Contains(HeadShotHitPair.Key))
			{
				DamageMap[HeadShotHitPair.Key] += HeadShotHitPair.Value * HeadShotDamage;
			}
			else
			{
				DamageMap.Emplace(HeadShotHitPair.Key, HeadShotHitPair.Value * HeadShotDamage);
			}
			HitCharacters.AddUnique(HeadShotHitPair.Key);
		}
	}

	// Single damage call per character — avoids redundant damage events.
	for (auto& DamagePair : DamageMap)
	{
		if (IsValid(DamagePair.Key) && IsValid(InstigatorController))
		{
			const bool bCauseAuthDamage = !bUseServerSideRewind || OwnerPawn->IsLocallyControlled();
			if (HasAuthority() && bCauseAuthDamage)
			{
				UGameplayStatics::ApplyDamage(DamagePair.Key, DamagePair.Value, InstigatorController, this, UDamageType::StaticClass());
			}
		}
	}

	if (!HasAuthority() && bUseServerSideRewind)
	{
		BlasterOwnerCharacter  = BlasterOwnerCharacter  == nullptr ? Cast<ABlasterCharacter>(OwnerPawn)               : BlasterOwnerCharacter;
		BlasterOwnerController = BlasterOwnerController == nullptr ? Cast<ABlasterPlayerController>(InstigatorController) : BlasterOwnerController;

		if (IsValid(BlasterOwnerController) && IsValid(BlasterOwnerCharacter) &&
			IsValid(BlasterOwnerCharacter->GetLagCompensation()) &&
			BlasterOwnerCharacter->IsLocallyControlled())
		{
			BlasterOwnerCharacter->GetLagCompensation()->ShotgunServerScoreRequest(
				HitCharacters, Start, HitTargets,
				BlasterOwnerController->GetServerTime() - BlasterOwnerController->SingleTripTime);
		}
	}
}

void AShotgun::ShotgunTraceEndWithScatter(const FVector& HitTarget, TArray<FVector_NetQuantize>& HitTargets)
{
	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName("MuzzleFlash");
	check(MuzzleFlashSocket);

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector TraceStart         = SocketTransform.GetLocation();

	const FVector ToTargetNormalized = (HitTarget - TraceStart).GetSafeNormal();
	const FVector SphereCenter       = TraceStart + ToTargetNormalized * DistanceToSphere;

	for (uint32 i = 0; i < NumberOfPellets; ++i)
	{
		const FVector RandVec  = UKismetMathLibrary::RandomUnitVector() * FMath::FRandRange(0.0f, SphereRadius);
		const FVector EndLoc   = SphereCenter + RandVec;
		FVector ToEndLoc       = EndLoc - TraceStart;
		ToEndLoc               = TraceStart + ToEndLoc * TRACE_LENGTH / ToEndLoc.Size();
		HitTargets.Add(ToEndLoc);
	}
}
