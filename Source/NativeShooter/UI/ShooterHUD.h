#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "ShooterHUD.generated.h"

class AShooterCharacter;
class AShooterGameState;
class AShooterPlayerController;

/**
 * In-game HUD drawn directly on the canvas: crosshair, hit marker, health, ammo,
 * match clock, kill feed, scoreboard (Tab) and the end-of-match screen.
 */
UCLASS()
class NATIVESHOOTER_API AShooterHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

	void AddKillFeedEntry(const FString& KillerName, const FString& VictimName, FName WeaponId, bool bHeadshot);
	void NotifyHitConfirm(bool bHeadshot, bool bKill);
	void NotifyDamaged(const FVector& SourceLocation);

private:
	struct FKillFeedEntry
	{
		FString Killer;
		FString Victim;
		FString WeaponName;
		bool bHeadshot = false;
		double Time = 0.0;
	};

	void DrawCrosshair(const AShooterCharacter* Chr, float Scale);
	void DrawHitMarker(float Scale);
	void DrawDamageFlash();
	void DrawVitals(const AShooterCharacter* Chr, float Scale);
	void DrawMatchInfo(const AShooterGameState* GS, float Scale);
	void DrawKillFeed(float Scale);
	void DrawScoreboard(const AShooterGameState* GS, float Scale);
	void DrawCenterMessages(const AShooterGameState* GS, const AShooterCharacter* Chr, float Scale);

	/** Text with a drop shadow. Returns the drawn width. */
	float DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bLarge = false);
	float MeasureWidth(const FString& Text, float Scale, bool bLarge = false) const;

	TArray<FKillFeedEntry> KillFeed;

	double LastHitMarkerTime = -100.0;
	bool bLastHitHeadshot = false;
	bool bLastHitKill = false;
	double LastDamageTime = -100.0;
};
