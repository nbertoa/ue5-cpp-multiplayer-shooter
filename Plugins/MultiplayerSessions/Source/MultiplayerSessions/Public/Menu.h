// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Interfaces/OnlineSessionInterface.h"

#include "Menu.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMenu, Log, All);

/**
 * UMenu
 *
 * Main lobby widget. Exposes Host and Join buttons, delegates session
 * management to UMultiplayerSessionsSubsystem, and travels to the lobby map
 * or the target session on success.
 */
UCLASS()
class MULTIPLAYERSESSIONS_API UMenu : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Initializes the menu: adds it to the viewport, sets UI input mode,
	 * and subscribes to the subsystem's session delegates.
	 *
	 * @param NumberOfPublicConnections  Max players for the hosted session.
	 * @param TypeOfMatch                Match-type tag used to filter sessions (e.g. "FreeForAll").
	 * @param LobbyPath                  Map path to travel to after a session is created.
	 */
	UFUNCTION(BlueprintCallable)
	void MenuSetup(
		int32   NumberOfPublicConnections = 4,
		FString TypeOfMatch               = FString(TEXT("FreeForAll")),
		FString LobbyPath                 = FString(TEXT("/Game/ThirdPersonCPP/Maps/Lobby")));

protected:
	virtual bool Initialize() override;
	virtual void OnLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld) override;

	//~ Callbacks bound to UMultiplayerSessionsSubsystem delegates

	UFUNCTION()
	void OnCreateSession(bool bWasSuccessful);

	void OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);
	void OnJoinSession(EOnJoinSessionCompleteResult::Type Result);

	UFUNCTION()
	void OnDestroySession(bool bWasSuccessful);

	UFUNCTION()
	void OnStartSession(bool bWasSuccessful);

private:
	/** Host button — bound via BindWidget; must match the Blueprint widget name. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UButton> HostButton;

	/** Join button — bound via BindWidget; must match the Blueprint widget name. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UButton> JoinButton;

	UFUNCTION()
	void HostButtonClicked();

	UFUNCTION()
	void JoinButtonClicked();

	/** Restores game input mode and removes the widget from the viewport. */
	void MenuTearDown();

	/**
	 * Cached subsystem reference. Obtained from GameInstance in MenuSetup.
	 * Not a UPROPERTY on purpose — the subsystem outlives the widget and is
	 * GC-protected by the GameInstance. Using a raw pointer here is intentional
	 * (same lifetime scope), but we validate it with IsValid checks before use.
	 */
	TObjectPtr<class UMultiplayerSessionsSubsystem> MultiplayerSessionsSubsystem;

	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	int32 NumPublicConnections{ 4 };

	UPROPERTY(BlueprintReadWrite, meta = (AllowPrivateAccess = "true"))
	FString MatchType{ TEXT("FreeForAll") };

	/** Full travel path built in MenuSetup as "LobbyPath?listen". */
	FString PathToLobby{ TEXT("") };
};
