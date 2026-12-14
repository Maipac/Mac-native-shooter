#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "ShooterGameState.generated.h"

UENUM()
enum class EMatchPhase : uint8
{
	InProgress,
	PostMatch
};

/** Replicated match state: phase, clock, rules and the kill feed broadcast. */
UCLASS()
class NATIVESHOOTER_API AShooterGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AShooterGameState();

	virtual void PostInitializeComponents() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated)
	EMatchPhase MatchPhase = EMatchPhase::InProgress;

	/** Seconds left in the match, or until the next match starts during PostMatch. */
	UPROPERTY(Replicated)
	int32 TimeRemaining = 0;

	UPROPERTY(Replicated)
	int32 ScoreLimit = 30;

	UPROPERTY(Replicated)
	FString WinnerName;

	/** Shown on every screen when somebody gets eliminated. */
	UFUNCTION(NetMulticast, Reliable)
	void MulticastKillFeed(const FString& KillerName, const FString& VictimName, FName WeaponId, bool bHeadshot);

	/** Players sorted by kills (descending), then deaths (ascending). */
	TArray<class AShooterPlayerState*> GetSortedPlayers() const;
};
