// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"

#include "LagCompensationComponent.generated.h"

DECLARE_LOG_CATEGORY_EXTERN(LogLagCompensation, Log, All);

/** Snapshot of one hit-box at a given moment in time. */
USTRUCT(BlueprintType)
struct FBoxInformation
{
	GENERATED_BODY()

	UPROPERTY()
	FVector Location{ 0.0f, 0.0f, 0.0f };

	UPROPERTY()
	FRotator Rotation{ 0.0f, 0.0f, 0.0f };

	UPROPERTY()
	FVector BoxExtent{ 0.0f, 0.0f, 0.0f };
};

/**
 * FFramePackage
 *
 * A complete snapshot of all hit-boxes on a character at timestamp Time.
 * Stored in a TDoubleLinkedList on the server and used to rewind the character
 * to its position at the moment the client fired.
 */
USTRUCT(BlueprintType)
struct FFramePackage
{
	GENERATED_BODY()

	UPROPERTY()
	float Time{ 0.0f };

	/** Map from bone/box name to its world-space snapshot data. */
	UPROPERTY()
	TMap<FName, FBoxInformation> HitBoxInfo;

	UPROPERTY()
	TObjectPtr<class ABlasterCharacter> Character{ nullptr };
};

/** Result of a single-target hit confirmation (hitscan or projectile). */
USTRUCT(BlueprintType)
struct FServerSideRewindResult
{
	GENERATED_BODY()

	UPROPERTY()
	bool bHitConfirmed{ false };

	UPROPERTY()
	bool bHeadShot{ false };
};

/** Result of a shotgun hit confirmation — tracks per-character hit counts for body and head. */
USTRUCT(BlueprintType)
struct FShotgunServerSideRewindResult
{
	GENERATED_BODY()

	UPROPERTY()
	TMap<TObjectPtr<ABlasterCharacter>, uint32> HeadShots;

	UPROPERTY()
	TMap<TObjectPtr<ABlasterCharacter>, uint32> BodyShots;
};

/**
 * ULagCompensationComponent
 *
 * Actor component attached to ABlasterCharacter.
 * On the server it records a rolling frame history (up to MaxRecordTime seconds)
 * of all hit-box positions. When a client reports a hit it sends the server-time
 * of the shot; the component rewinds the target to that moment, performs a
 * server-side trace, and applies damage if the hit is confirmed.
 *
 * This corrects the visual discrepancy caused by network lag: the client shoots
 * at where the enemy was on screen, not where the server thinks it currently is.
 */
UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class BLASTER_API ULagCompensationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	friend class ABlasterCharacter;

	ULagCompensationComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Debug helper — draws all hit-boxes in Package using the given Color. */
	void ShowFramePackage(const FFramePackage& Package, const FColor& Color);

	//~ Public rewind entry points (called from weapon classes on the owning client)

	FServerSideRewindResult ServerSideRewind(
		class ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation,
		float HitTime);

	FServerSideRewindResult ProjectileServerSideRewind(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime);

	FShotgunServerSideRewindResult ShotgunServerSideRewind(
		const TArray<ABlasterCharacter*>& HitCharacters,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations,
		float HitTime);

	//~ Server RPCs — sent by the locally controlled client to request damage

	UFUNCTION(Server, Reliable)
	void ServerScoreRequest(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation,
		float HitTime);

	UFUNCTION(Server, Reliable)
	void ProjectileServerScoreRequest(
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime);

	UFUNCTION(Server, Reliable)
	void ShotgunServerScoreRequest(
		const TArray<ABlasterCharacter*>& HitCharacters,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations,
		float HitTime);

protected:
	virtual void BeginPlay() override;

	void SaveFramePackage(FFramePackage& Package);
	void SaveFramePackage();

	/** Linear interpolation between two frame snapshots to reconstruct the exact hit moment. */
	FFramePackage InterpBetweenFrames(
		const FFramePackage& OlderFrame,
		const FFramePackage& YoungerFrame,
		float HitTime);

	/** Walks FrameHistory to find (or interpolate) the frame matching HitTime. */
	FFramePackage GetFrameToCheck(ABlasterCharacter* HitCharacter, float HitTime);

	//~ Box manipulation helpers used during rewind

	void CacheBoxPositions(ABlasterCharacter* HitCharacter, FFramePackage& OutFramePackage);
	void MoveBoxes(ABlasterCharacter* HitCharacter, const FFramePackage& Package);
	void ResetHitBoxes(ABlasterCharacter* HitCharacter, const FFramePackage& Package);
	void EnableCharacterMeshCollision(ABlasterCharacter* HitCharacter, ECollisionEnabled::Type CollisionEnabled);

	//~ Hit confirmation implementations

	FServerSideRewindResult ConfirmHit(
		const FFramePackage& Package,
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize& HitLocation);

	FServerSideRewindResult ProjectileConfirmHit(
		const FFramePackage& Package,
		ABlasterCharacter* HitCharacter,
		const FVector_NetQuantize& TraceStart,
		const FVector_NetQuantize100& InitialVelocity,
		float HitTime);

	FShotgunServerSideRewindResult ShotgunConfirmHit(
		const TArray<FFramePackage>& FramePackages,
		const FVector_NetQuantize& TraceStart,
		const TArray<FVector_NetQuantize>& HitLocations);

private:
	TObjectPtr<ABlasterCharacter>               Character;
	TObjectPtr<class ABlasterPlayerController>  Controller;

	/** Chronological list of frame snapshots — head is newest, tail is oldest. */
	TDoubleLinkedList<FFramePackage> FrameHistory;

	/** Maximum history to keep in seconds. Frames older than this are pruned. */
	UPROPERTY(EditAnywhere)
	float MaxRecordTime{ 4.0f };
};
