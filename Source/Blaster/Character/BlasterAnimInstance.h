// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "../BlasterTypes/TurningInPlace.h"
#include "Animation/AnimInstance.h"
#include "BlasterAnimInstance.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterAnim, Log, All);

/**
 * UBlasterAnimInstance
 *
 * Drives the Blaster character Animation Blueprint. Updated every frame via
 * NativeUpdateAnimation. Key responsibilities:
 *   - Strafing yaw offset and lean for movement direction blending
 *   - Aim offset (AO_Yaw / AO_Pitch) for upper-body aiming
 *   - Left-hand IK via FABRIK targeting the weapon's LeftHandSocket
 *   - Right-hand rotation correction so the muzzle tracks the crosshair hit point
 *   - FABRIK and aim offset suppression during reload, grenade throw, and weapon swap
 */
UCLASS()
class BLASTER_API UBlasterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaTime) override;

private:
	UPROPERTY(BlueprintReadOnly, Category = Character, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class ABlasterCharacter> BlasterCharacter;

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	float Speed{ 0.0f };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bIsInAir{ false };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bIsAccelerating{ false };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bWeaponEquipped{ false };

	/** Raw pointer — same lifetime as BlasterCharacter, not GC-managed here. */
	class AWeapon* EquippedWeapon{ nullptr };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bIsCrouched{ false };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bAiming{ false };

	/** Yaw delta between movement direction and aim direction — drives strafing blend. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	float YawOffset{ 0.0f };

	/** Interpolated rotation delta between frames — drives banking/lean blend. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	float Lean{ 0.0f };

	FRotator CharacterRotationLastFrame{ 0.0f, 0.0f, 0.0f };
	FRotator CharacterRotation{ 0.0f, 0.0f, 0.0f };
	FRotator DeltaRotation{ 0.0f, 0.0f, 0.0f };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	float AO_Yaw{ 0.0f };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	float AO_Pitch{ 0.0f };

	/** World-space transform of the weapon's LeftHandSocket, converted to hand_r bone space for FABRIK. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	FTransform LeftHandTransform;

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	ETurningInPlace TurningInPlace;

	/** Interpolated rotation applied to the right hand so the muzzle tracks the crosshair. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	FRotator RightHandRotation{ 0.0f, 0.0f, 0.0f };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bLocallyControlled{ false };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bRotateRootBone{ false };

	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bElimmed{ false };

	/** Enables FABRIK left-hand IK — suppressed during reload and swap. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bUseFABRIK{ false };

	/** Enables aim offset blending — suppressed when gameplay is disabled. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bUseAimOffsets{ false };

	/** Enables right-hand rotation correction — suppressed when gameplay is disabled. */
	UPROPERTY(BlueprintReadOnly, Category = Movement, meta = (AllowPrivateAccess = "true"))
	bool bTransformRightHand{ false };
};
