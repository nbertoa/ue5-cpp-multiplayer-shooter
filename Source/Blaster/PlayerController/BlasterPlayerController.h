// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BlasterPlayerController.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogBlasterPlayerController, Log, All);

/** Broadcast when ping crosses the high-ping threshold — weapons bind to disable SSR. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FHighPingDelegate, bool, bPingTooHigh);

/**
 * ABlasterPlayerController
 *
 * Owns all HUD update logic and the client-server clock synchronization.
 * Key responsibilities:
 *   - HUD value setters (health, shield, ammo, score, grenades, timers)
 *   - Clock sync via ServerRequestServerTime / ClientReportServerTime RTT
 *   - Match state replication and phase transitions (warmup → in-progress → cooldown)
 *   - High-ping detection and SSR toggle via HighPingDelegate
 *   - Elim announcement broadcast to all controllers
 *   - ReturnToMainMenu widget management
 */
UCLASS()
class BLASTER_API ABlasterPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	void SetHUDHealth(float Health, float MaxHealth);
	void SetHUDShield(float Shield, float MaxShield);
	void SetHUDScore(float Score);
	void SetHUDDefeats(int32 Defeats);
	void SetHUDWeaponAmmo(int32 Ammo);
	void SetHUDCarriedAmmo(int32 Ammo);
	void SetHUDMatchCountdown(float CountdownTime);
	void SetHUDAnnouncementCountdown(float CountdownTime);
	void SetHUDGrenades(int32 Grenades);

	virtual void OnPossess(APawn* InPawn) override;
	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Returns the server world clock time, corrected for round-trip latency. */
	virtual float GetServerTime();

	/** Initiates clock sync as early as possible after the controller is received. */
	virtual void ReceivedPlayer() override;

	void OnMatchStateSet(const FName& State);
	void HandleMatchHasStarted();
	void HandleCooldown();

	/** Cached single-trip time (half RTT) used by SSR score requests. */
	float SingleTripTime{ 0.0f };

	FHighPingDelegate HighPingDelegate;

	void BroadcastElim(APlayerState* Attacker, APlayerState* Victim);

protected:
	virtual void BeginPlay() override;
	void SetHUDTime();
	void PollInit();
	virtual void SetupInputComponent() override;

	//~ Clock synchronisation RPCs

	/** Client sends its local time; server responds with its current time. */
	UFUNCTION(Server, Reliable)
	void ServerRequestServerTime(float TimeOfClientRequest);

	/** Server replies with its time so the client can compute ClientServerDelta. */
	UFUNCTION(Client, Reliable)
	void ClientReportServerTime(float TimeOfClientRequest, float TimeServerReceivedClientRequest);

	/** Offset between client and server clocks — updated every TimeSyncFrequency seconds. */
	float ClientServerDelta{ 0.0f };

	UPROPERTY(EditAnywhere, Category = Time)
	float TimeSyncFrequency{ 5.0f };

	float TimeSyncRunningTime{ 0.0f };
	void CheckTimeSync(float DeltaTime);

	//~ Mid-game join support

	UFUNCTION(Server, Reliable)
	void ServerCheckMatchState();

	UFUNCTION(Client, Reliable)
	void ClientJoinMidgame(const FName& StateOfMatch, float Warmup, float Match, float Cooldown, float StartingTime);

	//~ High-ping warning

	void HighPingWarning();
	void StopHighPingWarning();
	void CheckPing(float DeltaTime);

	void ShowReturnToMainMenu();

	UFUNCTION(Client, Reliable)
	void ClientElimAnnouncement(APlayerState* Attacker, APlayerState* Victim);

	FString GetInfoText(const TArray<class ABlasterPlayerState*>& Players);

private:
	bool IsBlasterHUDInitialized();
	TObjectPtr<class ABlasterHUD> BlasterHUD;

	bool IsBlasterGameModeInitialized();
	TObjectPtr<class ABlasterGameMode> BlasterGameMode;

	bool IsPlayerStateInitialized();

	//~ Return to main menu

	UPROPERTY(EditAnywhere, Category = HUD)
	TSubclassOf<class UUserWidget> ReturnToMainMenuWidget;

	TObjectPtr<class UReturnToMainMenu> ReturnToMainMenu;
	bool bReturnToMainMenuOpen{ false };

	//~ Match timing state

	float LevelStartingTime{ 0.0f };
	float MatchTime{ 0.0f };
	float WarmupTime{ 0.0f };
	float CooldownTime{ 0.0f };
	uint32 CountdownInt{ 0 };

	UPROPERTY(ReplicatedUsing = OnRep_MatchState)
	FName MatchState;

	UFUNCTION()
	void OnRep_MatchState();

	TObjectPtr<class UCharacterOverlay> CharacterOverlay;

	//~ HUD value cache — stored so PollInit can push them once the overlay is ready

	float HUDHealth{ 0.0f };        bool bInitializeHealth{ false };
	float HUDMaxHealth{ 0.0f };
	float HUDScore{ 0.0f };         bool bInitializeScore{ false };
	int32 HUDDefeats{ 0 };          bool bInitializeDefeats{ false };
	int32 HUDGrenades{ 0 };         bool bInitializeGrenades{ false };
	float HUDShield{ 0.0f };        bool bInitializeShield{ false };
	float HUDMaxShield{ 0.0f };
	float HUDCarriedAmmo{ 0.0f };   bool bInitializeCarriedAmmo{ false };
	float HUDWeaponAmmo{ 0.0f };    bool bInitializeWeaponAmmo{ false };

	//~ High-ping tracking

	float HighPingRunningTime{ 0.0f };

	UPROPERTY(EditAnywhere)
	float HighPingDuration{ 5.0f };

	float PingAnimationRunningTime{ 0.0f };

	UPROPERTY(EditAnywhere)
	float CheckPingFrequency{ 20.0f };

	UFUNCTION(Server, Reliable)
	void ServerReportPingStatus(bool bHighPing);

	UPROPERTY(EditAnywhere)
	float HighPingThreshold{ 50.0f };
};
