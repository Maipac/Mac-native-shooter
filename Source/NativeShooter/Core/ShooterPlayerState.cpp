#include "Core/ShooterPlayerState.h"

#include "Net/UnrealNetwork.h"
#include "Weapons/ShooterWeaponCatalog.h"

AShooterPlayerState::AShooterPlayerState()
{
	PrimaryWeaponId = FWeaponCatalog::DefaultPrimary();
	SecondaryWeaponId = FWeaponCatalog::DefaultSecondary();
}

void AShooterPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShooterPlayerState, Kills);
	DOREPLIFETIME(AShooterPlayerState, Deaths);
	DOREPLIFETIME(AShooterPlayerState, PrimaryWeaponId);
	DOREPLIFETIME(AShooterPlayerState, SecondaryWeaponId);
}

void AShooterPlayerState::AddKill(int32 Amount)
{
	Kills = FMath::Max(0, Kills + Amount);
	SetScore(static_cast<float>(Kills));
}

void AShooterPlayerState::AddDeath()
{
	++Deaths;
}

void AShooterPlayerState::SetLoadout(FName InPrimary, FName InSecondary)
{
	// Only accept weapons that exist and sit in the right slot.
	const FWeaponDef* P = FWeaponCatalog::Find(InPrimary);
	const FWeaponDef* S = FWeaponCatalog::Find(InSecondary);
	if (P && P->Slot == EWeaponSlot::Primary)
	{
		PrimaryWeaponId = InPrimary;
	}
	if (S && S->Slot == EWeaponSlot::Secondary)
	{
		SecondaryWeaponId = InSecondary;
	}
}
