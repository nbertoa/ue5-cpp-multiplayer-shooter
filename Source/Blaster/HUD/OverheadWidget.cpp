// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: OverheadWidget.cpp

#include "OverheadWidget.h"
#include "Components/TextBlock.h"

void UOverheadWidget::SetDisplayText(const FString& TextToDisplay)
{
	check(DisplayText);
	DisplayText->SetText(FText::FromString(TextToDisplay));
}

void UOverheadWidget::ShowPlayerNetRole(APawn* InPawn)
{
	if (!IsValid(InPawn)) return;

	const ENetRole RemoteRole = InPawn->GetRemoteRole();
	FString Role;
	switch (RemoteRole)
	{
	case ENetRole::ROLE_Authority:        Role = FString("Authority");         break;
	case ENetRole::ROLE_AutonomousProxy:  Role = FString("Autonomous Proxy"); break;
	case ENetRole::ROLE_SimulatedProxy:   Role = FString("Simulated Proxy");  break;
	default:                              Role = FString("None");              break;
	}

	SetDisplayText(FString::Printf(TEXT("Remote Role: %s"), *Role));
}

void UOverheadWidget::OnLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld)
{
	RemoveFromParent();
	Super::OnLevelRemovedFromWorld(InLevel, InWorld);
}
