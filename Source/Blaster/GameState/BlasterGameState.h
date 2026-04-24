// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: BlasterGameState.h

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "BlasterGameState.generated.h"

/**
 * ABlasterGameState
 *
 * Holds the replicated list of top-scoring players and the current top score.
 * UpdateTopScore is called by ABlasterGameMode on every elimination so all
 * clients always have an up-to-date leaderboard.
 */
UCLASS()
class BLASTER_API ABlasterGameState : public AGameState
{
	GENERATED_BODY()
public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Updates TopScoringPlayers and TopScore based on ScoringPlayer's current score. */
	void UpdateTopScore(class ABlasterPlayerState* ScoringPlayer);

	/** Replicated to all clients — drives crown Niagara effect on the leader. */
	UPROPERTY(Replicated)
	TArray<TObjectPtr<ABlasterPlayerState>> TopScoringPlayers;

private:
	float TopScore{ 0.0f };
};
