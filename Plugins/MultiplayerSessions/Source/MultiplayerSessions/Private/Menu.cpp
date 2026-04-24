// Copyright Nicolás Bertoa - All Rights Reserved

#include "Menu.h"
#include "Components/Button.h"
#include "MultiplayerSessionsSubsystem.h"
#include "OnlineSessionSettings.h"
#include "OnlineSubsystem.h"

DEFINE_LOG_CATEGORY(LogMenu);

void UMenu::MenuSetup(int32 NumberOfPublicConnections, FString TypeOfMatch, FString LobbyPath)
{
	PathToLobby            = FString::Printf(TEXT("%s?listen"), *LobbyPath);
	NumPublicConnections   = NumberOfPublicConnections;
	MatchType              = TypeOfMatch;

	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	bIsFocusable = true;

	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (IsValid(PlayerController))
		{
			FInputModeUIOnly InputModeData;
			InputModeData.SetWidgetToFocus(TakeWidget());
			InputModeData.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(true);
		}
	}

	UGameInstance* GameInstance = GetGameInstance();
	if (IsValid(GameInstance))
	{
		MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
	}

	if (IsValid(MultiplayerSessionsSubsystem))
	{
		MultiplayerSessionsSubsystem->MultiplayerOnCreateSessionComplete.AddDynamic(this, &ThisClass::OnCreateSession);
		MultiplayerSessionsSubsystem->MultiplayerOnFindSessionsComplete.AddUObject(this, &ThisClass::OnFindSessions);
		MultiplayerSessionsSubsystem->MultiplayerOnJoinSessionComplete.AddUObject(this, &ThisClass::OnJoinSession);
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &ThisClass::OnDestroySession);
		MultiplayerSessionsSubsystem->MultiplayerOnStartSessionComplete.AddDynamic(this, &ThisClass::OnStartSession);
	}
	else
	{
		UE_LOG(LogMenu, Warning, TEXT("MenuSetup: MultiplayerSessionsSubsystem not found. Session features will not work."));
	}
}

bool UMenu::Initialize()
{
	if (!Super::Initialize())
	{
		return false;
	}

	if (IsValid(HostButton))
	{
		HostButton->OnClicked.AddDynamic(this, &ThisClass::HostButtonClicked);
	}
	if (IsValid(JoinButton))
	{
		JoinButton->OnClicked.AddDynamic(this, &ThisClass::JoinButtonClicked);
	}

	return true;
}

void UMenu::OnLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld)
{
	MenuTearDown();
	Super::OnLevelRemovedFromWorld(InLevel, InWorld);
}

void UMenu::OnCreateSession(bool bWasSuccessful)
{
	if (bWasSuccessful)
	{
		UE_LOG(LogMenu, Log, TEXT("OnCreateSession: Success — travelling to %s"), *PathToLobby);

		UWorld* World = GetWorld();
		if (IsValid(World))
		{
			World->ServerTravel(PathToLobby);
		}
	}
	else
	{
		UE_LOG(LogMenu, Warning, TEXT("OnCreateSession: Failed to create session."));

		// Re-enable host button so the player can try again.
		if (IsValid(HostButton))
		{
			HostButton->SetIsEnabled(true);
		}
	}
}

void UMenu::OnFindSessions(const TArray<FOnlineSessionSearchResult>& SessionResults, bool bWasSuccessful)
{
	if (!IsValid(MultiplayerSessionsSubsystem))
	{
		UE_LOG(LogMenu, Warning, TEXT("OnFindSessions: MultiplayerSessionsSubsystem is invalid."));
		return;
	}

	for (const FOnlineSessionSearchResult& Result : SessionResults)
	{
		FString SettingsValue;
		Result.Session.SessionSettings.Get(FName("MatchType"), SettingsValue);
		if (SettingsValue == MatchType)
		{
			UE_LOG(LogMenu, Log, TEXT("OnFindSessions: Found matching session (MatchType=%s). Joining."), *MatchType);
			MultiplayerSessionsSubsystem->JoinSession(Result);
			return;
		}
	}

	// No matching session found — re-enable button.
	if (!bWasSuccessful || SessionResults.Num() == 0)
	{
		UE_LOG(LogMenu, Log, TEXT("OnFindSessions: No matching sessions found."));
		if (IsValid(JoinButton))
		{
			JoinButton->SetIsEnabled(true);
		}
	}
}

void UMenu::OnJoinSession(EOnJoinSessionCompleteResult::Type Result)
{
	IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get();
	if (!Subsystem)
	{
		UE_LOG(LogMenu, Warning, TEXT("OnJoinSession: IOnlineSubsystem is null."));
		return;
	}

	IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface();
	if (!SessionInterface.IsValid())
	{
		UE_LOG(LogMenu, Warning, TEXT("OnJoinSession: SessionInterface is invalid."));
		return;
	}

	FString Address;
	SessionInterface->GetResolvedConnectString(NAME_GameSession, Address);

	APlayerController* PlayerController = GetGameInstance()->GetFirstLocalPlayerController();
	if (IsValid(PlayerController))
	{
		UE_LOG(LogMenu, Log, TEXT("OnJoinSession: ClientTravel to %s"), *Address);
		PlayerController->ClientTravel(Address, ETravelType::TRAVEL_Absolute);
	}
}

void UMenu::OnDestroySession(bool bWasSuccessful)
{
	UE_LOG(LogMenu, Log, TEXT("OnDestroySession: bWasSuccessful=%d"), bWasSuccessful);
}

void UMenu::OnStartSession(bool bWasSuccessful)
{
	UE_LOG(LogMenu, Log, TEXT("OnStartSession: bWasSuccessful=%d"), bWasSuccessful);
}

void UMenu::HostButtonClicked()
{
	if (IsValid(HostButton))
	{
		HostButton->SetIsEnabled(false);
	}

	if (IsValid(MultiplayerSessionsSubsystem))
	{
		UE_LOG(LogMenu, Log, TEXT("HostButtonClicked: Creating session (Connections=%d, MatchType=%s)."), NumPublicConnections, *MatchType);
		MultiplayerSessionsSubsystem->CreateSession(NumPublicConnections, MatchType);
	}
}

void UMenu::JoinButtonClicked()
{
	if (IsValid(JoinButton))
	{
		JoinButton->SetIsEnabled(false);
	}

	if (IsValid(MultiplayerSessionsSubsystem))
	{
		UE_LOG(LogMenu, Log, TEXT("JoinButtonClicked: Finding sessions."));
		MultiplayerSessionsSubsystem->FindSessions(10000);
	}
}

void UMenu::MenuTearDown()
{
	RemoveFromParent();

	UWorld* World = GetWorld();
	if (IsValid(World))
	{
		APlayerController* PlayerController = World->GetFirstPlayerController();
		if (IsValid(PlayerController))
		{
			FInputModeGameOnly InputModeData;
			PlayerController->SetInputMode(InputModeData);
			PlayerController->SetShowMouseCursor(false);
		}
	}
}
