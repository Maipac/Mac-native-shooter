#include "Core/ShooterMenuPlayerController.h"

#include "Core/ShooterGameInstance.h"
#include "UI/ShooterMenuWidgets.h"

#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Widgets/SWeakWidget.h"

AShooterMenuPlayerController::AShooterMenuPlayerController()
{
	bShowMouseCursor = true;
	bAutoManageActiveCameraTarget = false;
}

void AShooterMenuPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	// Camera that orbits the arena as the menu backdrop.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	MenuCamera = GetWorld()->SpawnActor<ACameraActor>(FVector(2200.f, 0.f, 1100.f), FRotator(-15.f, 180.f, 0.f), Params);
	if (MenuCamera)
	{
		MenuCamera->GetCameraComponent()->SetFieldOfView(70.f);
		SetViewTarget(MenuCamera);
	}

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	bShowMouseCursor = true;

	ShowMainMenu();
}

void AShooterMenuPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HideMainMenu();
	Super::EndPlay(EndPlayReason);
}

void AShooterMenuPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (MenuCamera)
	{
		OrbitAngleDeg = FMath::Fmod(OrbitAngleDeg + DeltaTime * 4.f, 360.f);
		const float Rad = FMath::DegreesToRadians(OrbitAngleDeg);
		const float Radius = 2600.f;
		const FVector Location(FMath::Cos(Rad) * Radius, FMath::Sin(Rad) * Radius, 1100.f);
		const FVector Target(0.f, 0.f, 150.f);
		MenuCamera->SetActorLocationAndRotation(Location, (Target - Location).Rotation());
	}
}

void AShooterMenuPlayerController::ShowMainMenu()
{
	UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr;
	if (!Viewport || MenuWidget.IsValid())
	{
		return;
	}

	MenuWidget = SNew(SMainMenuWidget).GameInstance(Cast<UShooterGameInstance>(GetGameInstance()));
	Viewport->AddViewportWidgetContent(
		SAssignNew(MenuWrapper, SWeakWidget).PossiblyNullContent(MenuWidget.ToSharedRef()),
		10);
}

void AShooterMenuPlayerController::HideMainMenu()
{
	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (Viewport && MenuWrapper.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(MenuWrapper.ToSharedRef());
	}
	MenuWrapper.Reset();
	MenuWidget.Reset();
}
