// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: LobbyGameMode.h

#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "LobbyGameMode.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogLobbyGameMode, Log, All);

/**
 * ALobbyGameMode
 *
 * Runs only in the Lobby map. Watches PostLogin until DesiredNumPublicConnections
 * players have joined, then seamlessly travels to the BlasterMap via ServerTravel.
 */
UCLASS()
class BLASTER_API ALobbyGameMode : public AGameMode
{
	GENERATED_BODY()
public:
	virtual void PostLogin(APlayerController* NewPlayer) override;
};
