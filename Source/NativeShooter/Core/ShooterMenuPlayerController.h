#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShooterMenuPlayerController.generated.h"

class ACameraActor;
class SWidget;
class SWeakWidget;

/** Shows the Slate main menu over a slowly orbiting camera that looks at the arena. */
UCLASS()
class NATIVESHOOTER_API AShooterMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AShooterMenuPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void ShowMainMenu();
	void HideMainMenu();

	UPROPERTY()
	TObjectPtr<ACameraActor> MenuCamera;

	TSharedPtr<SWidget> MenuWidget;
	TSharedPtr<SWeakWidget> MenuWrapper;

	float OrbitAngleDeg = 20.f;
};
