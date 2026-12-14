#include "Character/ShooterCharacter.h"

#include "NativeShooter.h"
#include "Character/ShooterMovementComponent.h"
#include "Core/ShooterGameMode.h"
#include "Core/ShooterGameState.h"
#include "Core/ShooterPlayerController.h"
#include "Core/ShooterPlayerState.h"
#include "Weapons/ShooterWeapon.h"
#include "Weapons/ShooterWeaponCatalog.h"
#include "World/ShooterVisuals.h"

#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr float StandEyeHeight = 64.f;
	constexpr float CrouchEyeHeight = 40.f;

	const FVector HipOffset(42.f, 17.f, -14.f);
	const FVector AdsOffset(42.f, 0.f, -9.f);
}

AShooterCharacter::AShooterCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UShooterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 88.f);
	// Only the body hit zones should catch bullets, not the capsule.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

	// There is no skeletal mesh yet (placeholder body is built from shapes).
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BaseEyeHeight = StandEyeHeight;
	CrouchedEyeHeight = CrouchEyeHeight;
	CurrentEyeHeight = StandEyeHeight;

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = true;
	bUseControllerRotationRoll = false;

	AimPivot = CreateDefaultSubobject<USceneComponent>(TEXT("AimPivot"));
	AimPivot->SetupAttachment(GetCapsuleComponent());
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, StandEyeHeight));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(AimPivot);
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(DefaultFov);

	WeaponHolder = CreateDefaultSubobject<USceneComponent>(TEXT("WeaponHolder"));
	WeaponHolder->SetupAttachment(AimPivot);
	WeaponHolder->SetRelativeLocation(HipOffset);

	BodyRoot = CreateDefaultSubobject<USceneComponent>(TEXT("BodyRoot"));
	BodyRoot->SetupAttachment(GetCapsuleComponent());
}

UShooterMovementComponent* AShooterCharacter::GetShooterMovement() const
{
	return Cast<UShooterMovementComponent>(GetCharacterMovement());
}

void AShooterCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION(AShooterCharacter, Health, COND_OwnerOnly);
	DOREPLIFETIME(AShooterCharacter, bIsDead);
	DOREPLIFETIME(AShooterCharacter, Weapons);
	DOREPLIFETIME(AShooterCharacter, CurrentWeapon);
}

// ---------------------------------------------------------------------------
// Lifecycle
// ---------------------------------------------------------------------------

void AShooterCharacter::BeginPlay()
{
	Super::BeginPlay();

	BuildBodyVisuals();

	// Late joiners can receive a character that is already dead.
	if (bIsDead)
	{
		OnRep_IsDead();
	}
}

void AShooterCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (HasAuthority())
	{
		Health = MaxHealth;
		SpawnLoadout();
	}
}

void AShooterCharacter::Destroyed()
{
	if (HasAuthority())
	{
		for (AShooterWeapon* Weapon : Weapons)
		{
			if (Weapon)
			{
				Weapon->Destroy();
			}
		}
	}
	Super::Destroyed();
}

void AShooterCharacter::SpawnLoadout()
{
	if (Weapons.Num() > 0)
	{
		return;
	}

	FName PrimaryId = FWeaponCatalog::DefaultPrimary();
	FName SecondaryId = FWeaponCatalog::DefaultSecondary();
	if (const AShooterPlayerState* PS = GetPlayerState<AShooterPlayerState>())
	{
		PrimaryId = PS->GetPrimaryWeaponId();
		SecondaryId = PS->GetSecondaryWeaponId();
	}

	const FName Ids[] = { PrimaryId, SecondaryId };
	for (const FName& Id : Ids)
	{
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.Instigator = this;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		AShooterWeapon* Weapon = GetWorld()->SpawnActor<AShooterWeapon>(AShooterWeapon::StaticClass(), GetActorTransform(), Params);
		if (Weapon)
		{
			Weapon->InitWeapon(Id);
			Weapons.Add(Weapon);
		}
	}

	if (Weapons.Num() > 0)
	{
		EquipWeaponServer(Weapons[0]);
	}
}

void AShooterCharacter::EquipWeaponServer(AShooterWeapon* NewWeapon)
{
	for (AShooterWeapon* Weapon : Weapons)
	{
		if (Weapon)
		{
			Weapon->SetEquipped(Weapon == NewWeapon);
		}
	}
	CurrentWeapon = NewWeapon;
}

// ---------------------------------------------------------------------------
// Body (placeholder visuals + hit zones)
// ---------------------------------------------------------------------------

void AShooterCharacter::AddBodyPart(bool bSphere, const FVector& Location, const FVector& SizeCm, const FLinearColor& Color, FName Tag)
{
	UShapeComponent* Hit = nullptr;
	if (bSphere)
	{
		USphereComponent* Sphere = NewObject<USphereComponent>(this);
		Sphere->SetSphereRadius(SizeCm.X * 0.5f);
		Hit = Sphere;
	}
	else
	{
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetBoxExtent(SizeCm * 0.5f);
		Hit = Box;
	}

	Hit->SetupAttachment(BodyRoot);
	Hit->SetRelativeLocation(Location);
	Hit->SetCanEverAffectNavigation(false);
	Hit->SetGenerateOverlapEvents(false);
	Hit->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Hit->SetCollisionObjectType(ECC_Pawn);
	Hit->SetCollisionResponseToAllChannels(ECR_Ignore);
	Hit->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	if (!Tag.IsNone())
	{
		Hit->ComponentTags.Add(Tag);
	}
	Hit->RegisterComponent();

	// The visible shape rides on the hit zone, so ragdolling the hit zone moves it too.
	UStaticMeshComponent* Visual = ShooterVisuals::AddShape(this, Hit,
		bSphere ? EShooterShape::Sphere : EShooterShape::Cube,
		FVector::ZeroVector, FRotator::ZeroRotator, SizeCm, Color);
	if (Visual)
	{
		Visual->SetOwnerNoSee(true); // the owner never sees their own body
	}

	BodyParts.Add(Hit);
}

void AShooterCharacter::BuildBodyVisuals()
{
	if (bBodyBuilt)
	{
		return;
	}
	bBodyBuilt = true;

	const FLinearColor Trousers(0.06f, 0.07f, 0.05f);
	const FLinearColor Jacket(0.12f, 0.15f, 0.09f);
	const FLinearColor Skin(0.55f, 0.40f, 0.30f);

	// Offsets are relative to the capsule centre; the feet are at Z = -88.
	AddBodyPart(false, FVector(0.f, 0.f, -48.f), FVector(30.f, 22.f, 80.f), Trousers, FName("Legs"));
	AddBodyPart(false, FVector(0.f, 0.f, 20.f), FVector(38.f, 24.f, 56.f), Jacket, FName("Torso"));
	AddBodyPart(false, FVector(0.f, 25.f, 18.f), FVector(11.f, 11.f, 46.f), Jacket, FName("Torso"));
	AddBodyPart(false, FVector(0.f, -25.f, 18.f), FVector(11.f, 11.f, 46.f), Jacket, FName("Torso"));
	AddBodyPart(true, FVector(0.f, 0.f, 64.f), FVector(22.f, 22.f, 22.f), Skin, FName("Head"));
}

void AShooterCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	// Capsule shrinks from 88 to 60 half height: squash the blocky body to match.
	BodyRoot->SetRelativeScale3D(FVector(1.f, 1.f, 0.73f));
	BodyRoot->SetRelativeLocation(FVector(0.f, 0.f, 4.f));
}

void AShooterCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	BodyRoot->SetRelativeScale3D(FVector::OneVector);
	BodyRoot->SetRelativeLocation(FVector::ZeroVector);
}

// ---------------------------------------------------------------------------
// Tick: view, weapon pose, health regeneration
// ---------------------------------------------------------------------------

FVector AShooterCharacter::GetPawnViewLocation() const
{
	return GetActorLocation() + FVector(0.f, 0.f, CurrentEyeHeight);
}

void AShooterCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Eye height follows the stance smoothly (on every machine, so the server's trace origin matches the camera).
	const float TargetEye = bIsCrouched ? CrouchEyeHeight : StandEyeHeight;
	CurrentEyeHeight = FMath::FInterpTo(CurrentEyeHeight, TargetEye, DeltaSeconds, 14.f);
	AimPivot->SetRelativeLocation(FVector(0.f, 0.f, CurrentEyeHeight));
	AimPivot->SetWorldRotation(GetBaseAimRotation());

	if (IsLocallyControlled())
	{
		const UShooterMovementComponent* Move = GetShooterMovement();
		const bool bAiming = Move && Move->bWantsToAim && !bIsDead;
		AdsAlpha = FMath::FInterpTo(AdsAlpha, bAiming ? 1.f : 0.f, DeltaSeconds, 12.f);

		const FWeaponDef* Def = CurrentWeapon ? CurrentWeapon->GetDef() : nullptr;
		const float AdsFov = Def ? Def->AdsFov : DefaultFov;
		Camera->SetFieldOfView(FMath::Lerp(DefaultFov, AdsFov, AdsAlpha));
	}

	WeaponKick = FMath::FInterpTo(WeaponKick, 0.f, DeltaSeconds, 18.f);
	const FVector Pose = FMath::Lerp(HipOffset, AdsOffset, AdsAlpha) - FVector(WeaponKick * 3.f, 0.f, 0.f);
	WeaponHolder->SetRelativeLocation(Pose);

	// Health regenerates after a few seconds without damage.
	if (HasAuthority() && !bIsDead && Health < MaxHealth)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (Now - LastDamageTime > RegenDelay)
		{
			Health = FMath::Min(MaxHealth, Health + RegenPerSecond * DeltaSeconds);
		}
	}
}

float AShooterCharacter::GetLookSensitivityMultiplier() const
{
	return FMath::Lerp(1.f, 0.6f, AdsAlpha);
}

void AShooterCharacter::ApplyRecoil(float PitchDeg, float YawDeg)
{
	WeaponKick = 1.f;

	if (AController* C = GetController())
	{
		FRotator Rot = C->GetControlRotation();
		Rot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rot.Pitch + PitchDeg), -85.f, 85.f);
		Rot.Yaw += YawDeg;
		C->SetControlRotation(Rot);
	}
}

float AShooterCharacter::GetCurrentSpreadDeg() const
{
	const FWeaponDef* Def = CurrentWeapon ? CurrentWeapon->GetDef() : nullptr;
	if (!Def)
	{
		return 0.f;
	}

	const UShooterMovementComponent* Move = GetShooterMovement();
	const bool bAds = Move && Move->bWantsToAim;
	float Spread = bAds ? Def->AdsSpreadDeg : Def->HipSpreadDeg;

	const float WalkSpeed = Move ? FMath::Max(1.f, Move->MaxWalkSpeed) : 400.f;
	Spread += Def->MoveSpreadAddDeg * FMath::Clamp(static_cast<float>(GetVelocity().Size2D()) / WalkSpeed, 0.f, 1.5f);

	if (GetCharacterMovement() && GetCharacterMovement()->IsFalling())
	{
		Spread += Def->AirSpreadAddDeg;
	}
	if (bIsCrouched)
	{
		Spread *= 0.7f;
	}
	return Spread;
}

// ---------------------------------------------------------------------------
// Input entry points
// ---------------------------------------------------------------------------

void AShooterCharacter::MoveInput(const FVector2D& Axis)
{
	if (bIsDead)
	{
		return;
	}
	AddMovementInput(GetActorForwardVector(), static_cast<float>(Axis.Y));
	AddMovementInput(GetActorRightVector(), static_cast<float>(Axis.X));
}

void AShooterCharacter::SetSprintInput(bool bSprint)
{
	if (UShooterMovementComponent* Move = GetShooterMovement())
	{
		Move->bWantsToSprint = bSprint && !bIsDead;
	}
}

void AShooterCharacter::ToggleCrouchInput()
{
	if (bIsDead)
	{
		return;
	}
	SetSprintInput(false);
	if (bIsCrouched)
	{
		UnCrouch();
	}
	else
	{
		Crouch();
	}
}

void AShooterCharacter::SetAimInput(bool bAim)
{
	if (UShooterMovementComponent* Move = GetShooterMovement())
	{
		Move->bWantsToAim = bAim && !bIsDead;
	}
}

void AShooterCharacter::SetFireInput(bool bFire)
{
	if (bIsDead && bFire)
	{
		return;
	}
	if (bFire)
	{
		// Shooting ends a sprint.
		SetSprintInput(false);
	}
	ServerSetFiring(bFire);
}

void AShooterCharacter::ReloadInput()
{
	if (!bIsDead)
	{
		ServerReload();
	}
}

void AShooterCharacter::EquipSlotInput(int32 SlotIndex)
{
	if (!bIsDead)
	{
		ServerEquipSlot(SlotIndex);
	}
}

void AShooterCharacter::ServerSetFiring_Implementation(bool bFiring)
{
	if (bIsDead && bFiring)
	{
		return;
	}
	if (CurrentWeapon)
	{
		CurrentWeapon->SetWantsToFire(bFiring);
	}
}

void AShooterCharacter::ServerReload_Implementation()
{
	if (!bIsDead && CurrentWeapon)
	{
		CurrentWeapon->StartReload();
	}
}

void AShooterCharacter::ServerEquipSlot_Implementation(int32 SlotIndex)
{
	if (bIsDead || !Weapons.IsValidIndex(SlotIndex) || !Weapons[SlotIndex] || Weapons[SlotIndex] == CurrentWeapon)
	{
		return;
	}
	EquipWeaponServer(Weapons[SlotIndex]);
}

// ---------------------------------------------------------------------------
// Damage and death (server)
// ---------------------------------------------------------------------------

float AShooterCharacter::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (!HasAuthority() || bIsDead || DamageAmount <= 0.f)
	{
		return 0.f;
	}

	const AShooterGameState* GS = GetWorld()->GetGameState<AShooterGameState>();
	if (GS && GS->MatchPhase != EMatchPhase::InProgress)
	{
		return 0.f;
	}

	const float Applied = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Applied <= 0.f)
	{
		return 0.f;
	}

	Health = FMath::Max(0.f, Health - Applied);
	LastDamageTime = GetWorld()->GetTimeSeconds();

	bool bHeadshot = false;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& PointEvent = static_cast<const FPointDamageEvent&>(DamageEvent);
		const UPrimitiveComponent* HitComp = PointEvent.HitInfo.GetComponent();
		bHeadshot = HitComp && HitComp->ComponentHasTag(FName("Head"));
	}

	FName WeaponId = NAME_None;
	if (const AShooterWeapon* Weapon = Cast<AShooterWeapon>(DamageCauser))
	{
		WeaponId = Weapon->GetWeaponId();
	}

	const bool bKilled = Health <= 0.f;

	if (AShooterPlayerController* ShooterPC = Cast<AShooterPlayerController>(EventInstigator))
	{
		if (EventInstigator != Controller)
		{
			ShooterPC->ClientHitConfirm(bHeadshot, bKilled);
		}
	}
	if (AShooterPlayerController* VictimPC = Cast<AShooterPlayerController>(Controller))
	{
		VictimPC->ClientDamaged(DamageCauser ? DamageCauser->GetActorLocation() : GetActorLocation());
	}

	if (bKilled)
	{
		Die(EventInstigator, WeaponId, bHeadshot);
	}
	return Applied;
}

void AShooterCharacter::Die(AController* KillerController, FName WeaponId, bool bHeadshot)
{
	if (bIsDead)
	{
		return;
	}

	AController* VictimController = Controller;
	bIsDead = true;

	for (AShooterWeapon* Weapon : Weapons)
	{
		if (Weapon)
		{
			Weapon->SetEquipped(false);
			Weapon->SetActorHiddenInGame(true);
		}
	}

	OnRep_IsDead(); // apply the death visuals on the server / listen host as well

	if (AShooterGameMode* GM = GetWorld()->GetAuthGameMode<AShooterGameMode>())
	{
		GM->NotifyCharacterKilled(VictimController, KillerController, WeaponId, bHeadshot);
	}

	DetachFromControllerPendingDestroy();
	SetLifeSpan(8.f);
}

void AShooterCharacter::OnRep_IsDead()
{
	if (!bIsDead)
	{
		return;
	}

	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	StartRagdoll();
}

void AShooterCharacter::StartRagdoll()
{
	for (UShapeComponent* Part : BodyParts)
	{
		if (!Part)
		{
			continue;
		}

		Part->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		Part->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Part->SetCollisionObjectType(ECC_PhysicsBody);
		Part->SetCollisionResponseToAllChannels(ECR_Ignore);
		Part->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Part->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
		Part->SetSimulatePhysics(true);

		const FVector Kick(FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(-120.f, 120.f), FMath::FRandRange(40.f, 160.f));
		Part->AddImpulse(Kick, NAME_None, /*bVelChange*/ true);
	}
}
