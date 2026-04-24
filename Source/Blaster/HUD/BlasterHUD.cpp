// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterHUD.h"

#include "Announcement.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "CharacterOverlay.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "ElimAnnouncement.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY(LogBlasterHUD);

void ABlasterHUD::BeginPlay()
{
	Super::BeginPlay();
}

void ABlasterHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}

	FVector2D ViewportSize;
	GEngine->GameViewport->GetViewportSize(ViewportSize);
	const FVector2D ViewportCenter(ViewportSize.X * 0.5f, ViewportSize.Y * 0.5f);

	const float SpreadScaled = CrosshairSpreadMax * HUDPackage.CrosshairSpread;

	if (IsValid(HUDPackage.CrosshairsCenter)) DrawCrosshair(HUDPackage.CrosshairsCenter, ViewportCenter, FVector2D(0.0f, 0.0f),            HUDPackage.CrosshairsColor);
	if (IsValid(HUDPackage.CrosshairsLeft))   DrawCrosshair(HUDPackage.CrosshairsLeft,   ViewportCenter, FVector2D(-SpreadScaled, 0.0f),   HUDPackage.CrosshairsColor);
	if (IsValid(HUDPackage.CrosshairsRight))  DrawCrosshair(HUDPackage.CrosshairsRight,  ViewportCenter, FVector2D(SpreadScaled, 0.0f),    HUDPackage.CrosshairsColor);
	if (IsValid(HUDPackage.CrosshairsTop))    DrawCrosshair(HUDPackage.CrosshairsTop,    ViewportCenter, FVector2D(0.0f, -SpreadScaled),   HUDPackage.CrosshairsColor);
	if (IsValid(HUDPackage.CrosshairsBottom)) DrawCrosshair(HUDPackage.CrosshairsBottom, ViewportCenter, FVector2D(0.0f, SpreadScaled),    HUDPackage.CrosshairsColor);
}

void ABlasterHUD::DrawCrosshair(UTexture2D* Texture, const FVector2D& ViewportCenter,
	const FVector2D& Spread, FLinearColor CrosshairColor)
{
	if (!IsValid(Texture)) return;

	const float TextureWidth  = Texture->GetSizeX();
	const float TextureHeight = Texture->GetSizeY();
	const FVector2D TextureDrawPoint(
		ViewportCenter.X - TextureWidth  * 0.5f + Spread.X,
		ViewportCenter.Y - TextureHeight * 0.5f + Spread.Y);

	DrawTexture(Texture, TextureDrawPoint.X, TextureDrawPoint.Y,
		TextureWidth, TextureHeight, 0.0f, 0.0f, 1.0f, 1.0f, CrosshairColor);
}

void ABlasterHUD::AddCharacterOverlay()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!IsValid(PlayerController) || !IsValid(CharacterOverlayClass))
	{
		UE_LOG(LogBlasterHUD, Warning, TEXT("AddCharacterOverlay: Missing PlayerController or CharacterOverlayClass."));
		return;
	}

	CharacterOverlay = CreateWidget<UCharacterOverlay>(PlayerController, CharacterOverlayClass);
	if (IsValid(CharacterOverlay))
	{
		CharacterOverlay->AddToViewport();
	}
}

void ABlasterHUD::AddAnnouncement()
{
	APlayerController* PlayerController = GetOwningPlayerController();
	if (!IsValid(PlayerController) || !IsValid(AnnouncementClass))
	{
		UE_LOG(LogBlasterHUD, Warning, TEXT("AddAnnouncement: Missing PlayerController or AnnouncementClass."));
		return;
	}

	Announcement = CreateWidget<UAnnouncement>(PlayerController, AnnouncementClass);
	if (IsValid(Announcement))
	{
		Announcement->AddToViewport();
	}
}

void ABlasterHUD::AddElimAnnouncement(const FString& Attacker, const FString& Victim)
{
	if (!IsValid(ElimAnnouncementClass))
	{
		UE_LOG(LogBlasterHUD, Warning, TEXT("AddElimAnnouncement: ElimAnnouncementClass not set."));
		return;
	}

	OwningPlayer = OwningPlayer == nullptr ? GetOwningPlayerController() : OwningPlayer;
	if (!IsValid(OwningPlayer))
	{
		return;
	}

	UElimAnnouncement* ElimAnnouncementWidget = CreateWidget<UElimAnnouncement>(OwningPlayer, ElimAnnouncementClass);
	if (!IsValid(ElimAnnouncementWidget))
	{
		return;
	}

	ElimAnnouncementWidget->SetElimAnnouncementText(Attacker, Victim);
	ElimAnnouncementWidget->AddToViewport();

	// Shift existing messages upward to make room for the new one.
	for (TObjectPtr<UElimAnnouncement> Msg : ElimMessages)
	{
		if (!IsValid(Msg) || !IsValid(Msg->AnnouncementBox))
		{
			continue;
		}

		UCanvasPanelSlot* CanvasSlot = UWidgetLayoutLibrary::SlotAsCanvasSlot(Msg->AnnouncementBox);
		if (IsValid(CanvasSlot))
		{
			const FVector2D Position    = CanvasSlot->GetPosition();
			const FVector2D NewPosition(Position.X, Position.Y - CanvasSlot->GetSize().Y);
			CanvasSlot->SetPosition(NewPosition);
		}
	}

	ElimMessages.Add(ElimAnnouncementWidget);

	FTimerHandle ElimMsgTimer;
	FTimerDelegate ElimMsgDelegate;
	ElimMsgDelegate.BindUFunction(this, FName("ElimAnnouncementTimerFinished"), ElimAnnouncementWidget);
	GetWorldTimerManager().SetTimer(ElimMsgTimer, ElimMsgDelegate, ElimAnnouncementTime, false);
}

void ABlasterHUD::ElimAnnouncementTimerFinished(UElimAnnouncement* MsgToRemove)
{
	if (IsValid(MsgToRemove))
	{
		MsgToRemove->RemoveFromParent();
	}
}
