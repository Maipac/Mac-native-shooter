#include "UI/ShooterHUD.h"

#include "Character/ShooterCharacter.h"
#include "Core/ShooterGameState.h"
#include "Core/ShooterPlayerController.h"
#include "Core/ShooterPlayerState.h"
#include "Weapons/ShooterWeapon.h"
#include "Weapons/ShooterWeaponCatalog.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

namespace
{
	const FLinearColor White(1.f, 1.f, 1.f, 1.f);
	const FLinearColor Grey(0.75f, 0.75f, 0.75f, 1.f);
	const FLinearColor Orange(0.95f, 0.65f, 0.15f, 1.f);
	const FLinearColor Red(0.9f, 0.1f, 0.1f, 1.f);
	const FLinearColor Panel(0.f, 0.f, 0.f, 0.55f);

	FString FormatTime(int32 Seconds)
	{
		Seconds = FMath::Max(0, Seconds);
		return FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60);
	}
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

void AShooterHUD::AddKillFeedEntry(const FString& KillerName, const FString& VictimName, FName WeaponId, bool bHeadshot)
{
	FKillFeedEntry Entry;
	Entry.Killer = KillerName;
	Entry.Victim = VictimName;
	if (const FWeaponDef* Def = FWeaponCatalog::Find(WeaponId))
	{
		Entry.WeaponName = Def->DisplayName;
	}
	Entry.bHeadshot = bHeadshot;
	Entry.Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;

	KillFeed.Insert(Entry, 0);
	if (KillFeed.Num() > 6)
	{
		KillFeed.SetNum(6);
	}
}

void AShooterHUD::NotifyHitConfirm(bool bHeadshot, bool bKill)
{
	LastHitMarkerTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	bLastHitHeadshot = bHeadshot;
	bLastHitKill = bKill;
}

void AShooterHUD::NotifyDamaged(const FVector& SourceLocation)
{
	LastDamageTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

float AShooterHUD::MeasureWidth(const FString& Text, float Scale, bool bLarge) const
{
	float W = 0.f;
	float H = 0.f;
	UFont* Font = bLarge ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	GetTextSize(Text, W, H, Font, Scale);
	return W;
}

float AShooterHUD::DrawLabel(const FString& Text, float X, float Y, const FLinearColor& Color, float Scale, bool bLarge)
{
	UFont* Font = bLarge ? GEngine->GetLargeFont() : GEngine->GetMediumFont();
	DrawText(Text, FLinearColor(0.f, 0.f, 0.f, 0.8f), X + 2.f * Scale, Y + 2.f * Scale, Font, Scale);
	DrawText(Text, Color, X, Y, Font, Scale);
	return MeasureWidth(Text, Scale, bLarge);
}

// ---------------------------------------------------------------------------
// Main draw
// ---------------------------------------------------------------------------

void AShooterHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld())
	{
		return;
	}

	const float Scale = FMath::Max(0.5f, Canvas->ClipY / 1080.f);
	const AShooterGameState* GS = GetWorld()->GetGameState<AShooterGameState>();
	const AShooterPlayerController* PC = Cast<AShooterPlayerController>(PlayerOwner);
	const AShooterCharacter* Chr = PC ? Cast<AShooterCharacter>(PC->GetPawn()) : nullptr;

	DrawDamageFlash();

	if (Chr && !Chr->IsDead())
	{
		DrawCrosshair(Chr, Scale);
		DrawHitMarker(Scale);
		DrawVitals(Chr, Scale);
	}
	else
	{
		DrawHitMarker(Scale);
	}

	DrawMatchInfo(GS, Scale);
	DrawKillFeed(Scale);
	DrawCenterMessages(GS, Chr, Scale);

	const bool bPostMatch = GS && GS->MatchPhase == EMatchPhase::PostMatch;
	if (bPostMatch || (PC && PC->IsScoreboardVisible()))
	{
		DrawScoreboard(GS, Scale);
	}
}

void AShooterHUD::DrawCrosshair(const AShooterCharacter* Chr, float Scale)
{
	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;

	// Convert the bullet cone angle to screen pixels for the current field of view.
	float FovDeg = 90.f;
	if (PlayerOwner && PlayerOwner->PlayerCameraManager)
	{
		FovDeg = PlayerOwner->PlayerCameraManager->GetFOVAngle();
	}
	const float PixelsPerRad = (Canvas->ClipX * 0.5f) / FMath::Tan(FMath::DegreesToRadians(FovDeg * 0.5f));
	const float SpreadPx = FMath::Tan(FMath::DegreesToRadians(Chr->GetCurrentSpreadDeg())) * PixelsPerRad;

	const float Gap = FMath::Clamp(SpreadPx, 3.f * Scale, 120.f * Scale);
	const float Len = 9.f * Scale;
	const float Thick = FMath::Max(1.f, 2.f * Scale);
	const FLinearColor Col(1.f, 1.f, 1.f, 0.9f);

	DrawLine(CX - Gap - Len, CY, CX - Gap, CY, Col, Thick);
	DrawLine(CX + Gap, CY, CX + Gap + Len, CY, Col, Thick);
	DrawLine(CX, CY - Gap - Len, CX, CY - Gap, Col, Thick);
	DrawLine(CX, CY + Gap, CX, CY + Gap + Len, Col, Thick);
}

void AShooterHUD::DrawHitMarker(float Scale)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const double Age = Now - LastHitMarkerTime;
	if (Age < 0.0 || Age > 0.3)
	{
		return;
	}

	const float Alpha = 1.f - static_cast<float>(Age / 0.3);
	FLinearColor Col = bLastHitKill ? Red : (bLastHitHeadshot ? Orange : White);
	Col.A = Alpha;

	const float CX = Canvas->ClipX * 0.5f;
	const float CY = Canvas->ClipY * 0.5f;
	const float In = 7.f * Scale;
	const float Out = 16.f * Scale;
	const float Thick = FMath::Max(1.f, 2.f * Scale);

	DrawLine(CX - Out, CY - Out, CX - In, CY - In, Col, Thick);
	DrawLine(CX + Out, CY - Out, CX + In, CY - In, Col, Thick);
	DrawLine(CX - Out, CY + Out, CX - In, CY + In, Col, Thick);
	DrawLine(CX + Out, CY + Out, CX + In, CY + In, Col, Thick);
}

void AShooterHUD::DrawDamageFlash()
{
	const double Age = GetWorld()->GetTimeSeconds() - LastDamageTime;
	if (Age < 0.0 || Age > 0.45)
	{
		return;
	}

	const float Alpha = 0.28f * (1.f - static_cast<float>(Age / 0.45));
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const float Edge = 0.12f;

	const FLinearColor Col(0.8f, 0.f, 0.f, Alpha);
	DrawRect(Col, 0.f, 0.f, W, H * Edge);
	DrawRect(Col, 0.f, H * (1.f - Edge), W, H * Edge);
	DrawRect(Col, 0.f, 0.f, W * Edge, H);
	DrawRect(Col, W * (1.f - Edge), 0.f, W * Edge, H);
}

void AShooterHUD::DrawVitals(const AShooterCharacter* Chr, float Scale)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	// Health bar, bottom left.
	const float BarW = 320.f * Scale;
	const float BarH = 22.f * Scale;
	const float BarX = 50.f * Scale;
	const float BarY = H - 80.f * Scale;
	const float Frac = FMath::Clamp(Chr->GetHealth() / FMath::Max(1.f, Chr->GetMaxHealth()), 0.f, 1.f);

	DrawRect(Panel, BarX - 4.f * Scale, BarY - 4.f * Scale, BarW + 8.f * Scale, BarH + 8.f * Scale);
	const FLinearColor HealthCol(
		FMath::Lerp(Red.R, 0.2f, Frac),
		FMath::Lerp(Red.G, 0.85f, Frac),
		FMath::Lerp(Red.B, 0.25f, Frac),
		1.f);
	DrawRect(HealthCol, BarX, BarY, BarW * Frac, BarH);
	DrawLabel(FString::Printf(TEXT("%d"), FMath::CeilToInt(Chr->GetHealth())), BarX, BarY - 34.f * Scale, White, Scale * 1.0f);

	// Ammo and weapon, bottom right.
	const AShooterWeapon* Weapon = Chr->GetCurrentWeapon();
	if (Weapon && Weapon->GetDef())
	{
		const FString Ammo = FString::Printf(TEXT("%d / %d"), Weapon->GetAmmoInMag(), Weapon->GetReserveAmmo());
		const float AmmoW = MeasureWidth(Ammo, Scale * 1.8f, true);
		const FLinearColor AmmoCol = Weapon->GetAmmoInMag() <= Weapon->GetDef()->MagazineSize / 4 ? Red : White;
		DrawLabel(Ammo, W - AmmoW - 60.f * Scale, H - 110.f * Scale, AmmoCol, Scale * 1.8f, true);

		const FString Name = Weapon->GetDef()->DisplayName;
		const float NameW = MeasureWidth(Name, Scale, false);
		DrawLabel(Name, W - NameW - 60.f * Scale, H - 55.f * Scale, Grey, Scale);

		if (Weapon->IsReloading())
		{
			const FString Msg = TEXT("RELOADING");
			DrawLabel(Msg, W * 0.5f - MeasureWidth(Msg, Scale) * 0.5f, H * 0.5f + 90.f * Scale, Orange, Scale);
		}
		else if (Weapon->GetAmmoInMag() == 0 && Weapon->GetReserveAmmo() == 0)
		{
			const FString Msg = TEXT("OUT OF AMMO");
			DrawLabel(Msg, W * 0.5f - MeasureWidth(Msg, Scale) * 0.5f, H * 0.5f + 90.f * Scale, Red, Scale);
		}
	}
}

void AShooterHUD::DrawMatchInfo(const AShooterGameState* GS, float Scale)
{
	if (!GS)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const bool bPost = GS->MatchPhase == EMatchPhase::PostMatch;
	const FString Clock = bPost ? FString(TEXT("MATCH OVER")) : FormatTime(GS->TimeRemaining);

	const float PanelW = 220.f * Scale;
	DrawRect(Panel, W * 0.5f - PanelW * 0.5f, 18.f * Scale, PanelW, 44.f * Scale);
	DrawLabel(Clock, W * 0.5f - MeasureWidth(Clock, Scale * 1.3f, true) * 0.5f, 22.f * Scale, White, Scale * 1.3f, true);

	// Own kills / limit
	if (const AShooterPlayerController* PC = Cast<AShooterPlayerController>(PlayerOwner))
	{
		if (const AShooterPlayerState* PS = PC->GetPlayerState<AShooterPlayerState>())
		{
			const FString Line = FString::Printf(TEXT("Kills %d / %d     Deaths %d"), PS->GetKills(), GS->ScoreLimit, PS->GetDeaths());
			DrawLabel(Line, W * 0.5f - MeasureWidth(Line, Scale) * 0.5f, 68.f * Scale, Grey, Scale);
		}
	}
}

void AShooterHUD::DrawKillFeed(float Scale)
{
	const double Now = GetWorld()->GetTimeSeconds();
	KillFeed.RemoveAll([Now](const FKillFeedEntry& E) { return Now - E.Time > 6.0; });

	const float W = Canvas->ClipX;
	float Y = 110.f * Scale;
	for (const FKillFeedEntry& E : KillFeed)
	{
		FString Line;
		if (E.Killer.IsEmpty())
		{
			Line = FString::Printf(TEXT("%s died"), *E.Victim);
		}
		else
		{
			Line = FString::Printf(TEXT("%s  [%s]%s  %s"), *E.Killer, *E.WeaponName, E.bHeadshot ? TEXT(" HEADSHOT") : TEXT(""), *E.Victim);
		}
		const float LineW = MeasureWidth(Line, Scale);
		DrawRect(Panel, W - LineW - 52.f * Scale, Y - 4.f * Scale, LineW + 24.f * Scale, 30.f * Scale);
		DrawLabel(Line, W - LineW - 40.f * Scale, Y, E.bHeadshot ? Orange : White, Scale);
		Y += 34.f * Scale;
	}
}

void AShooterHUD::DrawCenterMessages(const AShooterGameState* GS, const AShooterCharacter* Chr, float Scale)
{
	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;

	if (GS && GS->MatchPhase == EMatchPhase::PostMatch)
	{
		const FString Title = GS->WinnerName.IsEmpty() ? FString(TEXT("MATCH OVER")) : FString::Printf(TEXT("%s WINS"), *GS->WinnerName.ToUpper());
		DrawLabel(Title, W * 0.5f - MeasureWidth(Title, Scale * 2.f, true) * 0.5f, H * 0.18f, Orange, Scale * 2.f, true);

		const FString Next = FString::Printf(TEXT("Next match in %d"), GS->TimeRemaining);
		DrawLabel(Next, W * 0.5f - MeasureWidth(Next, Scale) * 0.5f, H * 0.18f + 70.f * Scale, Grey, Scale);
		return;
	}

	if (!Chr || Chr->IsDead())
	{
		const FString Msg = TEXT("ELIMINATED");
		DrawLabel(Msg, W * 0.5f - MeasureWidth(Msg, Scale * 1.8f, true) * 0.5f, H * 0.35f, Red, Scale * 1.8f, true);
		const FString Sub = TEXT("Respawning...");
		DrawLabel(Sub, W * 0.5f - MeasureWidth(Sub, Scale) * 0.5f, H * 0.35f + 64.f * Scale, Grey, Scale);
	}
}

void AShooterHUD::DrawScoreboard(const AShooterGameState* GS, float Scale)
{
	if (!GS)
	{
		return;
	}

	const float W = Canvas->ClipX;
	const float H = Canvas->ClipY;
	const TArray<AShooterPlayerState*> Players = GS->GetSortedPlayers();

	const float PanelW = 720.f * Scale;
	const float RowH = 34.f * Scale;
	const float PanelH = RowH * (Players.Num() + 2) + 30.f * Scale;
	const float X = W * 0.5f - PanelW * 0.5f;
	float Y = H * 0.5f - PanelH * 0.5f;

	DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.72f), X, Y, PanelW, PanelH);
	Y += 14.f * Scale;

	const float ColName = X + 24.f * Scale;
	const float ColKills = X + PanelW - 260.f * Scale;
	const float ColDeaths = X + PanelW - 160.f * Scale;
	const float ColPing = X + PanelW - 70.f * Scale;

	DrawLabel(TEXT("PLAYER"), ColName, Y, Orange, Scale);
	DrawLabel(TEXT("KILLS"), ColKills, Y, Orange, Scale);
	DrawLabel(TEXT("DEATHS"), ColDeaths, Y, Orange, Scale);
	DrawLabel(TEXT("PING"), ColPing, Y, Orange, Scale);
	Y += RowH;

	for (const AShooterPlayerState* PS : Players)
	{
		if (!PS)
		{
			continue;
		}
		const bool bMe = PlayerOwner && PS == PlayerOwner->PlayerState;
		const FLinearColor Col = bMe ? FLinearColor(0.6f, 0.9f, 1.f) : White;
		if (bMe)
		{
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.08f), X + 8.f * Scale, Y - 2.f * Scale, PanelW - 16.f * Scale, RowH - 2.f * Scale);
		}
		DrawLabel(PS->GetPlayerName(), ColName, Y, Col, Scale);
		DrawLabel(FString::FromInt(PS->GetKills()), ColKills, Y, Col, Scale);
		DrawLabel(FString::FromInt(PS->GetDeaths()), ColDeaths, Y, Col, Scale);
		DrawLabel(FString::FromInt(FMath::RoundToInt(PS->GetPingInMilliseconds())), ColPing, Y, Col, Scale);
		Y += RowH;
	}
}
