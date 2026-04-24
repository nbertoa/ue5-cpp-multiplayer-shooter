// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "MultiplayerSessionsSubsystem.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogMultiplayerSessions, Log, All);

/**
 * Delegates broadcast to the Menu class so it can bind callbacks without
 * directly coupling to the Online Session Interface.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnCreateSessionComplete, bool, bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_TwoParams(FMultiplayerOnFindSessionsComplete, const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful);
DECLARE_MULTICAST_DELEGATE_OneParam(FMultiplayerOnJoinSessionComplete, EOnJoinSessionCompleteResult::Type Result);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnDestroySessionComplete, bool, bWasSuccessful);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMultiplayerOnStartSessionComplete, bool, bWasSuccessful);

/**
 * UMultiplayerSessionsSubsystem
 *
 * GameInstance-scoped subsystem that wraps Unreal's Online Session Interface.
 * Exposes a clean API to the Menu widget and broadcasts custom delegates on completion,
 * decoupling UI logic from the OSS internals.
 */
UCLASS()
class MULTIPLAYERSESSIONS_API UMultiplayerSessionsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UMultiplayerSessionsSubsystem();

	//~ Session management API called by the Menu widget

	/** Creates a new online session with the given number of public slots and a match type tag. */
	void CreateSession(int32 NumPublicConnections, FString MatchType);

	/** Searches for available online sessions up to MaxSearchResults. */
	void FindSessions(int32 MaxSearchResults);

	/** Joins the session described by SessionResult. */
	void JoinSession(const FOnlineSessionSearchResult& SessionResult);

	/** Destroys the current NAME_GameSession. */
	void DestroySession();

	/** Starts the current session (transitions from lobby to match). */
	void StartSession();

	//~ Custom delegates — Menu binds callbacks to these

	FMultiplayerOnCreateSessionComplete  MultiplayerOnCreateSessionComplete;
	FMultiplayerOnFindSessionsComplete   MultiplayerOnFindSessionsComplete;
	FMultiplayerOnJoinSessionComplete    MultiplayerOnJoinSessionComplete;
	FMultiplayerOnDestroySessionComplete MultiplayerOnDestroySessionComplete;
	FMultiplayerOnStartSessionComplete   MultiplayerOnStartSessionComplete;

	/** Cached so LobbyGameMode can read them after players connect. */
	int32   DesiredNumPublicConnections{};
	FString DesiredMatchType{};

protected:
	//~ Internal OSS callbacks — not meant to be called from outside this class

	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void OnStartSessionComplete(FName SessionName, bool bWasSuccessful);

private:
	/** Pointer to the platform's session interface. Obtained once in the constructor. */
	IOnlineSessionPtr SessionInterface;

	/** Retained across frames so callbacks can inspect the final settings/results. */
	TSharedPtr<FOnlineSessionSettings> LastSessionSettings;
	TSharedPtr<FOnlineSessionSearch>   LastSessionSearch;

	//~ Delegate objects and their handles (needed to remove delegates from the OSS list)

	FOnCreateSessionCompleteDelegate  CreateSessionCompleteDelegate;
	FDelegateHandle                   CreateSessionCompleteDelegateHandle;
	FOnFindSessionsCompleteDelegate   FindSessionsCompleteDelegate;
	FDelegateHandle                   FindSessionsCompleteDelegateHandle;
	FOnJoinSessionCompleteDelegate    JoinSessionCompleteDelegate;
	FDelegateHandle                   JoinSessionCompleteDelegateHandle;
	FOnDestroySessionCompleteDelegate DestroySessionCompleteDelegate;
	FDelegateHandle                   DestroySessionCompleteDelegateHandle;
	FOnStartSessionCompleteDelegate   StartSessionCompleteDelegate;
	FDelegateHandle                   StartSessionCompleteDelegateHandle;

	/**
	 * When CreateSession is called while a session already exists, we first destroy
	 * the old one and then re-create using these cached parameters.
	 */
	bool    bCreateSessionOnDestroy{ false };
	int32   LastNumPublicConnections{ 0 };
	FString LastMatchType{};
};
