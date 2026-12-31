#include "BLStreet.h"
#include "BLBot.h"
#include "BLCharacter.h"
#include "BLFx.h"
#include "BLGear.h"
#include "BLSounds.h"
#include "BLWeaponData.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"

// ---- Tuning. Distances in cm, times in seconds.
static constexpr float BarrelHealth = 45.f, FuseTime = 1.6f, ChainTime = 0.16f;
static constexpr float BlastReach = 480.f, BlastDamage = 120.f, BlastEdge = 20.f;
static constexpr float FireTime = 6.f, FireReach = 170.f, FirePerSecond = 16.f;
static constexpr float LiveTime = 5.f, LivePerSecond = 26.f;
static constexpr float BarrelBack = 30.f, LampBack = 45.f, BoxBack = 6.f;
static constexpr float DarkShare = 0.55f; // how fast a bot notices somebody in the dark

ABLHazard::ABLHazard()
{
	PrimaryActorTick.bCanEverTick = true;
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	SetRootComponent(Model);
	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(Model);
	Light->SetIntensity(0.f);
	Light->SetCastShadows(false);
}

void ABLHazard::BeginPlay()
{
	Super::BeginPlay();
	Bright = Light->Intensity;
	Health = BarrelHealth;
	Beat = FMath::FRandRange(0.f, 10.f);
	SetActorTickEnabled(Kind == EBLHazard::Fire);
}

void ABLHazard::Turn(EState New, float Seconds)
{
	State = New;
	Left = Seconds;
	SetActorTickEnabled(Kind == EBLHazard::Fire || State != EState::Whole);
}

void ABLHazard::Struck(float Damage, AActor* By)
{
	if (State == EState::Fuse && Kind == EBLHazard::Barrel) { Left = FMath::Min(Left, 0.05f); return; } // hit again while it burns
	if (State != EState::Whole) { return; }
	switch (Kind)
	{
	case EBLHazard::Barrel:
		Health -= Damage;
		if (Health > BarrelHealth * 0.55f) { return; }
		Culprit = By;
		Turn(EState::Fuse, Health <= 0.f ? ChainTime : FuseTime);
		break;
	case EBLHazard::Fusebox:
		Culprit = By;
		Turn(EState::Live, LiveTime);
		UBLSounds::PlayAt(this, TEXT("Zap"), GetActorLocation(), 0.9f);
		ABLBot::Noise(GetWorld(), GetActorLocation(), 2200.f, nullptr, EBLNoise::Clatter);
		break;
	case EBLHazard::Lamp:
		Light->SetIntensity(0.f);
		Model->SetScalarParameterValueOnMaterials(TEXT("Power"), 0.f);
		ABLFx::Burst(GetWorld(), EBLBurst::Prop, Light->GetComponentLocation(), -FVector::UpVector);
		UBLSounds::PlayAt(this, TEXT("Glass"), GetActorLocation(), 0.8f);
		ABLBot::Noise(GetWorld(), GetActorLocation(), 1500.f, nullptr, EBLNoise::Clatter);
		Turn(EState::Broken, LampBack);
		break;
	default: break;
	}
}

/** Hurts everybody close to At, whatever side they are on. */
void ABLHazard::Burn(const FVector& At, double Range, float PerSecond, float DeltaSeconds, bool bFeet)
{
	HurtLeft -= DeltaSeconds;
	if (HurtLeft > 0.f) { return; }
	HurtLeft = 0.25f;
	const auto Hurt = [&](ACharacter* Who)
	{
		const FVector Way = Who->GetActorLocation() - At;
		if (Way.Size2D() > Range || Way.Z < -20.0 || Way.Z > 190.0 || (bFeet && !Who->GetCharacterMovement()->IsMovingOnGround())) { return; } // whoever jumps is safe from the live floor
		AActor* By = ABLBot::SideOf(Culprit.Get()) != ABLBot::SideOf(Who) ? Culprit.Get() : nullptr;
		ABLCharacter* Player = Cast<ABLCharacter>(By);
		if (Player) { Player->HurtWith(Who, PerSecond * 0.25f, BLWeapons::Street, false, At); }
		else { UGameplayStatics::ApplyDamage(Who, PerSecond * 0.25f, nullptr, By, nullptr); }
	};
	TArray<ABLBot*> Near;
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (It->IsAlive()) { Near.Add(*It); } }
	for (ABLBot* Who : Near) { Hurt(Who); }
	if (ABLCharacter* Me = Cast<ABLCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)); Me && !Me->IsHidden()) { Hurt(Me); }
}

void ABLHazard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UWorld* World = GetWorld();
	const FVector Here = GetActorLocation();
	const APlayerCameraManager* View = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const bool bNear = View && FVector::Dist(View->GetCameraLocation(), Here) < 3800.0;
	Beat += DeltaSeconds;
	const float Flicker = 0.78f + 0.16f * FMath::Sin(Beat * 11.f) * FMath::Sin(Beat * 7.3f) + 0.10f * FMath::Sin(Beat * 23.f);

	if (Kind == EBLHazard::Fire)
	{
		Light->SetIntensity(Bright * Flicker);
		if (bNear) { ABLFx::Flame(World, Light->GetComponentLocation() - FVector(0, 0, 25), DeltaSeconds, 16.f); }
		Burn(Here, 58.0, FirePerSecond, DeltaSeconds, false);
		return;
	}

	Left -= DeltaSeconds;
	switch (State)
	{
	case EState::Fuse:
		if (bNear) { ABLFx::Flame(World, Here + FVector(0, 0, 100), DeltaSeconds, 20.f); }
		Light->SetLightColor(FLinearColor(1.f, 0.42f, 0.1f));
		Light->SetIntensity(5000.f * Flicker);
		if (Left > 0.f) { return; }
		Model->SetVisibility(false);
		Model->SetCollisionEnabled(ECollisionEnabled::NoCollision); // before the blast, or it would shelter behind its own barrel
		Turn(EState::Burning, FireTime);
		ABLGear::Blast(World, Here + FVector(0, 0, 45), BlastReach, BlastDamage, BlastEdge, Culprit.Get(), BLWeapons::Street);
		break;

	case EState::Burning:
		if (bNear) { for (int32 Index = 0; Index < 3; ++Index) { const double A = Beat * 0.7 + Index * 2.1; ABLFx::Flame(World, Here + FVector(FMath::Cos(A) * 80.0, FMath::Sin(A) * 80.0, 8.0), DeltaSeconds, 30.f); } }
		Light->SetIntensity(9000.f * Flicker * FMath::Min(1.f, Left));
		Burn(Here, FireReach, FirePerSecond, DeltaSeconds, false);
		if (Left <= 0.f) { Light->SetIntensity(0.f); Turn(EState::Broken, BarrelBack); }
		break;

	case EState::Live:
		if (bNear && FMath::FRand() < DeltaSeconds * 34.f)
		{
			// Short crooked arcs over the wet floor
			FVector At = Pool + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * (Reach * FMath::Sqrt(FMath::FRand())) + FVector(0, 0, 4);
			for (int32 Index = 0; Index < 3; ++Index)
			{
				const FVector Next = At + FVector(FMath::FRandRange(-70.0, 70.0), FMath::FRandRange(-70.0, 70.0), FMath::FRandRange(0.0, 26.0));
				ABLFx::Tracer(World, At, At + (Next - At).GetSafeNormal() * 102.0, FLinearColor(1.6f, 4.f, 12.f), 1.6f);
				At = Next;
			}
			ABLFx::Burst(World, EBLBurst::Pellet, Here, GetActorForwardVector());
		}
		Light->SetLightColor(FLinearColor(0.35f, 0.65f, 1.f));
		Light->SetIntensity(FMath::FRand() < 0.6f ? 7000.f : 600.f);
		Burn(Pool, Reach, LivePerSecond, DeltaSeconds, true);
		if (Left <= 0.f) { Light->SetIntensity(0.f); Turn(EState::Broken, BoxBack); }
		break;

	case EState::Broken:
		if (Left > 0.f) { return; }
		if (Kind == EBLHazard::Barrel)
		{
			for (TActorIterator<ACharacter> It(World); It; ++It) { if (FVector::Dist2D(It->GetActorLocation(), Here) < 260.0) { return; } } // somebody stands there
			Model->SetVisibility(true);
			Model->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Health = BarrelHealth;
		}
		else if (Kind == EBLHazard::Lamp)
		{
			Light->SetIntensity(Bright);
			Model->SetScalarParameterValueOnMaterials(TEXT("Power"), 1.f);
		}
		Turn(EState::Whole, 0.f);
		break;

	default: break;
	}
}

bool ABLHazard::Danger(const UWorld* World, const FVector& At, FVector& OutAway)
{
	for (TActorIterator<ABLHazard> It(World); It; ++It)
	{
		const bool bLive = It->State == EState::Live;
		const double Range = It->Kind == EBLHazard::Fire ? 68.0 : It->State == EState::Fuse ? BlastReach + 60.0 : It->State == EState::Burning ? FireReach + 50.0 : bLive ? It->Reach + 40.0 : 0.0;
		const FVector Away = At - (bLive ? It->Pool : It->GetActorLocation());
		if (Range <= 0.0 || Away.Size2D() > Range || FMath::Abs(Away.Z) > 260.0) { continue; }
		OutAway = Away.IsNearlyZero(1.0) ? FVector::ForwardVector : Away.GetSafeNormal2D();
		return true;
	}
	return false;
}

float ABLHazard::LightAt(const UWorld* World, const FVector& At)
{
	bool bAny = false;
	for (TActorIterator<ABLHazard> It(World); It; ++It)
	{
		if (It->Kind != EBLHazard::Lamp && It->Kind != EBLHazard::Fire) { continue; }
		bAny = true;
		if (It->State == EState::Whole && FVector::Dist2D(It->GetActorLocation(), At) < It->Reach) { return 1.f; }
	}
	return bAny ? DarkShare : 1.f;
}

ABLHazard* ABLHazard::BarrelNear(const UWorld* World, const FVector& At, double Range)
{
	for (TActorIterator<ABLHazard> It(World); It; ++It)
	{
		if (It->Kind == EBLHazard::Barrel && It->State == EState::Whole && FVector::Dist(It->GetActorLocation(), At) < Range) { return *It; }
	}
	return nullptr;
}

void ABLHazard::BlastAll(const UWorld* World, const FVector& At, double Range, AActor* By)
{
	TArray<ABLHazard*> Near;
	for (TActorIterator<ABLHazard> It(World); It; ++It) { if (FVector::Dist(It->GetActorLocation(), At) < Range) { Near.Add(*It); } }
	for (ABLHazard* Hazard : Near) { Hazard->Struck(BarrelHealth, By); }
}

// ---------------------------------------------------------------- copies

ABLBatch::ABLBatch()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Copies = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Copies"));
	SetRootComponent(Copies);
	Copies->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Copies->SetCanEverAffectNavigation(false);
}

void ABLBatch::BeginPlay()
{
	Super::BeginPlay();
	if (Speed == 0.f) { return; }
	Places.SetNum(Copies->GetInstanceCount());
	for (int32 Index = 0; Index < Places.Num(); ++Index) { Copies->GetInstanceTransform(Index, Places[Index], true); }
	SetActorTickEnabled(Places.Num() > 0);
}

void ABLBatch::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	for (FTransform& Place : Places)
	{
		const FVector Nose = Place.GetUnitAxis(EAxis::X);
		FVector At = Place.GetLocation() + Nose * (Speed * DeltaSeconds);
		if ((At | Nose) > Span) { At -= Nose * (2.0 * Span); }
		Place.SetLocation(At);
	}
	Copies->BatchUpdateInstancesTransforms(0, Places, true, true, false);
}

// ---------------------------------------------------------------- rain

ABLRain::ABLRain()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	Curtain = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Curtain"));
	SetRootComponent(Curtain);
	Curtain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Curtain->SetCastShadow(false);
	Drops = CreateDefaultSubobject<UAudioComponent>(TEXT("Drops"));
	City = CreateDefaultSubobject<UAudioComponent>(TEXT("City"));
	for (UAudioComponent* Sound : { Drops.Get(), City.Get() })
	{
		Sound->SetupAttachment(Curtain);
		Sound->bAutoActivate = false;
		Sound->bAllowSpatialization = false;
	}
}

void ABLRain::BeginPlay()
{
	Super::BeginPlay();
	Look = Curtain->CreateDynamicMaterialInstance(0);
	UBLSounds* Sounds = UBLSounds::Get(this);
	const auto Loop = [Sounds](UAudioComponent* Sound, const TCHAR* Name)
	{
		if (USoundWave* Wave = Sounds ? Sounds->Find(Name) : nullptr) { Wave->bLooping = true; Sound->SetSound(Wave); Sound->SetVolumeMultiplier(0.01f); Sound->Play(); }
	};
	Loop(Drops, TEXT("Rain"));
	Loop(City, TEXT("City"));
}

void ABLRain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* View = UGameplayStatics::GetPlayerCameraManager(this, 0);
	if (!View) { return; }
	const FVector Eye = View->GetCameraLocation();
	SetActorLocation(Eye);
	FHitResult Roof;
	const bool bUnder = GetWorld()->LineTraceSingleByObjectType(Roof, Eye, Eye + FVector(0, 0, 3000), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLRain), false));
	Open = FMath::FInterpTo(Open, bUnder ? 0.f : 1.f, DeltaSeconds, 5.f);
	if (Look) { Look->SetScalarParameterValue(TEXT("Open"), Open); }
	// Drops that land: a few places near the eye every frame, more of them ahead of it than behind
	for (Landing = FMath::Min(4.f, Landing + DeltaSeconds * 150.f * Open); Landing >= 1.f; Landing -= 1.f)
	{
		const FVector Drop = Eye + View->GetCameraRotation().Vector().GetSafeNormal2D() * 350.0 + FVector(FMath::RandPointInCircle(800.f), 0.0);
		if (GetWorld()->LineTraceSingleByObjectType(Roof, Drop + FVector(0, 0, 250), Drop - FVector(0, 0, 900), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLRain), false)) && Roof.ImpactNormal.Z > 0.6)
		{
			ABLFx::Burst(GetWorld(), EBLBurst::Splash, Roof.ImpactPoint, Roof.ImpactNormal);
		}
	}
	const float Loud = UBLSounds::EffectsVolume(this);
	Drops->SetVolumeMultiplier(FMath::Max(0.01f, (0.22f + 0.38f * Open) * Loud));
	City->SetVolumeMultiplier(FMath::Max(0.01f, 0.34f * Loud));
}
