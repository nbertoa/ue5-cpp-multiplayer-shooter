// Copyright Nicolás Bertoa - All Rights Reserved

#include "BlasterPlayerController.h"

#include "../BlasterComponents/CombatComponent.h"
#include "../BlasterTypes/Announcement.h"
#include "../Character/BlasterCharacter.h"
#include "../GameMode/BlasterGameMode.h"
#include "../GameState/BlasterGameState.h"
#include "../HUD/Announcement.h"
#include "../HUD/BlasterHUD.h"
#include "../HUD/CharacterOverlay.h"
#include "../HUD/ReturnToMainMenu.h"
#include "../PlayerState/BlasterPlayerState.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"

DEFINE_LOG_CATEGORY(LogBlasterPlayerController);

// ─── Replication ──────────────────────────────────────────────────────────────

void ABlasterPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABlasterPlayerController, MatchState);
}

// ─── Lifecycle ────────────────────────────────────────────────────────────────

void ABlasterPlayerController::BeginPlay()
{
	Super::BeginPlay();
	BlasterHUD = Cast<ABlasterHUD>(GetHUD());
	ServerCheckMatchState();
}

void ABlasterPlayerController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	SetHUDTime();
	CheckTimeSync(DeltaTime);
	PollInit();
	CheckPing(DeltaTime);
}

void ABlasterPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(InPawn);
	if (IsValid(BlasterCharacter))
	{
		SetHUDHealth(BlasterCharacter->GetHealth(), BlasterCharacter->GetMaxHealth());
	}
}

void ABlasterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	check(InputComponent);
	InputComponent->BindAction("Quit", IE_Pressed, this, &ThisClass::ShowReturnToMainMenu);
}

// ─── Clock sync ───────────────────────────────────────────────────────────────

void ABlasterPlayerController::ReceivedPlayer()
{
	Super::ReceivedPlayer();
	if (IsLocalController())
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
	}
}

void ABlasterPlayerController::ServerRequestServerTime_Implementation(float TimeOfClientRequest)
{
	const float ServerTimeOfReceipt = GetWorld()->GetTimeSeconds();
	ClientReportServerTime(TimeOfClientRequest, ServerTimeOfReceipt);
}

void ABlasterPlayerController::ClientReportServerTime_Implementation(float TimeOfClientRequest, float TimeServerReceivedClientRequest)
{
	const float RoundTripTime   = GetWorld()->GetTimeSeconds() - TimeOfClientRequest;
	SingleTripTime              = 0.5f * RoundTripTime;
	const float CurrentServerTime = TimeServerReceivedClientRequest + SingleTripTime;
	ClientServerDelta           = CurrentServerTime - GetWorld()->GetTimeSeconds();
}

float ABlasterPlayerController::GetServerTime()
{
	return HasAuthority()
		? GetWorld()->GetTimeSeconds()
		: GetWorld()->GetTimeSeconds() + ClientServerDelta;
}

void ABlasterPlayerController::CheckTimeSync(float DeltaTime)
{
	TimeSyncRunningTime += DeltaTime;
	if (IsLocalController() && TimeSyncRunningTime > TimeSyncFrequency)
	{
		ServerRequestServerTime(GetWorld()->GetTimeSeconds());
		TimeSyncRunningTime = 0.0f;
	}
}

// ─── Match state ──────────────────────────────────────────────────────────────

void ABlasterPlayerController::ServerCheckMatchState_Implementation()
{
	ABlasterGameMode* GameMode = Cast<ABlasterGameMode>(UGameplayStatics::GetGameMode(this));
	if (!IsValid(GameMode))
	{
		UE_LOG(LogBlasterPlayerController, Warning, TEXT("ServerCheckMatchState: BlasterGameMode not found."));
		return;
	}

	WarmupTime        = GameMode->GetWarmupTime();
	MatchTime         = GameMode->GetMatchTime();
	CooldownTime      = GameMode->GetCooldownTime();
	LevelStartingTime = GameMode->GetLevelStartingTime();
	MatchState        = GameMode->GetMatchState();

	ClientJoinMidgame(MatchState, WarmupTime, MatchTime, CooldownTime, LevelStartingTime);
}

void ABlasterPlayerController::ClientJoinMidgame_Implementation(const FName& StateOfMatch,
	float Warmup, float Match, float Cooldown, float StartingTime)
{
	WarmupTime        = Warmup;
	MatchTime         = Match;
	CooldownTime      = Cooldown;
	LevelStartingTime = StartingTime;
	MatchState        = StateOfMatch;
	OnMatchStateSet(MatchState);

	if (MatchState == MatchState::WaitingToStart && IsBlasterHUDInitialized())
	{
		BlasterHUD->AddAnnouncement();
	}
}

void ABlasterPlayerController::OnMatchStateSet(const FName& State)
{
	MatchState = State;

	if (MatchState == MatchState::InProgress)
	{
		HandleMatchHasStarted();
	}
	else if (MatchState == MatchState::Cooldown)
	{
		HandleCooldown();
	}
}

void ABlasterPlayerController::OnRep_MatchState()
{
	if (MatchState == MatchState::InProgress)
	{
		HandleMatchHasStarted();
	}
	else if (MatchState == MatchState::Cooldown)
	{
		HandleCooldown();
	}
}

void ABlasterPlayerController::HandleMatchHasStarted()
{
	if (!IsBlasterHUDInitialized())
	{
		return;
	}

	if (!IsValid(BlasterHUD->CharacterOverlay))
	{
		BlasterHUD->AddCharacterOverlay();
	}

	if (IsValid(BlasterHUD->Announcement))
	{
		BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Hidden);
	}
}

void ABlasterPlayerController::HandleCooldown()
{
	if (!IsBlasterHUDInitialized())
	{
		return;
	}

	if (IsValid(BlasterHUD->CharacterOverlay))
	{
		BlasterHUD->CharacterOverlay->RemoveFromParent();
	}

	if (!IsValid(BlasterHUD->Announcement))
	{
		return;
	}

	check(BlasterHUD->Announcement->AnnouncementText);
	check(BlasterHUD->Announcement->InfoText);

	BlasterHUD->Announcement->SetVisibility(ESlateVisibility::Visible);
	BlasterHUD->Announcement->AnnouncementText->SetText(FText::FromString(Announcement::NewMatchStartsIn));

	ABlasterGameState*  BlasterGameState  = Cast<ABlasterGameState>(UGameplayStatics::GetGameState(this));
	ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();

	if (IsValid(BlasterGameState) && IsValid(BlasterPlayerState))
	{
		const FString InfoTextString = GetInfoText(BlasterGameState->TopScoringPlayers);
		BlasterHUD->Announcement->InfoText->SetText(FText::FromString(InfoTextString));
	}

	ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(GetPawn());
	if (IsValid(BlasterCharacter) && IsValid(BlasterCharacter->GetCombat()))
	{
		BlasterCharacter->bDisableGameplay = true;
		BlasterCharacter->GetCombat()->FireButtonPressed(false);
	}
}

FString ABlasterPlayerController::GetInfoText(const TArray<class ABlasterPlayerState*>& Players)
{
	ABlasterPlayerState* BlasterPlayerState = GetPlayerState<ABlasterPlayerState>();
	if (!IsValid(BlasterPlayerState))
	{
		return FString();
	}

	FString InfoTextString;
	if (Players.IsEmpty())
	{
		InfoTextString = Announcement::ThereIsNoWinner;
	}
	else if (Players.Num() == 1 && Players[0] == BlasterPlayerState)
	{
		InfoTextString = Announcement::YouAreTheWinner;
	}
	else if (Players.Num() == 1)
	{
		InfoTextString = FString::Printf(TEXT("Winner: \n%s"), *Players[0]->GetPlayerName());
	}
	else if (Players.Num() > 1)
	{
		InfoTextString = Announcement::PlayersTiedForTheWin;
		InfoTextString.Append(FString("\n"));
		for (const ABlasterPlayerState* TiedPlayer : Players)
		{
			if (IsValid(TiedPlayer))
			{
				InfoTextString.Append(FString::Printf(TEXT("%s\n"), *TiedPlayer->GetPlayerName()));
			}
		}
	}

	return InfoTextString;
}

// ─── HUD setters ──────────────────────────────────────────────────────────────

void ABlasterPlayerController::SetHUDHealth(float Health, float MaxHealth)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		UCharacterOverlay* O = BlasterHUD->CharacterOverlay;
		check(O->HealthBar); check(O->HealthText);
		O->HealthBar->SetPercent(Health / MaxHealth);
		O->HealthText->SetText(FText::FromString(
			FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Health), FMath::CeilToInt(MaxHealth))));
	}
	else
	{
		bInitializeHealth = true;
		HUDHealth = Health;
		HUDMaxHealth = MaxHealth;
	}
}

void ABlasterPlayerController::SetHUDShield(float Shield, float MaxShield)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		UCharacterOverlay* O = BlasterHUD->CharacterOverlay;
		check(O->ShieldBar); check(O->ShieldText);
		O->ShieldBar->SetPercent(Shield / MaxShield);
		O->ShieldText->SetText(FText::FromString(
			FString::Printf(TEXT("%d/%d"), FMath::CeilToInt(Shield), FMath::CeilToInt(MaxShield))));
	}
	else
	{
		bInitializeShield = true;
		HUDShield = Shield;
		HUDMaxShield = MaxShield;
	}
}

void ABlasterPlayerController::SetHUDScore(float Score)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		check(BlasterHUD->CharacterOverlay->ScoreAmount);
		BlasterHUD->CharacterOverlay->ScoreAmount->SetText(FText::FromString(
			FString::Printf(TEXT("%d"), FMath::FloorToInt(Score))));
	}
	else
	{
		bInitializeScore = true;
		HUDScore = Score;
	}
}

void ABlasterPlayerController::SetHUDDefeats(int32 Defeats)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		check(BlasterHUD->CharacterOverlay->DefeatsAmount);
		BlasterHUD->CharacterOverlay->DefeatsAmount->SetText(FText::FromString(
			FString::Printf(TEXT("%d"), Defeats)));
	}
	else
	{
		bInitializeDefeats = true;
		HUDDefeats = Defeats;
	}
}

void ABlasterPlayerController::SetHUDWeaponAmmo(int32 Ammo)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		check(BlasterHUD->CharacterOverlay->WeaponAmmoAmount);
		BlasterHUD->CharacterOverlay->WeaponAmmoAmount->SetText(FText::FromString(
			FString::Printf(TEXT("%d"), Ammo)));
	}
	else
	{
		bInitializeWeaponAmmo = true;
		HUDWeaponAmmo = Ammo;
	}
}

void ABlasterPlayerController::SetHUDCarriedAmmo(int32 Ammo)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		check(BlasterHUD->CharacterOverlay->CarriedAmmoAmount);
		BlasterHUD->CharacterOverlay->CarriedAmmoAmount->SetText(FText::FromString(
			FString::Printf(TEXT("%d"), Ammo)));
	}
	else
	{
		bInitializeCarriedAmmo = true;
		HUDCarriedAmmo = Ammo;
	}
}

void ABlasterPlayerController::SetHUDMatchCountdown(float CountdownTime)
{
	if (!IsBlasterHUDInitialized() || !IsValid(BlasterHUD->CharacterOverlay))
	{
		return;
	}

	check(BlasterHUD->CharacterOverlay->MatchCountdownText);

	if (CountdownTime < 0.0f)
	{
		BlasterHUD->CharacterOverlay->MatchCountdownText->SetText(FText());
		return;
	}

	const int32 Minutes = FMath::FloorToInt(CountdownTime / 60.0f);
	const int32 Seconds = static_cast<int32>(CountdownTime) - Minutes * 60;
	BlasterHUD->CharacterOverlay->MatchCountdownText->SetText(FText::FromString(
		FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds)));
}

void ABlasterPlayerController::SetHUDAnnouncementCountdown(float CountdownTime)
{
	if (!IsBlasterHUDInitialized() || !IsValid(BlasterHUD->Announcement))
	{
		return;
	}

	check(BlasterHUD->Announcement->WarmupTime);

	if (CountdownTime < 0.0f)
	{
		BlasterHUD->Announcement->WarmupTime->SetText(FText());
		return;
	}

	const int32 Minutes = FMath::FloorToInt(CountdownTime / 60.0f);
	const int32 Seconds = static_cast<int32>(CountdownTime) - Minutes * 60;
	BlasterHUD->Announcement->WarmupTime->SetText(FText::FromString(
		FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds)));
}

void ABlasterPlayerController::SetHUDGrenades(int32 Grenades)
{
	if (IsBlasterHUDInitialized() && IsValid(BlasterHUD->CharacterOverlay))
	{
		check(BlasterHUD->CharacterOverlay->GrenadesText);
		BlasterHUD->CharacterOverlay->GrenadesText->SetText(FText::FromString(
			FString::Printf(TEXT("%d"), Grenades)));
	}
	else
	{
		bInitializeGrenades = true;
		HUDGrenades = Grenades;
	}
}

// ─── Time display ─────────────────────────────────────────────────────────────

void ABlasterPlayerController::SetHUDTime()
{
	float TimeLeft = 0.0f;

	if      (MatchState == MatchState::WaitingToStart) TimeLeft = WarmupTime - GetServerTime() + LevelStartingTime;
	else if (MatchState == MatchState::InProgress)     TimeLeft = WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;
	else if (MatchState == MatchState::Cooldown)       TimeLeft = CooldownTime + WarmupTime + MatchTime - GetServerTime() + LevelStartingTime;

	uint32 SecondsLeft = FMath::CeilToInt(TimeLeft);

	if (HasAuthority() && IsBlasterGameModeInitialized())
	{
		SecondsLeft = FMath::CeilToInt(BlasterGameMode->GetCountdownTime() + LevelStartingTime);
	}

	if (CountdownInt != SecondsLeft)
	{
		if (MatchState == MatchState::WaitingToStart || MatchState == MatchState::Cooldown)
		{
			SetHUDAnnouncementCountdown(TimeLeft);
		}
		else if (MatchState == MatchState::InProgress)
		{
			SetHUDMatchCountdown(TimeLeft);
		}
	}

	CountdownInt = SecondsLeft;
}

// ─── PollInit ─────────────────────────────────────────────────────────────────

void ABlasterPlayerController::PollInit()
{
	if (IsValid(CharacterOverlay) || !IsBlasterHUDInitialized() || !IsValid(BlasterHUD->CharacterOverlay))
	{
		return;
	}

	CharacterOverlay = BlasterHUD->CharacterOverlay;

	if (bInitializeHealth)   SetHUDHealth(HUDHealth, HUDMaxHealth);
	if (bInitializeShield)   SetHUDShield(HUDShield, HUDMaxShield);
	if (bInitializeScore)    SetHUDScore(HUDScore);
	if (bInitializeDefeats)  SetHUDDefeats(HUDDefeats);
	if (bInitializeCarriedAmmo) SetHUDCarriedAmmo(HUDCarriedAmmo);
	if (bInitializeWeaponAmmo)  SetHUDWeaponAmmo(HUDWeaponAmmo);

	if (bInitializeGrenades)
	{
		ABlasterCharacter* BlasterCharacter = Cast<ABlasterCharacter>(GetPawn());
		if (IsValid(BlasterCharacter) && IsValid(BlasterCharacter->GetCombat()))
		{
			SetHUDGrenades(BlasterCharacter->GetCombat()->GetGrenades());
		}
	}
}

// ─── Ping ─────────────────────────────────────────────────────────────────────

void ABlasterPlayerController::CheckPing(float DeltaTime)
{
	if (HasAuthority() || !IsPlayerStateInitialized() ||
		!IsBlasterHUDInitialized() || !IsValid(BlasterHUD->CharacterOverlay))
	{
		return;
	}

	HighPingRunningTime += DeltaTime;
	if (HighPingRunningTime > CheckPingFrequency)
	{
		// Unreal compresses ping to ping/4 — multiply back.
		if (PlayerState->GetPing() * 4 > HighPingThreshold)
		{
			HighPingWarning();
			PingAnimationRunningTime = 0.0f;
			ServerReportPingStatus(true);
		}
		else
		{
			ServerReportPingStatus(false);
		}

		HighPingRunningTime = 0.0f;
	}

	UCharacterOverlay* O = BlasterHUD->CharacterOverlay;
	if (IsValid(O->HighPingAnimation) && O->IsAnimationPlaying(O->HighPingAnimation))
	{
		PingAnimationRunningTime += DeltaTime;
		if (PingAnimationRunningTime > HighPingDuration)
		{
			StopHighPingWarning();
		}
	}
}

void ABlasterPlayerController::HighPingWarning()
{
	if (!IsBlasterHUDInitialized()) return;
	UCharacterOverlay* O = BlasterHUD->CharacterOverlay;
	check(O); check(O->HighPingImage); check(O->HighPingAnimation);
	O->HighPingImage->SetOpacity(1.0f);
	O->PlayAnimation(O->HighPingAnimation, 0.0f, 5);
}

void ABlasterPlayerController::StopHighPingWarning()
{
	if (!IsBlasterHUDInitialized()) return;
	UCharacterOverlay* O = BlasterHUD->CharacterOverlay;
	check(O); check(O->HighPingImage); check(O->HighPingAnimation);
	O->HighPingImage->SetOpacity(0.0f);
	if (O->IsAnimationPlaying(O->HighPingAnimation)) O->StopAnimation(O->HighPingAnimation);
}

void ABlasterPlayerController::ServerReportPingStatus_Implementation(bool bHighPing)
{
	HighPingDelegate.Broadcast(bHighPing);
}

// ─── Elim announcement ────────────────────────────────────────────────────────

void ABlasterPlayerController::BroadcastElim(APlayerState* Attacker, APlayerState* Victim)
{
	ClientElimAnnouncement(Attacker, Victim);
}

void ABlasterPlayerController::ClientElimAnnouncement_Implementation(APlayerState* Attacker, APlayerState* Victim)
{
	if (!IsValid(Attacker) || !IsValid(Victim) || !IsBlasterHUDInitialized())
	{
		return;
	}

	APlayerState* Self = GetPlayerState<APlayerState>();
	if (!IsValid(Self)) return;

	if      (Attacker == Self && Victim != Self)     BlasterHUD->AddElimAnnouncement("You",                    Victim->GetPlayerName());
	else if (Victim == Self   && Attacker != Self)   BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "you");
	else if (Attacker == Victim && Attacker == Self) BlasterHUD->AddElimAnnouncement("You",                    "yourself");
	else if (Attacker == Victim && Attacker != Self) BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), "themselves");
	else                                             BlasterHUD->AddElimAnnouncement(Attacker->GetPlayerName(), Victim->GetPlayerName());
}

// ─── Return to main menu ──────────────────────────────────────────────────────

void ABlasterPlayerController::ShowReturnToMainMenu()
{
	if (!IsValid(ReturnToMainMenuWidget))
	{
		UE_LOG(LogBlasterPlayerController, Warning, TEXT("ShowReturnToMainMenu: ReturnToMainMenuWidget class not set."));
		return;
	}

	if (!IsValid(ReturnToMainMenu))
	{
		ReturnToMainMenu = CreateWidget<UReturnToMainMenu>(this, ReturnToMainMenuWidget);
	}

	check(ReturnToMainMenu);

	bReturnToMainMenuOpen = !bReturnToMainMenuOpen;
	if (bReturnToMainMenuOpen)
	{
		ReturnToMainMenu->MenuSetup();
	}
	else
	{
		ReturnToMainMenu->MenuTearDown();
	}
}

// ─── Lazy initialisation helpers ─────────────────────────────────────────────

bool ABlasterPlayerController::IsBlasterHUDInitialized()
{
	if (!IsValid(BlasterHUD))
	{
		BlasterHUD = Cast<ABlasterHUD>(GetHUD());
	}
	return IsValid(BlasterHUD);
}

bool ABlasterPlayerController::IsPlayerStateInitialized()
{
	if (!IsValid(PlayerState))
	{
		PlayerState = GetPlayerState<APlayerState>();
	}
	return IsValid(PlayerState);
}

bool ABlasterPlayerController::IsBlasterGameModeInitialized()
{
	const bool bWasNull = !IsValid(BlasterGameMode);

	if (bWasNull)
	{
		BlasterGameMode = Cast<ABlasterGameMode>(UGameplayStatics::GetGameMode(this));
	}

	if (bWasNull && IsValid(BlasterGameMode))
	{
		LevelStartingTime = BlasterGameMode->GetLevelStartingTime();
	}

	return IsValid(BlasterGameMode);
}
