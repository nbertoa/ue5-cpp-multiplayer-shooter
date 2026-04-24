// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "../BlasterTypes/CombatState.h"
#include "../HUD/BlasterHUD.h"
#include "../Weapon/WeaponTypes.h"
#include "Components/ActorComponent.h"

#include "CombatComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogCombat, Log, All);

/**
 * UCombatComponent
 *
 * Handles all combat logic for ABlasterCharacter:
 *   - Weapon equipping, swapping, and dropping
 *   - Firing (projectile, hit-scan, shotgun) with client-side prediction
 *   - Reloading with per-weapon montage sections
 *   - Grenade throwing
 *   - Crosshair spread calculation and FOV interpolation during ADS
 *   - Carried ammo tracking per weapon type
 *
 * Fire validation uses WithValidation to detect fire-rate cheating.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BLASTER_API UCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	friend class ABlasterCharacter;

	UCombatComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void EquipWeapon(class AWeapon* WeaponToEquip);
	void SwapWeapons();
	void Reload();

	UFUNCTION(BlueprintCallable)
	void FinishReloading();

	UFUNCTION(BlueprintCallable)
	void FinishSwap();

	UFUNCTION(BlueprintCallable)
	void FinishSwapAttachWeapons();

	void FireButtonPressed(bool bPressed);

	UFUNCTION(BlueprintCallable)
	void ShotgunShellReload();

	void JumpToShotgunEnd();

	UFUNCTION(BlueprintCallable)
	void ThrowGrenadeFinished();

	UFUNCTION(BlueprintCallable)
	void LaunchGrenade();

	UFUNCTION(Server, Reliable)
	void ServerLaunchGrenade(const FVector_NetQuantize& Target);

	void PickupAmmo(EWeaponType WeaponType, int32 AmmoAmount);

	/** True while a locally-initiated reload is in progress (before server confirms). */
	bool bLocallyReloading{ false };

	FORCEINLINE int32 GetGrenades() const { return Grenades; }
	bool ShouldSwapWeapons();

protected:
	virtual void BeginPlay() override;

	void SetAiming(bool bIsAiming);

	UFUNCTION(Server, Reliable)
	void ServerSetAiming(bool bIsAiming);

	UFUNCTION()
	void OnRep_EquippedWeapon();

	UFUNCTION()
	void OnRep_SecondaryWeapon();

	void Fire();
	void FireProjectileWeapon();
	void FireHitScanWeapon();
	void FireShotgun();
	void LocalFire(const FVector_NetQuantize& TraceHitTarget);
	void ShotgunLocalFire(const TArray<FVector_NetQuantize>& TraceHitTargets);

	/**
	 * Server RPC with validation. The Validate function checks that the fire delay
	 * matches the server's record to detect fire-rate manipulation.
	 */
	UFUNCTION(Server, Reliable, WithValidation)
	void ServerFire(const FVector_NetQuantize& TraceHitTarget, float FireDelay);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastFire(const FVector_NetQuantize& TraceHitTarget);

	UFUNCTION(Server, Reliable, WithValidation)
	void ServerShotgunFire(const TArray<FVector_NetQuantize>& TraceHitTargets, float FireDelay);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastShotgunFire(const TArray<FVector_NetQuantize>& TraceHitTargets);

	void TraceUnderCrosshairs(FHitResult& TraceHitResult);
	void SetHUDCrosshairs(float DeltaTime);

	UFUNCTION(Server, Reliable)
	void ServerReload();

	void HandleReload();
	int32 AmountToReload();

	void ThrowGrenade();

	UFUNCTION(Server, Reliable)
	void ServerThrowGrenade();

	UPROPERTY(EditAnywhere)
	TSubclassOf<class AProjectile> GrenadeClass;

	void DropEquippedWeapon();
	void AttachActorToRightHand(AActor* ActorToAttach);
	void AttachActorToLeftHand(AActor* ActorToAttach);
	void AttachActorToBackpack(AActor* ActorToAttach);
	void UpdateCarriedAmmo();
	void PlayEquipWeaponSound(AWeapon* WeaponToEquip);
	void ReloadEmptyWeapon();
	void ShowAttachedGrenade(bool bShowGrenade);
	void EquipPrimaryWeapon(AWeapon* WeaponToEquip);
	void EquipSecondaryWeapon(AWeapon* WeaponToEquip);

private:
	/** Lazily resolved in PostInitializeComponents and cached. */
	TObjectPtr<class ABlasterCharacter>        Character;
	TObjectPtr<class ABlasterPlayerController> Controller;
	TObjectPtr<class ABlasterHUD>              HUD;

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon)
	TObjectPtr<AWeapon> EquippedWeapon;

	UPROPERTY(ReplicatedUsing = OnRep_SecondaryWeapon)
	TObjectPtr<AWeapon> SecondaryWeapon;

	/**
	 * Replicated with OnRep so simulated proxies can update walk speed immediately.
	 * On the locally controlled client we also cache bAimButtonPressed so OnRep_Aiming
	 * can restore the correct value if the server corrects it.
	 */
	UPROPERTY(ReplicatedUsing = OnRep_Aiming)
	bool bAiming{ false };

	bool bAimButtonPressed{ false };

	UFUNCTION()
	void OnRep_Aiming();

	UPROPERTY(EditAnywhere)
	float BaseWalkSpeed{ 0.0f };

	UPROPERTY(EditAnywhere)
	float AimWalkSpeed{ 0.0f };

	bool bFireButtonPressed{ false };

	//~ Crosshair spread factors — each drives a component of the final spread value

	float CrosshairVelocityFactor{ 0.0f };
	float CrosshairInAirFactor{ 0.0f };
	float CrosshairAimFactor{ 0.0f };
	float CrosshairShootingFactor{ 0.0f };

	FVector HitTarget{ 0.0f, 0.0f, 0.0f };
	FHUDPackage HUDPackage;

	//~ FOV / ADS

	float DefaultFOV{ 0.0f };

	UPROPERTY(EditAnywhere, Category = Combat)
	float ZoomedFOV{ 30.0f };

	float CurrentFOV{ 0.0f };

	UPROPERTY(EditAnywhere, Category = Combat)
	float ZoomInterpSpeed{ 20.0f };

	void InterpFOV(float DeltaTime);

	//~ Automatic fire

	FTimerHandle FireTimer;
	bool bCanFire{ true };

	void StartFireTimer();
	void FireTimerFinished();
	bool CanFire();

	/** Carried ammo for the currently-equipped weapon type (replicated owner-only). */
	UPROPERTY(ReplicatedUsing = OnRep_CarriedAmmo)
	int32 CarriedAmmo{ 0 };

	UFUNCTION()
	void OnRep_CarriedAmmo();

	TMap<EWeaponType, int32> CarriedAmmoMap;

	UPROPERTY(EditAnywhere) int32 MaxCarriedAmmo{ 500 };
	UPROPERTY(EditAnywhere) int32 StartingARAmmo{ 30 };
	UPROPERTY(EditAnywhere) int32 StartingRocketAmmo{ 0 };
	UPROPERTY(EditAnywhere) int32 StartingPistolAmmo{ 0 };
	UPROPERTY(EditAnywhere) int32 StartingSMGAmmo{ 0 };
	UPROPERTY(EditAnywhere) int32 StartingShotgunAmmo{ 0 };
	UPROPERTY(EditAnywhere) int32 StartingSniperAmmo{ 0 };
	UPROPERTY(EditAnywhere) int32 StartingGrenadeLauncherAmmo{ 0 };

	void InitializeCarriedAmmo();

	UPROPERTY(ReplicatedUsing = OnRep_CombatState)
	ECombatState CombatState{ ECombatState::ECS_Unoccupied };

	UFUNCTION()
	void OnRep_CombatState();

	void UpdateAmmoValues();
	void UpdateShotgunAmmoValues();

	UPROPERTY(ReplicatedUsing = OnRep_Grenades)
	int32 Grenades{ 4 };

	UFUNCTION()
	void OnRep_Grenades();

	UPROPERTY(EditAnywhere)
	int32 MaxGrenades{ 4 };

	void UpdateHUDGrenades();
};
