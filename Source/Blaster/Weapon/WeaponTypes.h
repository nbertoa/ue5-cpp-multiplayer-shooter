// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

/** Maximum line trace length for all hitscan and scatter weapons. */
#define TRACE_LENGTH 80000.0f

/** Custom depth stencil values — must match the post-process material setup. */
#define CUSTOM_DEPTH_PURPLE 250
#define CUSTOM_DEPTH_BLUE   251
#define CUSTOM_DEPTH_TAN    252

/**
 * EWeaponType
 *
 * Identifies the category of a weapon for ammo tracking, reload montage
 * section selection, and SMG cloth-physics special-casing.
 */
UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	EWT_AssaultRifle    UMETA(DisplayName = "Assault Rifle"),
	EWT_RocketLauncher  UMETA(DisplayName = "Rocket Launcher"),
	EWT_Pistol          UMETA(DisplayName = "Pistol"),
	EWT_SubmachineGun   UMETA(DisplayName = "Submachine Gun"),
	EWT_Shotgun         UMETA(DisplayName = "Shotgun"),
	EWT_SniperRifle     UMETA(DisplayName = "Sniper Rifle"),
	EWT_GrenadeLauncher UMETA(DisplayName = "Grenade Launcher"),

	EWT_MAX             UMETA(DisplayName = "DefaultMAX")
};
