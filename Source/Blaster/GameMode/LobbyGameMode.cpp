// Copyright Nicolás Bertoa - All Rights Reserved

#include "LobbyGameMode.h"

#include "GameFramework/GameStateBase.h"
#include "MultiplayerSessionsSubsystem.h"

DEFINE_LOG_CATEGORY(LogLobbyGameMode);

void ALobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	const int32 NumberOfPlayers = GameState.Get()->PlayerArray.Num();

	UGameInstance* GameInstance = GetGameInstance();
	check(GameInstance);

	UMultiplayerSessionsSubsystem* Subsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
	check(Subsystem);

	UE_LOG(LogLobbyGameMode, Log, TEXT("PostLogin: %d / %d players connected."), NumberOfPlayers, Subsystem->DesiredNumPublicConnections);

	if (NumberOfPlayers == Subsystem->DesiredNumPublicConnections)
	{
		UWorld* World = GetWorld();
		check(World);

		bUseSeamlessTravel = true;

		const FString& MatchType = Subsystem->DesiredMatchType;
		if (MatchType == "FreeForAll")
		{
			UE_LOG(LogLobbyGameMode, Log, TEXT("PostLogin: All players joined. Travelling to BlasterMap."));
			World->ServerTravel(FString("/Game/Maps/BlasterMap?listen"));
		}
		else
		{
			UE_LOG(LogLobbyGameMode, Warning, TEXT("PostLogin: Unknown MatchType '%s' — travel skipped."), *MatchType);
		}
	}
}
