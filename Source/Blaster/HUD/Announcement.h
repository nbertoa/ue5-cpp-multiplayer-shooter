// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Announcement.generated.h"

/**
 * UAnnouncement
 *
 * Full-screen overlay shown during WaitingToStart (warmup countdown)
 * and Cooldown (winner announcement) phases. Hidden during InProgress.
 */
UCLASS()
class BLASTER_API UAnnouncement : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Displays the warmup or cooldown countdown timer. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<class UTextBlock> WarmupTime;

	/** Main announcement line (e.g. "New match starts in:"). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> AnnouncementText;

	/** Secondary info line (e.g. winner name or tie list). */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> InfoText;
};
