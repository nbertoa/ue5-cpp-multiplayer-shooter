// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterAnimInstance.h"

#include "../BlasterTypes/CombatState.h"
#include "../Weapon/Weapon.h"
#include "BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/KismetMathLibrary.h"

DEFINE_LOG_CATEGORY(LogBlasterAnim);

void UBlasterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();
	BlasterCharacter = Cast<ABlasterCharacter>(TryGetPawnOwner());
}

void UBlasterAnimInstance::NativeUpdateAnimation(float DeltaTime)
{
	Super::NativeUpdateAnimation(DeltaTime);

	if (!IsValid(BlasterCharacter))
	{
		BlasterCharacter = Cast<ABlasterCharacter>(TryGetPawnOwner());
	}

	if (!IsValid(BlasterCharacter))
	{
		return;
	}

	FVector Velocity = BlasterCharacter->GetVelocity();
	Velocity.Z = 0.0f;
	Speed = Velocity.Size();

	bIsInAir      = BlasterCharacter->GetCharacterMovement()->IsFalling();
	bIsAccelerating = BlasterCharacter->GetCharacterMovement()->GetCurrentAcceleration().Size() > 0.0f;
	bWeaponEquipped = BlasterCharacter->IsWeaponEquipped();
	EquippedWeapon  = BlasterCharacter->GetEquippedWeapon();
	bIsCrouched     = BlasterCharacter->bIsCrouched;
	bAiming         = BlasterCharacter->IsAiming();
	TurningInPlace  = BlasterCharacter->GetTurningInPlace();
	bRotateRootBone = BlasterCharacter->ShouldRotateRootBone();
	bElimmed        = BlasterCharacter->IsElimmed();

	// ── Strafing yaw offset ──────────────────────────────────────────────────
	const FRotator AimRotation      = BlasterCharacter->GetBaseAimRotation();
	const FRotator MovementRotation = UKismetMathLibrary::MakeRotFromX(BlasterCharacter->GetVelocity());
	const FRotator DeltaRot         = UKismetMathLibrary::NormalizedDeltaRotator(MovementRotation, AimRotation);
	DeltaRotation = FMath::RInterpTo(DeltaRotation, DeltaRot, DeltaTime, 6.0f);
	YawOffset     = DeltaRotation.Yaw;

	// ── Lean ────────────────────────────────────────────────────────────────
	CharacterRotationLastFrame = CharacterRotation;
	CharacterRotation          = BlasterCharacter->GetActorRotation();
	const FRotator Delta       = UKismetMathLibrary::NormalizedDeltaRotator(CharacterRotation, CharacterRotationLastFrame);
	const float Target         = Delta.Yaw / DeltaTime;
	const float Interp         = FMath::FInterpTo(Lean, Target, DeltaTime, 6.0f);
	Lean                       = FMath::Clamp(Interp, -90.0f, 90.0f);

	// ── Aim offset ──────────────────────────────────────────────────────────
	AO_Yaw   = BlasterCharacter->GetAO_Yaw();
	AO_Pitch = BlasterCharacter->GetAO_Pitch();

	// ── Left-hand FABRIK IK ─────────────────────────────────────────────────
	if (bWeaponEquipped && IsValid(EquippedWeapon) &&
		IsValid(EquippedWeapon->GetWeaponMesh()) &&
		IsValid(BlasterCharacter->GetMesh()))
	{
		LeftHandTransform = EquippedWeapon->GetWeaponMesh()->GetSocketTransform(
			FName("LeftHandSocket"), ERelativeTransformSpace::RTS_World);

		FVector  OutPosition;
		FRotator OutRotation;
		BlasterCharacter->GetMesh()->TransformToBoneSpace(
			FName("hand_r"),
			LeftHandTransform.GetLocation(), FRotator::ZeroRotator,
			OutPosition, OutRotation);

		LeftHandTransform.SetLocation(OutPosition);
		LeftHandTransform.SetRotation(FQuat(OutRotation));

		// ── Right-hand muzzle correction (owner only) ────────────────────────
		if (BlasterCharacter->IsLocallyControlled())
		{
			bLocallyControlled = true;

			const FTransform RightHandTransform =
				EquippedWeapon->GetWeaponMesh()->GetSocketTransform(FName("hand_r"), ERelativeTransformSpace::RTS_World);

			const FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(
				RightHandTransform.GetLocation(),
				RightHandTransform.GetLocation() + (RightHandTransform.GetLocation() - BlasterCharacter->GetHitTarget()));

			RightHandRotation = FMath::RInterpTo(RightHandRotation, LookAtRotation, DeltaTime, 30.0f);
		}
	}

	// ── FABRIK suppression during occupied states ────────────────────────────
	bUseFABRIK = BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied;

	const bool bFABRIKOverride =
		BlasterCharacter->IsLocallyControlled() &&
		BlasterCharacter->GetCombatState() != ECombatState::ECS_ThrowingGrenade &&
		BlasterCharacter->bFinishedSwapping;

	if (bFABRIKOverride)
	{
		bUseFABRIK = !BlasterCharacter->IsLocallyReloading();
	}

	// ── Aim offset and right-hand transform suppression ──────────────────────
	bUseAimOffsets      = BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !BlasterCharacter->GetDisableGameplay();
	bTransformRightHand = BlasterCharacter->GetCombatState() == ECombatState::ECS_Unoccupied && !BlasterCharacter->GetDisableGameplay();
}
