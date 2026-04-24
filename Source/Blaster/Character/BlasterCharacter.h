// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "../BlasterTypes/CombatState.h"
#include "../BlasterTypes/TurningInPlace.h"
#include "../Interfaces/InteractWithCrosshairsInterface.h"
#include "Components/TimelineComponent.h"
#include "GameFramework/Character.h"

#include "BlasterCharacter.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterCharacter, Log, All);

/** Fired (locally) when the character confirms it has left the game session. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLeftGame);

/**
 * ABlasterCharacter
 *
 * Central player pawn. Owns three actor components:
 *   - UCombatComponent   — weapon equipping, firing, reloading, grenade throwing.
 *   - UBuffComponent     — temporary stat boosts (speed, jump, heal, shield).
 *   - ULagCompensationComponent — server-side rewind infrastructure.
 *
 * Replication strategy:
 *   - Health and Shield replicate to all clients (OnRep updates the HUD).
 *   - OverlappingWeapon replicates only to the owner (COND_OwnerOnly).
 *   - bDisableGameplay replicates to all (eliminates input on all proxies).
 */
UCLASS()
class BLASTER_API ABlasterCharacter : public ACharacter, public IInteractWithCrosshairsInterface
{
	GENERATED_BODY()

public:
	ABlasterCharacter();

	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitializeComponents() override;

	//~ Montage playback

	void PlayFireMontage(bool bAiming);
	void PlayReloadMontage();
	void PlayElimMontage();
	void PlayThrowGrenadeMontage();
	void PlaySwapMontage();

	virtual void OnRep_ReplicatedMovement() override;

	/** Begins the elimination sequence (drops weapons, starts dissolve, sets timer for respawn). */
	void Elim(bool bPlayerLeftGame);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastElim(bool bPlayerLeftGame);

	virtual void Destroyed() override;

	/** Replicated flag — when true all input is ignored (set during elimination / cooldown). */
	UPROPERTY(Replicated)
	bool bDisableGameplay{ false };

	/** Implemented in Blueprint to show/hide the sniper scope overlay. */
	UFUNCTION(BlueprintImplementableEvent)
	void ShowSniperScopeWidget(bool bShowScope);

	void UpdateHUDHealth();
	void UpdateHUDShield();
	void UpdateHUDAmmo();

	/** Spawns DefaultWeaponClass and equips it if we are on the server and alive. */
	void SpawDefaultWeapon();

	/** All hit-box components mapped by bone name — used by ULagCompensationComponent. */
	UPROPERTY()
	TMap<FName, TObjectPtr<class UBoxComponent>> HitCollisionBoxes;

	/** Set to true by the swap animation notify so FABRIK IK knows the swap is done. */
	bool bFinishedSwapping{ false };

	UFUNCTION(Server, Reliable)
	void ServerLeaveGame();

	/** Broadcast locally once the character has fully left the game. */
	FOnLeftGame OnLeftGame;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastGainedTheLead();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastLostTheLead();

	void SetOverlappingWeapon(class AWeapon* Weapon);
	bool IsWeaponEquipped();
	bool IsAiming();

	FORCEINLINE float         GetAO_Yaw()         const { return AO_Yaw;                  }
	FORCEINLINE float         GetAO_Pitch()        const { return AO_Pitch;                }
	FORCEINLINE ETurningInPlace GetTurningInPlace() const { return TurningInPlace;         }
	FORCEINLINE bool          ShouldRotateRootBone() const { return bRotateRootBone;       }
	FORCEINLINE bool          IsElimmed()          const { return bElimmed;                }
	FORCEINLINE float         GetHealth()          const { return Health;                  }
	FORCEINLINE void          SetHealth(float Amount)    { Health = Amount;                }
	FORCEINLINE float         GetMaxHealth()       const { return MaxHealth;               }
	FORCEINLINE float         GetShield()          const { return Shield;                  }
	FORCEINLINE void          SetShield(float Amount)    { Shield = Amount;                }
	FORCEINLINE float         GetMaxShield()       const { return MaxShield;               }
	FORCEINLINE bool          GetDisableGameplay() const { return bDisableGameplay;        }
	FORCEINLINE class UCameraComponent*             GetFollowCamera()    const { return FollowCamera;    }
	FORCEINLINE class UCombatComponent*             GetCombat()          const { return Combat;          }
	FORCEINLINE class UBuffComponent*               GetBuff()            const { return Buff;            }
	FORCEINLINE class ULagCompensationComponent*    GetLagCompensation() const { return LagCompensation; }
	FORCEINLINE UAnimMontage*                       GetReloadMontage()   const { return ReloadMontage;   }
	FORCEINLINE UStaticMeshComponent*               GetAttachedGrenade() const { return AttachedGrenade; }

	class AWeapon* GetEquippedWeapon();
	FVector GetHitTarget() const;
	ECombatState GetCombatState() const;
	bool IsLocallyReloading();

protected:
	virtual void BeginPlay() override;

	//~ Input handlers

	void MoveForward(float Value);
	void MoveRight(float Value);
	void Turn(float Value);
	void LookUp(float Value);
	void EquipButtonPressed();
	void CrouchButtonPressed();
	void ReloadButtonPressed();
	void AimButtonPressed();
	void AimButtonReleased();
	void FireButtonPressed();
	void FireButtonReleased();
	void GrenadeButtonPressed();
	virtual void Jump() override;

	//~ Aim offset & proxy turn logic

	void AimOffset(float DeltaTime);
	void CalculateAO_Pitch();
	void SimProxiesTurn();
	void RotateInPlace(float DeltaTime);
	void TurnInPlace(float DeltaTime);
	void HideCameraIfCharacterClose();

	void PlayHitReactMontage();

	void DropOrDestroyWeapon(AWeapon* Weapon);
	void DropOrDestroyWeapons();
	void OnPlayerStateInitialized();

	/** Bound to OnTakeAnyDamage on the server — applies shield absorption then health damage. */
	UFUNCTION()
	void ReceiveDamage(
		AActor* DamagedActor,
		float Damage,
		const UDamageType* DamageType,
		class AController* InstigatorController,
		AActor* DamageCauser);

	/** Polls each Tick for HUD/PlayerState readiness so we can initialise after they replicate. */
	void PollInit();

	//~ Hit boxes for server-side rewind — one UBoxComponent per major skeletal bone

	UPROPERTY(EditAnywhere) TObjectPtr<class UBoxComponent> head;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> pelvis;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> spine_02;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> spine_03;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> upperarm_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> upperarm_r;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> lowerarm_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> lowerarm_r;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> hand_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> hand_r;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> backpack;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> blanket;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> thigh_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> thigh_r;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> calf_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> calf_r;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> foot_l;
	UPROPERTY(EditAnywhere) TObjectPtr<UBoxComponent> foot_r;

private:
	//~ Camera

	UPROPERTY(VisibleAnywhere, Category = Camera)
	TObjectPtr<class USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = Camera)
	TObjectPtr<class UCameraComponent> FollowCamera;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UWidgetComponent> OverheadWidget;

	/** Replicated only to the owner — avoids unnecessary bandwidth for other clients. */
	UPROPERTY(ReplicatedUsing = OnRep_OverlappingWeapon)
	TObjectPtr<class AWeapon> OverlappingWeapon;

	UFUNCTION()
	void OnRep_OverlappingWeapon(AWeapon* LastWeapon);

	//~ Components

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, meta = (AllowPrivateAccess = "true"))
	TObjectPtr<class UCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class UBuffComponent> Buff;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<class ULagCompensationComponent> LagCompensation;

	UFUNCTION(Server, Reliable)
	void ServerEquipButtonPressed();

	//~ Aim offset state

	float AO_Yaw{ 0.0f };
	float InterpAO_Yaw{ 0.0f };
	float AO_Pitch{ 0.0f };
	FRotator StartingAimRotation{ 0.0f, 0.0f, 0.0f };
	ETurningInPlace TurningInPlace;

	//~ Animation montages

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> FireWeaponMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> ReloadMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> HitReactMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> ElimMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> ThrowGrenadeMontage;

	UPROPERTY(EditAnywhere, Category = Combat)
	TObjectPtr<UAnimMontage> SwapMontage;

	UPROPERTY(EditAnywhere)
	float CameraThreshold{ 200.0f };

	//~ Simulated proxy turn tracking

	bool     bRotateRootBone{ false };
	float    TurnThreshold{ 0.5f };
	FRotator ProxyRotationLastFrame{ 0.0f, 0.0f, 0.0f };
	FRotator ProxyRotation{ 0.0f, 0.0f, 0.0f };
	float    ProxyYaw{ 0.0f };
	float    TimeSinceLastMovementReplication{ 0.0f };
	float    CalculateSpeed();

	//~ Health

	UPROPERTY(EditAnywhere, Category = "Player Stats")
	float MaxHealth{ 100.0f };

	UPROPERTY(ReplicatedUsing = OnRep_Health, VisibleAnywhere, Category = "Player Stats")
	float Health{ 100.0f };

	UFUNCTION()
	void OnRep_Health(float LastHealth);

	//~ Shield

	UPROPERTY(EditAnywhere, Category = "Player Stats")
	float MaxShield{ 100.0f };

	UPROPERTY(ReplicatedUsing = OnRep_Shield, EditAnywhere, Category = "Player Stats")
	float Shield{ 0.0f };

	UFUNCTION()
	void OnRep_Shield(float LastShield);

	/** Lazily resolved — cache avoids repeated Controller casts. */
	TObjectPtr<class ABlasterPlayerController> BlasterPlayerController;

	bool bElimmed{ false };

	FTimerHandle ElimTimer;

	UPROPERTY(EditDefaultsOnly)
	float ElimDelay{ 3.0f };

	void ElimTimerFinished();
	bool bLeftGame{ false };

	//~ Dissolve effect

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UTimelineComponent> DissolveTimeline;

	FOnTimelineFloat DissolveTrack;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UCurveFloat> DissolveCurve;

	UFUNCTION()
	void UpdateDissolveMaterial(float DissolveValue);

	void StartDissolve();

	UPROPERTY(VisibleAnywhere, Category = Elim)
	TObjectPtr<UMaterialInstanceDynamic> DynamicDissolveMaterialInstance;

	UPROPERTY(VisibleAnywhere, Category = Elim)
	TObjectPtr<UMaterialInstance> DissolveMaterialInstance;

	UPROPERTY(EditAnywhere, Category = Elim)
	TObjectPtr<UMaterialInstance> OriginalMaterial;

	//~ Elimination VFX

	UPROPERTY(EditAnywhere)
	TObjectPtr<UParticleSystem> ElimBotEffect;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UParticleSystemComponent> ElimBotComponent;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class USoundCue> ElimBotSound;

	TObjectPtr<class ABlasterPlayerState> BlasterPlayerState;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UNiagaraSystem> CrownSystem;

	TObjectPtr<class UNiagaraComponent> CrownComponent;

	//~ Grenade mesh (attached to character hand socket)

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> AttachedGrenade;

	//~ Default weapon

	UPROPERTY(EditAnywhere)
	TSubclassOf<AWeapon> DefaultWeaponClass;

	TObjectPtr<class ABlasterGameMode> BlasterGameMode;
};
