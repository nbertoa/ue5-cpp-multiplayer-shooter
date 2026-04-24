// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BlasterHUD.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterHUD, Log, All);

/** All data needed to draw the dynamic crosshair each frame. */
USTRUCT(BlueprintType)
struct FHUDPackage
{
	GENERATED_BODY()
public:
	TObjectPtr<class UTexture2D> CrosshairsCenter{ nullptr };
	TObjectPtr<UTexture2D>       CrosshairsLeft{   nullptr };
	TObjectPtr<UTexture2D>       CrosshairsRight{  nullptr };
	TObjectPtr<UTexture2D>       CrosshairsTop{    nullptr };
	TObjectPtr<UTexture2D>       CrosshairsBottom{ nullptr };
	float          CrosshairSpread{ 0.0f };
	FLinearColor   CrosshairsColor;
};

/**
 * ABlasterHUD
 *
 * Manages the three overlay layers:
 *   - CharacterOverlay  — health, ammo, score, timers (shown during InProgress)
 *   - Announcement      — warmup countdown and winner text (shown outside InProgress)
 *   - ElimAnnouncement  — scrolling kill feed (auto-removed after ElimAnnouncementTime)
 *
 * DrawHUD() renders the five-texture crosshair with spread applied each frame.
 */
UCLASS()
class BLASTER_API ABlasterHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	UPROPERTY(EditAnywhere, Category = "Player Stats")
	TSubclassOf<class UUserWidget> CharacterOverlayClass;

	void AddCharacterOverlay();
	TObjectPtr<class UCharacterOverlay> CharacterOverlay;

	UPROPERTY(EditAnywhere, Category = "Announcements")
	TSubclassOf<UUserWidget> AnnouncementClass;

	TObjectPtr<class UAnnouncement> Announcement;
	void AddAnnouncement();

	void AddElimAnnouncement(const FString& Attacker, const FString& Victim);

	FORCEINLINE void SetHUDPackage(const FHUDPackage& Package) { HUDPackage = Package; }

protected:
	virtual void BeginPlay() override;

private:
	TObjectPtr<APlayerController> OwningPlayer;

	FHUDPackage HUDPackage;

	void DrawCrosshair(UTexture2D* Texture, const FVector2D& ViewportCenter,
		const FVector2D& Spread, FLinearColor CrosshairColor);

	UPROPERTY(EditAnywhere) float CrosshairSpreadMax{ 16.0f };

	UPROPERTY(EditAnywhere) TSubclassOf<class UElimAnnouncement> ElimAnnouncementClass;
	UPROPERTY(EditAnywhere) float ElimAnnouncementTime{ 2.5f };

	UFUNCTION()
	void ElimAnnouncementTimerFinished(class UElimAnnouncement* MsgToRemove);

	UPROPERTY()
	TArray<TObjectPtr<UElimAnnouncement>> ElimMessages;
};
