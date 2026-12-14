#include "Core/ShooterGameMode.h"

#include "NativeShooter.h"
#include "Character/ShooterCharacter.h"
#include "Core/ShooterGameState.h"
#include "Core/ShooterMenuPlayerController.h"
#include "Core/ShooterPlayerController.h"
#include "Core/ShooterPlayerState.h"
#include "UI/ShooterHUD.h"
#include "World/ArenaBuilder.h"

#include "EngineUtils.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

// ---------------------------------------------------------------------------
// Deathmatch
// ---------------------------------------------------------------------------

AShooterGameMode::AShooterGameMode()
{
	DefaultPawnClass = AShooterCharacter::StaticClass();
	PlayerControllerClass = AShooterPlayerController::StaticClass();
	PlayerStateClass = AShooterPlayerState::StaticClass();
	GameStateClass = AShooterGameState::StaticClass();
	HUDClass = AShooterHUD::StaticClass();

	// Plain (non-seamless) travel keeps the restart logic simple for now.
	bUseSeamlessTravel = false;
}

void AShooterGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	ScoreLimit = UGameplayStatics::GetIntOption(Options, TEXT("ScoreLimit"), ShooterConst::DefaultScoreLimit);
	TimeLimitSeconds = UGameplayStatics::GetIntOption(Options, TEXT("TimeLimit"), ShooterConst::DefaultTimeLimitSeconds);

	// Build the arena before the first player spawns.
	Arena = AArenaBuilder::EnsureArena(GetWorld());
}

void AShooterGameMode::InitGameState()
{
	Super::InitGameState();

	if (AShooterGameState* GS = GetGameState<AShooterGameState>())
	{
		GS->MatchPhase = EMatchPhase::InProgress;
		GS->ScoreLimit = ScoreLimit;
		GS->TimeRemaining = TimeLimitSeconds;
	}
}

void AShooterGameMode::StartPlay()
{
	Super::StartPlay();

	GetWorldTimerManager().SetTimer(MatchTimer, this, &AShooterGameMode::MatchSecondTick, 1.f, true);
}

FTransform AShooterGameMode::ChooseSpawnTransform(const AController* Player) const
{
	const AArenaBuilder* Builder = Arena ? Arena.Get() : AArenaBuilder::EnsureArena(GetWorld());
	if (!Builder || Builder->GetSpawnPoints().Num() == 0)
	{
		return FTransform(FRotator::ZeroRotator, FVector(0.f, 0.f, 200.f));
	}

	// Pick the spawn point that is farthest from every living player (with a little randomness).
	float BestScore = -1.f;
	FTransform Best = Builder->GetSpawnPoints()[0];
	for (const FTransform& Point : Builder->GetSpawnPoints())
	{
		float NearestEnemy = 1e9f;
		for (TActorIterator<AShooterCharacter> It(GetWorld()); It; ++It)
		{
			const AShooterCharacter* Other = *It;
			if (Other && !Other->IsDead() && Other->GetController() != Player)
			{
				NearestEnemy = FMath::Min(NearestEnemy, static_cast<float>(FVector::Dist(Other->GetActorLocation(), Point.GetLocation())));
			}
		}
		const float Score = FMath::Min(NearestEnemy, 6000.f) + FMath::FRandRange(0.f, 500.f);
		if (Score > BestScore)
		{
			BestScore = Score;
			Best = Point;
		}
	}
	return Best;
}

void AShooterGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer || NewPlayer->IsPendingKillPending())
	{
		return;
	}

	// We pick the spawn transform ourselves (no PlayerStart actors needed).
	RestartPlayerAtTransform(NewPlayer, ChooseSpawnTransform(NewPlayer));
}

void AShooterGameMode::NotifyCharacterKilled(AController* VictimController, AController* KillerController, FName WeaponId, bool bHeadshot)
{
	AShooterGameState* GS = GetGameState<AShooterGameState>();
	if (!GS)
	{
		return;
	}

	AShooterPlayerState* VictimPS = VictimController ? VictimController->GetPlayerState<AShooterPlayerState>() : nullptr;
	AShooterPlayerState* KillerPS = KillerController ? KillerController->GetPlayerState<AShooterPlayerState>() : nullptr;
	const bool bSelfKill = (!KillerController || KillerController == VictimController);

	if (GS->MatchPhase == EMatchPhase::InProgress)
	{
		if (VictimPS)
		{
			VictimPS->AddDeath();
		}
		if (KillerPS)
		{
			KillerPS->AddKill(bSelfKill ? -1 : 1);
		}

		const FString KillerName = (KillerPS && !bSelfKill) ? KillerPS->GetPlayerName() : FString();
		const FString VictimName = VictimPS ? VictimPS->GetPlayerName() : FString(TEXT("Player"));
		GS->MulticastKillFeed(KillerName, VictimName, WeaponId, bHeadshot);

		if (KillerPS && !bSelfKill && KillerPS->GetKills() >= ScoreLimit)
		{
			BeginPostMatch();
		}
	}

	// Respawn the victim after a short delay.
	if (VictimController && GS->MatchPhase == EMatchPhase::InProgress)
	{
		FTimerHandle Handle;
		FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &AShooterGameMode::RespawnPlayerDelayed, TWeakObjectPtr<AController>(VictimController));
		GetWorldTimerManager().SetTimer(Handle, Delegate, RespawnDelay, false);
	}
}

void AShooterGameMode::RespawnPlayerDelayed(TWeakObjectPtr<AController> Controller)
{
	AShooterGameState* GS = GetGameState<AShooterGameState>();
	if (!GS || GS->MatchPhase != EMatchPhase::InProgress)
	{
		return;
	}

	AController* C = Controller.Get();
	if (C && !C->GetPawn())
	{
		RestartPlayer(C);
	}
}

void AShooterGameMode::MatchSecondTick()
{
	AShooterGameState* GS = GetGameState<AShooterGameState>();
	if (!GS)
	{
		return;
	}

	GS->TimeRemaining = FMath::Max(0, GS->TimeRemaining - 1);
	if (GS->TimeRemaining > 0)
	{
		return;
	}

	if (GS->MatchPhase == EMatchPhase::InProgress)
	{
		BeginPostMatch();
	}
	else
	{
		RestartMatch();
	}
}

void AShooterGameMode::BeginPostMatch()
{
	AShooterGameState* GS = GetGameState<AShooterGameState>();
	if (!GS || GS->MatchPhase != EMatchPhase::InProgress)
	{
		return;
	}

	const TArray<AShooterPlayerState*> Sorted = GS->GetSortedPlayers();
	GS->WinnerName = (Sorted.Num() > 0 && Sorted[0]) ? Sorted[0]->GetPlayerName() : FString();
	GS->MatchPhase = EMatchPhase::PostMatch;
	GS->TimeRemaining = PostMatchSeconds;

	UE_LOG(LogShooter, Log, TEXT("Match over. Winner: %s"), *GS->WinnerName);
}

void AShooterGameMode::RestartMatch()
{
	UE_LOG(LogShooter, Log, TEXT("Restarting match"));

	const FString Url = FString::Printf(TEXT("%s?game=%s?listen?ScoreLimit=%d?TimeLimit=%d"),
		ShooterConst::MapPath, ShooterConst::DeathmatchGameClass, ScoreLimit, TimeLimitSeconds);
	GetWorld()->ServerTravel(Url, /*bAbsolute*/ true);
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------

AShooterMenuGameMode::AShooterMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerControllerClass = AShooterMenuPlayerController::StaticClass();
	HUDClass = nullptr;
}

void AShooterMenuGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	// The arena doubles as the backdrop of the main menu.
	AArenaBuilder::EnsureArena(GetWorld());
}
