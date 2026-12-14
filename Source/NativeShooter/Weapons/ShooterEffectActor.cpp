#include "Weapons/ShooterEffectActor.h"

#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Math/RotationMatrix.h"
#include "World/ShooterVisuals.h"

AShooterEffectActor::AShooterEffectActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);
}

void AShooterEffectActor::SpawnTracer(UWorld* World, const FVector& Start, const FVector& End)
{
	if (!World)
	{
		return;
	}

	const FVector Delta = End - Start;
	const float Length = Delta.Size();
	if (Length < 50.f)
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AShooterEffectActor* Fx = World->SpawnActor<AShooterEffectActor>(Start, Delta.Rotation(), Params);
	if (!Fx)
	{
		return;
	}

	// Skip the first metre so the tracer does not hide the muzzle, and keep it short.
	const float Visible = FMath::Min(Length - 40.f, 2500.f);
	ShooterVisuals::AddShape(Fx, Fx->GetRootComponent(), EShooterShape::Cube,
		FVector(40.f + Visible * 0.5f, 0.f, 0.f), FRotator::ZeroRotator,
		FVector(Visible, 1.2f, 1.2f), FLinearColor(1.f, 0.85f, 0.4f));
	Fx->SetLifeSpan(0.06f);
}

void AShooterEffectActor::SpawnImpact(UWorld* World, const FVector& Point, const FVector& Normal, bool bOnCharacter)
{
	if (!World)
	{
		return;
	}

	const FVector N = Normal.GetSafeNormal();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AShooterEffectActor* Fx = World->SpawnActor<AShooterEffectActor>(
		Point + N * 0.3f, FRotationMatrix::MakeFromZ(N).Rotator(), Params);
	if (!Fx)
	{
		return;
	}

	if (bOnCharacter)
	{
		ShooterVisuals::AddShape(Fx, Fx->GetRootComponent(), EShooterShape::Sphere,
			FVector::ZeroVector, FRotator::ZeroRotator, FVector(14.f), FLinearColor(0.55f, 0.02f, 0.02f));
		Fx->SetLifeSpan(0.25f);
	}
	else
	{
		// A flat dark disc standing on the surface acts as the bullet hole.
		ShooterVisuals::AddShape(Fx, Fx->GetRootComponent(), EShooterShape::Cylinder,
			FVector::ZeroVector, FRotator::ZeroRotator, FVector(7.f, 7.f, 0.4f), FLinearColor(0.02f, 0.02f, 0.02f));
		Fx->SetLifeSpan(12.f);
	}
}
