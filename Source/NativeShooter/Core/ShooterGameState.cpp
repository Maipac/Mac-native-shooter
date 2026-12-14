#include "Core/ShooterGameState.h"

#include "Core/ShooterPlayerState.h"
#include "Core/ShooterPlayerController.h"
#include "Net/UnrealNetwork.h"
#include "UI/ShooterHUD.h"
#include "World/ArenaBuilder.h"

AShooterGameState::AShooterGameState()
{
}

void AShooterGameState::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// Server and clients each build the (non-replicated) arena locally and identically.
	AArenaBuilder::EnsureArena(GetWorld());
}

void AShooterGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShooterGameState, MatchPhase);
	DOREPLIFETIME(AShooterGameState, TimeRemaining);
	DOREPLIFETIME(AShooterGameState, ScoreLimit);
	DOREPLIFETIME(AShooterGameState, WinnerName);
}

void AShooterGameState::MulticastKillFeed_Implementation(const FString& KillerName, const FString& VictimName, FName WeaponId, bool bHeadshot)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		if (PC && PC->IsLocalController())
		{
			if (AShooterHUD* HUD = Cast<AShooterHUD>(PC->GetHUD()))
			{
				HUD->AddKillFeedEntry(KillerName, VictimName, WeaponId, bHeadshot);
			}
		}
	}
}

TArray<AShooterPlayerState*> AShooterGameState::GetSortedPlayers() const
{
	TArray<AShooterPlayerState*> Result;
	for (APlayerState* PS : PlayerArray)
	{
		if (AShooterPlayerState* SPS = Cast<AShooterPlayerState>(PS))
		{
			Result.Add(SPS);
		}
	}

	Result.Sort([](const AShooterPlayerState& A, const AShooterPlayerState& B)
	{
		if (A.GetKills() != B.GetKills())
		{
			return A.GetKills() > B.GetKills();
		}
		return A.GetDeaths() < B.GetDeaths();
	});
	return Result;
}
