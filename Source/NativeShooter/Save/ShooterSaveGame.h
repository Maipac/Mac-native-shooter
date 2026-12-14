#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "ShooterSaveGame.generated.h"

/**
 * The local player profile, stored on the player's own computer (slot "PlayerProfile").
 * Milestone 4 (shop) adds unlocked weapons/attachments on top of this.
 */
UCLASS()
class NATIVESHOOTER_API UShooterSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	/** Bump when the layout changes so old saves can be migrated. */
	UPROPERTY(SaveGame)
	int32 SaveVersion = 1;

	UPROPERTY(SaveGame)
	FString PlayerName = TEXT("Player");

	UPROPERTY(SaveGame)
	FName PrimaryWeaponId;

	UPROPERTY(SaveGame)
	FName SecondaryWeaponId;

	/** Currency for the shop (earned in matches, milestone 4). */
	UPROPERTY(SaveGame)
	int32 Credits = 0;

	UPROPERTY(SaveGame)
	int32 LifetimeKills = 0;

	UPROPERTY(SaveGame)
	int32 LifetimeDeaths = 0;
};
