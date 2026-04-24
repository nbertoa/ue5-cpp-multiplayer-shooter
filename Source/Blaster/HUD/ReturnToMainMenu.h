// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ReturnToMainMenu.h

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "ReturnToMainMenu.generated.h"

/**
 * UReturnToMainMenu
 *
 * Pause menu widget that destroys the current session and returns all
 * players to the main menu. Opened/closed by ABlasterPlayerController
 * on the Quit input action.
 */
UCLASS()
class BLASTER_API UReturnToMainMenu : public UUserWidget
{
	GENERATED_BODY()
public:
	void MenuSetup();
	void MenuTearDown();

protected:
	virtual bool Initialize() override;

	UFUNCTION()
	void OnDestroySession(bool bWasSuccessful);

	UFUNCTION()
	void OnPlayerLeftGame();

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UButton> ReturnButton;

	UFUNCTION()
	void ReturnButtonClicked();

	TObjectPtr<class UMultiplayerSessionsSubsystem> MultiplayerSessionsSubsystem;
	TObjectPtr<class APlayerController>             PlayerController;
};
