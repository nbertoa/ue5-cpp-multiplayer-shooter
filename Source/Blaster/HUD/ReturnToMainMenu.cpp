// Copyright Nicolás Bertoa - All Rights Reserved

#include "ReturnToMainMenu.h"

#include "../Character/BlasterCharacter.h"
#include "Components/Button.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "MultiplayerSessionsSubsystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogReturnToMainMenu, Log, All);

void UReturnToMainMenu::MenuSetup()
{
	AddToViewport();
	SetVisibility(ESlateVisibility::Visible);
	bIsFocusable = true;

	UWorld* World = GetWorld();
	check(World);

	PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
	if (IsValid(PlayerController))
	{
		FInputModeGameAndUI InputModeData;
		InputModeData.SetWidgetToFocus(TakeWidget());
		PlayerController->SetInputMode(InputModeData);
		PlayerController->SetShowMouseCursor(true);
	}

	check(ReturnButton);
	if (!ReturnButton->OnClicked.IsBound())
	{
		ReturnButton->OnClicked.AddDynamic(this, &ThisClass::ReturnButtonClicked);
	}

	UGameInstance* GameInstance = GetGameInstance();
	check(GameInstance);

	MultiplayerSessionsSubsystem = GameInstance->GetSubsystem<UMultiplayerSessionsSubsystem>();
	check(MultiplayerSessionsSubsystem);

	MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.AddDynamic(this, &ThisClass::OnDestroySession);
}

bool UReturnToMainMenu::Initialize()
{
	return Super::Initialize();
}

void UReturnToMainMenu::OnDestroySession(bool bWasSuccessful)
{
	if (!bWasSuccessful)
	{
		UE_LOG(LogReturnToMainMenu, Warning, TEXT("OnDestroySession: Failed to destroy session — re-enabling return button."));

		if (IsValid(ReturnButton))
		{
			ReturnButton->SetIsEnabled(true);
		}
		return;
	}

	UWorld* World = GetWorld();
	check(World);

	AGameModeBase* GameMode = World->GetAuthGameMode<AGameModeBase>();
	if (IsValid(GameMode))
	{
		// We are the server — use the game mode to return all clients to main menu.
		GameMode->ReturnToMainMenuHost();
	}
	else
	{
		// We are a client — request return via the player controller.
		PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
		if (IsValid(PlayerController))
		{
			PlayerController->ClientReturnToMainMenuWithTextReason(FText());
		}
	}
}

void UReturnToMainMenu::MenuTearDown()
{
	RemoveFromParent();

	UWorld* World = GetWorld();
	check(World);

	PlayerController = PlayerController == nullptr ? World->GetFirstPlayerController() : PlayerController;
	if (IsValid(PlayerController))
	{
		FInputModeGameOnly InputModeData;
		PlayerController->SetInputMode(InputModeData);
		PlayerController->SetShowMouseCursor(false);
	}

	if (IsValid(ReturnButton) && ReturnButton->OnClicked.IsBound())
	{
		ReturnButton->OnClicked.RemoveDynamic(this, &ThisClass::ReturnButtonClicked);
	}

	if (IsValid(MultiplayerSessionsSubsystem) &&
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.IsBound())
	{
		MultiplayerSessionsSubsystem->MultiplayerOnDestroySessionComplete.RemoveDynamic(this, &ThisClass::OnDestroySession);
	}
}

void UReturnToMainMenu::ReturnButtonClicked()
{
	if (IsValid(ReturnButton))
	{
		ReturnButton->SetIsEnabled(false);
	}

	UWorld* World = GetWorld();
	check(World);

	APlayerController* FirstPlayerController = World->GetFirstPlayerController();
	check(FirstPlayerController);

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(FirstPlayerController->GetPawn());
	if (IsValid(BlasterCharacter))
	{
		BlasterCharacter->ServerLeaveGame();
		BlasterCharacter->OnLeftGame.AddDynamic(this, &ThisClass::OnPlayerLeftGame);
	}
	else
	{
		UE_LOG(LogReturnToMainMenu, Warning, TEXT("ReturnButtonClicked: No valid BlasterCharacter — re-enabling button."));
		if (IsValid(ReturnButton))
		{
			ReturnButton->SetIsEnabled(true);
		}
	}
}

void UReturnToMainMenu::OnPlayerLeftGame()
{
	UE_LOG(LogReturnToMainMenu, Log, TEXT("OnPlayerLeftGame: Player confirmed departure. Destroying session."));

	if (IsValid(MultiplayerSessionsSubsystem))
	{
		MultiplayerSessionsSubsystem->DestroySession();
	}
	else
	{
		UE_LOG(LogReturnToMainMenu, Warning, TEXT("OnPlayerLeftGame: MultiplayerSessionsSubsystem is invalid — cannot destroy session."));
	}
}
