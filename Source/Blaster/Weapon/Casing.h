// Copyright Nicolás Bertoa - All Rights Reserved

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Casing.generated.h"

/**
 * ACasing
 *
 * Shell casing ejected from a weapon after each shot.
 * Physics-simulated on spawn via an impulse from the AmmoEject socket.
 * Plays a sound on first ground contact then self-destructs.
 * Not replicated — purely cosmetic, client-side only.
 */
UCLASS()
class BLASTER_API ACasing : public AActor
{
	GENERATED_BODY()

public:
	ACasing();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> CasingMesh;

	UPROPERTY(EditAnywhere)
	float ShellEjectionImpulse{ 10.0f };

	UPROPERTY(EditAnywhere)
	TObjectPtr<class USoundCue> ShellSound;
};
