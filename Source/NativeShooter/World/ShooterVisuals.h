#pragma once

#include "CoreMinimal.h"

class AActor;
class USceneComponent;
class UStaticMeshComponent;

enum class EShooterShape : uint8
{
	Cube,
	Sphere,
	Cylinder
};

/**
 * Helpers to build placeholder visuals purely from the engine's built-in basic shapes.
 * No imported assets are needed, so the project runs without any binary content.
 */
namespace ShooterVisuals
{
	/**
	 * Creates, colours and registers a static mesh component made of an engine basic shape.
	 * @param SizeCm  Full size of the shape in centimetres (the engine shapes are 100 cm).
	 * @param bStatic Static mobility (only valid when Parent is static as well).
	 */
	UStaticMeshComponent* AddShape(
		AActor* Owner,
		USceneComponent* Parent,
		EShooterShape Shape,
		const FVector& RelativeLocation,
		const FRotator& RelativeRotation,
		const FVector& SizeCm,
		const FLinearColor& Color,
		bool bStatic = false);

	/** Recolours a component created by AddShape. */
	void SetColor(UStaticMeshComponent* Component, const FLinearColor& Color);
}
