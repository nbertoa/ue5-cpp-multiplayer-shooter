// Copyright Nicolás Bertoa - All Rights Reserved

#include "CombatComponent.h"

#include "../Character/BlasterAnimInstance.h"
#include "../Character/BlasterCharacter.h"
#include "../Interfaces/InteractWithCrosshairsInterface.h"
#include "../PlayerController/BlasterPlayerController.h"
#include "../Weapon/Projectile.h"
#include "../Weapon/Shotgun.h"
#include "../Weapon/Weapon.h"
#include "Camera/CameraComponent.h"
#include "Components/SphereComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMeshSocket.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogCombat);

UCombatComponent::UCombatComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	BaseWalkSpeed = 600.0f;
	AimWalkSpeed  = 450.0f;
}

void UCombatComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UCombatComponent, EquippedWeapon);
	DOREPLIFETIME(UCombatComponent, SecondaryWeapon);
	DOREPLIFETIME(UCombatComponent, bAiming);
	DOREPLIFETIME_CONDITION(UCombatComponent, CarriedAmmo, COND_OwnerOnly);
	DOREPLIFETIME(UCombatComponent, CombatState);
	DOREPLIFETIME(UCombatComponent, Grenades);
}

void UCombatComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!IsValid(Character))
	{
		return;
	}

	Character->GetCharacterMovement()->MaxWalkSpeed = BaseWalkSpeed;

	if (Character->GetFollowCamera())
	{
		DefaultFOV = Character->GetFollowCamera()->FieldOfView;
		CurrentFOV = DefaultFOV;
	}

	if (Character->HasAuthority())
	{
		InitializeCarriedAmmo();
	}
}

void UCombatComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	check(Character);
	if (Character->IsLocallyControlled())
	{
		FHitResult HitResult;
		TraceUnderCrosshairs(HitResult);
		HitTarget = HitResult.ImpactPoint;
		SetHUDCrosshairs(DeltaTime);
		InterpFOV(DeltaTime);
	}
}

// ─── Fire ─────────────────────────────────────────────────────────────────────

void UCombatComponent::FireButtonPressed(bool bPressed)
{
	bFireButtonPressed = bPressed;
	if (bFireButtonPressed)
	{
		Fire();
	}
}

void UCombatComponent::Fire()
{
	if (!CanFire())
	{
		return;
	}

	bCanFire = false;

	if (IsValid(EquippedWeapon))
	{
		CrosshairShootingFactor = 0.75f;

		switch (EquippedWeapon->FireType)
		{
		case EFireType::EFT_Projectile: FireProjectileWeapon(); break;
		case EFireType::EFT_HitScan:    FireHitScanWeapon();    break;
		case EFireType::EFT_Shotgun:    FireShotgun();          break;
		default:                                                 break;
		}
	}

	StartFireTimer();
}

void UCombatComponent::FireProjectileWeapon()
{
	check(EquippedWeapon);
	check(Character);

	HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->TraceEndWithScatter(HitTarget) : HitTarget;

	if (!Character->HasAuthority())
	{
		LocalFire(HitTarget);
	}

	ServerFire(HitTarget, EquippedWeapon->FireDelay);
}

void UCombatComponent::FireHitScanWeapon()
{
	check(EquippedWeapon);
	check(Character);

	HitTarget = EquippedWeapon->bUseScatter ? EquippedWeapon->TraceEndWithScatter(HitTarget) : HitTarget;

	if (!Character->HasAuthority())
	{
		LocalFire(HitTarget);
	}

	ServerFire(HitTarget, EquippedWeapon->FireDelay);
}

void UCombatComponent::FireShotgun()
{
	check(Character);

	AShotgun* Shotgun = Cast<AShotgun>(EquippedWeapon);
	check(Shotgun);

	TArray<FVector_NetQuantize> HitTargets;
	Shotgun->ShotgunTraceEndWithScatter(HitTarget, HitTargets);

	if (!Character->HasAuthority())
	{
		ShotgunLocalFire(HitTargets);
	}

	ServerShotgunFire(HitTargets, EquippedWeapon->FireDelay);
}

void UCombatComponent::StartFireTimer()
{
	check(EquippedWeapon);
	check(Character);

	Character->GetWorldTimerManager().SetTimer(FireTimer, this, &ThisClass::FireTimerFinished, EquippedWeapon->FireDelay);
}

void UCombatComponent::FireTimerFinished()
{
	check(EquippedWeapon);

	bCanFire = true;

	if (bFireButtonPressed && EquippedWeapon->bAutomatic)
	{
		Fire();
	}

	ReloadEmptyWeapon();
}

void UCombatComponent::ServerFire_Implementation(const FVector_NetQuantize& TraceHitTarget, float FireDelay)
{
	MulticastFire(TraceHitTarget);
}

bool UCombatComponent::ServerFire_Validate(const FVector_NetQuantize& TraceHitTarget, float FireDelay)
{
	return IsValid(EquippedWeapon) ? FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f) : true;
}

void UCombatComponent::MulticastFire_Implementation(const FVector_NetQuantize& TraceHitTarget)
{
	check(Character);

	// Locally controlled clients already ran LocalFire before sending the server RPC.
	if (Character->IsLocallyControlled() && !Character->HasAuthority())
	{
		return;
	}

	LocalFire(TraceHitTarget);
}

void UCombatComponent::ServerShotgunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay)
{
	MulticastShotgunFire(TraceHitTargets);
}

bool UCombatComponent::ServerShotgunFire_Validate(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay)
{
	return IsValid(EquippedWeapon) ? FMath::IsNearlyEqual(EquippedWeapon->FireDelay, FireDelay, 0.001f) : true;
}

void UCombatComponent::MulticastShotgunFire_Implementation(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	check(Character);

	if (Character->IsLocallyControlled() && !Character->HasAuthority())
	{
		return;
	}

	ShotgunLocalFire(TraceHitTargets);
}

void UCombatComponent::LocalFire(const FVector_NetQuantize& TraceHitTarget)
{
	if (!IsValid(EquippedWeapon))
	{
		return;
	}

	check(Character);

	if (CombatState == ECombatState::ECS_Unoccupied)
	{
		Character->PlayFireMontage(bAiming);
		EquippedWeapon->Fire(TraceHitTarget);
	}
}

void UCombatComponent::ShotgunLocalFire(const TArray<FVector_NetQuantize>& TraceHitTargets)
{
	AShotgun* Shotgun = Cast<AShotgun>(EquippedWeapon);
	check(Shotgun);
	check(Character);

	if (CombatState == ECombatState::ECS_Reloading || CombatState == ECombatState::ECS_Unoccupied)
	{
		bLocallyReloading = false;
		Character->PlayFireMontage(bAiming);
		Shotgun->FireShotgun(TraceHitTargets);
		CombatState = ECombatState::ECS_Unoccupied;
	}
}

// ─── Equip / Swap ─────────────────────────────────────────────────────────────

void UCombatComponent::EquipWeapon(AWeapon* WeaponToEquip)
{
	check(Character);
	check(WeaponToEquip);

	if (CombatState != ECombatState::ECS_Unoccupied)
	{
		return;
	}

	if (IsValid(EquippedWeapon) && SecondaryWeapon == nullptr)
	{
		EquipSecondaryWeapon(WeaponToEquip);
	}
	else
	{
		EquipPrimaryWeapon(WeaponToEquip);
	}

	Character->GetCharacterMovement()->bOrientRotationToMovement = false;
	Character->bUseControllerRotationYaw = true;
}

void UCombatComponent::SwapWeapons()
{
	check(Character);

	if (CombatState != ECombatState::ECS_Unoccupied || !Character->HasAuthority())
	{
		return;
	}

	Character->PlaySwapMontage();
	CombatState = ECombatState::ECS_SwappingWeapons;
	Character->bFinishedSwapping = false;

	if (IsValid(SecondaryWeapon))
	{
		SecondaryWeapon->EnableCustomDepth(false);
	}
}

void UCombatComponent::EquipPrimaryWeapon(AWeapon* WeaponToEquip)
{
	check(WeaponToEquip);

	DropEquippedWeapon();
	EquippedWeapon = WeaponToEquip;
	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
	AttachActorToRightHand(EquippedWeapon);
	EquippedWeapon->SetOwner(Character);
	EquippedWeapon->SetHUDAmmo();
	UpdateCarriedAmmo();
	PlayEquipWeaponSound(WeaponToEquip);
	ReloadEmptyWeapon();
}

void UCombatComponent::EquipSecondaryWeapon(AWeapon* WeaponToEquip)
{
	check(WeaponToEquip);

	SecondaryWeapon = WeaponToEquip;
	SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
	AttachActorToBackpack(WeaponToEquip);
	PlayEquipWeaponSound(WeaponToEquip);
	SecondaryWeapon->SetOwner(Character);
}

void UCombatComponent::OnRep_EquippedWeapon()
{
	check(Character);

	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
		AttachActorToRightHand(EquippedWeapon);
		Character->GetCharacterMovement()->bOrientRotationToMovement = false;
		Character->bUseControllerRotationYaw = true;
		PlayEquipWeaponSound(EquippedWeapon);
		EquippedWeapon->EnableCustomDepth(false);
		EquippedWeapon->SetHUDAmmo();
	}
}

void UCombatComponent::OnRep_SecondaryWeapon()
{
	check(Character);

	if (IsValid(SecondaryWeapon))
	{
		SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
		AttachActorToBackpack(SecondaryWeapon);
		PlayEquipWeaponSound(SecondaryWeapon);
	}
}

void UCombatComponent::OnRep_Aiming()
{
	check(Character);

	if (Character->IsLocallyControlled())
	{
		bAiming = bAimButtonPressed;
	}
}

void UCombatComponent::DropEquippedWeapon()
{
	if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->Dropped();
	}
}

// ─── Attachment helpers ────────────────────────────────────────────────────────

void UCombatComponent::AttachActorToRightHand(AActor* ActorToAttach)
{
	check(Character);
	check(Character->GetMesh());
	check(ActorToAttach);

	const USkeletalMeshSocket* HandSocket = Character->GetMesh()->GetSocketByName(FName("RightHandSocket"));
	check(HandSocket);
	HandSocket->AttachActor(ActorToAttach, Character->GetMesh());
}

void UCombatComponent::AttachActorToLeftHand(AActor* ActorToAttach)
{
	check(Character);
	check(Character->GetMesh());
	check(ActorToAttach);
	check(EquippedWeapon);

	const bool bUsePistolSocket =
		EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Pistol ||
		EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SubmachineGun;

	const FName SocketName = bUsePistolSocket ? FName("PistolSocket") : FName("LeftHandSocket");
	const USkeletalMeshSocket* HandSocket = Character->GetMesh()->GetSocketByName(SocketName);
	check(HandSocket);
	HandSocket->AttachActor(ActorToAttach, Character->GetMesh());
}

void UCombatComponent::AttachActorToBackpack(AActor* ActorToAttach)
{
	check(Character);
	check(Character->GetMesh());
	check(ActorToAttach);

	const USkeletalMeshSocket* BackpackSocket = Character->GetMesh()->GetSocketByName(FName("BackpackSocket"));
	check(BackpackSocket);
	BackpackSocket->AttachActor(ActorToAttach, Character->GetMesh());
}

// ─── Ammo / HUD ───────────────────────────────────────────────────────────────

void UCombatComponent::UpdateCarriedAmmo()
{
	check(EquippedWeapon);

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (IsValid(Controller))
	{
		Controller->SetHUDCarriedAmmo(CarriedAmmo);
	}
}

void UCombatComponent::PlayEquipWeaponSound(AWeapon* WeaponToEquip)
{
	check(Character);
	check(WeaponToEquip);

	// EquipSound is optional — some weapons may not have one.
	if (IsValid(WeaponToEquip->EquipSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, WeaponToEquip->EquipSound, Character->GetActorLocation());
	}
}

void UCombatComponent::ReloadEmptyWeapon()
{
	if (IsValid(EquippedWeapon) && EquippedWeapon->IsEmpty())
	{
		Reload();
	}
}

void UCombatComponent::OnRep_CarriedAmmo()
{
	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (IsValid(Controller))
	{
		Controller->SetHUDCarriedAmmo(CarriedAmmo);
	}

	const bool bJumpToShotgunEnd =
		CombatState == ECombatState::ECS_Reloading &&
		IsValid(EquippedWeapon) &&
		EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Shotgun &&
		CarriedAmmo == 0;

	if (bJumpToShotgunEnd)
	{
		JumpToShotgunEnd();
	}
}

void UCombatComponent::InitializeCarriedAmmo()
{
	CarriedAmmoMap.Emplace(EWeaponType::EWT_AssaultRifle,    StartingARAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_RocketLauncher,  StartingRocketAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Pistol,          StartingPistolAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_SubmachineGun,   StartingSMGAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_Shotgun,         StartingShotgunAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_SniperRifle,     StartingSniperAmmo);
	CarriedAmmoMap.Emplace(EWeaponType::EWT_GrenadeLauncher, StartingGrenadeLauncherAmmo);
}

// ─── Reload ───────────────────────────────────────────────────────────────────

void UCombatComponent::Reload()
{
	if (CarriedAmmo > 0 &&
		CombatState == ECombatState::ECS_Unoccupied &&
		IsValid(EquippedWeapon) &&
		!EquippedWeapon->IsFull() &&
		!bLocallyReloading)
	{
		ServerReload();
		HandleReload();
		bLocallyReloading = true;
	}
}

void UCombatComponent::ServerReload_Implementation()
{
	check(Character);
	check(EquippedWeapon);

	CombatState = ECombatState::ECS_Reloading;
	if (!Character->IsLocallyControlled())
	{
		HandleReload();
	}
}

void UCombatComponent::FinishReloading()
{
	check(Character);

	bLocallyReloading = false;

	if (Character->HasAuthority())
	{
		CombatState = ECombatState::ECS_Unoccupied;
		UpdateAmmoValues();
	}

	if (bFireButtonPressed)
	{
		Fire();
	}
}

void UCombatComponent::HandleReload()
{
	check(Character);
	Character->PlayReloadMontage();
}

int32 UCombatComponent::AmountToReload()
{
	if (!IsValid(EquippedWeapon))
	{
		return 0;
	}

	const int32 RoomInMag = EquippedWeapon->GetMagCapacity() - EquippedWeapon->GetAmmo();

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		const int32 AmountCarried = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
		const int32 Least = FMath::Min(RoomInMag, AmountCarried);
		return FMath::Clamp(RoomInMag, 0, Least);
	}

	return 0;
}

void UCombatComponent::ShotgunShellReload()
{
	check(Character);

	if (Character->HasAuthority())
	{
		UpdateShotgunAmmoValues();
	}
}

void UCombatComponent::UpdateAmmoValues()
{
	check(Character);
	check(EquippedWeapon);

	const int32 ReloadAmount = AmountToReload();

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= ReloadAmount;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (IsValid(Controller))
	{
		Controller->SetHUDCarriedAmmo(CarriedAmmo);
	}

	EquippedWeapon->AddAmmo(ReloadAmount);
}

void UCombatComponent::UpdateShotgunAmmoValues()
{
	check(Character);
	check(EquippedWeapon);

	if (CarriedAmmoMap.Contains(EquippedWeapon->GetWeaponType()))
	{
		CarriedAmmoMap[EquippedWeapon->GetWeaponType()] -= 1;
		CarriedAmmo = CarriedAmmoMap[EquippedWeapon->GetWeaponType()];
	}

	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (IsValid(Controller))
	{
		Controller->SetHUDCarriedAmmo(CarriedAmmo);
	}

	EquippedWeapon->AddAmmo(1);
	bCanFire = true;

	if (EquippedWeapon->IsFull() || CarriedAmmo == 0)
	{
		JumpToShotgunEnd();
	}
}

void UCombatComponent::JumpToShotgunEnd()
{
	check(Character);

	UAnimInstance* AnimInstance = Character->GetMesh()->GetAnimInstance();
	check(AnimInstance);

	if (IsValid(Character->GetReloadMontage()))
	{
		AnimInstance->Montage_JumpToSection(FName("ShotgunEnd"));
	}
}

void UCombatComponent::FinishSwap()
{
	check(Character);

	if (Character->HasAuthority())
	{
		CombatState = ECombatState::ECS_Unoccupied;
	}

	Character->bFinishedSwapping = true;

	if (IsValid(SecondaryWeapon))
	{
		SecondaryWeapon->EnableCustomDepth(true);
	}
}

void UCombatComponent::FinishSwapAttachWeapons()
{
	check(Character);

	PlayEquipWeaponSound(SecondaryWeapon);

	if (!Character->HasAuthority())
	{
		return;
	}

	AWeapon* TempWeapon = EquippedWeapon;
	EquippedWeapon  = SecondaryWeapon;
	SecondaryWeapon = TempWeapon;

	EquippedWeapon->SetWeaponState(EWeaponState::EWS_Equipped);
	AttachActorToRightHand(EquippedWeapon);
	EquippedWeapon->SetHUDAmmo();
	UpdateCarriedAmmo();

	SecondaryWeapon->SetWeaponState(EWeaponState::EWS_EquippedSecondary);
	AttachActorToBackpack(SecondaryWeapon);
}

// ─── Grenade ──────────────────────────────────────────────────────────────────

void UCombatComponent::ThrowGrenade()
{
	check(Character);

	if (Grenades == 0 || CombatState != ECombatState::ECS_Unoccupied || !IsValid(EquippedWeapon))
	{
		return;
	}

	CombatState = ECombatState::ECS_ThrowingGrenade;
	Character->PlayThrowGrenadeMontage();
	AttachActorToLeftHand(EquippedWeapon);
	ShowAttachedGrenade(true);

	if (!Character->HasAuthority())
	{
		ServerThrowGrenade();
	}
	else
	{
		Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
		UpdateHUDGrenades();
	}
}

void UCombatComponent::ServerThrowGrenade_Implementation()
{
	check(Character);

	if (Grenades == 0)
	{
		return;
	}

	CombatState = ECombatState::ECS_ThrowingGrenade;
	Character->PlayThrowGrenadeMontage();
	AttachActorToLeftHand(EquippedWeapon);
	ShowAttachedGrenade(true);

	Grenades = FMath::Clamp(Grenades - 1, 0, MaxGrenades);
	UpdateHUDGrenades();
}

void UCombatComponent::ThrowGrenadeFinished()
{
	CombatState = ECombatState::ECS_Unoccupied;
	AttachActorToRightHand(EquippedWeapon);
}

void UCombatComponent::LaunchGrenade()
{
	check(Character);
	ShowAttachedGrenade(false);

	if (Character->IsLocallyControlled())
	{
		ServerLaunchGrenade(HitTarget);
	}
}

void UCombatComponent::ServerLaunchGrenade_Implementation(const FVector_NetQuantize& Target)
{
	check(Character);
	check(GrenadeClass);

	if (IsValid(Character->GetAttachedGrenade()))
	{
		const FVector StartingLocation = Character->GetAttachedGrenade()->GetComponentLocation();
		const FVector ToTarget = Target - StartingLocation;

		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner      = Character;
		SpawnParams.Instigator = Character;

		UWorld* World = GetWorld();
		check(World);
		World->SpawnActor<AProjectile>(GrenadeClass, StartingLocation, ToTarget.Rotation(), SpawnParams);
	}
}

// ─── Pickup ammo ──────────────────────────────────────────────────────────────

void UCombatComponent::PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount)
{
	if (CarriedAmmoMap.Contains(WeaponType))
	{
		CarriedAmmoMap[WeaponType] = FMath::Clamp(CarriedAmmoMap[WeaponType] + AmmoAmount, 0, MaxCarriedAmmo);
		UpdateCarriedAmmo();
	}

	if (IsValid(EquippedWeapon) && EquippedWeapon->IsEmpty() && EquippedWeapon->GetWeaponType() == WeaponType)
	{
		Reload();
	}
}

// ─── Aiming / FOV ─────────────────────────────────────────────────────────────

void UCombatComponent::SetAiming(bool bIsAiming)
{
	if (!IsValid(EquippedWeapon))
	{
		return;
	}

	check(Character);

	bAiming = bIsAiming;
	ServerSetAiming(bIsAiming);
	Character->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;

	if (Character->IsLocallyControlled() && EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SniperRifle)
	{
		Character->ShowSniperScopeWidget(bIsAiming);
	}

	if (Character->IsLocallyControlled())
	{
		bAimButtonPressed = bIsAiming;
	}
}

void UCombatComponent::ServerSetAiming_Implementation(bool bIsAiming)
{
	check(Character);
	bAiming = bIsAiming;
	Character->GetCharacterMovement()->MaxWalkSpeed = bIsAiming ? AimWalkSpeed : BaseWalkSpeed;
}

void UCombatComponent::InterpFOV(float DeltaTime)
{
	check(Character);

	if (!IsValid(EquippedWeapon))
	{
		return;
	}

	if (bAiming)
	{
		CurrentFOV = FMath::FInterpTo(CurrentFOV, EquippedWeapon->GetZoomedFOV(), DeltaTime, EquippedWeapon->GetZoomInterpSpeed());
	}
	else
	{
		CurrentFOV = FMath::FInterpTo(CurrentFOV, DefaultFOV, DeltaTime, ZoomInterpSpeed);
	}

	if (Character->GetFollowCamera())
	{
		Character->GetFollowCamera()->SetFieldOfView(CurrentFOV);
	}
}

// ─── Crosshairs ───────────────────────────────────────────────────────────────

void UCombatComponent::TraceUnderCrosshairs(FHitResult& TraceHitResult)
{
	check(GEngine);
	check(Character);

	FVector2D ViewportSize;
	if (GEngine->GameViewport)
	{
		GEngine->GameViewport->GetViewportSize(ViewportSize);
	}

	const FVector2D CrosshairLocation(ViewportSize.X * 0.5f, ViewportSize.Y * 0.5f);
	FVector CrosshairWorldPosition;
	FVector CrosshairWorldDirection;

	const bool bScreenToWorld = UGameplayStatics::DeprojectScreenToWorld(
		UGameplayStatics::GetPlayerController(this, 0),
		CrosshairLocation,
		CrosshairWorldPosition,
		CrosshairWorldDirection);

	if (bScreenToWorld)
	{
		FVector Start = CrosshairWorldPosition;
		const float DistanceToCharacter = (Character->GetActorLocation() - Start).Size();
		Start += CrosshairWorldDirection * (DistanceToCharacter + 100.0f);

		const FVector End = Start + CrosshairWorldDirection * TRACE_LENGTH;

		GetWorld()->LineTraceSingleByChannel(TraceHitResult, Start, End, ECollisionChannel::ECC_Visibility);

		if (TraceHitResult.GetActor() && TraceHitResult.GetActor()->Implements<UInteractWithCrosshairsInterface>())
		{
			HUDPackage.CrosshairsColor = FLinearColor::Red;
		}
		else
		{
			HUDPackage.CrosshairsColor = FLinearColor::White;
		}
	}
}

void UCombatComponent::SetHUDCrosshairs(float DeltaTime)
{
	check(Character);
	check(Character->Controller);

	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (!IsValid(Controller))
	{
		return;
	}

	HUD = HUD == nullptr ? Cast<ABlasterHUD>(Controller->GetHUD()) : HUD;
	if (!IsValid(HUD))
	{
		return;
	}

	if (IsValid(EquippedWeapon))
	{
		HUDPackage.CrosshairsCenter = EquippedWeapon->CrosshairsCenter;
		HUDPackage.CrosshairsLeft   = EquippedWeapon->CrosshairsLeft;
		HUDPackage.CrosshairsRight  = EquippedWeapon->CrosshairsRight;
		HUDPackage.CrosshairsBottom = EquippedWeapon->CrosshairsBottom;
		HUDPackage.CrosshairsTop    = EquippedWeapon->CrosshairsTop;
	}
	else
	{
		HUDPackage.CrosshairsCenter = nullptr;
		HUDPackage.CrosshairsLeft   = nullptr;
		HUDPackage.CrosshairsRight  = nullptr;
		HUDPackage.CrosshairsBottom = nullptr;
		HUDPackage.CrosshairsTop    = nullptr;
	}

	const FVector2D WalkSpeedRange(0.0f, Character->GetCharacterMovement()->MaxWalkSpeed);
	const FVector2D VelocityMultiplierRange(0.0f, 1.0f);
	FVector Velocity = Character->GetVelocity();
	Velocity.Z = 0.0f;

	CrosshairVelocityFactor = FMath::GetMappedRangeValueClamped(WalkSpeedRange, VelocityMultiplierRange, Velocity.Size());

	CrosshairInAirFactor = Character->GetCharacterMovement()->IsFalling()
		? FMath::FInterpTo(CrosshairInAirFactor, 2.25f, DeltaTime, 2.25f)
		: FMath::FInterpTo(CrosshairInAirFactor, 0.0f,  DeltaTime, 30.0f);

	CrosshairAimFactor = bAiming
		? FMath::FInterpTo(CrosshairAimFactor, 0.58f, DeltaTime, 30.0f)
		: FMath::FInterpTo(CrosshairAimFactor, 0.0f,  DeltaTime, 30.0f);

	CrosshairShootingFactor = FMath::FInterpTo(CrosshairShootingFactor, 0.0f, DeltaTime, 40.0f);

	HUDPackage.CrosshairSpread = 0.5f + CrosshairVelocityFactor + CrosshairInAirFactor - CrosshairAimFactor + CrosshairShootingFactor;

	HUD->SetHUDPackage(HUDPackage);
}

// ─── Combat state replication ─────────────────────────────────────────────────

void UCombatComponent::OnRep_CombatState()
{
	check(Character);

	switch (CombatState)
	{
	case ECombatState::ECS_Reloading:
		if (!Character->IsLocallyControlled())
		{
			HandleReload();
		}
		break;

	case ECombatState::ECS_Unoccupied:
		if (bFireButtonPressed)
		{
			Fire();
		}
		break;

	case ECombatState::ECS_ThrowingGrenade:
		if (!Character->IsLocallyControlled())
		{
			Character->PlayThrowGrenadeMontage();
			AttachActorToLeftHand(EquippedWeapon);
			ShowAttachedGrenade(true);
		}
		break;

	case ECombatState::ECS_SwappingWeapons:
		if (!Character->IsLocallyControlled())
		{
			Character->PlaySwapMontage();
		}
		break;

	default:
		break;
	}
}

bool UCombatComponent::CanFire()
{
	if (!IsValid(EquippedWeapon))
	{
		return false;
	}

	// Shotgun can fire mid-reload.
	if (!EquippedWeapon->IsEmpty() && bCanFire &&
		CombatState == ECombatState::ECS_Reloading &&
		EquippedWeapon->GetWeaponType() == EWeaponType::EWT_Shotgun)
	{
		return true;
	}

	if (bLocallyReloading)
	{
		return false;
	}

	return !EquippedWeapon->IsEmpty() && bCanFire && CombatState == ECombatState::ECS_Unoccupied;
}

// ─── Grenades HUD ─────────────────────────────────────────────────────────────

void UCombatComponent::OnRep_Grenades()
{
	UpdateHUDGrenades();
}

void UCombatComponent::UpdateHUDGrenades()
{
	Controller = Controller == nullptr ? Cast<ABlasterPlayerController>(Character->Controller) : Controller;
	if (IsValid(Controller))
	{
		Controller->SetHUDGrenades(Grenades);
	}
}

bool UCombatComponent::ShouldSwapWeapons()
{
	return IsValid(EquippedWeapon) && IsValid(SecondaryWeapon);
}

void UCombatComponent::ShowAttachedGrenade(bool bShowGrenade)
{
	check(Character);

	if (IsValid(Character->GetAttachedGrenade()))
	{
		Character->GetAttachedGrenade()->SetVisibility(bShowGrenade);
	}
}
