#include "Weapons/ShooterWeapon.h"

#include "NativeShooter.h"
#include "Character/ShooterCharacter.h"
#include "Core/ShooterGameState.h"
#include "Weapons/ShooterEffectActor.h"
#include "World/ShooterVisuals.h"

#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

AShooterWeapon::AShooterWeapon()
{
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
	SetReplicateMovement(false);
	bNetUseOwnerRelevancy = true;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Movable);
	SetRootComponent(Root);

	Muzzle = CreateDefaultSubobject<USceneComponent>(TEXT("Muzzle"));
	Muzzle->SetupAttachment(Root);

	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
	MuzzleFlash->SetupAttachment(Muzzle);
	MuzzleFlash->SetMobility(EComponentMobility::Movable);
	MuzzleFlash->SetIntensity(6000.f);
	MuzzleFlash->SetAttenuationRadius(500.f);
	MuzzleFlash->SetLightColor(FLinearColor(1.f, 0.75f, 0.35f));
	MuzzleFlash->SetCastShadows(false);
	MuzzleFlash->SetVisibility(false);
}

void AShooterWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AShooterWeapon, WeaponId);
	DOREPLIFETIME(AShooterWeapon, ShotNotify);
	DOREPLIFETIME_CONDITION(AShooterWeapon, AmmoInMag, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AShooterWeapon, ReserveAmmo, COND_OwnerOnly);
	DOREPLIFETIME_CONDITION(AShooterWeapon, bReloading, COND_OwnerOnly);
}

void AShooterWeapon::OnRep_Owner()
{
	Super::OnRep_Owner();
	AttachToOwnerHolder();
}

void AShooterWeapon::AttachToOwnerHolder()
{
	if (AShooterCharacter* Chr = Cast<AShooterCharacter>(GetOwner()))
	{
		if (USceneComponent* Holder = Chr->GetWeaponHolder())
		{
			AttachToComponent(Holder, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
	}
}

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

void AShooterWeapon::InitWeapon(FName InWeaponId)
{
	WeaponId = InWeaponId;
	ApplyWeaponId();

	if (Def)
	{
		AmmoInMag = Def->MagazineSize;
		ReserveAmmo = Def->MaxReserveAmmo;
	}

	AttachToOwnerHolder();
	SetEquipped(false);
}

void AShooterWeapon::OnRep_WeaponId()
{
	ApplyWeaponId();
}

void AShooterWeapon::ApplyWeaponId()
{
	Def = FWeaponCatalog::Find(WeaponId);
	if (Def)
	{
		BuildVisuals();
	}
}

void AShooterWeapon::BuildVisuals()
{
	if (!Def || bVisualsBuilt || IsNetMode(NM_DedicatedServer))
	{
		return;
	}
	bVisualsBuilt = true;

	const FWeaponDef& D = *Def;
	const FLinearColor Body = D.Color;
	const FLinearColor Light(Body.R * 1.8f, Body.G * 1.8f, Body.B * 1.8f);
	const FLinearColor Dark(Body.R * 0.6f, Body.G * 0.6f, Body.B * 0.6f);

	// Weapon space: +X points forward, body centred on the origin.
	ShooterVisuals::AddShape(this, Root, EShooterShape::Cube, FVector::ZeroVector, FRotator::ZeroRotator, D.BodySize, Body);

	const float BarrelZ = D.BodySize.Z * 0.2f;
	ShooterVisuals::AddShape(this, Root, EShooterShape::Cube,
		FVector(D.BodySize.X * 0.5f + D.BarrelLength * 0.5f, 0.f, BarrelZ), FRotator::ZeroRotator,
		FVector(D.BarrelLength, 2.6f, 2.6f), Dark);

	if (D.StockSize.X > 0.f)
	{
		ShooterVisuals::AddShape(this, Root, EShooterShape::Cube,
			FVector(-D.BodySize.X * 0.5f - D.StockSize.X * 0.5f, 0.f, -D.BodySize.Z * 0.1f), FRotator::ZeroRotator,
			D.StockSize, Body);
	}

	ShooterVisuals::AddShape(this, Root, EShooterShape::Cube,
		FVector(D.BodySize.X * 0.1f, 0.f, -D.BodySize.Z * 0.5f - D.MagSize.Z * 0.5f), FRotator::ZeroRotator,
		D.MagSize, Light);

	ShooterVisuals::AddShape(this, Root, EShooterShape::Cube,
		FVector(-D.BodySize.X * 0.3f, 0.f, -D.BodySize.Z * 0.5f - 5.f), FRotator(-15.f, 0.f, 0.f),
		FVector(3.5f, 3.f, 10.f), Dark);

	Muzzle->SetRelativeLocation(FVector(D.BodySize.X * 0.5f + D.BarrelLength, 0.f, BarrelZ));
}

FVector AShooterWeapon::GetMuzzleLocation() const
{
	return Muzzle ? Muzzle->GetComponentLocation() : GetActorLocation();
}

// ---------------------------------------------------------------------------
// Server-side control
// ---------------------------------------------------------------------------

void AShooterWeapon::SetEquipped(bool bNewEquipped)
{
	if (!HasAuthority())
	{
		return;
	}

	bEquipped = bNewEquipped;
	SetActorHiddenInGame(!bNewEquipped);

	if (!bNewEquipped)
	{
		bWantsToFire = false;
		bFirePending = false;
		CancelReload();
	}
	else if (Def && AmmoInMag <= 0 && ReserveAmmo > 0)
	{
		StartReload();
	}
}

void AShooterWeapon::SetWantsToFire(bool bFire)
{
	if (!HasAuthority())
	{
		return;
	}

	if (bFire && !bWantsToFire)
	{
		// Remember the press even if it is released before the next tick (quick clicks with semi-auto).
		bFirePending = true;
	}
	bWantsToFire = bFire;
}

void AShooterWeapon::StartReload()
{
	if (!HasAuthority() || !Def || bReloading || AmmoInMag >= Def->MagazineSize || ReserveAmmo <= 0)
	{
		return;
	}

	bReloading = true;
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &AShooterWeapon::FinishReload, Def->ReloadTime, false);
}

void AShooterWeapon::CancelReload()
{
	if (bReloading)
	{
		GetWorldTimerManager().ClearTimer(ReloadTimer);
		bReloading = false;
	}
}

void AShooterWeapon::FinishReload()
{
	if (!Def)
	{
		return;
	}

	const int32 Needed = Def->MagazineSize - AmmoInMag;
	const int32 Take = FMath::Min(Needed, ReserveAmmo);
	AmmoInMag += Take;
	ReserveAmmo -= Take;
	bReloading = false;
}

void AShooterWeapon::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!HasAuthority() || !Def || !bEquipped || bReloading)
	{
		return;
	}

	AShooterCharacter* Shooter = Cast<AShooterCharacter>(GetOwner());
	if (!Shooter || Shooter->IsDead())
	{
		return;
	}

	if (!bWantsToFire && !bFirePending)
	{
		return;
	}

	const AShooterGameState* GS = GetWorld()->GetGameState<AShooterGameState>();
	if (GS && GS->MatchPhase != EMatchPhase::InProgress)
	{
		bFirePending = false;
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (Now < NextFireTime)
	{
		return;
	}

	if (AmmoInMag <= 0)
	{
		bFirePending = false;
		StartReload();
		return;
	}

	FireOnce(*Shooter);
	bFirePending = false;

	const double Interval = 60.0 / FMath::Max(1.f, Def->RoundsPerMinute);
	NextFireTime = (Now - NextFireTime > Interval) ? Now + Interval : NextFireTime + Interval;

	if (!Def->bAutomatic)
	{
		bWantsToFire = false;
	}
	if (AmmoInMag <= 0)
	{
		StartReload();
	}
}

void AShooterWeapon::FireOnce(AShooterCharacter& Shooter)
{
	--AmmoInMag;

	const FVector Start = Shooter.GetPawnViewLocation();
	const FVector AimDir = Shooter.GetBaseAimRotation().Vector();
	const float SpreadDeg = Shooter.GetCurrentSpreadDeg();
	const FVector Dir = FMath::VRandCone(AimDir, FMath::DegreesToRadians(SpreadDeg));
	const FVector End = Start + Dir * Def->Range;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ShooterWeaponTrace), /*bTraceComplex*/ false, &Shooter);
	Params.AddIgnoredActor(this);

	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	FWeaponShotNotify Notify;
	Notify.Counter = static_cast<uint8>(ShotNotify.Counter + 1);

	if (bHit)
	{
		Notify.ImpactPoint = FVector_NetQuantize(Hit.ImpactPoint);
		Notify.ImpactNormal = FVector_NetQuantizeNormal(Hit.ImpactNormal);

		AShooterCharacter* Victim = Cast<AShooterCharacter>(Hit.GetActor());
		Notify.HitType = Victim ? 2 : 1;

		if (Victim && !Victim->IsDead())
		{
			float Damage = Def->Damage;

			// Damage drops off over the second half of the range.
			const float Dist = static_cast<float>(FVector::Dist(Start, Hit.ImpactPoint));
			const float Falloff = FMath::Clamp((Dist - Def->Range * 0.5f) / (Def->Range * 0.5f), 0.f, 1.f);
			Damage *= FMath::Lerp(1.f, 0.65f, Falloff);

			const UPrimitiveComponent* HitComp = Hit.GetComponent();
			if (HitComp && HitComp->ComponentHasTag(FName("Head")))
			{
				Damage *= Def->HeadshotMultiplier;
			}
			else if (HitComp && HitComp->ComponentHasTag(FName("Legs")))
			{
				Damage *= Def->LegMultiplier;
			}

			UGameplayStatics::ApplyPointDamage(Victim, Damage, Dir, Hit, Shooter.GetController(), this, UDamageType::StaticClass());
		}
	}
	else
	{
		Notify.ImpactPoint = FVector_NetQuantize(End);
		Notify.ImpactNormal = FVector_NetQuantizeNormal(-Dir);
		Notify.HitType = 0;
	}

	ShotNotify = Notify;

	// A listen server host never receives its own RepNotify, so play the effects directly.
	if (!IsNetMode(NM_DedicatedServer))
	{
		PlayShotEffects();
	}
}

// ---------------------------------------------------------------------------
// Client effects
// ---------------------------------------------------------------------------

void AShooterWeapon::OnRep_ShotNotify()
{
	if (ShotNotify.Counter != 0)
	{
		PlayShotEffects();
	}
}

void AShooterWeapon::PlayShotEffects()
{
	if (IsNetMode(NM_DedicatedServer) || !Def)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	MuzzleFlash->SetVisibility(true);
	World->GetTimerManager().SetTimer(FlashTimer, this, &AShooterWeapon::HideMuzzleFlash, 0.04f, false);

	AShooterEffectActor::SpawnTracer(World, GetMuzzleLocation(), ShotNotify.ImpactPoint);
	if (ShotNotify.HitType != 0)
	{
		AShooterEffectActor::SpawnImpact(World, ShotNotify.ImpactPoint, ShotNotify.ImpactNormal, ShotNotify.HitType == 2);
	}

	if (AShooterCharacter* Chr = Cast<AShooterCharacter>(GetOwner()))
	{
		if (Chr->IsLocallyControlled())
		{
			Chr->ApplyRecoil(Def->RecoilPitchDeg, FMath::FRandRange(-Def->RecoilYawDeg, Def->RecoilYawDeg));
		}
	}
}

void AShooterWeapon::HideMuzzleFlash()
{
	if (MuzzleFlash)
	{
		MuzzleFlash->SetVisibility(false);
	}
}
