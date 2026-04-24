// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "BlasterGameMode.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterGameMode, Log, All);

namespace MatchState
{
	/** Match timer has elapsed. Show winner and begin cooldown before restarting. */
	extern BLASTER_API const FName Cooldown;
}

/**
 * ABlasterGameMode
 *
 * Drives the match lifecycle: WaitingToStart → InProgress → Cooldown → restart.
 * Authoritative source for player elimination, respawning, scoring, and graceful
 * player departure handling.
 *
 * bDelayedStart = true so the warmup countdown can tick before the match begins.
 */
UCLASS()
class BLASTER_API ABlasterGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	ABlasterGameMode();

	virtual void Tick(float DeltaTime) override;

	/** Called by ABlasterCharacter::ReceiveDamage — awards score and triggers Elim sequence. */
	void PlayerEliminated(class ABlasterCharacter* ElimmedCharacter,
		class ABlasterPlayerController* VictimController,
		ABlasterPlayerController* AttackerController);

	/** Destroys the eliminated character and respawns it at a random PlayerStart. */
	void RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController);

	/** Removes the leaving player from the leaderboard and triggers their Elim. */
	void PlayerLeftGame(class ABlasterPlayerState* PlayerLeaving);

	/**
	 * Hook for game-mode-specific damage modification (e.g. team damage, invincibility).
	 * Base implementation returns BaseDamage unchanged.
	 */
	float CalculateDamage(AController* Attacker, AController* Victim, float BaseDamage);

	FORCEINLINE float GetCountdownTime()    const { return CountdownTime;    }
	FORCEINLINE float GetWarmupTime()       const { return WarmupTime;       }
	FORCEINLINE float GetMatchTime()        const { return MatchTime;        }
	FORCEINLINE float GetCooldownTime()     const { return CooldownTime;     }
	FORCEINLINE float GetLevelStartingTime() const { return LevelStartingTime; }

protected:
	virtual void BeginPlay() override;
	virtual void OnMatchStateSet() override;

private:
	UPROPERTY(EditDefaultsOnly) float WarmupTime{ 10.0f };
	UPROPERTY(EditDefaultsOnly) float MatchTime{ 120.0f };
	UPROPERTY(EditDefaultsOnly) float CooldownTime{ 10.0f };

	float LevelStartingTime{ 0.0f };
	float CountdownTime{ 0.0f };
};
