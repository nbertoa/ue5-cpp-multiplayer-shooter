// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

/**
 * ETurningInPlace
 *
 * Represents the in-place turn direction of ABlasterCharacter when standing still.
 * Drives the TurnLeft / TurnRight animation slots in the Animation Blueprint
 * and controls root-bone rotation blending.
 */
UENUM(BlueprintType)
enum class ETurningInPlace : uint8
{
	ETIP_Left       UMETA(DisplayName = "Turning Left"),
	ETIP_Right      UMETA(DisplayName = "Turning Right"),
	ETIP_NotTurning UMETA(DisplayName = "Not Turning"),
	ETIP_MAX        UMETA(DisplayName = "DefaultMAX")
};
