// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterPlayerState.h"

#include "../Character/BlasterCharacter.h"
#include "../PlayerController/BlasterPlayerController.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY(LogBlasterPlayerState);

void ABlasterPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABlasterPlayerState, Defeats);
}

void ABlasterPlayerState::AddToScore(float ScoreAmount)
{
	SetScore(GetScore() + ScoreAmount);

	if (IsPlayerControllerInitialized())
	{
		Controller->SetHUDScore(GetScore());
	}
}

void ABlasterPlayerState::OnRep_Score()
{
	Super::OnRep_Score();

	if (IsPlayerControllerInitialized())
	{
		Controller->SetHUDScore(GetScore());
	}
}

void ABlasterPlayerState::AddToDefeats(int32 DefeatsAmount)
{
	Defeats += DefeatsAmount;

	if (IsPlayerControllerInitialized())
	{
		Controller->SetHUDDefeats(Defeats);
	}
}

void ABlasterPlayerState::OnRep_Defeats()
{
	if (IsPlayerControllerInitialized())
	{
		Controller->SetHUDDefeats(Defeats);
	}
}

bool ABlasterPlayerState::IsCharacterInitialized()
{
	if (!IsValid(Character))
	{
		Character = Cast<ABlasterCharacter>(GetPawn());
	}
	return IsValid(Character);
}

bool ABlasterPlayerState::IsPlayerControllerInitialized()
{
	if (!IsCharacterInitialized())
	{
		return false;
	}

	if (!IsValid(Controller))
	{
		Controller = Cast<ABlasterPlayerController>(Character->Controller);
	}

	return IsValid(Controller);
}
