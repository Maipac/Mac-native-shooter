#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShooterGameMode.generated.h"

class AArenaBuilder;
class AShooterCharacter;

/**
 * Free-for-all deathmatch (server only).
 * Handles spawning, kills, respawns, the match clock and restarting after the match.
 */
UCLASS()
class NATIVESHOOTER_API AShooterGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShooterGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void InitGameState() override;
	virtual void StartPlay() override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	/** Called by the character on the server when its health reaches zero. */
	void NotifyCharacterKilled(AController* VictimController, AController* KillerController, FName WeaponId, bool bHeadshot);

protected:
	void MatchSecondTick();
	void BeginPostMatch();
	void RestartMatch();
	void RespawnPlayerDelayed(TWeakObjectPtr<AController> Controller);

	FTransform ChooseSpawnTransform(const AController* Player) const;

	UPROPERTY()
	TObjectPtr<AArenaBuilder> Arena;

	int32 ScoreLimit = 30;
	int32 TimeLimitSeconds = 600;
	float RespawnDelay = 3.f;
	int32 PostMatchSeconds = 12;

	FTimerHandle MatchTimer;
};

/** Game mode of the main menu: no pawn, just the menu player controller and the arena as backdrop. */
UCLASS()
class NATIVESHOOTER_API AShooterMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShooterMenuGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
};
