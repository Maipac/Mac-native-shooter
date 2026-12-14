#pragma once

#include "CoreMinimal.h"

DECLARE_LOG_CATEGORY_EXTERN(LogShooter, Log, All);

/** Project-wide constants. */
namespace ShooterConst
{
	/** Maximum players in one match (host included). */
	constexpr int32 MaxPlayers = 10;

	/** Default match rules (can be overridden with URL options ?ScoreLimit=..?TimeLimit=..). */
	constexpr int32 DefaultScoreLimit = 30;
	constexpr int32 DefaultTimeLimitSeconds = 600;

	/** The game builds its arena in code, so it only needs the empty engine map. */
	constexpr const TCHAR* MapPath = TEXT("/Engine/Maps/Entry");

	/** Game mode class path used in the "?game=" travel option. */
	constexpr const TCHAR* DeathmatchGameClass = TEXT("/Script/NativeShooter.ShooterGameMode");

	/** Save game slot for the local player profile. */
	constexpr const TCHAR* ProfileSlot = TEXT("PlayerProfile");
}
