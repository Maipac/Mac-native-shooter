#include "Weapons/ShooterWeaponCatalog.h"

namespace
{
	TArray<FWeaponDef> BuildCatalog()
	{
		TArray<FWeaponDef> Out;

		{
			FWeaponDef D;
			D.Id = FName("ARX7");
			D.DisplayName = TEXT("ARX-7 Assault Rifle");
			D.Slot = EWeaponSlot::Primary;
			D.Damage = 24.f;
			D.RoundsPerMinute = 700.f;
			D.bAutomatic = true;
			D.MagazineSize = 30;
			D.MaxReserveAmmo = 150;
			D.ReloadTime = 2.2f;
			D.Range = 12000.f;
			D.HipSpreadDeg = 2.2f;
			D.AdsSpreadDeg = 0.2f;
			D.RecoilPitchDeg = 0.55f;
			D.RecoilYawDeg = 0.25f;
			D.AdsFov = 62.f;
			D.BodySize = FVector(52.f, 5.f, 10.f);
			D.BarrelLength = 26.f;
			D.StockSize = FVector(20.f, 4.f, 9.f);
			D.MagSize = FVector(4.f, 3.f, 17.f);
			D.Color = FLinearColor(0.04f, 0.045f, 0.04f);
			D.Price = 0;
			Out.Add(D);
		}
		{
			FWeaponDef D;
			D.Id = FName("SMX9");
			D.DisplayName = TEXT("SMX-9 Submachine Gun");
			D.Slot = EWeaponSlot::Primary;
			D.Damage = 18.f;
			D.RoundsPerMinute = 900.f;
			D.bAutomatic = true;
			D.MagazineSize = 32;
			D.MaxReserveAmmo = 160;
			D.ReloadTime = 1.8f;
			D.Range = 7000.f;
			D.HipSpreadDeg = 1.6f;
			D.AdsSpreadDeg = 0.3f;
			D.MoveSpreadAddDeg = 0.8f;
			D.RecoilPitchDeg = 0.4f;
			D.RecoilYawDeg = 0.3f;
			D.AdsFov = 68.f;
			D.BodySize = FVector(38.f, 5.f, 9.f);
			D.BarrelLength = 14.f;
			D.StockSize = FVector(14.f, 3.f, 7.f);
			D.MagSize = FVector(3.f, 3.f, 18.f);
			D.Color = FLinearColor(0.08f, 0.07f, 0.05f);
			D.Price = 1500;
			Out.Add(D);
		}
		{
			FWeaponDef D;
			D.Id = FName("P12");
			D.DisplayName = TEXT("P-12 Pistol");
			D.Slot = EWeaponSlot::Secondary;
			D.Damage = 30.f;
			D.RoundsPerMinute = 360.f;
			D.bAutomatic = false;
			D.MagazineSize = 12;
			D.MaxReserveAmmo = 60;
			D.ReloadTime = 1.5f;
			D.Range = 6000.f;
			D.HipSpreadDeg = 1.5f;
			D.AdsSpreadDeg = 0.35f;
			D.MoveSpreadAddDeg = 1.0f;
			D.RecoilPitchDeg = 0.9f;
			D.RecoilYawDeg = 0.2f;
			D.AdsFov = 72.f;
			D.BodySize = FVector(16.f, 3.f, 6.f);
			D.BarrelLength = 6.f;
			D.StockSize = FVector(0.f, 0.f, 0.f);
			D.MagSize = FVector(3.f, 2.5f, 9.f);
			D.Color = FLinearColor(0.03f, 0.03f, 0.035f);
			D.Price = 0;
			Out.Add(D);
		}

		return Out;
	}
}

const TArray<FWeaponDef>& FWeaponCatalog::GetAll()
{
	static const TArray<FWeaponDef> Catalog = BuildCatalog();
	return Catalog;
}

const FWeaponDef* FWeaponCatalog::Find(FName Id)
{
	for (const FWeaponDef& D : GetAll())
	{
		if (D.Id == Id)
		{
			return &D;
		}
	}
	return nullptr;
}

FName FWeaponCatalog::DefaultPrimary()
{
	return FName("ARX7");
}

FName FWeaponCatalog::DefaultSecondary()
{
	return FName("P12");
}
