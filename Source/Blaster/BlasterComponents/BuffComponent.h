// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "BuffComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBuff, Log, All);

/**
 * UBuffComponent
 *
 * Manages temporary stat boosts for ABlasterCharacter. All buffs are
 * time-limited and replicated via NetMulticast so every client sees the
 * visual speed/jump change on the character.
 *
 * Heal and Shield replenish are tick-driven ramps rather than instant jumps
 * so the change feels smooth on the owning client's HUD.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BLASTER_API UBuffComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	friend class ABlasterCharacter;

	UBuffComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Begin healing HealAmount HP over HealingTime seconds. */
	void Heal(float HealAmount, float HealingTime);

	/** Begin replenishing ShieldAmount shield over ReplenishTime seconds. */
	void ReplenishShield(float ShieldAmount, float ReplenishTime);

	/** Temporarily boost walk and crouch speed; resets after BuffTime. */
	void BuffSpeed(float BuffBaseSpeed, float BuffCrouchSpeed, float BuffTime);

	/** Temporarily boost jump Z velocity; resets after BuffTime. */
	void BuffJump(float BuffJumpVelocity, float BuffTime);

	/** Called in PostInitializeComponents to store the character's baseline speeds. */
	void SetInitialSpeeds(float BaseSpeed, float CrouchSpeed);

	/** Called in PostInitializeComponents to store the character's baseline jump velocity. */
	void SetInitialJumpVelocity(float Velocity);

protected:
	virtual void BeginPlay() override;

	/** Per-tick heal ramp — advances Health toward target, stops when done or full. */
	void HealRampUp(float DeltaTime);

	/** Per-tick shield ramp — advances Shield toward target, stops when done or full. */
	void ShieldRampUp(float DeltaTime);

private:
	/** Owning character — set in PostInitializeComponents via friend access. */
	TObjectPtr<class ABlasterCharacter> Character;

	//~ Heal state

	bool  bHealing{ false };
	float HealingRate{ 0.0f };
	float AmountToHeal{ 0.0f };

	//~ Shield state

	bool  bReplenishingShield{ false };
	float ShieldReplenishRate{ 0.0f };
	float ShieldReplenishAmount{ 0.0f };

	//~ Speed buff

	FTimerHandle SpeedBuffTimer;
	void ResetSpeeds();
	float InitialBaseSpeed{ 0.0f };
	float InitialCrouchSpeed{ 0.0f };

	/**
	 * NetMulticast so ALL proxies update their CharacterMovement MaxWalkSpeed.
	 * Speed is a client-authoritative value on simulated proxies, so without
	 * this multicast the buff would only be visible on the server and owner.
	 */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastSpeedBuff(float BaseSpeed, float CrouchSpeed);

	//~ Jump buff

	FTimerHandle JumpBuffTimer;
	void ResetJump();
	float InitialJumpVelocity{ 0.0f };

	UFUNCTION(NetMulticast, Reliable)
	void MulticastJumpBuff(float JumpVelocity);
};
