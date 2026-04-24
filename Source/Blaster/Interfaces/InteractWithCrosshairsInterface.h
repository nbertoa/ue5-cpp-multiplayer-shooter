// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "InteractWithCrosshairsInterface.generated.h"

UINTERFACE(MinimalAPI)
class UInteractWithCrosshairsInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * IInteractWithCrosshairsInterface
 *
 * Marker interface implemented by any actor that should cause the crosshair
 * to turn red when traced by UCombatComponent::TraceUnderCrosshairs.
 * Typically implemented by ABlasterCharacter.
 */
class BLASTER_API IInteractWithCrosshairsInterface
{
	GENERATED_BODY()
};
