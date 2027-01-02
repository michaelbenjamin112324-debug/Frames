#include "BLBot.h"
#include "BLBody.h"
#include "BLBullets.h"
#include "BLCharacter.h"
#include "BLFootwork.h"
#include "BLFx.h"
#include "BLGear.h"
#include "BLGameMode.h"
#include "BLLook.h"
#include "BLManShape.h"
#include "BLRagdoll.h"
#include "BLFall.h"
#include "BLProgress.h"
#include "BLSounds.h"
#include "BLStreet.h"
#include "BLWeaponData.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

// ---- Tuning. Distances in cm, times in seconds.
static constexpr float BotMaxHealth = 100.f;
static constexpr float HealPerSecond = 22.f;
static constexpr float CalmPerSecond = 0.09f;       // twice as fast with nobody in sight
static constexpr float ReactionTime = 0.45f;
static constexpr float BurstShotGap = 0.12f;
static constexpr int32 BurstShots = 4;
static constexpr int32 Magazine = 28;
static constexpr float ReloadTime = 1.8f;
static constexpr float ShotDamage = 6.f;
static constexpr float ShotHeard = 2400.f;          // cm. Less than the player's guns, or the whole map would run to every fight
static constexpr BLWeapons::FFlight Rifle{ 320.f, 0.0022f, 0.f };
static constexpr float RespawnTime = 4.f;
static constexpr float FeetSeen = 4500.f;           // planted on the ground while the camera is this close

ABLBot::ABLBot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UBLFootwork>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::Disabled; // it steers itself, without a navmesh
	GetCapsuleComponent()->InitCapsuleSize(36.f, 90.f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false); // nothing listens, and it costs every step
	UBLFootwork* Move = CastChecked<UBLFootwork>(GetCharacterMovement());
	Move->bRunPhysicsWithNoController = true;
	Move->FullSpeed = 640.f;
	Move->PushAtTop = 0.42f;
	Move->MaxWalkSpeed = 260.f;
	Move->MaxAcceleration = 2600.f;
	Move->GravityScale = 1.5f;

	const TCHAR* Cube = TEXT("/Engine/BasicShapes/Cube.Cube");
	for (const double Side : { -1.0, 1.0 })
	{
		const bool bRight = Side > 0.0;
		AddPart(bRight ? TEXT("ThighR") : TEXT("ThighL"), Cube, FVector(2, 12 * Side, -18), FVector(18, 17, 44));
		AddPart(bRight ? TEXT("ShinR") : TEXT("ShinL"), Cube, FVector(0, 14 * Side, -62), FVector(14, 13, 44));
		AddPart(bRight ? TEXT("GearKneeR") : TEXT("GearKneeL"), Cube, FVector(9, 13 * Side, -40), FVector(5, 13, 12));
		AddPart(bRight ? TEXT("GearBootR") : TEXT("GearBootL"), Cube, FVector(6, 15 * Side, -85), FVector(28, 13, 10));
		AddPart(bRight ? TEXT("GearShoulderR") : TEXT("GearShoulderL"), Cube, FVector(0, 24 * Side, 52), FVector(18, 14, 17));
		AddPart(bRight ? TEXT("UpperArmR") : TEXT("UpperArmL"), Cube, FVector(8, 27 * Side, 40), FVector(20, 12, 24));
	}
	AddPart(TEXT("ForearmR"), Cube, FVector(24, 21, 42), FVector(28, 11, 11));
	AddPart(TEXT("ForearmL"), Cube, FVector(36, -6, 46), FVector(30, 11, 11))->SetRelativeRotation(FRotator(0.f, 38.f, 0.f));
	AddPart(TEXT("Torso"), Cube, FVector(1, 0, 38), FVector(26, 42, 46));
	AddPart(TEXT("GearVest"), Cube, FVector(3, 0, 42), FVector(30, 34, 32));
	AddPart(TEXT("GearBelt"), Cube, FVector(1, 0, 9), FVector(26, 38, 20));
	for (const double Side : { -11.0, 0.0, 11.0 })
	{
		AddPart(*FString::Printf(TEXT("GearPouch%d"), static_cast<int32>(Side)), Cube, FVector(19, Side, 29), FVector(6, 8, 12));
	}
	AddPart(TEXT("GearPack"), Cube, FVector(-19, 0, 42), FVector(12, 24, 30));
	AddPart(TEXT("GearRifle"), Cube, FVector(42, 9, 53), FVector(44, 5, 8));
	AddPart(TEXT("GearBarrel"), Cube, FVector(72, 9, 54), FVector(20, 3, 3));
	AddPart(TEXT("GearMagazine"), Cube, FVector(40, 9, 42), FVector(7, 4, 14));
	AddPart(TEXT("GearNeck"), Cube, FVector(0, 0, 65), FVector(12, 13, 9));
	Head = AddPart(TEXT("Head"), Cube, FVector(2, 0, 82), FVector(24, 20, 26));
	Visor = AddPart(TEXT("Visor"), Cube, FVector(13, 0, 84), FVector(6, 17, 6));

	Body = CreateDefaultSubobject<UBLBody>(TEXT("Body"));
	Body->SetupAttachment(GetCapsuleComponent());
	Body->SetRelativeLocation(FVector(0, 0, -90));
}

UStaticMeshComponent* ABLBot::AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& SizeCm)
{
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(GetCapsuleComponent());
	ConstructorHelpers::FObjectFinder<UStaticMesh> MeshAsset(Shape);
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	Part->SetStaticMesh(MeshAsset.Object);
	Part->SetMaterial(0, Basic.Object);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(SizeCm / 100.0);
	// Only bullets hit the parts. The capsule does the walking.
	Part->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCollisionObjectType(ECC_WorldDynamic);
	Part->SetCollisionResponseToAllChannels(ECR_Ignore);
	Part->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Parts.Add(Part);
	return Part;
}

void ABLBot::BeginPlay()
{
	Super::BeginPlay();
	Home = GetActorLocation();
	HomeRotation = GetActorRotation();
	Tags.Add(FName(bAlly ? TEXT("Ally") : TEXT("Enemy")));

	const FLinearColor Cloth = bAlly ? FLinearColor(0.05f, 0.16f, 0.18f) : FLinearColor(0.21f, 0.165f, 0.11f);
	const FLinearColor Light = bAlly ? FLinearColor(0.10f, 0.80f, 1.f) : FLinearColor(1.f, 0.06f, 0.02f);
	for (UStaticMeshComponent* Part : Parts)
	{
		if (Part == Visor) { BLLook::Glow(Part, Light, 9.f); }
		else if (Part->GetName().StartsWith(TEXT("Gear"))) { BLLook::Paint(Part, FLinearColor(0.05f, 0.052f, 0.055f), EBLSurface::Steel, 0.5f); }
		else { BLLook::Paint(Part, Cloth, EBLSurface::Concrete, Part == Head ? 0.4f : 0.f); }
	}
	// Rooftop shooters wear the cloak, the others alternate between the two heavier suits
	if (Body->Build(bAlly ? FBLUniform::Friend() : FBLUniform::Enemy(), bHoldPosition ? 2 : static_cast<int32>(GetUniqueID() % 2)))
	{
		for (UStaticMeshComponent* Part : Parts) { Part->SetVisibility(false); } // they still stop bullets
		FitBlocks();
	}
	ThinkLeft = FMath::FRandRange(0.f, 0.3f); // spread the thinking over frames
	LookLeft = FMath::FRandRange(0.f, 0.1f);
	Bold = FMath::FRandRange(0.8f, 1.2f);
}

void ABLBot::FitBlocks()
{
	static const struct { const TCHAR* Name; int32 Bone; } Blocks[] =
	{
		{ TEXT("GearBelt"), BLMan::Hips }, { TEXT("Torso"), BLMan::Chest }, { TEXT("Head"), BLMan::Head },
		{ TEXT("UpperArmR"), BLMan::ArmR }, { TEXT("ForearmR"), BLMan::ForeR }, { TEXT("UpperArmL"), BLMan::ArmL }, { TEXT("ForearmL"), BLMan::ForeL },
		{ TEXT("ThighR"), BLMan::LegR }, { TEXT("ShinR"), BLMan::ShinR }, { TEXT("ThighL"), BLMan::LegL }, { TEXT("ShinL"), BLMan::ShinL },
	};
	for (UStaticMeshComponent* Part : Parts)
	{
		int32 Bone = INDEX_NONE;
		for (const auto& Block : Blocks) { if (Part->GetName() == Block.Name) { Bone = Block.Bone; } }
		if (Bone == INDEX_NONE) { Part->SetCollisionEnabled(ECollisionEnabled::NoCollision); continue; } // pouches and plates are part of the model now
		const FBLLimb Limb = BLMan::AtRest(Bone);
		const BLMan::FPart& Shape = BLMan::Parts[Bone];
		const FTransform Rest(FQuat(Limb.Place.Turn[0], Limb.Place.Turn[1], Limb.Place.Turn[2], Limb.Place.Turn[3]), FVector(Limb.Place.At[0] - Shape.Joint[0], Limb.Place.At[1] - Shape.Joint[1], Limb.Place.At[2] - Shape.Joint[2]));
		const double Long = Shape.Half[0], Thick = Shape.bRound ? Shape.Half[1] : Shape.Half[2];
		Part->AttachToComponent(Body->Joint(static_cast<EBLBone>(Bone)), FAttachmentTransformRules::KeepRelativeTransform);
		Part->SetRelativeTransform(FTransform(Rest.GetRotation(), Rest.GetLocation(), FVector(Long, Shape.Half[1], Thick) * 2.1 / 100.0)); // a little more than the bone: clothes and plates
	}
}

bool ABLBot::IsHead(const UPrimitiveComponent* Part) const
{
	return Part && (Part == Head.Get() || Part == Visor.Get() || (Fallen.IsValid() && Fallen->IsHead(Part)));
}

void ABLBot::GoTo(const FVector& Goal)
{
	Heading = Goal;
	bRepath = false;
	if (const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>()) { Mode->FindPath(GetActorLocation(), Goal, Path); }
}

// ---------------------------------------------------------------- every frame

bool ABLBot::FollowPath(float Speed)
{
	if (bRepath) { GoTo(Heading); }
	while (!Path.IsEmpty() && FVector::Dist2D(Path[0], GetActorLocation()) < 70.0)
	{
		Path.RemoveAt(0);
	}
	if (Path.IsEmpty())
	{
		return false;
	}
	StuckFor = GetVelocity().Size2D() < 40.0 ? StuckFor + GetWorld()->GetDeltaSeconds() : 0.f;
	if (StuckFor > 1.3f) { StuckFor = 0.f; Path.Reset(); return false; } // something is in the way: think again
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	AddMovementInput((Path[0] - GetActorLocation()).GetSafeNormal2D());
	return true;
}

int32 ABLBot::Skill() const
{
	const UBLProgress* Progress = bAlly ? nullptr : UBLProgress::Get(this);
	return Progress ? Progress->Skill : 1;
}

void ABLBot::Lob(float DeltaSeconds)
{
	NadeLeft -= DeltaSeconds;
	if (NadeLeft > 0.f) { return; }
	static const float Slower[] = { 1.5f, 1.f, 0.7f };
	NadeLeft = FMath::FRandRange(16.f, 34.f) * Slower[Skill()];
	const FVector From = GetActorLocation() + FVector(0, 0, 70), To = LastKnown - From;
	const double Far = To.Size2D();
	FHitResult Roof;
	if (!bKnowsTarget || bSeesTarget || Far < 700.0 || Far > 2600.0 || GetWorld()->GetTimeSeconds() - LastSeenTime > 5.0
		|| GetWorld()->LineTraceSingleByObjectType(Roof, From, From + FVector(0, 0, 120), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLLob), false, this)))
	{
		return;
	}
	const double Flight = FMath::Clamp(Far / 1300.0, 0.7, 1.7);
	ABLGear::Throw(GetWorld(), BLWeapons::Grenade, this, From, FVector(To.X / Flight, To.Y / Flight, To.Z / Flight + 0.5 * 1470.0 * Flight), BLWeapons::Gears[BLWeapons::Grenade].Fuse);
	UBLSounds::PlayAt(this, TEXT("Throw"), From, 0.5f);
}

void ABLBot::Shoot(float DeltaSeconds)
{
	if (ReloadLeft > 0.f)
	{
		ReloadLeft -= DeltaSeconds;
		if (ReloadLeft <= 0.f) { Rounds = Magazine; }
		return;
	}
	if (Rounds <= 0 || (Rounds < Magazine / 3 && !bKnowsTarget))
	{
		ReloadLeft = ReloadTime;
		ThinkLeft = 0.f; // maybe behind something
		UBLSounds::PlayAt(this, TEXT("Reload"), GetActorLocation(), 0.25f);
		return;
	}
	ShotLeft -= DeltaSeconds;
	const AActor* Other = Target.Get();
	if (ShotLeft > 0.f || !bSeesTarget || !Other || Deed == EBLDeed::Cover || Deed == EBLDeed::Dodge) { return; }
	const FVector Muzzle = GetActorLocation() + GetActorRotation().RotateVector(FVector(70, 14, 12));
	if (FVector::DotProduct((Other->GetActorLocation() - Muzzle).GetSafeNormal2D(), GetActorForwardVector()) < 0.9) { return; } // still turning

	static const float Slower[] = { 1.5f, 1.f, 0.7f };
	if (BurstLeft == BurstShots)
	{
		ABLHazard* Barrel = ABLHazard::BarrelNear(GetWorld(), Other->GetActorLocation(), 330.0);
		Shortcut = Barrel && FVector::Dist(Barrel->GetActorLocation(), GetActorLocation()) > 650.0 && FMath::FRand() < 0.35f ? Barrel : nullptr; // why shoot the man
		Noise(GetWorld(), GetActorLocation(), ShotHeard, this, EBLNoise::Shot);
	}
	--BurstLeft;
	ShotLeft = BurstShotGap;
	if (BurstLeft <= 0)
	{
		BurstLeft = BurstShots;
		ShotLeft = FMath::FRandRange(0.8f, 1.5f) * Slower[Skill()] * (1.f + 0.4f * Stress);
	}
	if (!CanSee(Other)) { return; }

	// He aims at where the target will be when the bullet gets there. A change of direction makes him miss.
	FVector Aim = Shortcut.IsValid() ? Shortcut->GetActorLocation() + FVector(0, 0, 45) : Shows(Other, Other->IsA<ABLBot>() ? 35.0 : 12.0);
	const float Metres = static_cast<float>(FVector::Dist(Aim, Muzzle)) / 100.f;
	if (!Shortcut.IsValid()) { Aim += Other->GetVelocity() * (Rifle.Time(Metres) * FMath::FRandRange(0.75f, 1.05f)); }
	// Speed is armour: the faster the target moves, the farther away it is and the more he has been shot at, the wider he shoots.
	static const float Sharper[] = { 0.55f, 1.f, 1.45f };
	const float Chance = FMath::Clamp((0.76f - static_cast<float>(Other->GetVelocity().Size()) / 1900.f - Metres / 120.f) * (Other->IsA<ABLCharacter>() ? Sharper[Skill()] : 1.f) * (1.f - 0.35f * Stress), 0.05f, 0.88f);
	const double Wide = FMath::Sqrt(10200.0 / (2.0 * UE_DOUBLE_PI * -FMath::Loge(1.0 - Chance))); // cm at the target, so that this share of the shots would land
	const FVector Way = (Aim - Muzzle).GetSafeNormal(), Side = FVector::CrossProduct(FVector::UpVector, Way).GetSafeNormal();
	const double Turn = FMath::FRandRange(0.0, 2.0 * UE_DOUBLE_PI), Off = Wide * FMath::Sqrt(-2.0 * FMath::Loge(FMath::Max(1e-4, FMath::FRand())));
	Aim += Side * (FMath::Cos(Turn) * Off) + FVector::UpVector * (FMath::Sin(Turn) * Off);

	--Rounds;
	FBLShot Shot;
	Shot.By = this;
	Shot.From = Shot.Tip = Muzzle;
	Shot.Way = (Aim - Muzzle).GetSafeNormal();
	Shot.Flight = Rifle;
	Shot.Flight.Zero = Metres; // holds over for the drop
	Shot.Damage = ShotDamage;
	Shot.Color = bAlly ? FLinearColor(0.9f, 5.f, 7.f) : FLinearColor(9.f, 1.6f, 0.4f);
	ABLBullets::Fire(GetWorld(), Shot);
	ABLFx::Burst(GetWorld(), EBLBurst::Muzzle, Muzzle, Shot.Way);
	UBLSounds::PlayAt(this, TEXT("Far"), Muzzle, 0.4f);
}

void ABLBot::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!IsAlive())
	{
		DeadLeft -= DeltaSeconds;
		if (IsAlive()) { Revive(); }
		return;
	}
	if (ABLRagdoll* Lying = Fallen.Get())
	{
		SetActorLocation(Lying->HipsAt() + FVector(0, 0, 5)); // everyone who looks for him finds him there
		if (Lying->MayRise()) { StandUp(); } // not in the air
		return;
	}
	if (Body->IsRising()) { Animate(DeltaSeconds); return; }
	if (GetWorld()->GetTimeSeconds() - LastHurtTime > 2.5)
	{
		Health = FMath::Min(BotMaxHealth, Health + HealPerSecond * DeltaSeconds);
	}
	Stress = FMath::Max(0.f, Stress - CalmPerSecond * (bSeesTarget ? 1.f : 2.f) * DeltaSeconds);
	LookLeft -= DeltaSeconds;
	if (LookLeft <= 0.f)
	{
		Look(0.1f - LookLeft);
		LookLeft = 0.1f;
	}
	ThinkLeft -= DeltaSeconds;
	if (ThinkLeft <= 0.f)
	{
		ThinkLeft = 0.25f;
		Think();
	}
	const FVector Face = (this->*Info(Deed).Step)(DeltaSeconds);
	if (!Face.IsNearlyZero()) { SetActorRotation(FMath::RInterpTo(GetActorRotation(), FRotator(0.0, Face.Rotation().Yaw, 0.0), DeltaSeconds, bKnowsTarget ? 9.f : 5.f)); }
	Lob(DeltaSeconds);
	Shoot(DeltaSeconds);
	Animate(DeltaSeconds);
}

float ABLBot::GetHealthFraction() const { return FMath::Clamp(Health / BotMaxHealth, 0.f, 1.f); }

void ABLBot::Animate(float DeltaSeconds)
{
	const FVector Going = GetVelocity();
	const float Speed = static_cast<float>(Going.Size2D()) / 100.f;
	Stride += Speed * DeltaSeconds;
	ShownSpeed = FMath::FInterpTo(ShownSpeed, Speed, DeltaSeconds, 12.f);
	const float Way = Speed > 0.3f ? FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(static_cast<float>(GetActorRotation().Yaw), static_cast<float>(Going.Rotation().Yaw))) : 0.f;
	const bool bFlip = (FMath::Abs(Way) > 1.75f) != (FMath::Abs(ShownWay) > 1.75f); // from forwards to backwards there is no in-between
	ShownWay = bFlip ? Way : FMath::FInterpTo(ShownWay, Way, DeltaSeconds, 9.f);
	const AActor* Other = Target.Get();
	const FVector To = Other && bSeesTarget ? Other->GetActorLocation() - GetActorLocation() : FVector::ZeroVector;
	ShownAim = FMath::FInterpTo(ShownAim, To.IsNearlyZero() ? 0.f : FMath::Clamp(static_cast<float>(FMath::Atan2(To.Z, To.Size2D())), -0.7f, 0.7f), DeltaSeconds, 8.f);

	AirFor = GetCharacterMovement()->IsFalling() ? AirFor + DeltaSeconds : 0.f;
	if (DeltaSeconds > 0.f)
	{
		const FVector Pull = ((Going - WasGoing) / DeltaSeconds).GetClampedToMaxSize2D(3000.0);
		ShownPull = FMath::VInterpTo(ShownPull, AirFor > 0.f ? FVector::ZeroVector : FVector(Pull.X, Pull.Y, 0.0), DeltaSeconds, 7.f);
		WasGoing = Going;
	}
	const FVector Lean = GetActorRotation().UnrotateVector(ShownPull);

	FBLStance Stance;
	Stance.Speed = ShownSpeed;
	Stance.Tilt = FVector2f(static_cast<float>(Lean.X) * 0.00007f, static_cast<float>(Lean.Y) * 0.00006f);
	Stance.Up = static_cast<float>(Going.Z) / 100.f;
	Stance.Crouch = Deed == EBLDeed::Cover && Path.IsEmpty() && Speed < 0.6f ? 1.f : 0.f; // keeps his head down
	Stance.Way = ShownWay;
	Stance.Stride = Stride;
	Stance.Aim = ShownAim;
	Stance.Reload = ReloadLeft > 0.f ? 1.f - ReloadLeft / ReloadTime : -1.f;
	Stance.bAir = AirFor > 0.09f; // a kerb is not a jump
	Stance.Time = static_cast<float>(GetWorld()->GetTimeSeconds()) + static_cast<float>(GetUniqueID() % 7);
	const APlayerCameraManager* View = UGameplayStatics::GetPlayerCameraManager(this, 0);
	Stance.bGround = GetCharacterMovement()->IsMovingOnGround() && View && FVector::DistSquared(View->GetCameraLocation(), GetActorLocation()) < FeetSeen * FeetSeen;
	if (Body->IsRising() || WasRecentlyRendered(0.3f) || (GFrameCounter + GetUniqueID()) % 8 == 0) { Body->Pose(Stance); } // out of sight, now and then is enough
	if (Stride > StepAt)
	{
		StepAt = Stride + 2.3f;
		if (Speed > 3.f) { Noise(GetWorld(), GetActorLocation(), Speed * 150.f, this, EBLNoise::Step); } // a patrol walks quietly
	}
	Gone = FMath::Max(0.f, Gone - DeltaSeconds * 1.6f); // fades in after a respawn
	Body->SetGone(Gone);
}

// ---------------------------------------------------------------- life and death

float ABLBot::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	ABLCharacter* Shooter = Cast<ABLCharacter>(Causer);
	if (!IsAlive() || (bAlly && Shooter))
	{
		return 0.f; // no friendly fire
	}
	const double Time = GetWorld()->GetTimeSeconds();
	bool bHeadshot = false;
	FVector Blow = Causer ? (GetActorLocation() - Causer->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector, HitAt = GetActorLocation() + FVector(0, 0, 25);
	const bool bBlast = Event.IsOfType(FRadialDamageEvent::ClassID);
	if (bBlast) { Blow = (GetActorLocation() - static_cast<const FRadialDamageEvent&>(Event).Origin).GetSafeNormal2D(); HitAt = GetActorLocation() - FVector(0, 0, 40); }
	if (Event.IsOfType(FPointDamageEvent::ClassID))
	{
		const FPointDamageEvent& Point = static_cast<const FPointDamageEvent&>(Event);
		bHeadshot = IsHead(Point.HitInfo.GetComponent()); // the shooter has already worked in the bonus
		Blow = Point.ShotDirection;
		HitAt = Point.HitInfo.ImpactPoint;
	}
	// Not Event itself: the engine scales a blast without a radius down to nothing, and ABLGear::Blast has already counted the distance
	const float Taken = Super::TakeDamage(Damage, FDamageEvent(), EventInstigator, Causer);
	Health -= Taken;
	LastHurtTime = Time;
	Suppress(Taken * 0.006f);
	Body->Hit(Blow * FMath::Clamp(Taken * 0.16, 1.5, 7.0));
	if (Shooter) { LastPlayerHit = Time; }
	if (Causer && !bSeesTarget)
	{
		// Being shot tells it where the shooter is.
		Learn(Causer->GetActorLocation());
		ThinkLeft = 0.f;
	}

	if (Health <= 0.f)
	{
		DeadLeft = RespawnTime;
		++Deaths;
		if (ABLBot* Killer = Cast<ABLBot>(Causer)) { Killer->CreditKill(); }
		if (Blow.IsNearlyZero()) { Blow = -GetActorForwardVector(); }
		const FVector Push = Blow * (bBlast ? 280.0 : bHeadshot ? 340.0 : 460.0) + FVector(0, 0, bBlast ? 180.0 : 110.0);
		if (ABLRagdoll* Lying = Fallen.Get()) { Lying->Die(); Lying->Push(Push * 0.5, HitAt); Fallen = nullptr; } // he dies where he lies
		else { ABLRagdoll::Drop(GetWorld(), Body, GetVelocity(), Push, HitAt); }
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) // seeing a friend fall shakes them
		{
			if (*It != this && It->bAlly == bAlly && It->IsAlive() && FVector::Dist(It->GetActorLocation(), GetActorLocation()) < 1600.0 && It->CanSee(this)) { It->Suppress(0.3f); }
		}
		UBLSounds::PlayAt(this, TEXT("Down"), GetActorLocation(), 0.7f);
		SetAlive(false);
		if (Shooter)
		{
			Shooter->AddKill(bHeadshot);
		}
		else if (!bAlly && Time - LastPlayerHit < 8.0) // a teammate finished an enemy the player hurt
		{
			if (ABLCharacter* Player = Cast<ABLCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) { Player->AddAssist(); }
		}
		LastPlayerHit = -100.0;
	}
	else if (bBlast && Taken >= BLFall::KnockFrom && !bHoldPosition) // a marksman on a roof would not find his way back up
	{
		Knock(Blow * 180.0 + FVector(0, 0, 190.0), HitAt); // the blast itself adds to it, UBLJolt::Blast
	}
	else if (bBlast && !bHoldPosition) { Stagger(Blow * (Taken * 16.0) + FVector(0, 0, 130.0 + Taken * 9.0)); }
	return Taken;
}

void ABLBot::Stagger(const FVector& Push)
{
	if (!IsAlive() || IsDown()) { return; }
	LaunchCharacter(Push, false, true);
	ForgetPath();
}

bool ABLBot::IsDown() const { return Fallen.IsValid() || Body->IsRising(); }

void ABLBot::Knock(const FVector& Push, const FVector& HitAt)
{
	UE_LOG(LogTemp, Display, TEXT("BOTLOG fall %s knocked over, health %.0f"), *Label, Health);
	if (ABLRagdoll* Lying = Fallen.Get()) { Lying->Push(Push * 0.6, HitAt); return; }
	KnockedFrom = GetActorLocation();
	Fallen = ABLRagdoll::Drop(GetWorld(), Body, GetVelocity(), Push, HitAt, this);
	if (Fallen.IsValid()) { SetAlive(false); } // hides him and lets go of the floor; the lying body takes the bullets
}

bool ABLBot::StandUp()
{
	ABLRagdoll* Lying = Fallen.Get();
	const float Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Round = GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Lies = Lying->HipsAt();
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLStandUp), false, this);
	Params.AddIgnoredActor(Lying);
	FHitResult Floor;
	if (!GetWorld()->LineTraceSingleByObjectType(Floor, Lies + FVector(0, 0, 30), Lies - FVector(0, 0, 90), Solid, Params) && !Lying->MustRise()) { return false; } // still in the air

	// Room for a whole man: where he lies, or the closest place around him that he could roll to
	FVector Place = KnockedFrom;
	bool bRoom = false;
	for (const double Far : { 0.0, 35.0, 70.0, 110.0, 150.0 })
	{
		for (int32 Turn = 0; Turn < (Far > 0.0 ? 8 : 1) && !bRoom; ++Turn)
		{
			const FVector Over = Lies + FRotator(0.0, Turn * 45.0, 0.0).Vector() * Far + FVector(0, 0, 30);
			FHitResult Hit;
			if (Far > 0.0 && GetWorld()->LineTraceSingleByObjectType(Hit, Lies + FVector(0, 0, 15), Over, Solid, Params)) { continue; } // not through a wall
			if (!GetWorld()->LineTraceSingleByObjectType(Hit, Over, Over - FVector(0, 0, 160), Solid, Params) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.7) { continue; }
			const FVector Middle = Hit.ImpactPoint + FVector(0, 0, Half + 3.0);
			if (GetWorld()->OverlapAnyTestByObjectType(Middle, FQuat::Identity, Solid, FCollisionShape::MakeCapsule(Round, Half), Params)) { continue; }
			Place = Middle;
			bRoom = true;
		}
		if (bRoom) { break; }
	}

	// Lies on what everybody else stands on? If not, physics and Unreal do not agree about the map
	const double Above = GetWorld()->LineTraceSingleByObjectType(Floor, Lies, Lies - FVector(0, 0, 400), Solid, Params) ? Floor.Distance : 400.0;
	if (Above > 45.0) { UE_LOG(LogTemp, Display, TEXT("BOTLOG fall %s lay %.0f cm above %s at %s"), *Label, Above, *GetNameSafe(Floor.GetActor()), *Lies.ToCompactString()); }

	const USceneComponent *Chest = Lying->GetBody()->Joint(EBLBone::Chest), *Hips = Lying->GetBody()->Joint(EBLBone::Hips);
	FVector Facing = (Chest->GetComponentLocation() - Hips->GetComponentLocation()).GetSafeNormal2D();
	if (Chest->GetForwardVector().Z > 0.0) { Facing *= -1.0; } // on his back he sits up towards his feet
	const double Yaw = Facing.IsNearlyZero() ? GetActorRotation().Yaw : Facing.Rotation().Yaw;
	Body->RiseFrom(Lying->GetBody());
	Lying->Destroy();
	Fallen = nullptr;
	SetAlive(true);
	SetActorLocationAndRotation(Place, FRotator(0.0, Yaw, 0.0), false, nullptr, ETeleportType::ResetPhysics);
	GetCharacterMovement()->SetMovementMode(MOVE_Walking); // he lies on it: no frame of falling
	AirFor = 0.f;
	WasGoing = ShownPull = FVector::ZeroVector;
	ForgetPath();
	ShotLeft = ReactionTime;
	Animate(0.f);
	UE_LOG(LogTemp, Display, TEXT("BOTLOG fall %s stood up %.0f cm from where he was hit, %.0f cm from where he lay, room %d"), *Label, FVector::Dist(KnockedFrom, GetActorLocation()), FVector::Dist2D(Lies, GetActorLocation()), bRoom ? 1 : 0);
	return true;
}

void ABLBot::SetAlive(bool bAlive)
{
	SetActorHiddenInGame(!bAlive);
	SetActorEnableCollision(bAlive);
	if (bAlive)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	}
	else
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}
}

void ABLBot::Revive()
{
	if (ABLRagdoll* Lying = Fallen.Get()) { Lying->Destroy(); Fallen = nullptr; }
	DeadLeft = 0.f;
	Health = BotMaxHealth;
	Forget();
	Suspects.Reset();
	Path.Reset();
	Deed = EBLDeed::Patrol;
	DeedSince = GetWorld()->GetTimeSeconds();
	bDone = bRepath = false;
	Pause = StuckFor = Stress = ReloadLeft = 0.f;
	Rounds = Magazine;
	NextFlankTime = 0.0;
	LastSeenTime = LastHurtTime = LastPlayerHit = -100.0;
	NextCoverTime = 0.0;
	ShotLeft = ReactionTime;
	Gone = 1.f;
	SetActorLocationAndRotation(Home, HomeRotation, false, nullptr, ETeleportType::ResetPhysics);
	SetAlive(true);
}

void ABLBot::ResetForMatch()
{
	Score = Kills = Deaths = Assists = 0;
	Revive();
}
