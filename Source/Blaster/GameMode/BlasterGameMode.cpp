// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterGameMode.h"

#include "../GameState/BlasterGameState.h"
#include "../Character/BlasterCharacter.h"
#include "../PlayerController/BlasterPlayerController.h"
#include "../PlayerState/BlasterPlayerState.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"

DEFINE_LOG_CATEGORY(LogBlasterGameMode);

namespace MatchState
{
	const FName Cooldown = FName("Cooldown");
}

ABlasterGameMode::ABlasterGameMode()
{
	bDelayedStart = true;
}

void ABlasterGameMode::BeginPlay()
{
	Super::BeginPlay();
	LevelStartingTime = GetWorld()->GetTimeSeconds();
}

void ABlasterGameMode::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (MatchState == MatchState::WaitingToStart)
	{
		CountdownTime = WarmupTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountdownTime <= 0.0f)
		{
			StartMatch();
		}
	}
	else if (MatchState == MatchState::InProgress)
	{
		CountdownTime = WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountdownTime <= 0.0f)
		{
			SetMatchState(MatchState::Cooldown);
		}
	}
	else if (MatchState == MatchState::Cooldown)
	{
		CountdownTime = CooldownTime + WarmupTime + MatchTime - GetWorld()->GetTimeSeconds() + LevelStartingTime;
		if (CountdownTime <= 0.0f)
		{
			RestartGame();
		}
	}
}

void ABlasterGameMode::OnMatchStateSet()
{
	Super::OnMatchStateSet();

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ABlasterPlayerController* BlasterPlayer = Cast<ABlasterPlayerController>(*It);
		if (IsValid(BlasterPlayer))
		{
			BlasterPlayer->OnMatchStateSet(MatchState);
		}
	}
}

float ABlasterGameMode::CalculateDamage(AController* Attacker, AController* Victim, float BaseDamage)
{
	return BaseDamage;
}

void ABlasterGameMode::PlayerEliminated(ABlasterCharacter* ElimmedCharacter,
	ABlasterPlayerController* VictimController, ABlasterPlayerController* AttackerController)
{
	check(ElimmedCharacter);
	check(VictimController);
	check(AttackerController);

	ABlasterPlayerState* AttackerPlayerState = Cast<ABlasterPlayerState>(AttackerController->PlayerState);
	ABlasterPlayerState* VictimPlayerState   = Cast<ABlasterPlayerState>(VictimController->PlayerState);
	ABlasterGameState*   BlasterGameState    = GetGameState<ABlasterGameState>();

	check(AttackerPlayerState);
	check(VictimPlayerState);
	check(BlasterGameState);

	// Snapshot current leaders before score update so we can detect lead changes.
	TArray<ABlasterPlayerState*> PlayersCurrentlyInTheLead;
	for (ABlasterPlayerState* LeadPlayer : BlasterGameState->TopScoringPlayers)
	{
		PlayersCurrentlyInTheLead.Add(LeadPlayer);
	}

	AttackerPlayerState->AddToScore(1.0f);
	BlasterGameState->UpdateTopScore(AttackerPlayerState);

	if (BlasterGameState->TopScoringPlayers.Contains(AttackerPlayerState))
	{
		ABlasterCharacter* Leader = Cast<ABlasterCharacter>(AttackerPlayerState->GetPawn());
		if (IsValid(Leader))
		{
			Leader->MulticastGainedTheLead();
		}
	}

	for (ABlasterPlayerState* PlayerInTheLead : PlayersCurrentlyInTheLead)
	{
		if (IsValid(PlayerInTheLead) && !BlasterGameState->TopScoringPlayers.Contains(PlayerInTheLead))
		{
			ABlasterCharacter* Loser = Cast<ABlasterCharacter>(PlayerInTheLead->GetPawn());
			if (IsValid(Loser))
			{
				Loser->MulticastLostTheLead();
			}
		}
	}

	VictimPlayerState->AddToDefeats(1);
	ElimmedCharacter->Elim(false);

	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		ABlasterPlayerController* BlasterPlayer = Cast<ABlasterPlayerController>(*It);
		if (IsValid(BlasterPlayer))
		{
			BlasterPlayer->BroadcastElim(AttackerPlayerState, VictimPlayerState);
		}
	}
}

void ABlasterGameMode::RequestRespawn(ACharacter* ElimmedCharacter, AController* ElimmedController)
{
	check(ElimmedCharacter);
	check(ElimmedController);

	ElimmedCharacter->Reset();
	ElimmedCharacter->Destroy();

	TArray<AActor*> PlayerStarts;
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), PlayerStarts);

	if (PlayerStarts.Num() == 0)
	{
		UE_LOG(LogBlasterGameMode, Warning, TEXT("RequestRespawn: No PlayerStart actors found in level."));
		return;
	}

	const int32 Selection = FMath::RandRange(0, PlayerStarts.Num() - 1);
	RestartPlayerAtPlayerStart(ElimmedController, PlayerStarts[Selection]);
}

void ABlasterGameMode::PlayerLeftGame(ABlasterPlayerState* PlayerLeaving)
{
	check(PlayerLeaving);

	ABlasterGameState* BlasterGameState = GetGameState<ABlasterGameState>();
	check(BlasterGameState);

	BlasterGameState->TopScoringPlayers.Remove(PlayerLeaving);

	ABlasterCharacter* CharacterLeaving = Cast<ABlasterCharacter>(PlayerLeaving->GetPawn());
	if (IsValid(CharacterLeaving))
	{
		CharacterLeaving->Elim(true);
	}
}
