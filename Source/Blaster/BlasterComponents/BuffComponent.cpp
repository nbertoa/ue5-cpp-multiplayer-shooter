// Copyright Nicolás Bertoa - All Rights Reserved

#include "BuffComponent.h"

#include "../Character/BlasterCharacter.h"
#include "GameFramework/CharacterMovementComponent.h"

DEFINE_LOG_CATEGORY(LogBuff);

UBuffComponent::UBuffComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UBuffComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UBuffComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	HealRampUp(DeltaTime);
	ShieldRampUp(DeltaTime);
}

// ─── Heal ─────────────────────────────────────────────────────────────────────

void UBuffComponent::Heal(float HealAmount, float HealingTime)
{
	bHealing    = true;
	HealingRate = HealAmount / HealingTime;
	AmountToHeal += HealAmount;

	UE_LOG(LogBuff, Log, TEXT("%s — Heal started: Amount=%.1f over %.1fs"), *GetOwner()->GetName(), HealAmount, HealingTime);
}

void UBuffComponent::HealRampUp(float DeltaTime)
{
	if (!IsValid(Character) || !bHealing || Character->IsElimmed())
	{
		return;
	}

	const float HealThisFrame = HealingRate * DeltaTime;
	Character->SetHealth(FMath::Clamp(Character->GetHealth() + HealThisFrame, 0.0f, Character->GetMaxHealth()));
	Character->UpdateHUDHealth();
	AmountToHeal -= HealThisFrame;

	if (AmountToHeal <= 0.0f || Character->GetHealth() >= Character->GetMaxHealth())
	{
		bHealing     = false;
		AmountToHeal = 0.0f;
	}
}

// ─── Shield ───────────────────────────────────────────────────────────────────

void UBuffComponent::ReplenishShield(float ShieldAmount, float ReplenishTime)
{
	bReplenishingShield  = true;
	ShieldReplenishRate  = ShieldAmount / ReplenishTime;
	ShieldReplenishAmount += ShieldAmount;

	UE_LOG(LogBuff, Log, TEXT("%s — Shield replenish started: Amount=%.1f over %.1fs"), *GetOwner()->GetName(), ShieldAmount, ReplenishTime);
}

void UBuffComponent::ShieldRampUp(float DeltaTime)
{
	check(Character);

	if (!bReplenishingShield || Character->IsElimmed())
	{
		return;
	}

	const float ReplenishThisFrame = ShieldReplenishRate * DeltaTime;
	Character->SetShield(FMath::Clamp(Character->GetShield() + ReplenishThisFrame, 0.0f, Character->GetMaxShield()));
	Character->UpdateHUDShield();
	ShieldReplenishAmount -= ReplenishThisFrame;

	if (ShieldReplenishAmount <= 0.0f || Character->GetShield() >= Character->GetMaxShield())
	{
		bReplenishingShield  = false;
		ShieldReplenishAmount = 0.0f;
	}
}

// ─── Speed buff ───────────────────────────────────────────────────────────────

void UBuffComponent::SetInitialSpeeds(float BaseSpeed, float CrouchSpeed)
{
	InitialBaseSpeed   = BaseSpeed;
	InitialCrouchSpeed = CrouchSpeed;
}

void UBuffComponent::BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime)
{
	check(Character);

	Character->GetWorldTimerManager().SetTimer(SpeedBuffTimer, this, &UBuffComponent::ResetSpeeds, BuffTime);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->MaxWalkSpeed        = BuffBaseSpeed;
	CharMovement->MaxWalkSpeedCrouched = BuffCrouchSpeed;

	MulticastSpeedBuff(BuffBaseSpeed, BuffCrouchSpeed);

	UE_LOG(LogBuff, Log, TEXT("%s — Speed buff: Base=%.0f Crouch=%.0f for %.1fs"), *GetOwner()->GetName(), BuffBaseSpeed, BuffCrouchSpeed, BuffTime);
}

void UBuffComponent::ResetSpeeds()
{
	check(Character);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->MaxWalkSpeed        = InitialBaseSpeed;
	CharMovement->MaxWalkSpeedCrouched = InitialCrouchSpeed;

	MulticastSpeedBuff(InitialBaseSpeed, InitialCrouchSpeed);
}

void UBuffComponent::MulticastSpeedBuff_Implementation(float BaseSpeed, float CrouchSpeed)
{
	check(Character);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->MaxWalkSpeed        = BaseSpeed;
	CharMovement->MaxWalkSpeedCrouched = CrouchSpeed;
}

// ─── Jump buff ────────────────────────────────────────────────────────────────

void UBuffComponent::SetInitialJumpVelocity(float Velocity)
{
	InitialJumpVelocity = Velocity;
}

void UBuffComponent::BuffJump(float BuffJumpVelocity, float BuffTime)
{
	check(Character);

	Character->GetWorldTimerManager().SetTimer(JumpBuffTimer, this, &ThisClass::ResetJump, BuffTime);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->JumpZVelocity = BuffJumpVelocity;

	MulticastJumpBuff(BuffJumpVelocity);

	UE_LOG(LogBuff, Log, TEXT("%s — Jump buff: Velocity=%.0f for %.1fs"), *GetOwner()->GetName(), BuffJumpVelocity, BuffTime);
}

void UBuffComponent::ResetJump()
{
	check(Character);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->JumpZVelocity = InitialJumpVelocity;

	MulticastJumpBuff(InitialJumpVelocity);
}

void UBuffComponent::MulticastJumpBuff_Implementation(float JumpVelocity)
{
	check(Character);

	UCharacterMovementComponent* CharMovement = Character->GetCharacterMovement();
	check(CharMovement);
	CharMovement->JumpZVelocity = JumpVelocity;
}
