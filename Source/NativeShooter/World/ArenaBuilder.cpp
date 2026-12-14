#include "World/ArenaBuilder.h"

#include "NativeShooter.h"
#include "World/ShooterVisuals.h"

#include "Components/BoxComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkyAtmosphereComponent.h" // also declares ASkyAtmosphere
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"

namespace
{
	const FLinearColor ColConcrete(0.30f, 0.30f, 0.28f);
	const FLinearColor ColConcreteDark(0.20f, 0.20f, 0.19f);
	const FLinearColor ColGround(0.20f, 0.19f, 0.16f);
	const FLinearColor ColWall(0.36f, 0.34f, 0.30f);
	const FLinearColor ColRoof(0.14f, 0.14f, 0.15f);
	const FLinearColor ColRust(0.42f, 0.13f, 0.07f);
	const FLinearColor ColBlue(0.07f, 0.13f, 0.26f);
	const FLinearColor ColGreen(0.08f, 0.22f, 0.10f);
	const FLinearColor ColCrate(0.30f, 0.20f, 0.09f);
	const FLinearColor ColMetal(0.12f, 0.13f, 0.14f);
}

AArenaBuilder::AArenaBuilder()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);
}

AArenaBuilder* AArenaBuilder::EnsureArena(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	TActorIterator<AArenaBuilder> Existing(World);
	if (Existing)
	{
		return *Existing;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AArenaBuilder* Arena = World->SpawnActor<AArenaBuilder>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	if (Arena)
	{
		Arena->Build();
	}
	return Arena;
}

void AArenaBuilder::Build()
{
	if (bBuilt)
	{
		return;
	}
	bBuilt = true;

	BuildGeometry();
	if (GetNetMode() != NM_DedicatedServer)
	{
		BuildLighting();
	}

	UE_LOG(LogShooter, Log, TEXT("Arena built: %d spawn points"), SpawnPoints.Num());
}

// ---------------------------------------------------------------------------
// Block helpers
// ---------------------------------------------------------------------------

void AArenaBuilder::AddFreeBlock(const FVector& Center, const FVector& SizeCm, const FRotator& Rotation, const FLinearColor& Color)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(this);
	Box->SetMobility(EComponentMobility::Static);
	Box->SetBoxExtent(SizeCm * 0.5f);
	Box->SetCollisionProfileName(TEXT("BlockAll"));
	Box->SetCanEverAffectNavigation(false);
	Box->SetupAttachment(GetRootComponent());
	Box->SetRelativeLocation(Center);
	Box->SetRelativeRotation(Rotation);
	Box->RegisterComponent();

	ShooterVisuals::AddShape(this, GetRootComponent(), EShooterShape::Cube, Center, Rotation, SizeCm, Color, /*bStatic*/ true);
}

void AArenaBuilder::AddBlock(const FVector2D& XY, float Z0, const FVector& SizeCm, float YawDeg, const FLinearColor& Color, bool bBlockCrates)
{
	const FVector Center(XY.X, XY.Y, Z0 + SizeCm.Z * 0.5f);
	AddFreeBlock(Center, SizeCm, FRotator(0.f, YawDeg, 0.f), Color);

	if (bBlockCrates && Z0 < 50.f)
	{
		const float Rad = FMath::DegreesToRadians(YawDeg);
		const float C = FMath::Abs(FMath::Cos(Rad));
		const float S = FMath::Abs(FMath::Sin(Rad));
		const float HX = C * SizeCm.X * 0.5f + S * SizeCm.Y * 0.5f;
		const float HY = S * SizeCm.X * 0.5f + C * SizeCm.Y * 0.5f;
		Occupied.Add(FBox2D(XY - FVector2D(HX, HY), XY + FVector2D(HX, HY)));
	}
}

void AArenaBuilder::AddWall(const FVector2D& A, const FVector2D& B, float Thickness, float Height, const FLinearColor& Color)
{
	const FVector2D Mid = (A + B) * 0.5f;
	const FVector2D Dir = B - A;
	const float Length = Dir.Size();
	if (Length < 1.f)
	{
		return;
	}
	const float Yaw = FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	AddBlock(Mid, 0.f, FVector(Length, Thickness, Height), Yaw, Color);
}

bool AArenaBuilder::IsFreeForCrate(const FVector2D& P, float Radius) const
{
	const FBox2D Probe(P - FVector2D(Radius, Radius), P + FVector2D(Radius, Radius));
	for (const FBox2D& Box : Occupied)
	{
		if (Box.Intersect(Probe))
		{
			return false;
		}
	}
	for (const FTransform& Spawn : SpawnPoints)
	{
		if (FVector2D::Distance(FVector2D(Spawn.GetLocation().X, Spawn.GetLocation().Y), P) < 450.f)
		{
			return false;
		}
	}
	return true;
}

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------

void AArenaBuilder::BuildGeometry()
{
	const float S = HalfSize;
	const float WallH = 700.f;
	const float WallT = 100.f;

	// Ground slab (top surface at Z = 0).
	AddFreeBlock(FVector(0.f, 0.f, -50.f), FVector(2.f * S + 400.f, 2.f * S + 400.f, 100.f), FRotator::ZeroRotator, ColGround);

	// Perimeter walls.
	AddBlock(FVector2D(0.f, S + WallT * 0.5f), 0.f, FVector(2.f * S + 2.f * WallT, WallT, WallH), 0.f, ColConcreteDark);
	AddBlock(FVector2D(0.f, -S - WallT * 0.5f), 0.f, FVector(2.f * S + 2.f * WallT, WallT, WallH), 0.f, ColConcreteDark);
	AddBlock(FVector2D(S + WallT * 0.5f, 0.f), 0.f, FVector(WallT, 2.f * S, WallH), 0.f, ColConcreteDark);
	AddBlock(FVector2D(-S - WallT * 0.5f, 0.f), 0.f, FVector(WallT, 2.f * S, WallH), 0.f, ColConcreteDark);

	// ---- Spawn points (kept clear of all geometry below) ----
	const FVector2D SpawnXY[] = {
		FVector2D(3600.f, 3600.f),  FVector2D(-3600.f, 3600.f),
		FVector2D(3600.f, -3600.f), FVector2D(-3600.f, -3600.f),
		FVector2D(0.f, 3500.f),     FVector2D(0.f, -3500.f),
		FVector2D(3600.f, 0.f),     FVector2D(-3600.f, 0.f),
		FVector2D(3200.f, 1300.f),  FVector2D(-3200.f, -1300.f),
		FVector2D(1500.f, -3300.f), FVector2D(-1500.f, 3300.f),
	};
	for (const FVector2D& P : SpawnXY)
	{
		const FRotator Facing(0.f, FMath::RadiansToDegrees(FMath::Atan2(-P.Y, -P.X)), 0.f);
		SpawnPoints.Add(FTransform(Facing, FVector(P.X, P.Y, 100.f)));
	}

	// ---- Central two-door building (one storey, climbable roof) ----
	const float BX = 900.f;   // half width  (X)
	const float BY = 700.f;   // half depth  (Y)
	const float BH = 320.f;   // wall height
	const float BT = 40.f;    // wall thickness
	const float Door = 150.f; // half door width

	// North and south walls with a door gap in the middle.
	AddWall(FVector2D(-BX, BY), FVector2D(-Door, BY), BT, BH, ColWall);
	AddWall(FVector2D(Door, BY), FVector2D(BX, BY), BT, BH, ColWall);
	AddWall(FVector2D(-BX, -BY), FVector2D(-Door, -BY), BT, BH, ColWall);
	AddWall(FVector2D(Door, -BY), FVector2D(BX, -BY), BT, BH, ColWall);
	// East wall solid, west wall with a door gap.
	AddWall(FVector2D(BX, -BY), FVector2D(BX, BY), BT, BH, ColWall);
	AddWall(FVector2D(-BX, -BY), FVector2D(-BX, -Door), BT, BH, ColWall);
	AddWall(FVector2D(-BX, Door), FVector2D(-BX, BY), BT, BH, ColWall);
	// Interior partition with a gap.
	AddWall(FVector2D(0.f, -BY), FVector2D(0.f, -250.f), BT, BH, ColConcrete);
	AddWall(FVector2D(0.f, 250.f), FVector2D(0.f, BY), BT, BH, ColConcrete);
	// Roof slab (walkable, reached by the ramp on the west side).
	AddFreeBlock(FVector(0.f, 0.f, BH + 20.f), FVector(2.f * BX + BT, 2.f * BY + BT, 40.f), FRotator::ZeroRotator, ColRoof);
	// Roof parapet on the east side for cover.
	AddBlock(FVector2D(BX - 60.f, 0.f), BH + 40.f, FVector(30.f, 1000.f, 90.f), 0.f, ColConcrete, false);
	// Ramp from the ground (x = -1700) up to the roof edge (x = -900).
	{
		const float Run = 800.f;
		const float Rise = BH + 40.f;
		const float Length = FMath::Sqrt(Run * Run + Rise * Rise);
		const float Pitch = FMath::RadiansToDegrees(FMath::Atan2(Rise, Run));
		const float Thick = 30.f;
		const FVector Mid(-BX - Run * 0.5f - 20.f, 0.f, Rise * 0.5f - Thick * 0.5f * FMath::Cos(FMath::DegreesToRadians(Pitch)));
		AddFreeBlock(Mid, FVector(Length, 320.f, Thick), FRotator(Pitch, 0.f, 0.f), ColConcrete);
		Occupied.Add(FBox2D(FVector2D(-BX - Run - 100.f, -260.f), FVector2D(-BX + 60.f, 260.f)));
	}

	// ---- Shipping containers (600 x 240 x 260) ----
	struct FContainerDef { float X, Y, Yaw; const FLinearColor* Color; };
	const FContainerDef Containers[] = {
		{ -2600.f, -2000.f, 0.f,  &ColRust },
		{ -1900.f, -2000.f, 0.f,  &ColBlue },
		{  2600.f,  2000.f, 0.f,  &ColGreen },
		{  1900.f,  2000.f, 0.f,  &ColRust },
		{ -2600.f,  2000.f, 90.f, &ColBlue },
		{  2600.f, -2000.f, 90.f, &ColGreen },
		{     0.f, -2600.f, 0.f,  &ColRust },
		{     0.f,  2600.f, 0.f,  &ColBlue },
		{  1200.f, -1500.f, 0.f,  &ColGreen },
		{ -1200.f,  1500.f, 0.f,  &ColGreen },
		{  2200.f,  -400.f, 90.f, &ColRust },
		{ -2200.f,   400.f, 90.f, &ColBlue },
	};
	for (const FContainerDef& C : Containers)
	{
		AddBlock(FVector2D(C.X, C.Y), 0.f, FVector(600.f, 240.f, 260.f), C.Yaw, *C.Color);
	}
	// Two stacked containers (cross stack) for vertical cover.
	AddBlock(FVector2D(0.f, -2600.f), 260.f, FVector(600.f, 240.f, 260.f), 90.f, ColGreen, false);
	AddBlock(FVector2D(0.f, 2600.f), 260.f, FVector(600.f, 240.f, 260.f), 90.f, ColRust, false);

	// ---- Jersey barriers (300 x 60 x 90) forming lanes ----
	const FVector2D Barriers[] = {
		FVector2D(1000.f, 1500.f), FVector2D(1400.f, 1500.f),
		FVector2D(-1000.f, -1500.f), FVector2D(-1400.f, -1500.f),
		FVector2D(2400.f, -1100.f), FVector2D(-2400.f, 1100.f),
		FVector2D(-600.f, -2000.f), FVector2D(600.f, 2000.f),
	};
	for (const FVector2D& B : Barriers)
	{
		AddBlock(B, 0.f, FVector(300.f, 60.f, 90.f), 0.f, ColConcrete);
	}

	// ---- Low cover walls (400 x 40 x 120) ----
	const FVector2D LowWalls[] = {
		FVector2D(-3000.f, 0.f), FVector2D(3000.f, 0.f),
		FVector2D(0.f, 1400.f), FVector2D(0.f, -1400.f),
	};
	for (const FVector2D& W : LowWalls)
	{
		AddBlock(W, 0.f, FVector(400.f, 40.f, 120.f), 90.f, ColConcrete);
	}

	// ---- Scattered crates (deterministic) ----
	FRandomStream Rand(1337);
	int32 Placed = 0;
	for (int32 Attempt = 0; Attempt < 400 && Placed < 36; ++Attempt)
	{
		const FVector2D P(Rand.FRandRange(-3500.f, 3500.f), Rand.FRandRange(-3500.f, 3500.f));
		const float Size = Rand.FRandRange(0.f, 1.f) < 0.35f ? 160.f : 100.f;
		if (!IsFreeForCrate(P, Size * 0.9f))
		{
			continue;
		}
		const float Yaw = Rand.FRandRange(0.f, 90.f);
		AddBlock(P, 0.f, FVector(Size, Size, Size), Yaw, ColCrate);
		if (Rand.FRandRange(0.f, 1.f) < 0.3f)
		{
			// Small crate stacked on top.
			AddBlock(P, Size, FVector(Size * 0.6f, Size * 0.6f, Size * 0.6f), Yaw + 20.f, ColMetal, false);
		}
		++Placed;
	}
}

// ---------------------------------------------------------------------------
// Lighting
// ---------------------------------------------------------------------------

void AArenaBuilder::BuildLighting()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Sun
	{
		const FTransform SunTransform(FRotator(-48.f, 35.f, 0.f));
		ADirectionalLight* Sun = World->SpawnActorDeferred<ADirectionalLight>(ADirectionalLight::StaticClass(), SunTransform, this);
		if (Sun)
		{
			if (UDirectionalLightComponent* Comp = Cast<UDirectionalLightComponent>(Sun->GetLightComponent()))
			{
				Comp->SetMobility(EComponentMobility::Movable);
				Comp->SetIntensity(8.f);
				Comp->bAtmosphereSunLight = true; // renamed from bUsedAsAtmosphereSunLight
			}
			Sun->FinishSpawning(SunTransform);
		}
	}

	// Sky light (captures the atmosphere in real time, so it works without baked lighting).
	{
		const FTransform SkyTransform(FVector(0.f, 0.f, 500.f));
		ASkyLight* Sky = World->SpawnActorDeferred<ASkyLight>(ASkyLight::StaticClass(), SkyTransform, this);
		if (Sky)
		{
			if (USkyLightComponent* Comp = Sky->GetLightComponent())
			{
				Comp->SetMobility(EComponentMobility::Movable);
				Comp->bRealTimeCapture = true;
				Comp->SetIntensity(1.f);
			}
			Sky->FinishSpawning(SkyTransform);
		}
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	World->SpawnActor<ASkyAtmosphere>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	World->SpawnActor<AExponentialHeightFog>(FVector(0.f, 0.f, 0.f), FRotator::ZeroRotator, Params);
}
