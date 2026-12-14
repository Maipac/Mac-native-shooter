#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ShooterCharacter.generated.h"

class AShooterWeapon;
class UCameraComponent;
class UShapeComponent;
class UShooterMovementComponent;
class USceneComponent;

/**
 * First-person soldier.
 * - Movement, sprint and aim are client-predicted (see UShooterMovementComponent).
 * - Health, damage, death and weapons are server-authoritative.
 * - The body is a simple blocky placeholder built from basic shapes (hit zones: Head, Torso, Legs).
 */
UCLASS()
class NATIVESHOOTER_API AShooterCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AShooterCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void Destroyed() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
	virtual FVector GetPawnViewLocation() const override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	// ---- Input entry points (called by the player controller) ----
	void MoveInput(const FVector2D& Axis);
	void SetSprintInput(bool bSprint);
	void ToggleCrouchInput();
	void SetAimInput(bool bAim);
	void SetFireInput(bool bFire);
	void ReloadInput();
	void EquipSlotInput(int32 SlotIndex);

	// ---- State ----
	bool IsDead() const { return bIsDead; }
	float GetHealth() const { return Health; }
	float GetMaxHealth() const { return MaxHealth; }
	AShooterWeapon* GetCurrentWeapon() const { return CurrentWeapon; }
	USceneComponent* GetWeaponHolder() const { return WeaponHolder; }
	UShooterMovementComponent* GetShooterMovement() const;

	/** Current bullet cone half-angle in degrees (movement, stance and aiming included). */
	float GetCurrentSpreadDeg() const;

	/** Mouse sensitivity multiplier (lower while aiming down sights). */
	float GetLookSensitivityMultiplier() const;

	/** Local view kick when firing. */
	void ApplyRecoil(float PitchDeg, float YawDeg);

	// ---- RPCs ----
	UFUNCTION(Server, Reliable)
	void ServerSetFiring(bool bFiring);

	UFUNCTION(Server, Reliable)
	void ServerReload();

	UFUNCTION(Server, Reliable)
	void ServerEquipSlot(int32 SlotIndex);

private:
	void SpawnLoadout();
	void EquipWeaponServer(AShooterWeapon* NewWeapon);
	void BuildBodyVisuals();
	void AddBodyPart(bool bSphere, const FVector& Location, const FVector& SizeCm, const FLinearColor& Color, FName Tag);
	void Die(AController* KillerController, FName WeaponId, bool bHeadshot);
	void StartRagdoll();

	UFUNCTION()
	void OnRep_IsDead();

	// ---- Components ----
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> AimPivot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> WeaponHolder;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> BodyRoot;

	UPROPERTY()
	TArray<TObjectPtr<UShapeComponent>> BodyParts;

	// ---- Replicated state ----
	UPROPERTY(Replicated)
	float Health = 100.f;

	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead = false;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<AShooterWeapon>> Weapons;

	UPROPERTY(Replicated)
	TObjectPtr<AShooterWeapon> CurrentWeapon;

	// ---- Tuning ----
	float MaxHealth = 100.f;
	float RegenDelay = 5.f;
	float RegenPerSecond = 25.f;
	float DefaultFov = 90.f;

	// ---- Local state ----
	float CurrentEyeHeight = 64.f;
	float AdsAlpha = 0.f;
	float WeaponKick = 0.f;
	double LastDamageTime = -100.0;
	bool bBodyBuilt = false;
};
