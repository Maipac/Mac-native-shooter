#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShooterMovementComponent.generated.h"

/**
 * Saved move that also carries the sprint and aim-down-sights flags, so both
 * are client-predicted without correction jitter in multiplayer.
 */
class FSavedMove_Shooter : public FSavedMove_Character
{
public:
	typedef FSavedMove_Character Super;

	uint8 bSavedWantsToSprint : 1;
	uint8 bSavedWantsToAim : 1;

	FSavedMove_Shooter()
		: bSavedWantsToSprint(false)
		, bSavedWantsToAim(false)
	{
	}

	virtual void Clear() override;
	virtual uint8 GetCompressedFlags() const override;
	virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override;
	virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData) override;
	virtual void PrepMoveFor(ACharacter* C) override;
};

class FNetworkPredictionData_Client_Shooter : public FNetworkPredictionData_Client_Character
{
public:
	typedef FNetworkPredictionData_Client_Character Super;

	FNetworkPredictionData_Client_Shooter(const UCharacterMovementComponent& ClientMovement)
		: Super(ClientMovement)
	{
	}

	virtual FSavedMovePtr AllocateNewMove() override;
};

UCLASS()
class NATIVESHOOTER_API UShooterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UShooterMovementComponent();

	/** Requested by the owning client; replayed on the server through the move flags. */
	bool bWantsToSprint = false;
	bool bWantsToAim = false;

	/** Speed while sprinting (cm/s). */
	float SprintSpeed = 640.f;

	/** Walk speed multiplier while aiming down sights. */
	float AimSpeedMultiplier = 0.55f;

	bool IsSprinting() const;

	virtual float GetMaxSpeed() const override;
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;
};
