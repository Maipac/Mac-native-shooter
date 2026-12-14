#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "ShooterPlayerController.generated.h"

class AShooterCharacter;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;
class SWidget;
class SWeakWidget;

/**
 * Player controller of a running match.
 * Input is set up completely in code (Enhanced Input assets are created at runtime),
 * so no input asset files are needed.
 */
UCLASS()
class NATIVESHOOTER_API AShooterPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AShooterPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

	/** Tells this client that a shot of theirs hit somebody (hit marker). */
	UFUNCTION(Client, Unreliable)
	void ClientHitConfirm(bool bHeadshot, bool bKill);

	/** Tells this client where damage came from (damage flash). */
	UFUNCTION(Client, Unreliable)
	void ClientDamaged(FVector SourceLocation);

	/** The client sends its local profile (name + loadout) to the server. */
	UFUNCTION(Server, Reliable)
	void ServerSetProfile(const FString& InName, FName InPrimary, FName InSecondary);

	bool IsScoreboardVisible() const { return bScoreboardHeld; }
	bool IsPauseMenuOpen() const { return bPauseMenuOpen; }

private:
	AShooterCharacter* GetShooterCharacter() const;

	void BuildInputAssets();
	void AddMappingContext();

	// Input handlers
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnJumpStarted();
	void OnJumpCompleted();
	void OnSprintStarted();
	void OnSprintCompleted();
	void OnCrouchPressed();
	void OnAimStarted();
	void OnAimCompleted();
	void OnFireStarted();
	void OnFireCompleted();
	void OnReloadPressed();
	void OnEquipPrimary();
	void OnEquipSecondary();
	void OnScoreboardStarted();
	void OnScoreboardCompleted();
	void OnPausePressed();

	void ShowPauseMenu();
	void HidePauseMenu();
	void LeaveMatch();
	void QuitGame();

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MappingContext;

	UPROPERTY()
	TObjectPtr<UInputAction> IA_Move;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Look;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Jump;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Sprint;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Crouch;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Aim;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Fire;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Reload;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_EquipPrimary;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_EquipSecondary;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Scoreboard;
	UPROPERTY()
	TObjectPtr<UInputAction> IA_Pause;

	/** Degrees of view rotation per mouse count. */
	float LookSensitivity = 0.08f;

	bool bScoreboardHeld = false;
	bool bPauseMenuOpen = false;

	TSharedPtr<SWidget> PauseWidget;
	TSharedPtr<SWeakWidget> PauseWrapper;
};
