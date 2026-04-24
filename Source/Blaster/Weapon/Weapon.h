// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WeaponTypes.h"

#include "Weapon.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogWeapon, Log, All);

/** Lifecycle state of a weapon in the world. */
UENUM(BlueprintType)
enum class EWeaponState : uint8
{
	EWS_Initial          UMETA(DisplayName = "Initial State"),
	EWS_Equipped         UMETA(DisplayName = "Equipped"),
	EWS_EquippedSecondary UMETA(DisplayName = "Equipped Secondary"),
	EWS_Dropped          UMETA(DisplayName = "Dropped"),
	EWS_MAX              UMETA(DisplayName = "DefaultMAX")
};

/** Determines which firing path (hit-scan, projectile, or shotgun scatter) is used. */
UENUM(BlueprintType)
enum class EFireType : uint8
{
	EFT_HitScan   UMETA(DisplayName = "Hit Scan Weapon"),
	EFT_Projectile UMETA(DisplayName = "Projectile Weapon"),
	EFT_Shotgun   UMETA(DisplayName = "Shotgun Weapon"),
	EFT_MAX       UMETA(DisplayName = "DefaultMAX")
};

/**
 * AWeapon
 *
 * Base class for all weapons. Handles state replication, ammo management with
 * client-side prediction, sphere-overlap pickup detection, and scatter tracing.
 * Subclasses specialise the Fire() method for hit-scan, projectile, and shotgun paths.
 */
UCLASS()
class BLASTER_API AWeapon : public AActor
{
	GENERATED_BODY()

public:
	AWeapon();

	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_Owner() override;

	void SetHUDAmmo();
	void ShowPickupWidget(bool bShowWidget);
	virtual void Fire(const FVector& HitTarget);
	void Dropped();
	void AddAmmo(int32 AmmoToAdd);

	/** Returns a scatter-adjusted end point for non-shotgun weapons that use spread. */
	FVector TraceEndWithScatter(const FVector& HitTarget);

	void EnableCustomDepth(bool bEnable);

	//~ Crosshair textures — configured per weapon in the editor

	UPROPERTY(EditAnywhere, Category = Crosshairs)
	TObjectPtr<class UTexture2D> CrosshairsCenter;

	UPROPERTY(EditAnywhere, Category = Crosshairs)
	TObjectPtr<UTexture2D> CrosshairsLeft;

	UPROPERTY(EditAnywhere, Category = Crosshairs)
	TObjectPtr<UTexture2D> CrosshairsRight;

	UPROPERTY(EditAnywhere, Category = Crosshairs)
	TObjectPtr<UTexture2D> CrosshairsTop;

	UPROPERTY(EditAnywhere, Category = Crosshairs)
	TObjectPtr<UTexture2D> CrosshairsBottom;

	//~ Zoom (ADS)

	UPROPERTY(EditAnywhere)
	float ZoomedFOV{ 30.0f };

	UPROPERTY(EditAnywhere)
	float ZoomInterpSpeed{ 20.0f };

	//~ Automatic fire

	UPROPERTY(EditAnywhere, Category = Combat)
	float FireDelay{ 0.15f };

	UPROPERTY(EditAnywhere, Category = Combat)
	bool bAutomatic{ true };

	UPROPERTY(EditAnywhere)
	TObjectPtr<class USoundCue> EquipSound;

	/** When true the weapon actor is destroyed on drop rather than made pickupable. */
	bool bDestroyWeapon{ false };

	UPROPERTY(EditAnywhere)
	EFireType FireType;

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	bool bUseScatter{ false };

protected:
	virtual void BeginPlay() override;
	virtual void OnWeaponStateSet();
	virtual void OnEquipped();
	virtual void OnDropped();
	virtual void OnEquippedSecondary();

	UFUNCTION()
	virtual void OnSphereOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	UFUNCTION()
	void OnSphereEndOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex);

	//~ Scatter parameters

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float DistanceToSphere{ 800.0f };

	UPROPERTY(EditAnywhere, Category = "Weapon Scatter")
	float SphereRadius{ 75.0f };

	UPROPERTY(EditAnywhere)
	float Damage{ 20.0f };

	UPROPERTY(EditAnywhere)
	float HeadShotDamage{ 40.0f };

	/**
	 * Replicated only to the owning client so it can toggle SSR on ping spikes
	 * without broadcasting the flag to all clients.
	 */
	UPROPERTY(Replicated, EditAnywhere)
	bool bUseServerSideRewind{ false };

	/** Cached owner references — lazily resolved to avoid frequent casts in Tick. */
	TObjectPtr<class ABlasterCharacter>        BlasterOwnerCharacter;
	TObjectPtr<class ABlasterPlayerController> BlasterOwnerController;

	UFUNCTION()
	void OnPingTooHigh(bool bPingTooHigh);

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	TObjectPtr<USkeletalMeshComponent> WeaponMesh;

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	TObjectPtr<class USphereComponent> AreaSphere;

	/** Replication notify triggers OnWeaponStateSet so clients update visuals/physics. */
	UPROPERTY(ReplicatedUsing = OnRep_WeaponState, VisibleAnywhere, Category = "Weapon Properties")
	EWeaponState WeaponState;

	UFUNCTION()
	void OnRep_WeaponState();

	UPROPERTY(VisibleAnywhere, Category = "Weapon Properties")
	TObjectPtr<class UWidgetComponent> PickupWidget;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	TObjectPtr<class UAnimationAsset> FireAnimation;

	UPROPERTY(EditAnywhere)
	TSubclassOf<class ACasing> CasingClass;

	UPROPERTY(EditAnywhere)
	int32 Ammo{ 0 };

	/**
	 * Client RPC that reconciles ammo after the server authorises a shot.
	 * The Sequence counter tracks in-flight unprocessed requests so the client
	 * can apply them on top of the server value without double-subtracting.
	 */
	UFUNCTION(Client, Reliable)
	void ClientUpdateAmmo(int32 ServerAmmo);

	UFUNCTION(Client, Reliable)
	void ClientAddAmmo(int32 AmmoToAdd);

	void SpendRound();

	UPROPERTY(EditAnywhere)
	int32 MagCapacity{ 0 };

	/** Number of unprocessed server requests; incremented in SpendRound, decremented in ClientUpdateAmmo. */
	int32 Sequence{ 0 };

	UPROPERTY(EditAnywhere)
	EWeaponType WeaponType;

public:
	void SetWeaponState(EWeaponState State);

	FORCEINLINE TObjectPtr<USphereComponent>       GetAreaSphere()    const { return AreaSphere;    }
	FORCEINLINE TObjectPtr<USkeletalMeshComponent> GetWeaponMesh()    const { return WeaponMesh;    }
	FORCEINLINE TObjectPtr<UWidgetComponent>       GetPickupWidget()  const { return PickupWidget;  }
	FORCEINLINE float    GetZoomedFOV()        const { return ZoomedFOV;        }
	FORCEINLINE float    GetZoomInterpSpeed()  const { return ZoomInterpSpeed;  }
	FORCEINLINE EWeaponType GetWeaponType()    const { return WeaponType;        }
	FORCEINLINE int32    GetAmmo()             const { return Ammo;              }
	FORCEINLINE int32    GetMagCapacity()      const { return MagCapacity;       }
	FORCEINLINE float    GetDamage()           const { return Damage;            }
	FORCEINLINE float    GetHeadShotDamage()   const { return HeadShotDamage;   }

	bool IsEmpty();
	bool IsFull();
};
