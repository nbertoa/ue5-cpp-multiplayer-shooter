// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: CharacterOverlay.h

#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CharacterOverlay.generated.h"

/**
 * UCharacterOverlay
 * In-game HUD overlay — health, shield, ammo, score, timers, grenades, and high-ping indicator.
 * All widgets are bound via BindWidget so the Blueprint must have matching names.
 */
UCLASS()
class BLASTER_API UCharacterOverlay : public UUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UProgressBar> HealthBar;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UTextBlock>   HealthText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UProgressBar>       ShieldBar;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         ShieldText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         ScoreAmount;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         DefeatsAmount;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         WeaponAmmoAmount;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         CarriedAmmoAmount;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         MatchCountdownText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<UTextBlock>         GrenadesText;
	UPROPERTY(meta = (BindWidget)) TObjectPtr<class UImage>       HighPingImage;
	UPROPERTY(meta = (BindWidgetAnim), Transient) TObjectPtr<UWidgetAnimation> HighPingAnimation;
};
