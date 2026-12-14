#include "Character/ShooterMovementComponent.h"

#include "GameFramework/Character.h"

// ---------------------------------------------------------------------------
// Saved move
// ---------------------------------------------------------------------------

void FSavedMove_Shooter::Clear()
{
	Super::Clear();
	bSavedWantsToSprint = false;
	bSavedWantsToAim = false;
}

uint8 FSavedMove_Shooter::GetCompressedFlags() const
{
	uint8 Result = Super::GetCompressedFlags();
	if (bSavedWantsToSprint)
	{
		Result |= FLAG_Custom_0;
	}
	if (bSavedWantsToAim)
	{
		Result |= FLAG_Custom_1;
	}
	return Result;
}

bool FSavedMove_Shooter::CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const
{
	const FSavedMove_Shooter* Other = static_cast<const FSavedMove_Shooter*>(NewMove.Get());
	if (bSavedWantsToSprint != Other->bSavedWantsToSprint || bSavedWantsToAim != Other->bSavedWantsToAim)
	{
		return false;
	}
	return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
}

void FSavedMove_Shooter::SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel, FNetworkPredictionData_Client_Character& ClientData)
{
	Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

	if (const UShooterMovementComponent* Move = Cast<UShooterMovementComponent>(C->GetCharacterMovement()))
	{
		bSavedWantsToSprint = Move->bWantsToSprint;
		bSavedWantsToAim = Move->bWantsToAim;
	}
}

void FSavedMove_Shooter::PrepMoveFor(ACharacter* C)
{
	Super::PrepMoveFor(C);

	if (UShooterMovementComponent* Move = Cast<UShooterMovementComponent>(C->GetCharacterMovement()))
	{
		Move->bWantsToSprint = bSavedWantsToSprint;
		Move->bWantsToAim = bSavedWantsToAim;
	}
}

FSavedMovePtr FNetworkPredictionData_Client_Shooter::AllocateNewMove()
{
	return FSavedMovePtr(new FSavedMove_Shooter());
}

// ---------------------------------------------------------------------------
// Movement component
// ---------------------------------------------------------------------------

UShooterMovementComponent::UShooterMovementComponent()
{
	// Snappy, shooter-like ground movement.
	MaxWalkSpeed = 400.f;
	MaxWalkSpeedCrouched = 200.f;
	MaxAcceleration = 2400.f;
	BrakingDecelerationWalking = 2600.f;
	GroundFriction = 8.f;
	JumpZVelocity = 480.f;
	AirControl = 0.25f;
	GravityScale = 1.3f;
	bCanWalkOffLedgesWhenCrouching = true;
	NavAgentProps.bCanCrouch = true;
}

bool UShooterMovementComponent::IsSprinting() const
{
	if (!bWantsToSprint || bWantsToAim || IsCrouching() || !IsMovingOnGround() || !CharacterOwner)
	{
		return false;
	}

	// Only sprint while pushing the stick forward.
	const FVector Accel = GetCurrentAcceleration().GetSafeNormal2D();
	return FVector::DotProduct(Accel, CharacterOwner->GetActorForwardVector()) > 0.3f;
}

float UShooterMovementComponent::GetMaxSpeed() const
{
	float Speed = Super::GetMaxSpeed();

	if (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking)
	{
		if (IsSprinting())
		{
			Speed = SprintSpeed;
		}
		else if (bWantsToAim)
		{
			Speed *= AimSpeedMultiplier;
		}
	}
	return Speed;
}

void UShooterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	bWantsToSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsToAim = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

FNetworkPredictionData_Client* UShooterMovementComponent::GetPredictionData_Client() const
{
	check(PawnOwner != nullptr);

	if (ClientPredictionData == nullptr)
	{
		UShooterMovementComponent* MutableThis = const_cast<UShooterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_Shooter(*this);
		MutableThis->ClientPredictionData->MaxSmoothNetUpdateDist = 92.f;
		MutableThis->ClientPredictionData->NoSmoothNetUpdateDist = 140.f;
	}
	return ClientPredictionData;
}
