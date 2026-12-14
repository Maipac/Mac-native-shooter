#pragma once

#include "CoreMinimal.h"

enum class EWeaponSlot : uint8
{
	Primary,
	Secondary
};

/**
 * Static description of a weapon (stats + procedural look).
 * All weapons are defined in code in ShooterWeaponCatalog.cpp, so the shop and the
 * loadout menu can read the same table later.
 */
struct FWeaponDef
{
	FName Id;
	FString DisplayName;
	EWeaponSlot Slot = EWeaponSlot::Primary;

	// --- Combat ---
	float Damage = 25.f;
	float HeadshotMultiplier = 2.f;
	float LegMultiplier = 0.8f;
	float RoundsPerMinute = 600.f;
	bool bAutomatic = true;
	int32 MagazineSize = 30;
	int32 MaxReserveAmmo = 120;
	float ReloadTime = 2.f;
	float Range = 9000.f; // cm

	// --- Accuracy (degrees, half-angle of the bullet cone) ---
	float HipSpreadDeg = 2.f;
	float AdsSpreadDeg = 0.25f;
	float MoveSpreadAddDeg = 1.5f;
	float AirSpreadAddDeg = 3.f;

	// --- Recoil (degrees kicked into the view per shot) ---
	float RecoilPitchDeg = 0.6f;
	float RecoilYawDeg = 0.25f;

	// --- Handling ---
	float AdsFov = 65.f;

	// --- Procedural look (cm): body box, barrel box, stock box, magazine box ---
	FVector BodySize = FVector(50.f, 5.f, 9.f);
	float BarrelLength = 25.f;
	FVector StockSize = FVector(18.f, 4.f, 8.f);
	FVector MagSize = FVector(4.f, 3.f, 16.f);
	FLinearColor Color = FLinearColor(0.05f, 0.05f, 0.05f);

	// --- Shop (milestone 4) ---
	int32 Price = 0;
};

class FWeaponCatalog
{
public:
	static const FWeaponDef* Find(FName Id);
	static const TArray<FWeaponDef>& GetAll();

	static FName DefaultPrimary();
	static FName DefaultSecondary();
};
