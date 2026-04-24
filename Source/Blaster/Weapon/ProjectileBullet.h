// Copyright Nicolás Bertoa - All Rights Reserved
// FILE: ProjectileBullet.h

#pragma once
#include "CoreMinimal.h"
#include "Projectile.h"
#include "ProjectileBullet.generated.h"

/**
 * AProjectileBullet
 *
 * Replicated projectile for rifles and pistols. On the server it applies
 * direct damage (no SSR). On the owning client with SSR enabled it sends
 * a ProjectileServerScoreRequest to let the server rewind and validate.
 */
UCLASS()
class BLASTER_API AProjectileBullet : public AProjectile
{
	GENERATED_BODY()
public:
	AProjectileBullet();
#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif
protected:
	virtual void OnHit(UPrimitiveComponent* HitComp, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit) override;
	virtual void BeginPlay() override;
};
