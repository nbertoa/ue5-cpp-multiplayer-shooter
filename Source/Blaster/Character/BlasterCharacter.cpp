// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterCharacter.h"

#include "../Blaster.h"
#include "../BlasterComponents/CombatComponent.h"
#include "../BlasterComponents/BuffComponent.h"
#include "../BlasterComponents/LagCompensationComponent.h"
#include "../GameMode/BlasterGameMode.h"
#include "../PlayerController/BlasterPlayerController.h"
#include "../PlayerState/BlasterPlayerState.h"
#include "../Weapon/Weapon.h"
#include "../Weapon/WeaponTypes.h"
#include "../GameState/BlasterGameState.h"
#include "BlasterAnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Particles/ParticleSystemComponent.h"
#include "Sound/SoundCue.h"
#include "TimerManager.h"

DEFINE_LOG_CATEGORY(LogBlasterCharacter);

ABlasterCharacter::ABlasterCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetMesh());
	CameraBoom->TargetArmLength    = 600.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;

	OverheadWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverheadWidget"));
	OverheadWidget->SetupAttachment(RootComponent);

	Combat = CreateDefaultSubobject<UCombatComponent>(TEXT("Combat"));
	Combat->SetIsReplicated(true);

	Buff = CreateDefaultSubobject<UBuffComponent>(TEXT("BuffComponent"));
	Buff->SetIsReplicated(true);

	LagCompensation = CreateDefaultSubobject<ULagCompensationComponent>(TEXT("LagCompensation"));

	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionObjectType(ECC_SkeletalMesh);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Camera,     ECollisionResponse::ECR_Ignore);
	GetMesh()->SetCollisionResponseToChannel(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 0.0f, 850.0f);

	TurningInPlace     = ETurningInPlace::ETIP_NotTurning;
	NetUpdateFrequency    = 66.0f;
	MinNetUpdateFrequency = 33.0f;

	DissolveTimeline = CreateDefaultSubobject<UTimelineComponent>(TEXT("DissolveTimelineComponent"));

	AttachedGrenade = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Attached Grenade"));
	AttachedGrenade->SetupAttachment(GetMesh(), FName("GrenadeSocket"));
	AttachedGrenade->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// ── Hit boxes for server-side rewind ──────────────────────────────────────
	auto MakeHitBox = [&](const TCHAR* Name, const FName& BoneName) -> UBoxComponent*
	{
		UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(Name);
		Box->SetupAttachment(GetMesh(), BoneName);
		Box->SetCollisionObjectType(ECC_HitBox);
		Box->SetCollisionResponseToAllChannels(ECollisionResponse::ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_HitBox, ECollisionResponse::ECR_Block);
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Box;
	};

	head       = MakeHitBox(TEXT("head"),       FName("head"));
	pelvis     = MakeHitBox(TEXT("pelvis"),     FName("pelvis"));
	spine_02   = MakeHitBox(TEXT("spine_02"),   FName("spine_02"));
	spine_03   = MakeHitBox(TEXT("spine_03"),   FName("spine_03"));
	upperarm_l = MakeHitBox(TEXT("upperarm_l"), FName("upperarm_l"));
	upperarm_r = MakeHitBox(TEXT("upperarm_r"), FName("upperarm_r"));
	lowerarm_l = MakeHitBox(TEXT("lowerarm_l"), FName("lowerarm_l"));
	lowerarm_r = MakeHitBox(TEXT("lowerarm_r"), FName("lowerarm_r"));
	hand_l     = MakeHitBox(TEXT("hand_l"),     FName("hand_l"));
	hand_r     = MakeHitBox(TEXT("hand_r"),     FName("hand_r"));
	blanket    = MakeHitBox(TEXT("blanket"),    FName("backpack"));
	backpack   = MakeHitBox(TEXT("backpack"),   FName("backpack"));
	thigh_l    = MakeHitBox(TEXT("thigh_l"),    FName("thigh_l"));
	thigh_r    = MakeHitBox(TEXT("thigh_r"),    FName("thigh_r"));
	calf_l     = MakeHitBox(TEXT("calf_l"),     FName("calf_l"));
	calf_r     = MakeHitBox(TEXT("calf_r"),     FName("calf_r"));
	foot_l     = MakeHitBox(TEXT("foot_l"),     FName("foot_l"));
	foot_r     = MakeHitBox(TEXT("foot_r"),     FName("foot_r"));

	HitCollisionBoxes.Add(FName("head"),       head);
	HitCollisionBoxes.Add(FName("pelvis"),     pelvis);
	HitCollisionBoxes.Add(FName("spine_02"),   spine_02);
	HitCollisionBoxes.Add(FName("spine_03"),   spine_03);
	HitCollisionBoxes.Add(FName("upperarm_l"), upperarm_l);
	HitCollisionBoxes.Add(FName("upperarm_r"), upperarm_r);
	HitCollisionBoxes.Add(FName("lowerarm_l"), lowerarm_l);
	HitCollisionBoxes.Add(FName("lowerarm_r"), lowerarm_r);
	HitCollisionBoxes.Add(FName("hand_l"),     hand_l);
	HitCollisionBoxes.Add(FName("hand_r"),     hand_r);
	HitCollisionBoxes.Add(FName("blanket"),    blanket);
	HitCollisionBoxes.Add(FName("backpack"),   backpack);
	HitCollisionBoxes.Add(FName("thigh_l"),    thigh_l);
	HitCollisionBoxes.Add(FName("thigh_r"),    thigh_r);
	HitCollisionBoxes.Add(FName("calf_l"),     calf_l);
	HitCollisionBoxes.Add(FName("calf_r"),     calf_r);
	HitCollisionBoxes.Add(FName("foot_l"),     foot_l);
	HitCollisionBoxes.Add(FName("foot_r"),     foot_r);
}

// ─── Replication ──────────────────────────────────────────────────────────────

void ABlasterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ABlasterCharacter, OverlappingWeapon, COND_OwnerOnly);
	DOREPLIFETIME(ABlasterCharacter, Health);
	DOREPLIFETIME(ABlasterCharacter, Shield);
	DOREPLIFETIME(ABlasterCharacter, bDisableGameplay);
}

// ─── Lifecycle ────────────────────────────────────────────────────────────────

void ABlasterCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority())
	{
		OnTakeAnyDamage.AddDynamic(this, &ThisClass::ReceiveDamage);
	}

	if (IsValid(AttachedGrenade))
	{
		AttachedGrenade->SetVisibility(false);
	}
}

void ABlasterCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	check(Combat);
	Combat->Character = this;

	check(Buff);
	Buff->Character = this;
	Buff->SetInitialSpeeds(GetCharacterMovement()->MaxWalkSpeed, GetCharacterMovement()->MaxWalkSpeedCrouched);
	Buff->SetInitialJumpVelocity(GetCharacterMovement()->JumpZVelocity);

	if (IsValid(LagCompensation))
	{
		LagCompensation->Character = this;
		if (IsValid(Controller))
		{
			LagCompensation->Controller = Cast<ABlasterPlayerController>(Controller);
		}
	}
}

void ABlasterCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	RotateInPlace(DeltaTime);
	HideCameraIfCharacterClose();
	PollInit();
}

void ABlasterCharacter::Destroyed()
{
	Super::Destroyed();

	if (IsValid(ElimBotComponent))
	{
		ElimBotComponent->DestroyComponent();
	}

	BlasterGameMode = BlasterGameMode == nullptr ? GetWorld()->GetAuthGameMode<ABlasterGameMode>() : BlasterGameMode;

	const bool bMatchNotInProgress = IsValid(BlasterGameMode) &&
		BlasterGameMode->GetMatchState() != MatchState::InProgress;

	if (IsValid(Combat) && IsValid(Combat->EquippedWeapon) && bMatchNotInProgress)
	{
		Combat->EquippedWeapon->Destroy();
	}
}

// ─── Input ────────────────────────────────────────────────────────────────────

void ABlasterCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAction("Jump",         IE_Pressed,  this, &ThisClass::Jump);
	PlayerInputComponent->BindAction("Equip",        IE_Pressed,  this, &ThisClass::EquipButtonPressed);
	PlayerInputComponent->BindAction("Crouch",       IE_Pressed,  this, &ThisClass::CrouchButtonPressed);
	PlayerInputComponent->BindAction("Aim",          IE_Pressed,  this, &ThisClass::AimButtonPressed);
	PlayerInputComponent->BindAction("Aim",          IE_Released, this, &ThisClass::AimButtonReleased);
	PlayerInputComponent->BindAction("Fire",         IE_Pressed,  this, &ThisClass::FireButtonPressed);
	PlayerInputComponent->BindAction("Fire",         IE_Released, this, &ThisClass::FireButtonReleased);
	PlayerInputComponent->BindAction("Reload",       IE_Pressed,  this, &ThisClass::ReloadButtonPressed);
	PlayerInputComponent->BindAction("ThrowGrenade", IE_Pressed,  this, &ThisClass::GrenadeButtonPressed);

	PlayerInputComponent->BindAxis("MoveForward", this, &ThisClass::MoveForward);
	PlayerInputComponent->BindAxis("MoveRight",   this, &ThisClass::MoveRight);
	PlayerInputComponent->BindAxis("Turn",        this, &ThisClass::Turn);
	PlayerInputComponent->BindAxis("LookUp",      this, &ThisClass::LookUp);
}

void ABlasterCharacter::MoveForward(float Value)
{
	if (bDisableGameplay || !IsValid(Controller) || Value == 0.0f) return;
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X), Value);
}

void ABlasterCharacter::MoveRight(float Value)
{
	if (bDisableGameplay || !IsValid(Controller) || Value == 0.0f) return;
	const FRotator YawRotation(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y), Value);
}

void ABlasterCharacter::Turn(float Value)        { AddControllerYawInput(Value);   }
void ABlasterCharacter::LookUp(float Value)      { AddControllerPitchInput(Value); }

void ABlasterCharacter::Jump()
{
	if (bDisableGameplay) return;
	if (bIsCrouched) UnCrouch();
	else             Super::Jump();
}

void ABlasterCharacter::EquipButtonPressed()
{
	if (bDisableGameplay) return;
	check(Combat);

	if (Combat->CombatState == ECombatState::ECS_Unoccupied)
	{
		ServerEquipButtonPressed();
	}

	const bool bSwap = Combat->ShouldSwapWeapons() &&
		!HasAuthority() &&
		Combat->CombatState == ECombatState::ECS_Unoccupied &&
		OverlappingWeapon == nullptr;

	if (bSwap)
	{
		PlaySwapMontage();
		Combat->CombatState  = ECombatState::ECS_SwappingWeapons;
		bFinishedSwapping    = false;
	}
}

void ABlasterCharacter::ServerEquipButtonPressed_Implementation()
{
	check(Combat);
	if (IsValid(OverlappingWeapon))       Combat->EquipWeapon(OverlappingWeapon);
	else if (Combat->ShouldSwapWeapons()) Combat->SwapWeapons();
}

void ABlasterCharacter::CrouchButtonPressed()
{
	if (bDisableGameplay) return;
	if (bIsCrouched) UnCrouch();
	else             Crouch();
}

void ABlasterCharacter::ReloadButtonPressed()
{
	if (bDisableGameplay) return;
	check(Combat);
	Combat->Reload();
}

void ABlasterCharacter::AimButtonPressed()
{
	if (bDisableGameplay) return;
	check(Combat);
	Combat->SetAiming(true);
}

void ABlasterCharacter::AimButtonReleased()
{
	if (bDisableGameplay) return;
	check(Combat);
	Combat->SetAiming(false);
}

void ABlasterCharacter::FireButtonPressed()
{
	if (bDisableGameplay) return;
	check(Combat);
	Combat->FireButtonPressed(true);
}

void ABlasterCharacter::FireButtonReleased()
{
	if (bDisableGameplay) return;
	check(Combat);
	Combat->FireButtonPressed(false);
}

void ABlasterCharacter::GrenadeButtonPressed()
{
	check(Combat);
	Combat->ThrowGrenade();
}

// ─── Aim offset ───────────────────────────────────────────────────────────────

void ABlasterCharacter::RotateInPlace(float DeltaTime)
{
	check(Combat);

	if (IsValid(Combat->EquippedWeapon))
	{
		GetCharacterMovement()->bOrientRotationToMovement = false;
		bUseControllerRotationYaw = true;
	}

	if (bDisableGameplay)
	{
		bUseControllerRotationYaw = false;
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		return;
	}

	if (GetLocalRole() > ENetRole::ROLE_SimulatedProxy && IsLocallyControlled())
	{
		AimOffset(DeltaTime);
	}
	else
	{
		TimeSinceLastMovementReplication += DeltaTime;
		if (TimeSinceLastMovementReplication > 0.25f)
		{
			OnRep_ReplicatedMovement();
		}
		CalculateAO_Pitch();
	}
}

void ABlasterCharacter::AimOffset(float DeltaTime)
{
	check(Combat);
	if (!IsValid(Combat->EquippedWeapon)) return;

	const float Speed    = CalculateSpeed();
	const bool  bInAir   = GetCharacterMovement()->IsFalling();

	if (Speed == 0.0f && !bInAir)
	{
		bRotateRootBone = true;
		const FRotator CurrentAimRotation(0.0f, GetBaseAimRotation().Yaw, 0.0f);
		const FRotator DeltaAimRotation = UKismetMathLibrary::NormalizedDeltaRotator(CurrentAimRotation, StartingAimRotation);
		AO_Yaw = DeltaAimRotation.Yaw;
		if (TurningInPlace == ETurningInPlace::ETIP_NotTurning) InterpAO_Yaw = AO_Yaw;
		bUseControllerRotationYaw = true;
		TurnInPlace(DeltaTime);
	}

	if (Speed > 0.0f || bInAir)
	{
		bRotateRootBone      = false;
		StartingAimRotation  = FRotator(0.0f, GetBaseAimRotation().Yaw, 0.0f);
		AO_Yaw               = 0.0f;
		bUseControllerRotationYaw = true;
		TurningInPlace       = ETurningInPlace::ETIP_NotTurning;
	}

	CalculateAO_Pitch();
}

void ABlasterCharacter::CalculateAO_Pitch()
{
	AO_Pitch = GetBaseAimRotation().Pitch;
	if (AO_Pitch > 90.0f && !IsLocallyControlled())
	{
		// Remap compressed network pitch from [270,360) back to [-90,0).
		AO_Pitch = FMath::GetMappedRangeValueClamped(
			FVector2D(270.0f, 360.0f), FVector2D(-90.0f, 0.0f), AO_Pitch);
	}
}

void ABlasterCharacter::TurnInPlace(float DeltaTime)
{
	if      (AO_Yaw >  90.0f) TurningInPlace = ETurningInPlace::ETIP_Right;
	else if (AO_Yaw < -90.0f) TurningInPlace = ETurningInPlace::ETIP_Left;

	if (TurningInPlace != ETurningInPlace::ETIP_NotTurning)
	{
		InterpAO_Yaw = FMath::FInterpTo(InterpAO_Yaw, 0.0f, DeltaTime, 4.0f);
		AO_Yaw = InterpAO_Yaw;
		if (FMath::Abs(AO_Yaw) < 15.0f)
		{
			TurningInPlace      = ETurningInPlace::ETIP_NotTurning;
			StartingAimRotation = FRotator(0.0f, GetBaseAimRotation().Yaw, 0.0f);
		}
	}
}

void ABlasterCharacter::SimProxiesTurn()
{
	check(Combat);
	if (!IsValid(Combat->EquippedWeapon)) return;

	bRotateRootBone = false;
	if (CalculateSpeed() > 0.0f)
	{
		TurningInPlace = ETurningInPlace::ETIP_NotTurning;
		return;
	}

	ProxyRotationLastFrame = ProxyRotation;
	ProxyRotation          = GetActorRotation();
	ProxyYaw               = UKismetMathLibrary::NormalizedDeltaRotator(ProxyRotation, ProxyRotationLastFrame).Yaw;

	if (FMath::Abs(ProxyYaw) > TurnThreshold)
	{
		TurningInPlace = ProxyYaw > TurnThreshold ? ETurningInPlace::ETIP_Right : ETurningInPlace::ETIP_Left;
		return;
	}

	TurningInPlace = ETurningInPlace::ETIP_NotTurning;
}

void ABlasterCharacter::OnRep_ReplicatedMovement()
{
	Super::OnRep_ReplicatedMovement();
	SimProxiesTurn();
	TimeSinceLastMovementReplication = 0.0f;
}

float ABlasterCharacter::CalculateSpeed()
{
	FVector Velocity = GetVelocity();
	Velocity.Z = 0.0f;
	return Velocity.Size();
}

void ABlasterCharacter::HideCameraIfCharacterClose()
{
	if (!IsLocallyControlled()) return;
	check(Combat);

	const bool bClose = (FollowCamera->GetComponentLocation() - GetActorLocation()).Size() < CameraThreshold;

	GetMesh()->SetVisibility(!bClose);

	if (IsValid(Combat->EquippedWeapon) && IsValid(Combat->EquippedWeapon->GetWeaponMesh()))
	{
		Combat->EquippedWeapon->GetWeaponMesh()->bOwnerNoSee = bClose;
	}
	if (IsValid(Combat->SecondaryWeapon) && IsValid(Combat->SecondaryWeapon->GetWeaponMesh()))
	{
		Combat->SecondaryWeapon->GetWeaponMesh()->bOwnerNoSee = bClose;
	}
}

// ─── Montages ─────────────────────────────────────────────────────────────────

void ABlasterCharacter::PlayFireMontage(bool bAiming)
{
	check(Combat);
	if (!IsValid(Combat->EquippedWeapon)) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	check(AnimInstance); check(FireWeaponMontage);
	AnimInstance->Montage_Play(FireWeaponMontage);
	AnimInstance->Montage_JumpToSection(bAiming ? FName("RifleAim") : FName("RifleHip"));
}

void ABlasterCharacter::PlayReloadMontage()
{
	check(Combat);
	if (!IsValid(Combat->EquippedWeapon)) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	check(AnimInstance); check(ReloadMontage);
	AnimInstance->Montage_Play(ReloadMontage);

	FName SectionName;
	switch (Combat->EquippedWeapon->GetWeaponType())
	{
	case EWeaponType::EWT_AssaultRifle:    SectionName = FName("Rifle");           break;
	case EWeaponType::EWT_RocketLauncher:  SectionName = FName("RocketLauncher");  break;
	case EWeaponType::EWT_Pistol:          SectionName = FName("Pistol");          break;
	case EWeaponType::EWT_SubmachineGun:   SectionName = FName("Pistol");          break;
	case EWeaponType::EWT_Shotgun:         SectionName = FName("Shotgun");         break;
	case EWeaponType::EWT_SniperRifle:     SectionName = FName("SniperRifle");     break;
	case EWeaponType::EWT_GrenadeLauncher: SectionName = FName("GrenadeLauncher"); break;
	default:                                                                        break;
	}

	AnimInstance->Montage_JumpToSection(SectionName);
}

void ABlasterCharacter::PlayElimMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (IsValid(AnimInstance) && IsValid(ElimMontage))
	{
		AnimInstance->Montage_Play(ElimMontage);
	}
}

void ABlasterCharacter::PlayThrowGrenadeMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (IsValid(AnimInstance) && IsValid(ThrowGrenadeMontage))
	{
		AnimInstance->Montage_Play(ThrowGrenadeMontage);
	}
}

void ABlasterCharacter::PlaySwapMontage()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	check(AnimInstance); check(SwapMontage);
	AnimInstance->Montage_Play(SwapMontage);
}

void ABlasterCharacter::PlayHitReactMontage()
{
	check(Combat);
	if (!IsValid(Combat->EquippedWeapon)) return;

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	check(AnimInstance); check(HitReactMontage);
	AnimInstance->Montage_Play(HitReactMontage);
	AnimInstance->Montage_JumpToSection(FName("FromFront"));
}

// ─── Health / Shield / Damage ─────────────────────────────────────────────────

void ABlasterCharacter::ReceiveDamage(AActor* DamagedActor, float Damage,
	const UDamageType* DamageType, AController* InstigatorController, AActor* DamageCauser)
{
	BlasterGameMode = BlasterGameMode == nullptr ? GetWorld()->GetAuthGameMode<ABlasterGameMode>() : BlasterGameMode;

	if (bElimmed || !IsValid(BlasterGameMode)) return;

	Damage = BlasterGameMode->CalculateDamage(InstigatorController, Controller, Damage);

	float DamageToHealth = Damage;
	if (Shield > 0.0f)
	{
		if (Shield >= Damage)
		{
			Shield = FMath::Clamp(Shield - Damage, 0.0f, MaxShield);
			DamageToHealth = 0.0f;
		}
		else
		{
			DamageToHealth = FMath::Clamp(DamageToHealth - Shield, 0.0f, Damage);
			Shield = 0.0f;
		}
	}

	Health = FMath::Clamp(Health - DamageToHealth, 0.0f, MaxHealth);
	UpdateHUDHealth();
	UpdateHUDShield();
	PlayHitReactMontage();

	if (Health == 0.0f)
	{
		BlasterPlayerController = BlasterPlayerController == nullptr
			? Cast<ABlasterPlayerController>(Controller)
			: BlasterPlayerController;

		ABlasterPlayerController* AttackerController = Cast<ABlasterPlayerController>(InstigatorController);

		if (IsValid(BlasterGameMode) && IsValid(BlasterPlayerController))
		{
			BlasterGameMode->PlayerEliminated(this, BlasterPlayerController, AttackerController);
		}
	}
}

void ABlasterCharacter::OnRep_Health(float LastHealth)
{
	UpdateHUDHealth();
	if (Health < LastHealth) PlayHitReactMontage();
}

void ABlasterCharacter::OnRep_Shield(float LastShield)
{
	UpdateHUDShield();
	if (Shield < LastShield) PlayHitReactMontage();
}

void ABlasterCharacter::UpdateHUDHealth()
{
	BlasterPlayerController = BlasterPlayerController == nullptr
		? Cast<ABlasterPlayerController>(Controller)
		: BlasterPlayerController;
	if (IsValid(BlasterPlayerController))
	{
		BlasterPlayerController->SetHUDHealth(Health, MaxHealth);
	}
}

void ABlasterCharacter::UpdateHUDShield()
{
	BlasterPlayerController = BlasterPlayerController == nullptr
		? Cast<ABlasterPlayerController>(Controller)
		: BlasterPlayerController;
	if (IsValid(BlasterPlayerController))
	{
		BlasterPlayerController->SetHUDShield(Shield, MaxShield);
	}
}

void ABlasterCharacter::UpdateHUDAmmo()
{
	BlasterPlayerController = BlasterPlayerController == nullptr
		? Cast<ABlasterPlayerController>(Controller)
		: BlasterPlayerController;
	check(Combat);
	if (IsValid(BlasterPlayerController) && IsValid(Combat->EquippedWeapon))
	{
		BlasterPlayerController->SetHUDCarriedAmmo(Combat->CarriedAmmo);
		BlasterPlayerController->SetHUDWeaponAmmo(Combat->EquippedWeapon->GetAmmo());
	}
}

// ─── Elimination ──────────────────────────────────────────────────────────────

void ABlasterCharacter::Elim(bool bPlayerLeftGame)
{
	DropOrDestroyWeapons();
	MulticastElim(bPlayerLeftGame);
}

void ABlasterCharacter::MulticastElim_Implementation(bool bPlayerLeftGame)
{
	bLeftGame = bPlayerLeftGame;

	if (IsValid(BlasterPlayerController))
	{
		BlasterPlayerController->SetHUDWeaponAmmo(0);
	}

	bElimmed = true;
	PlayElimMontage();

	// Dissolve effect
	check(DissolveMaterialInstance);
	DynamicDissolveMaterialInstance = UMaterialInstanceDynamic::Create(DissolveMaterialInstance, this);
	GetMesh()->SetMaterial(0, DynamicDissolveMaterialInstance);
	DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"), 0.55f);
	DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Glow"),     200.0f);
	StartDissolve();

	// Disable input and collision
	bDisableGameplay = true;
	GetCharacterMovement()->DisableMovement();
	check(Combat);
	Combat->FireButtonPressed(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (IsValid(AttachedGrenade)) AttachedGrenade->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	// Elim bot VFX
	if (IsValid(ElimBotEffect))
	{
		const FVector SpawnPoint(GetActorLocation().X, GetActorLocation().Y, GetActorLocation().Z + 200.0f);
		ElimBotComponent = UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ElimBotEffect, SpawnPoint, GetActorRotation());
	}
	if (IsValid(ElimBotSound))
	{
		UGameplayStatics::SpawnSoundAtLocation(this, ElimBotSound, GetActorLocation());
	}

	// Hide sniper scope if open
	const bool bHideSniperScope =
		IsLocallyControlled() &&
		IsValid(Combat->EquippedWeapon) &&
		Combat->bAiming &&
		Combat->EquippedWeapon->GetWeaponType() == EWeaponType::EWT_SniperRifle;
	if (bHideSniperScope) ShowSniperScopeWidget(false);

	if (IsValid(CrownComponent)) CrownComponent->DestroyComponent();

	GetWorldTimerManager().SetTimer(ElimTimer, this, &ABlasterCharacter::ElimTimerFinished, ElimDelay);
}

void ABlasterCharacter::ElimTimerFinished()
{
	BlasterGameMode = BlasterGameMode == nullptr ? GetWorld()->GetAuthGameMode<ABlasterGameMode>() : BlasterGameMode;

	if (IsValid(BlasterGameMode) && !bLeftGame)
	{
		BlasterGameMode->RequestRespawn(this, Controller);
	}

	if (bLeftGame && IsLocallyControlled())
	{
		OnLeftGame.Broadcast();
	}
}

void ABlasterCharacter::ServerLeaveGame_Implementation()
{
	BlasterGameMode = BlasterGameMode == nullptr ? GetWorld()->GetAuthGameMode<ABlasterGameMode>() : BlasterGameMode;
	BlasterPlayerState = BlasterPlayerState == nullptr ? GetPlayerState<ABlasterPlayerState>() : BlasterPlayerState;

	if (IsValid(BlasterGameMode) && IsValid(BlasterPlayerState))
	{
		BlasterGameMode->PlayerLeftGame(BlasterPlayerState);
	}
}

void ABlasterCharacter::DropOrDestroyWeapon(AWeapon* Weapon)
{
	if (!IsValid(Weapon)) return;
	Weapon->bDestroyWeapon ? Weapon->Destroy() : Weapon->Dropped();
}

void ABlasterCharacter::DropOrDestroyWeapons()
{
	check(Combat);
	if (IsValid(Combat->EquippedWeapon))  DropOrDestroyWeapon(Combat->EquippedWeapon);
	if (IsValid(Combat->SecondaryWeapon)) DropOrDestroyWeapon(Combat->SecondaryWeapon);
}

// ─── Lead crown ───────────────────────────────────────────────────────────────

void ABlasterCharacter::MulticastGainedTheLead_Implementation()
{
	if (!IsValid(CrownSystem)) return;

	if (!IsValid(CrownComponent))
	{
		CrownComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
			CrownSystem, GetMesh(), FName(),
			GetActorLocation() + FVector(0.0f, 0.0f, 110.0f), GetActorRotation(),
			EAttachLocation::KeepWorldPosition, false);
		CrownComponent->Activate();
	}
}

void ABlasterCharacter::MulticastLostTheLead_Implementation()
{
	if (IsValid(CrownComponent)) CrownComponent->DestroyComponent();
}

// ─── Overlapping weapon ───────────────────────────────────────────────────────

void ABlasterCharacter::SetOverlappingWeapon(AWeapon* Weapon)
{
	if (IsValid(OverlappingWeapon)) OverlappingWeapon->ShowPickupWidget(false);
	OverlappingWeapon = Weapon;
	if (IsLocallyControlled() && IsValid(OverlappingWeapon)) OverlappingWeapon->ShowPickupWidget(true);
}

void ABlasterCharacter::OnRep_OverlappingWeapon(AWeapon* LastWeapon)
{
	if (IsValid(OverlappingWeapon)) OverlappingWeapon->ShowPickupWidget(true);
	if (IsValid(LastWeapon))        LastWeapon->ShowPickupWidget(false);
}

// ─── Dissolve ─────────────────────────────────────────────────────────────────

void ABlasterCharacter::UpdateDissolveMaterial(float DissolveValue)
{
	check(DynamicDissolveMaterialInstance);
	DynamicDissolveMaterialInstance->SetScalarParameterValue(TEXT("Dissolve"), DissolveValue);
}

void ABlasterCharacter::StartDissolve()
{
	DissolveTrack.BindDynamic(this, &ThisClass::UpdateDissolveMaterial);
	check(DissolveCurve); check(DissolveTimeline);
	DissolveTimeline->AddInterpFloat(DissolveCurve, DissolveTrack);
	DissolveTimeline->Play();
}

// ─── Default weapon / poll init ───────────────────────────────────────────────

void ABlasterCharacter::SpawDefaultWeapon()
{
	BlasterGameMode = BlasterGameMode == nullptr ? GetWorld()->GetAuthGameMode<ABlasterGameMode>() : BlasterGameMode;
	UWorld* World = GetWorld();
	check(World);

	if (IsValid(BlasterGameMode) && !bElimmed && IsValid(DefaultWeaponClass))
	{
		AWeapon* StartingWeapon = World->SpawnActor<AWeapon>(DefaultWeaponClass);
		StartingWeapon->bDestroyWeapon = true;
		check(Combat);
		Combat->EquipWeapon(StartingWeapon);
	}
}

void ABlasterCharacter::PollInit()
{
	if (!IsValid(BlasterPlayerState))
	{
		BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();
		if (IsValid(BlasterPlayerState))
		{
			OnPlayerStateInitialized();

			ABlasterGameState* BlasterGameState = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
			if (IsValid(BlasterGameState) && BlasterGameState->TopScoringPlayers.Contains(BlasterPlayerState))
			{
				MulticastGainedTheLead();
			}
		}
	}

	if (!IsValid(BlasterPlayerController))
	{
		BlasterPlayerController = Cast<ABlasterPlayerController>(Controller);
		if (IsValid(BlasterPlayerController))
		{
			SpawDefaultWeapon();
			UpdateHUDAmmo();
			UpdateHUDHealth();
			UpdateHUDShield();
		}
	}
}

void ABlasterCharacter::OnPlayerStateInitialized()
{
	if (IsValid(BlasterPlayerState))
	{
		BlasterPlayerState->AddToScore(0.0f);
		BlasterPlayerState->AddToDefeats(0);
	}
}

// ─── Accessors ────────────────────────────────────────────────────────────────

bool ABlasterCharacter::IsWeaponEquipped()       { return IsValid(Combat) && IsValid(Combat->EquippedWeapon); }
bool ABlasterCharacter::IsAiming()               { return IsValid(Combat) && Combat->bAiming;                 }
bool ABlasterCharacter::IsLocallyReloading()     { check(Combat); return Combat->bLocallyReloading;           }

AWeapon* ABlasterCharacter::GetEquippedWeapon()  { return IsValid(Combat) ? Combat->EquippedWeapon.Get() : nullptr; }
FVector  ABlasterCharacter::GetHitTarget() const { check(Combat); return Combat->HitTarget;                   }
ECombatState ABlasterCharacter::GetCombatState() const { check(Combat); return Combat->CombatState;           }
