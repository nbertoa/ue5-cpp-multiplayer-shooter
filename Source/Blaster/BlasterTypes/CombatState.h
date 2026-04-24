// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

/**
 * ECombatState
 *
 * Tracks what the character's combat system is currently doing.
 * Used by UCombatComponent and UBlasterAnimInstance to gate actions
 * (e.g. firing is blocked while reloading, FABRIK is suppressed during throws).
 */
UENUM(BlueprintType)
enum class ECombatState : uint8
{
	/** No action in progress — firing, reloading, and swapping are all available. */
	ECS_Unoccupied      UMETA(DisplayName = "Unoccupied"),

	/** Reload montage is playing — only shotgun mid-reload fire is permitted. */
	ECS_Reloading       UMETA(DisplayName = "Reloading"),

	/** Grenade throw montage is playing — all other combat actions blocked. */
	ECS_ThrowingGrenade UMETA(DisplayName = "Throwing Grenade"),

	/** Weapon swap montage is playing — all other combat actions blocked. */
	ECS_SwappingWeapons UMETA(DisplayName = "Swapping Weapons"),

	ECS_MAX             UMETA(DisplayName = "DefaultMAX")
};
