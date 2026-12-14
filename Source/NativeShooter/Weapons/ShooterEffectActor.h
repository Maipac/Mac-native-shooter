#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShooterEffectActor.generated.h"

/**
 * Tiny local-only effect actor (bullet tracer, bullet hole, hit puff).
 * Built from basic shapes so no particle assets are needed yet.
 */
UCLASS(NotBlueprintable)
class NATIVESHOOTER_API AShooterEffectActor : public AActor
{
	GENERATED_BODY()

public:
	AShooterEffectActor();

	static void SpawnTracer(UWorld* World, const FVector& Start, const FVector& End);
	static void SpawnImpact(UWorld* World, const FVector& Point, const FVector& Normal, bool bOnCharacter);
};
