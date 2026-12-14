#include "World/ShooterVisuals.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace
{
	UStaticMesh* GetShapeMesh(EShooterShape Shape)
	{
		switch (Shape)
		{
		case EShooterShape::Sphere:
			return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
		case EShooterShape::Cylinder:
			return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
		case EShooterShape::Cube:
		default:
			return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		}
	}

	UMaterialInterface* GetBaseMaterial()
	{
		return LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
}

UStaticMeshComponent* ShooterVisuals::AddShape(
	AActor* Owner,
	USceneComponent* Parent,
	EShooterShape Shape,
	const FVector& RelativeLocation,
	const FRotator& RelativeRotation,
	const FVector& SizeCm,
	const FLinearColor& Color,
	bool bStatic)
{
	if (!Owner)
	{
		return nullptr;
	}

	UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(Owner);
	Comp->SetMobility(bStatic ? EComponentMobility::Static : EComponentMobility::Movable);
	Comp->SetStaticMesh(GetShapeMesh(Shape));
	Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Comp->SetCanEverAffectNavigation(false);

	USceneComponent* AttachTo = Parent ? Parent : Owner->GetRootComponent();
	if (AttachTo)
	{
		Comp->SetupAttachment(AttachTo);
	}
	Comp->SetRelativeLocation(RelativeLocation);
	Comp->SetRelativeRotation(RelativeRotation);
	Comp->SetRelativeScale3D(SizeCm / 100.f);
	Comp->RegisterComponent();

	SetColor(Comp, Color);
	return Comp;
}

void ShooterVisuals::SetColor(UStaticMeshComponent* Component, const FLinearColor& Color)
{
	if (!Component)
	{
		return;
	}

	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Component->GetMaterial(0));
	if (!MID)
	{
		if (UMaterialInterface* Base = GetBaseMaterial())
		{
			MID = UMaterialInstanceDynamic::Create(Base, Component);
			Component->SetMaterial(0, MID);
		}
	}
	if (MID)
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}
