// Copyright Nicolás Bertoa - All Rights Reserved

#include "ProjectileWeapon.h"

#include "Engine/SkeletalMeshSocket.h"
#include "Projectile.h"

void AProjectileWeapon::Fire(const FVector& HitTarget)
{
	Super::Fire(HitTarget);

	APawn* InstigatorPawn = Cast<APawn>(GetOwner());
	check(InstigatorPawn);

	const USkeletalMeshSocket* MuzzleFlashSocket = GetWeaponMesh()->GetSocketByName(FName("MuzzleFlash"));
	check(MuzzleFlashSocket);

	UWorld* World = GetWorld();
	check(World);

	const FTransform SocketTransform = MuzzleFlashSocket->GetSocketTransform(GetWeaponMesh());
	const FVector    ToTarget        = HitTarget - SocketTransform.GetLocation();
	const FRotator   TargetRotation  = ToTarget.Rotation();

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner      = GetOwner();
	SpawnParams.Instigator = InstigatorPawn;

	AProjectile* SpawnedProjectile = nullptr;

	if (bUseServerSideRewind)
	{
		if (InstigatorPawn->HasAuthority())
		{
			if (InstigatorPawn->IsLocallyControlled())
			{
				// Server host — spawn replicated projectile with authoritative damage.
				SpawnedProjectile = World->SpawnActor<AProjectile>(ProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParams);
				if (IsValid(SpawnedProjectile))
				{
					SpawnedProjectile->bUseServerSideRewind = false;
					SpawnedProjectile->Damage               = Damage;
					SpawnedProjectile->HeadShotDamage       = HeadShotDamage;
				}
			}
			else
			{
				// Dedicated server firing for a remote client — non-replicated, SSR handles damage.
				SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParams);
				if (IsValid(SpawnedProjectile))
				{
					SpawnedProjectile->bUseServerSideRewind = true;
				}
			}
		}
		else
		{
			if (InstigatorPawn->IsLocallyControlled())
			{
				// Owning client — spawn non-replicated projectile for visual prediction.
				SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParams);
				if (IsValid(SpawnedProjectile))
				{
					SpawnedProjectile->bUseServerSideRewind = true;
					SpawnedProjectile->TraceStart           = SocketTransform.GetLocation();
					SpawnedProjectile->InitialVelocity      = SpawnedProjectile->GetActorForwardVector() * SpawnedProjectile->InitialSpeed;
				}
			}
			else
			{
				// Simulated proxy — cosmetic non-replicated projectile, no damage.
				SpawnedProjectile = World->SpawnActor<AProjectile>(ServerSideRewindProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParams);
				if (IsValid(SpawnedProjectile))
				{
					SpawnedProjectile->bUseServerSideRewind = false;
				}
			}
		}
	}
	else if (InstigatorPawn->HasAuthority())
	{
		// SSR disabled — server spawns replicated projectile and applies damage directly.
		SpawnedProjectile = World->SpawnActor<AProjectile>(ProjectileClass, SocketTransform.GetLocation(), TargetRotation, SpawnParams);
		if (IsValid(SpawnedProjectile))
		{
			SpawnedProjectile->bUseServerSideRewind = false;
			SpawnedProjectile->Damage               = Damage;
			SpawnedProjectile->HeadShotDamage       = HeadShotDamage;
		}
	}
}
