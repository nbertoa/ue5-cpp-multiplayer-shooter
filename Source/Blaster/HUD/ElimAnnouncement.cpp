// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ElimAnnouncement.cpp

#include "ElimAnnouncement.h"
#include "Components/TextBlock.h"

void UElimAnnouncement::SetElimAnnouncementText(const FString& AttackerName, const FString& VictimName)
{
	check(AnnouncementText);
	const FString Text = FString::Printf(TEXT("%s elimmed %s!"), *AttackerName, *VictimName);
	AnnouncementText->SetText(FText::FromString(Text));
}
