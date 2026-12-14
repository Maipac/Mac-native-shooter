#include "Core/ShooterPlayerController.h"

#include "NativeShooter.h"
#include "Character/ShooterCharacter.h"
#include "Core/ShooterGameInstance.h"
#include "Core/ShooterPlayerState.h"
#include "UI/ShooterHUD.h"
#include "UI/ShooterMenuWidgets.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Widgets/SWeakWidget.h"

AShooterPlayerController::AShooterPlayerController()
{
}

AShooterCharacter* AShooterPlayerController::GetShooterCharacter() const
{
	return Cast<AShooterCharacter>(GetPawn());
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

void AShooterPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalController())
	{
		return;
	}

	AddMappingContext();

	FInputModeGameOnly InputMode;
	SetInputMode(InputMode);
	bShowMouseCursor = false;

	// Send name and loadout from the local profile to the server.
	if (UShooterGameInstance* GI = Cast<UShooterGameInstance>(GetGameInstance()))
	{
		ServerSetProfile(GI->GetPlayerName(), GI->GetPrimaryWeaponId(), GI->GetSecondaryWeaponId());
	}
}

void AShooterPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	HidePauseMenu();
	Super::EndPlay(EndPlayReason);
}

void AShooterPlayerController::ServerSetProfile_Implementation(const FString& InName, FName InPrimary, FName InSecondary)
{
	AShooterPlayerState* PS = GetPlayerState<AShooterPlayerState>();
	if (!PS)
	{
		return;
	}

	FString Clean = InName.TrimStartAndEnd().Left(20);
	if (!Clean.IsEmpty())
	{
		PS->SetPlayerName(Clean);
	}
	PS->SetLoadout(InPrimary, InSecondary);
}

void AShooterPlayerController::ClientHitConfirm_Implementation(bool bHeadshot, bool bKill)
{
	if (AShooterHUD* HUD = Cast<AShooterHUD>(GetHUD()))
	{
		HUD->NotifyHitConfirm(bHeadshot, bKill);
	}
}

void AShooterPlayerController::ClientDamaged_Implementation(FVector SourceLocation)
{
	if (AShooterHUD* HUD = Cast<AShooterHUD>(GetHUD()))
	{
		HUD->NotifyDamaged(SourceLocation);
	}
}

// ---------------------------------------------------------------------------
// Input setup (all assets created in code)
// ---------------------------------------------------------------------------

void AShooterPlayerController::BuildInputAssets()
{
	if (MappingContext)
	{
		return;
	}

	auto MakeAction = [this](const TCHAR* Name, EInputActionValueType Type)
	{
		UInputAction* Action = NewObject<UInputAction>(this, FName(Name));
		Action->ValueType = Type;
		return Action;
	};

	IA_Move = MakeAction(TEXT("IA_Move"), EInputActionValueType::Axis2D);
	IA_Look = MakeAction(TEXT("IA_Look"), EInputActionValueType::Axis2D);
	IA_Jump = MakeAction(TEXT("IA_Jump"), EInputActionValueType::Boolean);
	IA_Sprint = MakeAction(TEXT("IA_Sprint"), EInputActionValueType::Boolean);
	IA_Crouch = MakeAction(TEXT("IA_Crouch"), EInputActionValueType::Boolean);
	IA_Aim = MakeAction(TEXT("IA_Aim"), EInputActionValueType::Boolean);
	IA_Fire = MakeAction(TEXT("IA_Fire"), EInputActionValueType::Boolean);
	IA_Reload = MakeAction(TEXT("IA_Reload"), EInputActionValueType::Boolean);
	IA_EquipPrimary = MakeAction(TEXT("IA_EquipPrimary"), EInputActionValueType::Boolean);
	IA_EquipSecondary = MakeAction(TEXT("IA_EquipSecondary"), EInputActionValueType::Boolean);
	IA_Scoreboard = MakeAction(TEXT("IA_Scoreboard"), EInputActionValueType::Boolean);
	IA_Pause = MakeAction(TEXT("IA_Pause"), EInputActionValueType::Boolean);

	MappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_Shooter"));

	// --- Movement: W/A/S/D on one 2D axis (X = right, Y = forward) ---
	{
		FEnhancedActionKeyMapping& W = MappingContext->MapKey(IA_Move, EKeys::W);
		UInputModifierSwizzleAxis* SwizzleW = NewObject<UInputModifierSwizzleAxis>(this);
		SwizzleW->Order = EInputAxisSwizzle::YXZ;
		W.Modifiers.Add(SwizzleW);

		FEnhancedActionKeyMapping& S = MappingContext->MapKey(IA_Move, EKeys::S);
		UInputModifierSwizzleAxis* SwizzleS = NewObject<UInputModifierSwizzleAxis>(this);
		SwizzleS->Order = EInputAxisSwizzle::YXZ;
		S.Modifiers.Add(SwizzleS);
		S.Modifiers.Add(NewObject<UInputModifierNegate>(this));

		FEnhancedActionKeyMapping& A = MappingContext->MapKey(IA_Move, EKeys::A);
		A.Modifiers.Add(NewObject<UInputModifierNegate>(this));

		MappingContext->MapKey(IA_Move, EKeys::D);
	}

	// --- Look ---
	MappingContext->MapKey(IA_Look, EKeys::Mouse2D);

	// --- Buttons ---
	MappingContext->MapKey(IA_Jump, EKeys::SpaceBar);
	MappingContext->MapKey(IA_Sprint, EKeys::LeftShift);
	MappingContext->MapKey(IA_Crouch, EKeys::C);
	MappingContext->MapKey(IA_Crouch, EKeys::LeftControl);
	MappingContext->MapKey(IA_Aim, EKeys::RightMouseButton);
	MappingContext->MapKey(IA_Fire, EKeys::LeftMouseButton);
	MappingContext->MapKey(IA_Reload, EKeys::R);
	MappingContext->MapKey(IA_EquipPrimary, EKeys::One);
	MappingContext->MapKey(IA_EquipSecondary, EKeys::Two);
	MappingContext->MapKey(IA_Scoreboard, EKeys::Tab);
	MappingContext->MapKey(IA_Pause, EKeys::Escape);
	MappingContext->MapKey(IA_Pause, EKeys::P); // fallback: the editor swallows Escape
}

void AShooterPlayerController::AddMappingContext()
{
	BuildInputAssets();

	if (ULocalPlayer* LP = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LP))
		{
			Subsystem->AddMappingContext(MappingContext, 0);
		}
	}
}

void AShooterPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	BuildInputAssets();

	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC)
	{
		UE_LOG(LogShooter, Error, TEXT("Enhanced Input component missing - check DefaultInput.ini"));
		return;
	}

	EIC->BindAction(IA_Move, ETriggerEvent::Triggered, this, &AShooterPlayerController::OnMove);
	EIC->BindAction(IA_Look, ETriggerEvent::Triggered, this, &AShooterPlayerController::OnLook);

	EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &AShooterPlayerController::OnJumpStarted);
	EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &AShooterPlayerController::OnJumpCompleted);
	EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AShooterPlayerController::OnSprintStarted);
	EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AShooterPlayerController::OnSprintCompleted);
	EIC->BindAction(IA_Crouch, ETriggerEvent::Started, this, &AShooterPlayerController::OnCrouchPressed);
	EIC->BindAction(IA_Aim, ETriggerEvent::Started, this, &AShooterPlayerController::OnAimStarted);
	EIC->BindAction(IA_Aim, ETriggerEvent::Completed, this, &AShooterPlayerController::OnAimCompleted);
	EIC->BindAction(IA_Fire, ETriggerEvent::Started, this, &AShooterPlayerController::OnFireStarted);
	EIC->BindAction(IA_Fire, ETriggerEvent::Completed, this, &AShooterPlayerController::OnFireCompleted);
	EIC->BindAction(IA_Reload, ETriggerEvent::Started, this, &AShooterPlayerController::OnReloadPressed);
	EIC->BindAction(IA_EquipPrimary, ETriggerEvent::Started, this, &AShooterPlayerController::OnEquipPrimary);
	EIC->BindAction(IA_EquipSecondary, ETriggerEvent::Started, this, &AShooterPlayerController::OnEquipSecondary);
	EIC->BindAction(IA_Scoreboard, ETriggerEvent::Started, this, &AShooterPlayerController::OnScoreboardStarted);
	EIC->BindAction(IA_Scoreboard, ETriggerEvent::Completed, this, &AShooterPlayerController::OnScoreboardCompleted);
	EIC->BindAction(IA_Pause, ETriggerEvent::Started, this, &AShooterPlayerController::OnPausePressed);
}

// ---------------------------------------------------------------------------
// Input handlers
// ---------------------------------------------------------------------------

void AShooterPlayerController::OnMove(const FInputActionValue& Value)
{
	if (bPauseMenuOpen)
	{
		return;
	}
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		const FVector2D Axis = Value.Get<FVector2D>();
		Chr->MoveInput(Axis);
	}
}

void AShooterPlayerController::OnLook(const FInputActionValue& Value)
{
	if (bPauseMenuOpen)
	{
		return;
	}

	const FVector2D Delta = Value.Get<FVector2D>();

	// Slower mouse while aiming down sights.
	float Scale = LookSensitivity;
	if (const AShooterCharacter* Chr = GetShooterCharacter())
	{
		Scale *= Chr->GetLookSensitivityMultiplier();
	}

	FRotator Rot = GetControlRotation();
	Rot.Yaw += Delta.X * Scale;
	Rot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch + Delta.Y * Scale), -85.f, 85.f);
	Rot.Roll = 0.f;
	SetControlRotation(Rot);
}

void AShooterPlayerController::OnJumpStarted()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->Jump();
		}
	}
}

void AShooterPlayerController::OnJumpCompleted()
{
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		Chr->StopJumping();
	}
}

void AShooterPlayerController::OnSprintStarted()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->SetSprintInput(true);
		}
	}
}

void AShooterPlayerController::OnSprintCompleted()
{
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		Chr->SetSprintInput(false);
	}
}

void AShooterPlayerController::OnCrouchPressed()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->ToggleCrouchInput();
		}
	}
}

void AShooterPlayerController::OnAimStarted()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->SetAimInput(true);
		}
	}
}

void AShooterPlayerController::OnAimCompleted()
{
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		Chr->SetAimInput(false);
	}
}

void AShooterPlayerController::OnFireStarted()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->SetFireInput(true);
		}
	}
}

void AShooterPlayerController::OnFireCompleted()
{
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		Chr->SetFireInput(false);
	}
}

void AShooterPlayerController::OnReloadPressed()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->ReloadInput();
		}
	}
}

void AShooterPlayerController::OnEquipPrimary()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->EquipSlotInput(0);
		}
	}
}

void AShooterPlayerController::OnEquipSecondary()
{
	if (!bPauseMenuOpen)
	{
		if (AShooterCharacter* Chr = GetShooterCharacter())
		{
			Chr->EquipSlotInput(1);
		}
	}
}

void AShooterPlayerController::OnScoreboardStarted()
{
	bScoreboardHeld = true;
}

void AShooterPlayerController::OnScoreboardCompleted()
{
	bScoreboardHeld = false;
}

void AShooterPlayerController::OnPausePressed()
{
	if (bPauseMenuOpen)
	{
		HidePauseMenu();
	}
	else
	{
		ShowPauseMenu();
	}
}

// ---------------------------------------------------------------------------
// Pause menu
// ---------------------------------------------------------------------------

void AShooterPlayerController::ShowPauseMenu()
{
	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (!Viewport || bPauseMenuOpen)
	{
		return;
	}

	// Stop shooting/aiming while the menu is open.
	if (AShooterCharacter* Chr = GetShooterCharacter())
	{
		Chr->SetFireInput(false);
		Chr->SetAimInput(false);
		Chr->SetSprintInput(false);
	}

	PauseWidget = SNew(SPauseMenuWidget)
		.OnResume(FSimpleDelegate::CreateUObject(this, &AShooterPlayerController::HidePauseMenu))
		.OnLeave(FSimpleDelegate::CreateUObject(this, &AShooterPlayerController::LeaveMatch))
		.OnQuit(FSimpleDelegate::CreateUObject(this, &AShooterPlayerController::QuitGame));

	Viewport->AddViewportWidgetContent(
		SAssignNew(PauseWrapper, SWeakWidget).PossiblyNullContent(PauseWidget.ToSharedRef()),
		50);

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);
	bShowMouseCursor = true;
	bPauseMenuOpen = true;
}

void AShooterPlayerController::HidePauseMenu()
{
	UWorld* World = GetWorld();
	UGameViewportClient* Viewport = World ? World->GetGameViewport() : nullptr;
	if (Viewport && PauseWrapper.IsValid())
	{
		Viewport->RemoveViewportWidgetContent(PauseWrapper.ToSharedRef());
	}
	PauseWrapper.Reset();
	PauseWidget.Reset();

	if (bPauseMenuOpen)
	{
		bPauseMenuOpen = false;
		if (IsLocalController())
		{
			FInputModeGameOnly InputMode;
			SetInputMode(InputMode);
			bShowMouseCursor = false;
		}
	}
}

void AShooterPlayerController::LeaveMatch()
{
	if (UShooterGameInstance* GI = Cast<UShooterGameInstance>(GetGameInstance()))
	{
		GI->ReturnToMainMenu();
	}
}

void AShooterPlayerController::QuitGame()
{
	FPlatformMisc::RequestExit(false);
}
