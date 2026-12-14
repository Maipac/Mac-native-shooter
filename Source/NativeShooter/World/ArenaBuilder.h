#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaBuilder.generated.h"

/**
 * Builds the deathmatch arena entirely in code (greybox: floor, walls, a central building,
 * shipping containers, crates, barriers) plus sun, sky and fog.
 *
 * The builder is NOT replicated. Every machine (server, clients, menu) spawns its own copy
 * through EnsureArena() and builds identical geometry deterministically, so collision
 * matches everywhere and no level file is needed yet.
 */
UCLASS(NotBlueprintable)
class NATIVESHOOTER_API AArenaBuilder : public AActor
{
	GENERATED_BODY()

public:
	AArenaBuilder();

	/** Returns the arena of this world, creating and building it on first call. */
	static AArenaBuilder* EnsureArena(UWorld* World);

	const TArray<FTransform>& GetSpawnPoints() const { return SpawnPoints; }

	/** Half of the arena edge length in cm (arena is square). */
	float GetHalfSize() const { return HalfSize; }

private:
	void Build();
	void BuildGeometry();
	void BuildLighting();

	/** Box with its base on the ground plane at height Z0. Registers collision and visuals. */
	void AddBlock(const FVector2D& XY, float Z0, const FVector& SizeCm, float YawDeg, const FLinearColor& Color, bool bBlockCrates = true);

	/** Box with a free centre and rotation (ramps, roofs). */
	void AddFreeBlock(const FVector& Center, const FVector& SizeCm, const FRotator& Rotation, const FLinearColor& Color);

	/** A straight wall segment between two points on the ground. */
	void AddWall(const FVector2D& A, const FVector2D& B, float Thickness, float Height, const FLinearColor& Color);

	bool IsFreeForCrate(const FVector2D& P, float Radius) const;

	bool bBuilt = false;
	float HalfSize = 4000.f;

	UPROPERTY()
	TArray<FTransform> SpawnPoints;

	/** Footprints used to keep scattered crates out of walls and spawn points. */
	TArray<FBox2D> Occupied;
};
