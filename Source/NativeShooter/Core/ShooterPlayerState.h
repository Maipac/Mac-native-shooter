#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "ShooterPlayerState.generated.h"

/** Per-player match data: score and the chosen weapon loadout. */
UCLASS()
class NATIVESHOOTER_API AShooterPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AShooterPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server only. */
	void AddKill(int32 Amount = 1);
	void AddDeath();
	void SetLoadout(FName InPrimary, FName InSecondary);

	int32 GetKills() const { return Kills; }
	int32 GetDeaths() const { return Deaths; }
	FName GetPrimaryWeaponId() const { return PrimaryWeaponId; }
	FName GetSecondaryWeaponId() const { return SecondaryWeaponId; }

private:
	UPROPERTY(Replicated)
	int32 Kills = 0;

	UPROPERTY(Replicated)
	int32 Deaths = 0;

	UPROPERTY(Replicated)
	FName PrimaryWeaponId;

	UPROPERTY(Replicated)
	FName SecondaryWeaponId;
};
