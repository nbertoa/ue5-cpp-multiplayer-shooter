// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "BlasterPlayerState.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterPlayerState, Log, All);

/**
 * ABlasterPlayerState
 *
 * Extends APlayerState with Defeats tracking (replicated) and helper methods
 * that push Score and Defeats to the HUD via ABlasterPlayerController.
 *
 * Controller and Character references are lazily resolved and cached to avoid
 * repeated casts each time HUD values need to be updated.
 */
UCLASS()
class BLASTER_API ABlasterPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Adds ScoreAmount to the current score and pushes the new value to the HUD. */
	void AddToScore(float ScoreAmount);

	/** Increments Defeats by DefeatsAmount and pushes the new value to the HUD. */
	void AddToDefeats(int32 DefeatsAmount);

private:
	/** Resolves BlasterCharacter from GetPawn() on first call, then caches. */
	bool IsCharacterInitialized();
	TObjectPtr<class ABlasterCharacter> Character;

	/** Resolves BlasterPlayerController from Character->Controller on first call, then caches. */
	bool IsPlayerControllerInitialized();
	TObjectPtr<class ABlasterPlayerController> Controller;

	UPROPERTY(ReplicatedUsing = OnRep_Defeats)
	int32 Defeats{ 0 };

	virtual void OnRep_Score() override;

	UFUNCTION()
	void OnRep_Defeats();
};
