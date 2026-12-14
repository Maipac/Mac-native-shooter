#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/EngineTypes.h"
#include "Weapons/ShooterWeaponCatalog.h"
#include "ShooterWeapon.generated.h"

class AShooterCharacter;
class UPointLightComponent;
class USceneComponent;

/** Replicated description of the last shot, used to play effects on every machine. */
USTRUCT()
struct FWeaponShotNotify
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize ImpactPoint = FVector_NetQuantize(ForceInit);

	UPROPERTY()
	FVector_NetQuantizeNormal ImpactNormal = FVector_NetQuantizeNormal(ForceInit);

	/** Increases with every shot so identical consecutive shots still replicate. */
	UPROPERTY()
	uint8 Counter = 0;

	/** 0 = missed everything, 1 = hit the world, 2 = hit a player. */
	UPROPERTY()
	uint8 HitType = 0;
};

/**
 * A hitscan weapon. The server decides everything (fire rate, ammo, spread, damage);
 * clients only receive the shot notification for tracers, muzzle flash and recoil.
 * The look is built from basic shapes (see ShooterWeaponCatalog for the dimensions).
 */
UCLASS(NotBlueprintable)
class NATIVESHOOTER_API AShooterWeapon : public AActor
{
	GENERATED_BODY()

public:
	AShooterWeapon();

	virtual void Tick(float DeltaSeconds) override;
	virtual void OnRep_Owner() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server: sets which weapon this is and fills the ammo. */
	void InitWeapon(FName InWeaponId);

	FName GetWeaponId() const { return WeaponId; }
	const FWeaponDef* GetDef() const { return Def; }

	// ---- Server-side control ----
	void SetEquipped(bool bNewEquipped);
	void SetWantsToFire(bool bFire);
	void StartReload();
	void CancelReload();

	// ---- State for the HUD (ammo values are replicated to the owner only) ----
	int32 GetAmmoInMag() const { return AmmoInMag; }
	int32 GetReserveAmmo() const { return ReserveAmmo; }
	bool IsReloading() const { return bReloading; }

	FVector GetMuzzleLocation() const;

	/** Attaches this weapon to the weapon holder of its owning character. */
	void AttachToOwnerHolder();

private:
	void ApplyWeaponId();
	void BuildVisuals();
	void FireOnce(AShooterCharacter& Shooter);
	void FinishReload();
	void PlayShotEffects();
	void HideMuzzleFlash();

	UFUNCTION()
	void OnRep_WeaponId();

	UFUNCTION()
	void OnRep_ShotNotify();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> Muzzle;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> MuzzleFlash;

	UPROPERTY(ReplicatedUsing = OnRep_WeaponId)
	FName WeaponId;

	UPROPERTY(Replicated)
	int32 AmmoInMag = 0;

	UPROPERTY(Replicated)
	int32 ReserveAmmo = 0;

	UPROPERTY(Replicated)
	bool bReloading = false;

	UPROPERTY(ReplicatedUsing = OnRep_ShotNotify)
	FWeaponShotNotify ShotNotify;

	const FWeaponDef* Def = nullptr;
	bool bVisualsBuilt = false;

	// Server-only state
	bool bEquipped = false;
	bool bWantsToFire = false;
	bool bFirePending = false;
	double NextFireTime = 0.0;
	FTimerHandle ReloadTimer;
	FTimerHandle FlashTimer;
};
