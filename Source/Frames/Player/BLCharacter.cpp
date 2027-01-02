#include "BLCharacter.h"
#include "BLAir.h"
#include "BLBody.h"
#include "BLBot.h"
#include "BLBullets.h"
#include "BLFx.h"
#include "BLGear.h"
#include "BLGraffiti.h"
#include "BLHands.h"
#include "BLGunFit.h"
#include "BLLoadouts.h"
#include "BLLook.h"
#include "BLMovementComponent.h"
#include "BLPlayerController.h"
#include "BLProgress.h"
#include "BLRagdoll.h"
#include "BLScenery.h"
#include "BLSounds.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/CRRecoilComponent.h"
#include "Components/InputComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/CRRecoilPattern.h"
#include "Data/CRRecoilUnitGraph.h"
#include "Engine/BlendableInterface.h"
#include "Engine/DamageEvents.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "UObject/ConstructorHelpers.h"

static constexpr double TackleFrom = 750.0;   // cm/s of a slide that takes a man with it
static constexpr int32 TackleScore = 25;
static constexpr double YankReach = 1900.0;   // cm the hook reaches for a man
static constexpr double YankWait = 5.0;       // seconds until it does so again

static const FLinearColor GFrameAccents[BLWeapons::NumColors] =
{
	FLinearColor(1.00f, 0.28f, 0.03f),
	FLinearColor(0.02f, 0.65f, 0.75f),
	FLinearColor(0.55f, 0.85f, 0.10f),
	FLinearColor(0.50f, 0.16f, 0.95f),
	FLinearColor(1.00f, 0.66f, 0.04f),
	FLinearColor(0.72f, 0.76f, 0.80f),
};

static constexpr float StandEye = 64.f;
static constexpr float ShotHeard = 3500.f; // cm. A suppressor takes most of it away
static constexpr float CrouchEye = 34.f;
static constexpr double SightHeight = 3.2; // red dot above the top of the gun, cm

// Field of view, in degrees
static constexpr float FovBase = 110.f;
static constexpr float FovAtTopSpeed = 135.f;

// Score. Speeds in cm/s: 600 is a jog, 850 a sprint, 1200 a slide, 2100 a full grapple.
static constexpr float PointsPerKill = 100.f;
static constexpr float HeadshotBonus = 50.f;
static constexpr float PointsPerAssist = 50.f;
static constexpr int32 PointsLostOnDeath = 75;
static constexpr float SpeedPointsFrom = 1000.f;     // 36 km/h: faster than a sprint
static constexpr float SpeedPointsPerSecond = 5.f;   // at that speed, more when faster
static constexpr float MultiplierStartSpeed = 600.f;
static constexpr float MultiplierTopSpeed = 2100.f;
static constexpr float MaxMultiplier = 4.f;
static constexpr float MomentumDecay = 700.f;

ABLCharacter::ABLCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UBLMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;
	Kit = Cast<UBLMovementComponent>(GetCharacterMovement());
	GetCapsuleComponent()->InitCapsuleSize(36.f, 92.f);
	GetCapsuleComponent()->SetGenerateOverlapEvents(false);
	JumpMaxCount = 2; // double jump
	bUseControllerRotationYaw = true;

	Recoil = CreateDefaultSubobject<UCRRecoilComponent>(TEXT("Recoil"));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(GetCapsuleComponent());
	Camera->SetRelativeLocation(FVector(0.0, 0.0, StandEye));
	Camera->bUsePawnControlRotation = true;
	Camera->SetFieldOfView(FovBase);

	GunRoot = CreateDefaultSubobject<USceneComponent>(TEXT("GunRoot"));
	GunRoot->SetupAttachment(Camera);

	// Models from ArtSource/Guns when they have been imported, bevelled blocks otherwise. ShapeGun puts them in place.
	GunModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GunModel"));
	ScopeModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ScopeModel"));
	MagazineModel = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MagazineModel"));
	GloveR = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GloveR"));
	GloveL = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GloveL"));
	for (UStaticMeshComponent* Model : { GunModel.Get(), ScopeModel.Get(), MagazineModel.Get(), GloveR.Get(), GloveL.Get() })
	{
		Model->SetupAttachment(GunRoot);
		BLLook::OnlyForShow(Model);
	}
	for (const TCHAR* Name : { TEXT("Receiver"), TEXT("Shroud"), TEXT("Barrel"), TEXT("Stock"), TEXT("StockPad"), TEXT("Magazine"), TEXT("Grip"),
		TEXT("Muzzle"), TEXT("LongBarrel"), TEXT("Foregrip"), TEXT("MagazineExtra"), TEXT("SightBase"), TEXT("SightLeft"), TEXT("SightRight"), TEXT("SightTop"),
		TEXT("StockExtra"), TEXT("StockCheek"), TEXT("LaserBody"), TEXT("LaserBeam"), TEXT("RoundsMark") })
	{
		AddGunPart(Name, FVector::ZeroVector, FVector(1.0));
	}
	GunAccent = AddGunPart(TEXT("Accent"), FVector::ZeroVector, FVector(1.0));
	SightDot = AddGunPart(TEXT("SightDot"), FVector::ZeroVector, FVector(0.3, 0.32, 0.32));

	// Gloves and sleeves
	AddGunPart(TEXT("HandR"), FVector(-12, 0.4, -7), FVector(7.5, 7, 9));
	AddGunPart(TEXT("ArmR"), FVector(-31, 6, -15), FVector(34, 9, 9))->SetRelativeRotation(FRotator(24.f, -16.f, 0.f));
	AddGunPart(TEXT("HandL"), FVector(27, -1.2, -4.2), FVector(9, 8, 5.5));
	AddGunPart(TEXT("ArmL"), FVector(6, -13, -14), FVector(40, 9, 9))->SetRelativeRotation(FRotator(24.f, 32.f, 0.f));

	Hands = CreateDefaultSubobject<UBLHands>(TEXT("Hands"));
	Hands->SetupAttachment(Camera);
	Self = CreateDefaultSubobject<UBLBody>(TEXT("Self"));
	Self->SetupAttachment(GetRootComponent());
	Self->SetAbsolute(true, true, true);

	Air = CreateDefaultSubobject<UBLAir>(TEXT("Air"));
	Air->SetupAttachment(GetRootComponent());
	MuzzleFlash = CreateDefaultSubobject<UPointLightComponent>(TEXT("MuzzleFlash"));
	MuzzleFlash->SetupAttachment(GunRoot);
	MuzzleFlash->SetRelativeLocation(FVector(64, 0, 1.6));
	MuzzleFlash->SetLightColor(FLinearColor(1.f, 0.6f, 0.25f));
	MuzzleFlash->SetAttenuationRadius(500.f);
	MuzzleFlash->SetIntensity(0.f);
	MuzzleFlash->SetCastShadows(false);
}

UStaticMeshComponent* ABLCharacter::AddGunPart(const TCHAR* Name, const FVector& Location, const FVector& SizeCm)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Basic(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(GunRoot);
	Part->SetStaticMesh(Cube.Object);
	Part->SetMaterial(0, Basic.Object);
	Part->SetRelativeLocation(Location);
	Part->SetRelativeScale3D(SizeCm / 100.0); // the engine cube is 100 cm
	BLLook::OnlyForShow(Part);
	GunParts.Add(Part);
	return Part;
}

void ABLCharacter::BeginPlay()
{
	Super::BeginPlay();
	SpawnTransform = GetActorTransform();
	for (UStaticMeshComponent* Part : GunParts)
	{
		const FString Name = Part->GetName();
		const bool bArm = Name.StartsWith(TEXT("Arm")), bHand = Name.StartsWith(TEXT("Hand")) && Name != TEXT("Handle");
		if (bArm) { BLLook::Paint(Part, FLinearColor(0.10f, 0.105f, 0.085f), EBLSurface::Concrete, 0.f); }
		else if (bHand) { BLLook::Paint(Part, FLinearColor(0.03f, 0.03f, 0.03f), EBLSurface::Concrete, 0.f); }
		else { BLLook::Paint(Part, FLinearColor(0.045f, 0.05f, 0.056f), EBLSurface::Steel, 0.55f); }
	}
	BLLook::Glow(SightDot, FLinearColor(1.f, 0.08f, 0.02f), 20.f);
	EquipFrame();
	if (UMaterialInterface* Rush = BLLook::FindMaterial(TEXT("M_Rush")))
	{
		Lens = UMaterialInstanceDynamic::Create(Rush, this);
		Camera->AddOrUpdateBlendable(Lens.Get(), 1.f);
	}
	LastView = GetControlRotation();
	Air->Start();
}

/** Every gun has a fixed pattern the player can learn: a steep climb first, then a sway from side to side. */
UCRRecoilPattern* ABLCharacter::MakeRecoilPattern(const BLWeapons::FGun& Gun)
{
	TArray<FVector2f> Points;
	FVector2f Place = FVector2f::ZeroVector;
	for (int32 Shot = 0; Shot < Gun.Magazine; ++Shot)
	{
		Place.Y += Gun.RecoilUp * (Shot < 8 ? 1.f : 0.45f);
		Place.X = Gun.RecoilSide * FMath::Sin(Shot * 0.62f) * FMath::Min(1.f, Shot / 6.f);
		Points.Add(Place);
	}
	UCRRecoilPattern* Pattern = NewObject<UCRRecoilPattern>(this);
	Pattern->GetUnitGraph()->SetPositions(Points);
	Pattern->UpliftSpeed = Gun.RecoilSnap;
	Pattern->RecoveryDelay = 0.12f;
	Pattern->InitialRecoverySpeed = 4.f;
	Pattern->MaxRecoverySpeed = 16.f;
	Pattern->PatternEndBehavior = ERecoilPatternEndBehavior::RestartFromCustomIndex;
	return Pattern;
}

void ABLCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Super::SetupPlayerInputComponent(Input);
	Input->BindAxis("MoveForward", this, &ABLCharacter::MoveForward);
	Input->BindAxis("MoveRight", this, &ABLCharacter::MoveRight);
	Input->BindAxis("Turn", this, &ABLCharacter::Turn);
	Input->BindAxis("LookUp", this, &ABLCharacter::LookUp);
	Input->BindAxis("TurnRate", this, &ABLCharacter::TurnRate);
	Input->BindAxis("LookUpRate", this, &ABLCharacter::LookUpRate);
	Input->BindAction("Jump", IE_Pressed, this, &ABLCharacter::JumpPressed);
	Input->BindAction("Jump", IE_Released, this, &ABLCharacter::JumpReleased);
	Input->BindAction("Sprint", IE_Pressed, this, &ABLCharacter::SprintPressed);
	Input->BindAction("Sprint", IE_Released, this, &ABLCharacter::SprintReleased);
	Input->BindAction("Slide", IE_Pressed, this, &ABLCharacter::SlidePressed);
	Input->BindAction("Slide", IE_Released, this, &ABLCharacter::SlideReleased);
	Input->BindAction("Grapple", IE_Pressed, this, &ABLCharacter::GrapplePressed);
	Input->BindAction("Grapple", IE_Released, this, &ABLCharacter::GrappleReleased);
	Input->BindAction("Fire", IE_Pressed, this, &ABLCharacter::FirePressed);
	Input->BindAction("Fire", IE_Released, this, &ABLCharacter::FireReleased);
	Input->BindAction("Aim", IE_Pressed, this, &ABLCharacter::AimPressed);
	Input->BindAction("Aim", IE_Released, this, &ABLCharacter::AimReleased);
	Input->BindAction("Reload", IE_Pressed, this, &ABLCharacter::Reload);
	Input->BindAction("Gear1", IE_Pressed, this, &ABLCharacter::Gear1Pressed);
	Input->BindAction("Gear1", IE_Released, this, &ABLCharacter::Gear1Released);
	Input->BindAction("Gear2", IE_Pressed, this, &ABLCharacter::Gear2Pressed);
	Input->BindAction("Gear2", IE_Released, this, &ABLCharacter::Gear2Released);
	Input->BindAction("Spray", IE_Pressed, this, &ABLCharacter::SprayPressed);
	Input->BindAction("Cover", IE_Pressed, this, &ABLCharacter::CoverPressed);
	Input->BindAction("Cover", IE_Released, this, &ABLCharacter::CoverReleased);
	Input->BindAction("Weapon1", IE_Pressed, this, &ABLCharacter::TakeWeapon1);
	Input->BindAction("Weapon2", IE_Pressed, this, &ABLCharacter::TakeWeapon2);
	Input->BindAction("OtherWeapon", IE_Pressed, this, &ABLCharacter::TakeOther);
}

// ---------------------------------------------------------------- input

void ABLCharacter::MoveForward(float Value)
{
	ForwardInput = Value;
	if (Value != 0.f) { AddMovementInput(GetActorForwardVector(), Value); }
}

void ABLCharacter::MoveRight(float Value)
{
	if (Value != 0.f) { AddMovementInput(GetActorRightVector(), Value); }
}

/** Zoomed in, the same hand movement covers the same distance on screen. */
float ABLCharacter::LookScale() const
{
	const float Fov = FMath::Min(Camera->FieldOfView, BaseFov());
	return FMath::Tan(FMath::DegreesToRadians(Fov * 0.5f)) / FMath::Tan(FMath::DegreesToRadians(BaseFov() * 0.5f));
}

float ABLCharacter::BaseFov() const
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	return Progress ? Progress->FieldOfView : FovBase;
}

float ABLCharacter::PadSlow() const
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	if (!Progress || !Progress->bAssist) { return 1.f; }
	const FVector Eye = EyeAt(), Way = GetControlRotation().Vector();
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (It->bAlly || !It->IsAlive()) { continue; }
		const FVector To = It->GetActorLocation() + FVector(0, 0, 20) - Eye;
		const double Far = To.Size();
		FHitResult Wall;
		if (Far < 4500.0 && FVector::DotProduct(To / Far, Way) > FMath::Cos(0.06 * LookScale() + 35.0 / Far)
			&& !GetWorld()->LineTraceSingleByObjectType(Wall, Eye, It->GetActorLocation(), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLAssist), false, this)))
		{
			return 0.5f;
		}
	}
	return 1.f;
}

void ABLCharacter::Turn(float Value)
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	AddControllerYawInput(Value * LookScale() * (Progress ? Progress->MouseSpeed : 1.f));
}

void ABLCharacter::LookUp(float Value)
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	AddControllerPitchInput(Value * LookScale() * (Progress ? Progress->MouseSpeed : 1.f));
}

void ABLCharacter::TurnRate(float Value)
{
	if (Value == 0.f) { return; }
	const UBLProgress* Progress = UBLProgress::Get(this);
	const float Bent = FMath::Sign(Value) * FMath::Pow(FMath::Abs(Value), 1.8f); // fine near the middle, fast at the edge
	AddControllerYawInput(Bent * LookScale() * PadSlow() * (Progress ? Progress->PadSpeedX : 1.f) * 95.f * GetWorld()->GetDeltaSeconds());
}

void ABLCharacter::LookUpRate(float Value)
{
	if (Value == 0.f) { return; }
	const UBLProgress* Progress = UBLProgress::Get(this);
	const float Bent = FMath::Sign(Value) * FMath::Pow(FMath::Abs(Value), 1.8f) * (Progress && Progress->bInvert ? -1.f : 1.f);
	AddControllerPitchInput(Bent * LookScale() * PadSlow() * (Progress ? Progress->PadSpeedY : 1.f) * 60.f * GetWorld()->GetDeltaSeconds());
}

void ABLCharacter::AimPressed()
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	bAiming = Progress && Progress->bToggleAim ? !bAiming : true;
}

void ABLCharacter::AimReleased()
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	if (!Progress || !Progress->bToggleAim) { bAiming = false; }
}

void ABLCharacter::JumpReleased()
{
	Kit->SetJumpHeld(false);
	StopJumping();
}

void ABLCharacter::JumpPressed()
{
	Kit->SetJumpHeld(true); // held, he hops again on every landing
	if (Kit->IsOnWallOrLate())
	{
		JumpCurrentCount = 0; // a wall gives the double jump back
	}
	if (!Kit->HandleJump())
	{
		Jump();
	}
}

void ABLCharacter::SprintPressed()
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	bSprintHeld = Progress && Progress->bToggleSprint ? !bSprintHeld : true;
}

void ABLCharacter::SprintReleased()
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	if (!Progress || !Progress->bToggleSprint) { bSprintHeld = false; }
}
void ABLCharacter::SlidePressed() { Kit->SetSlideHeld(true); }
void ABLCharacter::SlideReleased() { Kit->SetSlideHeld(false); }

void ABLCharacter::CoverPressed()
{
	Kit->SetCoverHeld(true);
	if (Kit->IsInCover()) // with a direction held: on to the next one
	{
		const bool bGoes = !GetLastMovementInputVector().IsNearlyZero();
		Kit->LeaveCover();
		if (bGoes) { Kit->DashToCover(); }
		return;
	}
	if (Kit->IsMovingOnGround()) { Kit->TakeCover(); } // in the air the kit looks for a wall for as long as the key is down
}

void ABLCharacter::CoverReleased() { Kit->SetCoverHeld(false); }

/** What the movement does to people: a fast slide sweeps them off their feet. */
void ABLCharacter::Tackle()
{
	const FVector Going = GetVelocity();
	if (!Kit->IsSliding() || Going.Size2D() < TackleFrom) { return; }
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - GetActorLocation();
		if (It->bAlly || !It->IsAlive() || It->IsDown() || To.Size2D() > 120.0 || FMath::Abs(To.Z) > 110.0 || FVector::DotProduct(To, Going) < 0.0) { continue; }
		It->Knock(Going * 0.55 + FVector(0, 0, 260), It->GetActorLocation() - FVector(0, 0, 70)); // at the ankles
		UBLSounds::Play(this, TEXT("Hit"), 0.6f, 0.7f);
		Announce(TackleScore, TEXT("Slide tackle"));
		Stats.Score += TackleScore;
	}
}

/** The hook on a man instead of a wall: he comes flying. True when it found one. */
bool ABLCharacter::Yank(const FVector& Start, const FVector& Way)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLYank), true, this);
	FHitResult Hit;
	if (GetWorld()->GetTimeSeconds() < YankFrom || !GetWorld()->LineTraceSingleByChannel(Hit, Start, Start + Way * YankReach, ECC_Visibility, Params)) { return false; }
	const FVector Pull = (Start - Hit.ImpactPoint).GetSafeNormal() * FMath::Clamp(FVector::Dist(Start, Hit.ImpactPoint) * 0.75, 500.0, 1250.0) + FVector(0, 0, 330);
	if (ABLBot* Bot = Cast<ABLBot>(Hit.GetActor()); Bot && !Bot->bAlly && Bot->IsAlive()) { Bot->Knock(Pull, Hit.ImpactPoint); }
	else if (ABLProp* Prop = Cast<ABLProp>(Hit.GetActor())) { Prop->Shove(Pull, Hit.ImpactPoint, this); }
	else if (ABLRagdoll* Lying = Cast<ABLRagdoll>(Hit.GetActor())) { Lying->Push(Pull, Hit.ImpactPoint); }
	else { return false; }
	YankFrom = GetWorld()->GetTimeSeconds() + YankWait;
	ABLFx::Tracer(GetWorld(), Start + Way * 60.0 - FVector(0, 0, 18), Hit.ImpactPoint, Current.Accent * 7.f);
	UBLSounds::Play(this, TEXT("Grapple"), 0.5f);
	return true;
}

void ABLCharacter::GrapplePressed()
{
	if (Yank(EyeAt(), GetControlRotation().Vector())) { return; }
	FHitResult Hit;
	if (Hooks.Look(this, EyeAt(), GetControlRotation().Vector(), Kit->GrappleRange, Hit)) { Kit->StartGrapple(Hit); }
	else { UBLSounds::Play(this, TEXT("Dry"), 0.4f); }
}

void ABLCharacter::FirePressed()
{
	bFiring = true;
	Recoil->SetTargetController(GetController());
	Recoil->StartShooting(); // the pattern starts again with every pull of the trigger
}

void ABLCharacter::GrappleReleased() { Kit->StopGrapple(); }

void ABLCharacter::Reload()
{
	if (Throwing <= 0.f && CookSlot < 0 && ReloadLeft <= 0.f && SwapLeft <= 0.f && Ammo < GetOperator().Magazine) 
	{
		ReloadLong = Weapon.Gun.Reload * (Trait == BLWeapons::SecondWind && GetWorld()->GetTimeSeconds() < LoaderUntil ? 0.6f : 1.f);
		ReloadLeft = ReloadLong;
		UBLSounds::Play(this, TEXT("Reload"), 0.5f);
	}
}

FLinearColor ABLCharacter::FrameAccent(int32 Color) { return GFrameAccents[FMath::Clamp(Color, 0, BLWeapons::NumColors - 1)]; }

void ABLCharacter::EquipFrame()
{
	const UGameInstance* Game = GetGameInstance();
	const UBLLoadouts* Data = Game ? Game->GetSubsystem<UBLLoadouts>() : nullptr;
	const BLWeapons::FFrameSetup Setup = Data ? Data->Get() : BLWeapons::Default;

	Current.Name = BLWeapons::Traits[Setup.Trait].Name; // the trait is what he is
	Current.Accent = FrameAccent(Setup.Suit.Color[BLWeapons::BodyChest]);
	Current.Health = BLWeapons::FullHealth;
	Trait = Setup.Trait;
	LoaderUntil = RunnerUntil = -10.0;
	Health = Current.Health;
	RecoilPatterns.Reset();
	for (int32 Slot = 0; Slot < BLWeapons::NumGear; ++Slot)
	{
		Gear[Slot] = FGearSlot();
		Gear[Slot].Kind = Setup.Gear[Slot];
		Gear[Slot].Left = BLWeapons::Gears[Setup.Gear[Slot]].Count;
	}
	CookSlot = -1;
	Throwing = 0.f;
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		Held[Slot].Setup = Setup.Weapons[Slot];
		Held[Slot].Stats = BLWeapons::Build(Setup.Weapons[Slot]);
		Held[Slot].Ammo = Held[Slot].Stats.Gun.Magazine;
		RecoilPatterns.Add(MakeRecoilPattern(Held[Slot].Stats.Gun));
	}
	TakeInHand(0);
	SwapLeft = 0.f;

	if (!bSelfDressed || !(SelfSuit == Setup.Suit)) { Self->Dress(Setup.Suit, 0.06f); SelfSuit = Setup.Suit; bSelfDressed = true; SelfGun = -1; Self->SetVisibility(false, true); }
	if (SelfGun != Held[InHand].Setup.Gun) { SelfGun = Held[InHand].Setup.Gun; Self->Carry(SelfGun); }
}

void ABLCharacter::SwapTo(int32 Slot)
{
	if (Slot == InHand) { return; }
	const bool bEmpty = Ammo <= 0;
	Held[InHand].Ammo = Ammo; // an unfinished reload is lost
	TakeInHand(Slot);
	if (bEmpty && Trait == BLWeapons::QuickHands) { SwapLeft *= 0.5f; } // quick hands
	UBLSounds::Play(this, TEXT("Swap"), 0.35f);
}

void ABLCharacter::TakeInHand(int32 Slot)
{
	InHand = Slot;
	Weapon = Held[Slot].Stats;
	Ammo = Held[Slot].Ammo;
	Current.Gun = Weapon.Gun.Name;
	Current.Magazine = Weapon.Gun.Magazine;
	ReloadLeft = 0.f;
	ShotCooldown = 0.f;
	AimAlpha = 0.f;
	SwapLeft = Weapon.Gun.SwapTime;
	Kit->MobilityScale = Weapon.Gun.Mobility;
	Recoil->SetRecoilPattern(RecoilPatterns[Slot]);
	ShapeGun();
	if (bSelfDressed) { SelfGun = Held[Slot].Setup.Gun; Self->Carry(SelfGun); }
	GunPlace = FVector(36, 17, -42); // comes up from below
	GunTurn = FRotator(-35.f, 0.f, 0.f);
	HeadRow = 0;
}

int32 ABLCharacter::GetScopeView() const
{
	const int32 Sight = Held[InHand].Setup.Parts[BLWeapons::Optic];
	return AimAlpha > 0.9f ? Sight : 0;
}

UStaticMeshComponent* ABLCharacter::FindGunPart(const TCHAR* Name) const
{
	for (UStaticMeshComponent* Part : GunParts)
	{
		if (Part->GetName() == Name) { return Part; }
	}
	return nullptr;
}

void ABLCharacter::SetGunPart(const TCHAR* Name, const FVector& Location, const FVector& SizeCm, bool bShow)
{
	if (UStaticMeshComponent* Part = FindGunPart(Name))
	{
		Part->SetRelativeLocation(Location);
		Part->SetRelativeScale3D(SizeCm / 100.0);
		Part->SetVisibility(bShow);
		if (bShow) { BLLook::Paint(Part, FLinearColor(0.045f, 0.05f, 0.056f), EBLSurface::Steel, 0.55f); } // bevels follow the new size
	}
}

/** Builds what the player holds: the model of this gun, or blocks of the same size, and the attachments on top. */
void ABLCharacter::ShapeGun()
{
	const BLWeapons::FWeaponSetup& Setup = Held[InHand].Setup;
	const FBLGunFit& Fit = GGunFits[Setup.Gun];

	// The gun itself. The model is scaled and moved so it fills exactly the space in the table.
	UStaticMesh* Model = BLLook::FindMesh(FString::Printf(TEXT("SM_%s"), Weapon.Gun.Model));
	GunModel->SetStaticMesh(Model);
	if (Model)
	{
		const FBox Box = Model->GetBoundingBox();
		const double Scale = Fit.Length / FMath::Max(0.01, Box.GetSize().X);
		GunModel->SetRelativeScale3D(FVector(Scale));
		GunModel->SetRelativeLocation(FVector(Fit.Back - Box.Min.X * Scale, -Box.GetCenter().Y * Scale, Fit.Bottom - Box.Min.Z * Scale));
		BLLook::PaintMan(GunModel, Weapon.Gun.Model, FBLUniform::ForGun(Current.Accent));
	}
	GunWhole = Model;
	GunOpen = BLLook::FindMesh(FString::Printf(TEXT("SM_%s_Open"), Weapon.Gun.Model));
	MagazineModel->SetStaticMesh(BLLook::FindMesh(FString::Printf(TEXT("SM_%s_Mag"), Weapon.Gun.Model)));
	if (MagazineModel->GetStaticMesh()) { BLLook::PaintMan(MagazineModel, Weapon.Gun.Model, FBLUniform::ForGun(Current.Accent)); }
	MagazineModel->SetVisibility(false);
	const bool bBlocks = Model == nullptr;
	const double Rear = FMath::Max(Fit.Back, -20.0), Middle = FMath::Min(Fit.MuzzleX - 10.0, 18.0), Front = Fit.MuzzleX - 6.0;
	const double Tall = Fit.Top + 3.0, MidZ = Fit.Top - Tall / 2;
	SetGunPart(TEXT("Receiver"), FVector((Rear + Middle) / 2, 0, MidZ), FVector(Middle - Rear, 5.2, Tall), bBlocks);
	SetGunPart(TEXT("Shroud"), FVector((Middle + Front) / 2, 0, MidZ), FVector(FMath::Max(2.0, Front - Middle), 5.6, Tall * 0.8), bBlocks);
	SetGunPart(TEXT("Barrel"), FVector(Fit.MuzzleX - 4.0, 0, Fit.MuzzleZ), FVector(8, 2.2, 2.2), bBlocks);
	SetGunPart(TEXT("Stock"), FVector((Fit.Back + Rear) / 2, 0, MidZ), FVector(FMath::Max(2.0, Rear - Fit.Back), 2.6, 4.2), bBlocks && Fit.Back < -24.0);
	SetGunPart(TEXT("StockPad"), FVector(Fit.Back + 3.0, 0, MidZ - 2.0), FVector(6, 4, 11), bBlocks && Fit.Back < -24.0);
	SetGunPart(TEXT("Magazine"), FVector(Fit.MagazineX, 0, (Fit.MagazineBottom - 3.0) / 2), FVector(6, 3.4, FMath::Max(2.0, -Fit.MagazineBottom - 3.0)), bBlocks && Fit.MagazineX != 0.0);
	SetGunPart(TEXT("Grip"), FVector(-12, 0, -8.5), FVector(5, 3.6, 11), bBlocks);
	GunAccent->SetRelativeLocation(FVector((Rear + Middle) / 2, 0, MidZ));
	GunAccent->SetRelativeScale3D(FVector(FMath::Max(2.0, Middle - Rear - 8.0), 5.7, 1.4) / 100.0);
	GunAccent->SetVisibility(bBlocks);
	if (bBlocks) { BLLook::Paint(GunAccent, Current.Accent, EBLSurface::Panel, 0.8f); }

	// Barrel, then whatever sits on its end
	const int32 Device = Setup.Parts[BLWeapons::Muzzle];
	const bool bLong = Setup.Parts[BLWeapons::Barrel] == 1;
	double End = Fit.MuzzleX;
	SetGunPart(TEXT("LongBarrel"), FVector(End + 5.0, 0, Fit.MuzzleZ), FVector(11, 2.1, 2.1), bLong);
	if (bLong) { BLLook::Attach(FindGunPart(TEXT("LongBarrel")), TEXT("LongBarrel"), FVector(End, 0, Fit.MuzzleZ), Current.Accent); }
	if (bLong) { End += 10.0; }
	const FVector Size = Device == 1 ? FVector(7, 3.6, 3.6) : Device == 2 ? FVector(17, 3.9, 3.9) : FVector(8, 4.8, 3.0);
	SetGunPart(TEXT("Muzzle"), FVector(End + Size.X / 2 - 0.5, 0, Fit.MuzzleZ), Size, Device != 0);
	if (Device != 0) { BLLook::Attach(FindGunPart(TEXT("Muzzle")), GMuzzles[Device], FVector(End, 0, Fit.MuzzleZ), Current.Accent); }
	if (Device != 0) { End += Size.X; }
	MuzzleFlash->SetRelativeLocation(FVector(End + 3.0, 0, Fit.MuzzleZ));

	// Stock, laser, and a coloured mark for special rounds
	const int32 Stock = Setup.Parts[BLWeapons::Stock], Rounds = Setup.Parts[BLWeapons::Rounds];
	const bool bLaser = Setup.Parts[BLWeapons::Laser] == 1;
	SetGunPart(TEXT("StockExtra"), FVector(Fit.Back - (Stock == 2 ? 2.5 : 5.5), 0, Fit.MuzzleZ - 3.0), FVector(Stock == 2 ? 5.0 : 2.2, Stock == 2 ? 4.6 : 3.0, 13), Stock != 0);
	SetGunPart(TEXT("StockCheek"), FVector(Fit.Back + (Stock == 2 ? 4.0 : -2.0), 0, Fit.MuzzleZ + (Stock == 2 ? 3.4 : 1.4)), Stock == 2 ? FVector(11, 4, 1.8) : FVector(8, 1.6, 1.6), Stock != 0);
	const double LaserX = (Fit.GripX + Fit.MuzzleX) / 2 + 2.0;
	SetGunPart(TEXT("LaserBody"), FVector(LaserX, 3.1, Fit.MuzzleZ), FVector(6.5, 2.3, 2.6), bLaser);
	if (bLaser) { BLLook::Attach(FindGunPart(TEXT("LaserBody")), TEXT("Laser"), FVector(LaserX, 3.1, Fit.MuzzleZ), Current.Accent); }
	SetGunPart(TEXT("LaserBeam"), FVector(LaserX + 163.0, 3.1, Fit.MuzzleZ), FVector(320, 0.12, 0.12), bLaser);
	if (UStaticMeshComponent* Part = FindGunPart(TEXT("LaserBeam"))) { BLLook::Glow(Part, FLinearColor(1.f, 0.06f, 0.02f), 4.f); }
	const bool bMagazine = Fit.MagazineX != 0.0;
	SetGunPart(TEXT("RoundsMark"), FVector(bMagazine ? Fit.MagazineX : Fit.GripX - 9.0, bMagazine ? 1.75 : 2.6, bMagazine ? Fit.MagazineBottom + 5.0 : Fit.Under + 2.4), FVector(3.4, 0.5, 2.2), Rounds != 0);
	if (UStaticMeshComponent* Part = FindGunPart(TEXT("RoundsMark"))) { BLLook::Glow(Part, Rounds == 1 ? FLinearColor(1.f, 0.32f, 0.04f) : FLinearColor(0.14f, 0.72f, 1.f), 5.f); }

	// Magazine and grip. The left hand takes the grip when there is one.
	SetGunPart(TEXT("MagazineExtra"), FVector(Fit.MagazineX, 0, Fit.MagazineBottom - 2.5), FVector(6.2, 3.0, 6.5), Fit.MagazineX != 0.0 && Setup.Parts[BLWeapons::Magazine] == 1);
	const int32 Grip = Setup.Parts[BLWeapons::Grip];
	SetGunPart(TEXT("Foregrip"), FVector(Fit.GripX, 0, Fit.Under - (Grip == 2 ? 1.6 : 4.0)), Grip == 2 ? FVector(9.0, 3.4, 4.0) : FVector(3.6, 3.2, 9.0), Grip != 0);
	if (UStaticMeshComponent* Part = FindGunPart(TEXT("Foregrip"))) { Part->SetRelativeRotation(FRotator(Grip == 2 ? -24.f : 0.f, 0.f, 0.f)); }
	if (Grip != 0) { BLLook::Attach(FindGunPart(TEXT("Foregrip")), GGrips[Grip], FVector(Fit.GripX, 0, Fit.Under), Current.Accent); }
	const FVector Hand(Fit.GripX, -1.2, Fit.Under - (Grip == 1 ? 5.0 : 1.5));
	if (UStaticMeshComponent* Part = FindGunPart(TEXT("HandL"))) { Part->SetRelativeLocation(Hand); }
	if (UStaticMeshComponent* Part = FindGunPart(TEXT("ArmL"))) { Part->SetRelativeLocation(Hand + FVector(-21, -12, -10)); }

	// Armoured gloves instead of blocks, once the models are there
	const UBLLoadouts* Worn = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBLLoadouts>() : nullptr;
	const auto Sleeve = [Worn](int32 Part)
	{
		const BLWeapons::FOutfit Suit = Worn ? Worn->Get().Suit : BLWeapons::FOutfit();
		FBLUniform Out = FBLUniform::ForFrame(Suit.Look[Part], Suit.Color[Part]);
		Out.Paint = FrameAccent(Suit.Color[Part]) * 0.42f;
		Out.Glow = FrameAccent(Suit.Color[Part]) * 1.1f;
		Out.Rim = 0.f;
		return Out;
	};
	const FBLUniform Uniform = Sleeve(BLWeapons::BodyArmR), Left = Sleeve(BLWeapons::BodyArmL);
	bool bGloves = true;
	const auto Wear = [&](UStaticMeshComponent* Glove, const TCHAR* Name, const FVector& Place)
	{
		if (!BLLook::PlaceModel(Glove, Name)) { bGloves = false; return; }
		Glove->SetRelativeLocation(Glove->GetRelativeLocation() + Place);
		BLLook::PaintMan(Glove, Name + 3, Uniform); // without the SM_
	};
	const FVector LeftPalm(Fit.GripX, 0.0, Fit.Under - (Grip == 1 ? 5.5 : Grip == 2 ? 2.4 : 0.6));
	const bool bArms = Hands->Build(); // real arms; the stiff gloves only while those are missing
	if (bArms) { Hands->Wear(Uniform, Left); Hands->Hold(LeftPalm); }
	GloveR->SetVisibility(!bArms);
	GloveL->SetVisibility(!bArms);
	Wear(GloveR, TEXT("SM_HandR"), FVector(-12.0, 0.0, -6.6));
	Wear(GloveL, TEXT("SM_HandL"), LeftPalm);
	for (const TCHAR* Name : { TEXT("HandR"), TEXT("ArmR"), TEXT("HandL"), TEXT("ArmL") })
	{
		if (UStaticMeshComponent* Part = FindGunPart(Name)) { Part->SetVisibility(!bGloves && !bArms); }
	}

	// Optic: an open frame with a dot, or a scope
	const int32 Sight = Setup.Parts[BLWeapons::Optic];
	UStaticMesh* Scope = Sight == 0 ? nullptr : BLLook::FindMesh(Sight == 1 ? TEXT("SM_Scope2x") : TEXT("SM_Scope4x"));
	ScopeModel->SetStaticMesh(Scope);
	if (Scope)
	{
		const FBox Box = Scope->GetBoundingBox();
		const double Scale = (Sight == 1 ? 10.7 : 21.6) / FMath::Max(0.01, Box.GetSize().X);
		ScopeModel->SetRelativeScale3D(FVector(Scale));
		ScopeModel->SetRelativeLocation(FVector(Fit.OpticX - Box.GetCenter().X * Scale, -Box.GetCenter().Y * Scale, Fit.Top - 0.4 - Box.Min.Z * Scale));
		BLLook::PaintMan(ScopeModel, Sight == 1 ? TEXT("Scope2x") : TEXT("Scope4x"), FBLUniform::ForGun(Current.Accent));
	}
	const bool bFrame = Scope == nullptr;
	const double Deep = Sight == 0 ? 6.0 : Sight == 1 ? 12.0 : 18.0, Z = Fit.Top + SightHeight;
	SetGunPart(TEXT("SightBase"), FVector(Fit.OpticX, 0, Fit.Top + 0.4), FVector(Deep + 2.0, 3.6, 1.2), bFrame);
	SetGunPart(TEXT("SightLeft"), FVector(Fit.OpticX, -1.9, Z), FVector(Deep, 0.6, 4.4), bFrame);
	SetGunPart(TEXT("SightRight"), FVector(Fit.OpticX, 1.9, Z), FVector(Deep, 0.6, 4.4), bFrame);
	SetGunPart(TEXT("SightTop"), FVector(Fit.OpticX, 0, Z + 2.2), FVector(Deep, 4.4, 0.7), bFrame);
	SightDot->SetRelativeLocation(FVector(Fit.OpticX, 0, Z));
	SightDot->SetVisibility(bFrame);
	AimPlace = FVector(40.0 - Fit.OpticX, 0.0, -Z);
}

// ---------------------------------------------------------------- every frame

void ABLCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	AutoPlay(DeltaSeconds);

	const UBLProgress* Settings = UBLProgress::Get(this);
	const bool bPlaying = !IsHidden();
	Air->Set(bPlaying ? FMath::Clamp((static_cast<float>(GetVelocity().Size()) - 550.f) / 1500.f, 0.f, 1.f) : 0.f, bPlaying && Health > 0.f ? FMath::Clamp((40.f - Health) / 30.f, 0.f, 1.f) : 0.f);
	Air->SetVolumeMultiplier(Settings ? Settings->Effects : 0.8f);
	Kit->SetSprinting((bSprintHeld || (Settings && Settings->bAlwaysSprint)) && ForwardInput > 0.3f && !bAiming);
	Kit->MobilityScale = Weapon.Gun.Mobility * (GetWorld()->GetTimeSeconds() < RunnerUntil ? 1.1f : 1.f);
	UpdateGear(DeltaSeconds);
	Tackle();
	if (Trait == BLWeapons::SlideLoader && Kit->IsSliding() && ReloadLeft <= 0.f && Ammo < GetOperator().Magazine)
	{
		FeedLeft -= DeltaSeconds; // rounds slip in while sliding: an empty gun is full after about two seconds
		if (FeedLeft <= 0.f) { FeedLeft = 1.92f / GetOperator().Magazine; ++Ammo; UBLSounds::Play(this, TEXT("Feed"), 0.4f); }
	}

	// A little overshoot is kept while firing, so the next shot is not late.
	ShotCooldown = FMath::Max(bFiring && Ammo > 0 && ReloadLeft <= 0.f && SwapLeft <= 0.f ? -DeltaSeconds : 0.f, ShotCooldown - DeltaSeconds);
	if (SwapLeft > 0.f)
	{
		SwapLeft -= DeltaSeconds; // hands are busy: no shooting, aiming or reloading
		if (SwapLeft <= 0.f && bFiring) { Recoil->StartShooting(); }
	}
	else if (ReloadLeft > 0.f)
	{
		ReloadLeft -= DeltaSeconds;
		if (ReloadLeft <= 0.f)
		{
			Ammo = GetOperator().Magazine;
			if (bFiring) { Recoil->StartShooting(); }
		}
	}
	else if (bFiring && bCoverClear && ShotCooldown <= 0.f && Throwing <= 0.f && CookSlot < 0)
	{
		if (Ammo > 0) { FireShot(); }
		else { Reload(); }
	}

	if (GetWorld()->GetTimeSeconds() - LastHurtTime > 4.0)
	{
		Health = FMath::Min(GetOperator().Health, Health + 40.f * DeltaSeconds);
	}
	AimAlpha = FMath::Clamp(AimAlpha + (bAiming && CoverView < 0.4f && ReloadLeft <= 0.f && SwapLeft <= 0.f ? 1.f : -1.4f) * DeltaSeconds / Weapon.Gun.AimTime, 0.f, 1.f);
	if (GetActorLocation().Z < -1500.0) { Die(); }
	ScoreSpeed(DeltaSeconds);

	Momentum = FMath::Max(static_cast<float>(GetVelocity().Size()), Momentum - MomentumDecay * DeltaSeconds);

	UpdateView(DeltaSeconds);
	UpdateEffects(DeltaSeconds);
	if (!HitNotes.IsEmpty() && GetWorld()->GetTimeSeconds() - HitNotes[0].Time > 0.9) { HitNotes.RemoveAt(0); }
}

FVector ABLCharacter::Feet() const { return GetActorLocation() - FVector::UpVector * GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); }

void ABLCharacter::UpdateEffects(float DeltaSeconds)
{
	UWorld* World = GetWorld();
	const bool bSliding = Kit->IsSliding(), bWall = Kit->IsWallRunning(), bHook = Kit->IsGrappling(), bMantle = Kit->IsMantling() || Kit->IsOnEdge();
	const bool bAir = Kit->IsFalling();
	const FVector Low = Feet(), Going = GetVelocity();

	if (bSliding && !bWasSliding) { UBLSounds::Play(this, TEXT("Slide"), 0.35f); }
	const bool bHangs = Kit->IsHanging();
	if (bHangs && !bWasHanging) { UBLSounds::Play(this, TEXT("Mantle"), 0.5f, 1.15f); ABLFx::Burst(World, EBLBurst::Land, Kit->GetHangPoint(), Kit->GetWallNormal()); Dip = 0.7f; }
	bWasHanging = bHangs;
	if (bWall && !bWasOnWall) { UBLSounds::Play(this, TEXT("Wall"), 0.4f); }
	if (bMantle && !bWasMantling) { UBLSounds::Play(this, TEXT("Mantle"), 0.4f); Dip = 0.8f; }
	if (bHook && !bWasGrappling)
	{
		UBLSounds::Play(this, TEXT("Grapple"), 0.35f);
		ABLFx::Burst(World, EBLBurst::Hook, Kit->GetGrapplePoint(), (Low - Kit->GetGrapplePoint()).GetSafeNormal());
	}
	if (bWasInAir && Kit->IsMovingOnGround())
	{
		UBLSounds::Play(this, TEXT("Land"), 0.45f);
		ABLFx::Burst(World, EBLBurst::Land, Low, FVector::UpVector);
		ABLBot::Noise(World, Low, 1100.f, this, EBLNoise::Step);
		Dip = 1.f;
	}
	if (JumpCurrentCount > LastJumps && bAir)
	{
		UBLSounds::Play(this, TEXT("Jump"), 0.35f);
		if (JumpCurrentCount > 1) { ABLFx::Burst(World, EBLBurst::Boost, Low, FVector::UpVector); } // the second jump is the jets
	}
	if (UBLProgress* Progress = UBLProgress::Get(this); Progress && IsPlayerControlled())
	{
		Progress->Best(EBLCount::Hops, static_cast<float>(Kit->GetHopChain()));
		Progress->Best(EBLCount::Walls, static_cast<float>(Kit->GetWallChain()));
		if (bWall) { Progress->Add(EBLCount::WallTime, DeltaSeconds); }
	}
	if (Kit->GetWallChain() > LastWallKicks)
	{
		UBLSounds::Play(this, TEXT("Kick"), 0.5f);
		ABLFx::Burst(World, EBLBurst::Land, Low + FVector(0, 0, 40), FVector::UpVector);
	}
	LastWallKicks = Kit->GetWallChain();
	if (Kit->GetSnaps() != LastSnaps)
	{
		LastSnaps = Kit->GetSnaps();
		UBLSounds::Play(this, TEXT("Kick"), 0.45f, 1.2f);
	}
	if (Kit->GetLaunches() != LastLaunches)
	{
		LastLaunches = Kit->GetLaunches();
		UBLSounds::Play(this, TEXT("Kick"), 0.5f, 0.9f);
		ABLFx::Burst(World, EBLBurst::Boost, Low, FVector::UpVector);
	}
	if (Kit->GetHops() != LastHops)
	{
		LastHops = Kit->GetHops();
		UBLSounds::Play(this, TEXT("Jump"), Kit->WasGainHop() ? 0.5f : 0.3f, Kit->WasGainHop() ? 1.15f : 1.f);
		if (Kit->WasGainHop()) { ABLFx::Burst(World, EBLBurst::Land, Low, FVector::UpVector); }
	}
	bWasSliding = bSliding; bWasOnWall = bWall; bWasGrappling = bHook; bWasMantling = bMantle; bWasInAir = bAir;
	LastJumps = JumpCurrentCount;

	const FVector Back = (-Going.GetSafeNormal() + FVector(0, 0, 0.35)).GetSafeNormal();
	if (bSliding) { ABLFx::Scrape(World, Low, Back, DeltaSeconds, true); }
	if (bWall) { ABLFx::Scrape(World, Low + FVector(0, 0, 25) + GetActorRightVector() * (38.0 * Kit->GetWallSide()), Back, DeltaSeconds, false); }
	if (Kit->IsHandDragging()) { ABLFx::Scrape(World, Kit->GetHangPoint(), Back, DeltaSeconds, false); }
	if (bWall || bHook || (bAir && Going.Z > 300.0)) { ABLFx::Jet(World, Low + FVector(0, 0, 95), DeltaSeconds); }
	if (bHook) { ABLFx::Tracer(World, MuzzleFlash->GetComponentLocation() - GetActorRightVector() * 34.0 - FVector::UpVector * 12.0, Kit->GetGrapplePoint(), FLinearColor(0.25f, 1.5f, 2.f), 0.6f); }

	if ((Kit->IsMovingOnGround() && !bSliding) || bWall)
	{
		StepLeft -= static_cast<float>(Going.Size()) * DeltaSeconds / 100.f;
		if (StepLeft <= 0.f) { StepLeft = 2.3f; UBLSounds::Play(this, TEXT("Step"), Going.Size() > 700.0 ? 0.22f : 0.13f, FMath::FRandRange(0.92f, 1.08f)); ABLBot::Noise(World, Low, Kit->IsCrouching() || Kit->IsInCover() ? 0.f : static_cast<float>(Going.Size()) * 1.5f, this, EBLNoise::Step); }
	}

	if (Lens)
	{
		RushShown = FMath::FInterpTo(RushShown, FMath::Clamp((static_cast<float>(Going.Size()) - 950.f) / 1000.f, 0.f, 1.f), DeltaSeconds, 6.f);
		const float Hit = FMath::Clamp(1.f - static_cast<float>(World->GetTimeSeconds() - LastHurtTime) / 0.7f, 0.f, 1.f);
		Lens->SetScalarParameterValue(TEXT("Rush"), RushShown * (1.f - 0.8f * AimAlpha));
		Lens->SetScalarParameterValue(TEXT("Pain"), FMath::Min(1.f, Hit * 0.55f + FMath::Max(0.f, 0.45f - Health / 100.f) * 1.2f));
	}
}

void ABLCharacter::FireShot()
{
	const BLWeapons::FGun& Gun = Weapon.Gun;
	ShotCooldown += 1.f / Gun.ShotsPerSecond; // += keeps the true fire rate at any frame rate
	--Ammo;

	const float Spread = FMath::Lerp(Gun.HipSpread, Gun.AimSpread, AimAlpha) * (Kit->IsHanging() ? 1.3f : 1.f); // one hand
	const FVector Tip = MuzzleFlash->GetComponentLocation();
	FBLShot Shot;
	Shot.By = this;
	Shot.From = EyeAt();
	Shot.Tip = Tip;
	Shot.Stats = Weapon;
	Shot.Gun = Held[InHand].Setup.Gun;
	Shot.Flight = BLWeapons::Flights[Shot.Gun];
	Shot.Flight.Speed *= Weapon.Swift;
	Shot.Id = ++ShotId;
	for (int32 Pellet = 0; Pellet < Gun.Pellets; ++Pellet)
	{
		Shot.Way = FMath::VRandCone(GetControlRotation().Vector(), FMath::DegreesToRadians(Spread));
		ABLBullets::Fire(GetWorld(), Shot);
	}

	if (Weapon.Noise > 0.6f) { ABLFx::Burst(GetWorld(), EBLBurst::Muzzle, Tip, GetControlRotation().Vector()); }
	const FVector Right = FRotationMatrix(GetControlRotation()).GetUnitAxis(EAxis::Y);
	ABLFx::Casing(GetWorld(), Tip - GetControlRotation().Vector() * 45.0 + Right * 4.0, GetVelocity() + Right * FMath::FRandRange(200.f, 320.f) + FVector(0, 0, 240));
	if (Weapon.Noise > 0.6f) { UBLSounds::Play(this, *FString::Printf(TEXT("Shot%d"), static_cast<int32>(Held[InHand].Setup.Gun)), 0.9f, FMath::FRandRange(0.96f, 1.04f)); }
	else { UBLSounds::Play(this, TEXT("ShotQuiet"), 0.5f, FMath::FRandRange(0.96f, 1.04f)); }

	Kick = FMath::Min(1.f, Kick + 0.55f);
	// Each gun has its own shove: how far back, how high, how much roll
	static const float Feel[BLWeapons::NumGuns][3] = { {1.f, 1.f, 0.5f}, {2.5f, 2.6f, 0.9f}, {0.7f, 0.65f, 0.7f}, {3.f, 3.f, 0.7f}, {1.9f, 1.9f, 0.5f}, {0.65f, 0.7f, 0.9f}, {1.3f, 1.9f, 0.6f} };
	const float* Shove = Feel[Held[InHand].Setup.Gun];
	const float Loose = 1.f - 0.55f * AimAlpha;
	BackSpeed += 95.f * Shove[0] * Loose;
	TiltSpeed += 2.9f * Shove[1] * Loose;
	SideSpeed += FMath::FRandRange(-2.5f, 2.5f) * Shove[2] * Loose;
	MuzzleFlash->SetIntensity(9000.f * Weapon.Noise);
	Recoil->SetRecoilStrength(FMath::Lerp(1.f, 0.75f, AimAlpha) * (Trait == BLWeapons::SteadyHand ? 1.f - 0.18f * HeadRow : 1.f));
	Recoil->ApplyShot();
	ABLBot::Noise(GetWorld(), GetActorLocation(), ShotHeard * Weapon.Noise, this, EBLNoise::Shot);
}

void ABLCharacter::Strike(ABLBot* Bot, const FHitResult& Hit, const FVector& Way, float Metres, float Keep, const FBLShot& Shot)
{
	const bool bHead = Bot->IsHead(Hit.GetComponent());
	const float Damage = Shot.Stats.DamageAt(Metres) * (bHead ? Shot.Stats.Gun.HeadScale : 1.f) * Keep;
	ABLFx::Burst(GetWorld(), bHead ? EBLBurst::Crit : EBLBurst::Armor, Hit.ImpactPoint, Hit.ImpactNormal);
	AddHitNote(Bot, Damage, bHead);
	HurtKind = BLWeapons::NoGear;
	LastMetres = Metres;
	if (Shot.Id != StruckShot) // the first pellet of this shot
	{
		StruckShot = Shot.Id;
		HeadRow = bHead ? FMath::Min(3, HeadRow + 1) : 0;
		UBLSounds::Play(this, bHead ? TEXT("HitHead") : TEXT("Hit"), 0.35f);
	}
	if (bHead && Shot.Id != RefundedShot && Held[InHand].Setup.Gun == Shot.Gun && Trait == BLWeapons::CleanShot)
	{
		RefundedShot = Shot.Id; // one round back, however many pellets struck
		Ammo = FMath::Min(Ammo + 1, GetOperator().Magazine);
	}
	UGameplayStatics::ApplyPointDamage(Bot, Damage, Way, Hit, GetController(), this, nullptr);
}

void ABLCharacter::AddHitNote(AActor* Target, float Damage, bool bHead)
{
	const double Time = GetWorld()->GetTimeSeconds();
	LastHitTime = Time;
	bHeadHit = bHead;
	// The pellets of one shot add up to one number
	if (!HitNotes.IsEmpty() && HitNotes.Last().Who == Target && Time - HitNotes.Last().Time < 0.03)
	{
		HitNotes.Last().Amount += FMath::RoundToInt32(Damage);
		return;
	}
	FBLHitNote Note;
	Note.At = Target->GetActorLocation() + FVector(0, 0, bHead ? 85 : 55);
	Note.Amount = FMath::RoundToInt32(Damage);
	Note.bHead = bHead;
	Note.Time = Time;
	Note.Side = FMath::FRandRange(28.f, 62.f);
	Note.Who = Target;
	HitNotes.Add(Note);
}

// ---------------------------------------------------------------- equipment

bool ABLCharacter::IsTraitOn() const
{
	const double Time = GetWorld()->GetTimeSeconds();
	switch (Trait)
	{
	case BLWeapons::SecondWind:  return Time < LoaderUntil;
	case BLWeapons::SlideLoader: return Kit->IsSliding() && Ammo < GetOperator().Magazine;
	case BLWeapons::Runner:      return Time < RunnerUntil;
	case BLWeapons::CleanShot:   return bHeadHit && Time - LastHitTime < 0.6;
	case BLWeapons::SteadyHand:  return HeadRow > 0;
	case BLWeapons::QuickHands:  return Ammo <= 0;
	default:                     return false;
	}
}

void ABLCharacter::GearPressed(int32 Slot)
{
	FGearSlot& Item = Gear[Slot];
	if (Item.Kind == BLWeapons::NoGear || CookSlot >= 0) { return; }
	if (Item.Left <= 0 || Throwing > 0.f) { UBLSounds::Play(this, TEXT("Dry"), 0.4f); return; }
	ReloadLeft = 0.f;
	if (Item.Kind == BLWeapons::Grenade)
	{
		CookSlot = Slot;
		CookTime = 0.f;
		UBLSounds::Play(this, TEXT("Pin"), 0.5f);
		return;
	}
	if (Item.Kind == BLWeapons::Knife) { ThrowGear(Slot, 9.f); return; }

	// A claymore stands on the floor in front of him
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLPlant), false, this);
	const FVector Eye = EyeAt(), Way = GetActorForwardVector();
	FHitResult Hit;
	const FVector Over = Eye + Way * (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + Way * 110.0, Solid, Params) ? 20.0 : 90.0);
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, Over, Over - FVector(0, 0, 300), Solid, Params) || Hit.ImpactNormal.Z < 0.9)
	{
		UBLSounds::Play(this, TEXT("Dry"), 0.4f);
		return;
	}
	--Item.Left;
	Throwing = 0.35f;
	ABLGear::Plant(GetWorld(), this, Hit.ImpactPoint, static_cast<float>(GetActorRotation().Yaw));
	UBLSounds::Play(this, TEXT("Plant"), 0.5f);
}

void ABLCharacter::GearReleased(int32 Slot)
{
	if (CookSlot != Slot) { return; }
	CookSlot = -1;
	ThrowGear(Slot, BLWeapons::Gears[BLWeapons::Grenade].Fuse - CookTime);
}

void ABLCharacter::ThrowGear(int32 Slot, float Fuse)
{
	FGearSlot& Item = Gear[Slot];
	const bool bGrenade = Item.Kind == BLWeapons::Grenade;
	const FVector Way = GetControlRotation().Vector();
	const FVector Speed = (Way + FVector(0, 0, bGrenade ? 0.16 : 0.025)).GetSafeNormal() * (BLWeapons::Gears[Item.Kind].Speed * 100.0) + GetVelocity() * (bGrenade ? 0.6 : 0.35);
	--Item.Left;
	Throwing = 0.35f;
	ABLGear::Throw(GetWorld(), Item.Kind, this, EyeAt() + Way * 30.0, Speed, Fuse);
	UBLSounds::Play(this, TEXT("Throw"), 0.5f);
}

void ABLCharacter::UpdateGear(float DeltaSeconds)
{
	Throwing = FMath::Max(0.f, Throwing - DeltaSeconds);
	for (FGearSlot& Item : Gear)
	{
		const BLWeapons::FGear& Info = BLWeapons::Gears[Item.Kind];
		if (Item.Left >= Info.Count) { continue; }
		Item.Wait += DeltaSeconds;
		if (Item.Wait >= Info.Recharge) { ++Item.Left; Item.Wait = 0.f; UBLSounds::Play(this, TEXT("Ready"), 0.3f); }
	}
	if (CookSlot >= 0)
	{
		CookTime += DeltaSeconds;
		if (CookTime >= BLWeapons::Gears[BLWeapons::Grenade].Fuse) { GearReleased(CookSlot); } // held too long
	}
}

bool ABLCharacter::TakeBackKnife()
{
	for (FGearSlot& Item : Gear)
	{
		if (Item.Kind == BLWeapons::Knife && Item.Left < BLWeapons::Gears[BLWeapons::Knife].Count)
		{
			++Item.Left;
			UBLSounds::Play(this, TEXT("Pick"), 0.4f);
			return true;
		}
	}
	return false;
}

void ABLCharacter::HurtWith(AActor* Target, float Damage, int32 Kind, bool bHead, const FVector& From)
{
	AddHitNote(Target, Damage, bHead);
	HurtKind = Kind;
	UBLSounds::Play(this, bHead ? TEXT("HitHead") : TEXT("Hit"), 0.35f);
	FRadialDamageEvent Blow;
	Blow.Origin = From.IsZero() ? GetActorLocation() : From; // which way he is thrown
	Target->TakeDamage(Damage, Blow, GetController(), this);
	HurtKind = BLWeapons::NoGear;
}

void ABLCharacter::SprayPressed()
{
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Eye = EyeAt();
	FHitResult Hit;
	if (Time < SprayedAt + 1.0 || !GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + GetControlRotation().Vector() * 450.0, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLSpray), false, this))) { return; }
	SprayedAt = Time;
	ABLGraffiti::Spray(GetWorld(), Hit.ImpactPoint, Hit.ImpactNormal);
	ABLFx::Burst(GetWorld(), EBLBurst::Paint, Hit.ImpactPoint, Hit.ImpactNormal);
	UBLSounds::Play(this, TEXT("Spray"), 0.45f);
	if (UBLProgress* Progress = UBLProgress::Get(this)) { Progress->Add(EBLCount::Sprays); }
}

void ABLCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	// On the ground the capsule centre drops at once: hide that, then ease down. In the air it stays put.
	if (Kit->bCrouchMaintainsBaseLocation) { CameraZ += HalfHeightAdjust; }
}

void ABLCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	if (Kit->bCrouchMaintainsBaseLocation) { CameraZ -= HalfHeightAdjust; }
}

bool ABLCharacter::IsLeaningOut() const { return Kit->IsInCover() && PeekShown.SizeSquared() > 600.0; }

void ABLCharacter::PlaceCamera(float DeltaSeconds)
{
	const FRotator Turn = GetControlRotation();
	const FVector Way = Turn.Vector(), Up = FVector::UpVector, Head = GetActorLocation() + Up * CameraZ;
	const bool bCovered = Kit->IsInCover(), bOut = bCovered && (bAiming || bFiring || CookSlot >= 0 || Throwing > 0.f);
	Kit->bStaysInCover = bOut;
	const FVector Normal = Kit->GetCoverNormal();
	if (bCovered && !bWasCovered)
	{
		PeekShown = FVector::ZeroVector;
		SelfYaw = static_cast<float>(Normal.Rotation().Yaw);
		UBLSounds::Play(this, TEXT("Mantle"), 0.3f, 0.85f);
		Shake(0.25f);
		Dip = 0.6f;
	}
	bWasCovered = bCovered;
	CoverView = FMath::FInterpTo(CoverView, bCovered && !bOut ? 1.f : 0.f, DeltaSeconds, bOut ? 15.f : 8.f);
	if (CoverView < 0.004f) { CoverView = 0.f; }

	FVector Want = FVector::ZeroVector;
	if (bOut && FVector::DotProduct(Way, Normal) < 0.35) // away from the wall there is nothing to look around
	{
		if (const int32 End = Kit->GetCoverEnd(Way)) { Want = Kit->GetCoverRight() * (End * Kit->CoverOut) + Normal * 8.0; }
		else if (Kit->IsCoverLow()) { Want = Up * FMath::Clamp(Kit->GetCoverTop() + 22.0 - Head.Z, 0.0, 100.0); }
	}
	const bool bHangs = Kit->IsHanging();
	if (bHangs) { Want = Kit->GetWallNormal() * 6.0 + Up * 3.0; } // leans out on his arm
	PeekShown = FMath::VInterpTo(PeekShown, Want, DeltaSeconds, bHangs ? 9.f : bCovered ? 13.f : 18.f);
	bCoverClear = !bCovered || (CoverView < 0.15f && FVector::Dist(PeekShown, Want) < 12.0);

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLCoverView), false, this);
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const auto Free = [&](const FVector& From, const FVector& To, double Round) // as far as the walls let him
	{
		FHitResult Wall;
		return GetWorld()->SweepSingleByObjectType(Wall, From, To, FQuat::Identity, Solid, FCollisionShape::MakeSphere(static_cast<float>(Round)), Params) ? (Wall.bStartPenetrating ? From : Wall.Location) : To;
	};
	const FVector EyePlace = PeekShown.IsNearlyZero(0.1) ? Head : Free(Head, Head + PeekShown, 9.0);
	EyeOff = EyePlace - GetActorLocation();
	FVector Place = EyePlace;
	if (CoverView > 0.f)
	{
		const FVector Right = FRotationMatrix(Turn).GetUnitAxis(EAxis::Y);
		const double Side = FVector::DotProduct(Right, Normal); // the shoulder that is away from the wall
		CoverShoulder = FMath::FInterpTo(CoverShoulder, FMath::Abs(Side) > 0.25 ? (Side > 0.0 ? 1.f : -1.f) : CoverShoulder > 0.f ? 1.f : -1.f, DeltaSeconds, 5.f);
		const FVector Neck = Head + Up * 10.0 + Normal * 10.0;
		const FVector Behind = Free(Neck, Neck - Way * 220.0 + Right * (31.0 * CoverShoulder) + Normal * 26.0 + Up * 6.0, 11.0);
		Place = FMath::Lerp(EyePlace, Behind, static_cast<double>(FMath::SmoothStep(0.f, 1.f, CoverView)));
	}
	Camera->SetWorldLocation(Place);
}

void ABLCharacter::ShowSelf(float DeltaSeconds)
{
	NoticeLeft -= DeltaSeconds;
	if (NoticeLeft <= 0.f)
	{
		NoticeLeft = 0.1f;
		Noticed = 0.f;
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (!It->bAlly && It->IsAlive()) { Noticed = FMath::Max(Noticed, It->SureOf(this)); } }
	}
	const bool bShow = CoverView > 0.35f && !IsHidden() && FVector::Dist(Camera->GetComponentLocation(), GetActorLocation() + FVector(0, 0, CameraZ)) > 62.0;
	if (Self->IsVisible() != bShow) { Self->SetVisibility(bShow, true); }
	if (!Kit->IsInCover() && CoverView <= 0.f) { return; }

	const FVector Normal = Kit->GetCoverNormal(), Right = Kit->GetCoverRight(), Going = GetVelocity();
	const double Along = FVector::DotProduct(Going, Right);
	if (FMath::Abs(Along) > 30.0) { SelfSide = Along > 0.0 ? 1.f : -1.f; }
	else if (const int32 End = Kit->GetCoverEnd(Right * SelfSide)) { SelfSide = static_cast<float>(End); }
	const float Wish = static_cast<float>((Normal + Right * (SelfSide * 0.55)).Rotation().Yaw); // his back to the wall, a shoulder towards where he goes
	SelfYaw += FMath::FindDeltaAngleDegrees(SelfYaw, Wish) * (1.f - FMath::Exp(-DeltaSeconds * 9.f));
	const FVector Low = Feet() - Normal * 15.0;
	Self->SetWorldLocationAndRotation(Low, FRotator(0.0, SelfYaw, 0.0));

	const float Speed = static_cast<float>(Going.Size2D()) / 100.f;
	SelfStride += Speed * DeltaSeconds;
	FBLStance Stance;
	Stance.Speed = Speed;
	Stance.Way = Speed > 0.3f ? FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(SelfYaw, static_cast<float>(Going.Rotation().Yaw))) : 0.f;
	Stance.Stride = SelfStride;
	Stance.Time = static_cast<float>(GetWorld()->GetTimeSeconds());
	Stance.bGround = true;
	// How he hides depends on how high it is: sits behind a kerb, kneels behind a crate, bends behind a counter, stands with his back to a wall
	const float High = static_cast<float>(Kit->GetCoverHeight());
	const float Bent = Kit->IsCrouching() ? FMath::GetMappedRangeValueClamped(FVector2f(100.f, 150.f), FVector2f(1.f, 0.52f), High) : FMath::GetMappedRangeValueClamped(FVector2f(150.f, 195.f), FVector2f(0.38f, 0.f), High);
	SelfBent = FMath::FInterpTo(SelfBent, Bent, DeltaSeconds, 7.f);
	SelfSits = FMath::FInterpTo(SelfSits, Kit->IsCrouching() && Speed < 0.4f ? FMath::GetMappedRangeValueClamped(FVector2f(92.f, 122.f), FVector2f(1.f, 0.f), High) : 0.f, DeltaSeconds, 6.f);
	Stance.Crouch = SelfBent;
	Stance.Sit = SelfSits;
	Stance.Ready = 1.f - 0.6f * SelfSits;
	Stance.Tilt.X = -0.07f * (1.f - SelfBent); // his back against it
	Stance.Reload = IsReloading() ? GetReloadFraction() : -1.f;
	Stance.Look = FMath::DegreesToRadians(FMath::Clamp(FMath::FindDeltaAngleDegrees(SelfYaw, static_cast<float>((Right * SelfSide - Normal * 0.1).Rotation().Yaw)), -58.f, 58.f));
	Self->Pose(Stance);
}

void ABLCharacter::UpdateView(float DeltaSeconds)
{
	const bool bLow = GetCharacterMovement()->IsCrouching();
	float EyeZ = bLow ? CrouchEye : StandEye;
	if (Kit->IsInCover() && bLow) { EyeZ = FMath::Clamp(static_cast<float>(Kit->GetCoverHeight()) - 20.f, 72.f, 128.f) - Kit->GetCrouchedHalfHeight(); } // just below the top
	CameraZ = FMath::FInterpTo(CameraZ, EyeZ, DeltaSeconds, 12.f);
	PlaceCamera(DeltaSeconds);
	ShowSelf(DeltaSeconds);
	if ((HookLookLeft -= DeltaSeconds) <= 0.f) // the mark where the next hook would land
	{
		HookLookLeft = 0.08f;
		FHitResult Hit;
		bHookSeen = !Kit->IsGrappling() && Kit->GetHooks() > 0 && !Kit->IsInCover() && !bAiming && Hooks.Look(this, EyeAt(), GetControlRotation().Vector(), Kit->GrappleRange, Hit);
		if (bHookSeen) { HookSeen = Hit.ImpactPoint; }
	}

	// Lean away from the wall, and a little into a slide.
	float WantRoll = 0.f;
	if (Kit->IsWallRunning()) { WantRoll = -13.f * Kit->GetWallSide(); }
	else if (Kit->IsHanging()) { WantRoll = -8.f * static_cast<float>(FVector::DotProduct(-Kit->GetWallNormal(), GetActorRightVector())); }
	else if (Kit->IsSliding()) { WantRoll = -3.5f; }
	ViewRoll = FMath::FInterpTo(ViewRoll, WantRoll, DeltaSeconds, 9.f);
	if (Controller)
	{
		FRotator View = Controller->GetControlRotation();
		Shaking = FMath::Max(0.f, Shaking - DeltaSeconds * 2.2f);
		View.Roll = ViewRoll + FMath::FRandRange(-1.f, 1.f) * Shaking * Shaking * 2.2f;
		Controller->SetControlRotation(View);
	}

	const float Speed = GetVelocity().Size();
	const float Rush = FMath::Clamp((Speed - 600.f) / 1200.f, 0.f, 1.f);
	const float Free = FMath::Min(150.f, BaseFov() + (FovAtTopSpeed - FovBase) * Rush);
	RunFov = FMath::FInterpTo(RunFov, FMath::Lerp(Free, FMath::Min(Free, 84.f), CoverView), DeltaSeconds, 8.f);
	const float Aimed = AimAlpha * AimAlpha * (3.f - 2.f * AimAlpha);
	Camera->SetFieldOfView(FMath::Lerp(RunFov, Weapon.AimFov, Aimed));

	Kick = FMath::FInterpTo(Kick, 0.f, DeltaSeconds, 14.f);
	MuzzleFlash->SetIntensity(FMath::FInterpTo(MuzzleFlash->Intensity, 0.f, DeltaSeconds, 40.f));

	// The gun hangs behind the view a little, floats on jumps and dips on landing
	const double Time = GetWorld()->GetTimeSeconds();
	const FRotator View = GetControlRotation();
	const float Step = FMath::Max(DeltaSeconds, 0.004f);
	const FRotator Turned = (View - LastView).GetNormalized();
	LastView = View;
	SwayYaw = FMath::FInterpTo(SwayYaw, FMath::Clamp(FMath::DegreesToRadians(static_cast<float>(Turned.Yaw)) / Step, -9.f, 9.f), DeltaSeconds, 11.f);
	SwayPitch = FMath::FInterpTo(SwayPitch, FMath::Clamp(FMath::DegreesToRadians(static_cast<float>(Turned.Pitch)) / Step, -9.f, 9.f), DeltaSeconds, 11.f);
	SwayRise = FMath::FInterpTo(SwayRise, Kit->IsFalling() ? FMath::Clamp(static_cast<float>(GetVelocity().Z) / 100.f, -9.f, 7.f) : 0.f, DeltaSeconds, 11.f);
	Dip = FMath::FInterpTo(Dip, 0.f, DeltaSeconds, 7.f);

	const int32 Steps = FMath::Max(1, FMath::CeilToInt32(DeltaSeconds / 0.006f)); // small steps keep the springs calm at any frame rate
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		const float H = DeltaSeconds / Steps;
		BackSpeed += (-520.f * BackPlace - 30.f * BackSpeed) * H;   BackPlace += BackSpeed * H;
		TiltSpeed += (-430.f * TiltPlace - 25.f * TiltSpeed) * H;   TiltPlace += TiltSpeed * H;
		SideSpeed += (-380.f * SidePlace - 22.f * SideSpeed) * H;   SidePlace += SideSpeed * H;
	}
	const bool bHandsBusy = Throwing > 0.f || CookSlot >= 0;
	const double Hip = 1.0 - Aimed * 0.88;
	const bool bFeet = Kit->IsMovingOnGround() || Kit->IsWallRunning();
	BobPhase += Speed / 100.0 * DeltaSeconds * (bFeet ? 0.85 : 0.17);
	const double Bob = bFeet && !Kit->IsSliding() ? FMath::Min(1.0, Speed / 800.0) * (1.0 - Aimed) : 0.0;
	const bool bRun = Kit->IsMovingOnGround() && Speed > 700.f && !bFiring && !Kit->IsSliding() && !IsReloading() && AimAlpha < 0.05f;
	const double Busy = IsReloading() ? FMath::Sin(UE_DOUBLE_PI * GetReloadFraction()) : 0.0;
	FVector Want = FMath::Lerp(FVector(42, 17.5, -17.5), AimPlace, static_cast<double>(Aimed));
	Want.X -= bHandsBusy ? 7.0 : 0.0;
	if (bHandsBusy) { Want.Z -= 11.0; }
	Want.Y += FMath::Sin(BobPhase) * 1.5 * Bob - SwayYaw * 0.5 * Hip;
	Want.Z += -FMath::Abs(FMath::Sin(BobPhase)) * 1.1 * Bob - Busy * 9.0 - Dip * 5.0 * Hip - SwayRise * 0.28 * Hip + FMath::Sin(Time * 1.6) * 0.25 * Hip - SwayPitch * 0.28 * Hip;
	GunRoot->SetHiddenInGame(GetScopeView() > 0 || CoverView > 0.35f, true); // the HUD draws the scope, his body the gun
	const FRotator WantRot(
		Busy * 24.0 - (bHandsBusy ? 14.0 : 0.0) + (bRun ? -11.0 : 0.0) - SwayPitch * 0.7 * Hip,
		(bRun ? -28.0 : 0.0) - Busy * 12.0 - SwayYaw * 0.9 * Hip,
		(Kit->IsSliding() ? -17.0 : Kit->IsWallRunning() ? -9.0 * Kit->GetWallSide() : 0.0) - Busy * 28.0 - SwayYaw * 1.1 * Hip - (bRun ? 9.0 : 0.0));
	GunPlace = FMath::VInterpTo(GunPlace, Want, DeltaSeconds, bAiming ? 40.f : 18.f);
	GunTurn = FMath::RInterpTo(GunTurn, WantRot, DeltaSeconds, 14.f);
	GunRoot->SetRelativeLocation(GunPlace - FVector(BackPlace, 0.0, 0.0));
	GunRoot->SetRelativeRotation(GunTurn + FRotator(FMath::RadiansToDegrees(TiltPlace), SidePlace * 1.f, SidePlace * 2.9f));
	const bool bHands = GetScopeView() == 0 && CoverView <= 0.35f;
	if (Hands->IsBuilt() && Hands->IsVisible() != bHands) { Hands->SetVisibility(bHands, true); }
	{
		const FTransform Eyes = Camera->GetComponentTransform();
		Hands->Cling(Kit->IsHanging(), Eyes.InverseTransformPositionNoScale(Kit->GetHangPoint()), Eyes.InverseTransformVectorNoScale(Kit->GetWallNormal()), Eyes.InverseTransformVectorNoScale(FVector::UpVector));
	}
	if (bHands) { Hands->Pose(GunRoot->GetRelativeTransform(), IsReloading() ? GetReloadFraction() : -1.f, DeltaSeconds); }
	MoveMagazine();
}

void ABLCharacter::MoveMagazine()
{
	if (!GunOpen || !GunWhole || !MagazineModel->GetStaticMesh()) { return; }
	FTransform Moved;
	const UBLHands::EMagazine Now = IsReloading() ? Hands->Magazine(GetReloadFraction(), Moved) : UBLHands::EMagazine::InGun;
	UStaticMesh* Want = Now == UBLHands::EMagazine::InGun ? GunWhole : GunOpen;
	if (GunModel->GetStaticMesh() != Want) { GunModel->SetStaticMesh(Want); } // both were cut from one model and share its place
	const bool bHeld = Now == UBLHands::EMagazine::InHand && CoverView <= 0.35f;
	if (bHeld) { MagazineModel->SetRelativeTransform(GunModel->GetRelativeTransform() * Moved); }
	if (MagazineModel->IsVisible() != bHeld) { MagazineModel->SetVisibility(bHeld); }
}

// ---------------------------------------------------------------- score

float ABLCharacter::GetSpeedMultiplier() const
{
	const float T = FMath::Clamp((Momentum - MultiplierStartSpeed) / (MultiplierTopSpeed - MultiplierStartSpeed), 0.f, 1.f);
	return FMath::RoundToFloat((1.f + (MaxMultiplier - 1.f) * T) * 10.f) / 10.f; // steps of 0.1, same as the HUD shows
}

void ABLCharacter::Announce(int32 Points, const FString& Text)
{
	LastPoints = Points;
	LastEvent = Text;
	LastScoreTime = GetWorld()->GetTimeSeconds();
}

void ABLCharacter::AddKill(bool bHeadshot)
{
	const float Mult = GetSpeedMultiplier();
	const int32 Points = FMath::RoundToInt32((PointsPerKill + (bHeadshot || HurtKind == BLWeapons::Knife ? HeadshotBonus : 0.f)) * Mult);
	++Stats.Kills;
	++Streak;
	Stats.Score += Points;
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bGun = HurtKind == BLWeapons::NoGear;
	const bool bWallKill = bGun && Kit->IsOnWallOrLate(), bSlideKill = bGun && !bWallKill && Kit->IsSliding(), bHookKill = bGun && Kit->IsGrappling(), bLedgeKill = bGun && Kit->IsOnEdge(), bAirKill = bGun && !bWallKill && !bHookKill && Kit->IsFalling();
	if (bGun && Trait == BLWeapons::SecondWind) { LoaderUntil = Time + 6.0; }
	if (bGun && Trait == BLWeapons::Runner) { RunnerUntil = Time + 5.0; }
	if (UBLProgress* Progress = UBLProgress::Get(this))
	{
		Progress->Add(EBLCount::Kills);
		if (bHeadshot) { Progress->Add(EBLCount::Heads); if (bGun) { Progress->Best(EBLCount::Far, LastMetres); } }
		if (bWallKill) { Progress->Add(EBLCount::Wall); }
		if (bSlideKill) { Progress->Add(EBLCount::Slide); }
		if (bAirKill) { Progress->Add(EBLCount::Air); }
		if (bHookKill) { Progress->Add(EBLCount::Grapple); }
		if (HurtKind == BLWeapons::Knife) { Progress->Add(EBLCount::Knife); }
		if (HurtKind == BLWeapons::Grenade) { Progress->Add(EBLCount::Grenade); }
		if (HurtKind == BLWeapons::Claymore) { Progress->Add(EBLCount::Claymore); }
		Progress->Best(EBLCount::Streak, static_cast<float>(Streak));
		Progress->Best(EBLCount::Score, static_cast<float>(Stats.Score));
	}
	const TCHAR* How = HurtKind == BLWeapons::Knife ? TEXT("Knife ") : HurtKind == BLWeapons::Grenade ? TEXT("Grenade ") : HurtKind == BLWeapons::Claymore ? TEXT("Claymore ") : HurtKind == BLWeapons::Street ? TEXT("Street ")
		: bWallKill ? TEXT("Wall-run ") : bSlideKill ? TEXT("Slide ") : bHookKill ? TEXT("Grapple ") : bLedgeKill ? TEXT("Ledge ") : bAirKill ? TEXT("Airborne ") : TEXT("");
	FString What = FString(How) + (bHeadshot ? TEXT("headshot") : TEXT("elimination"));
	What = What.Left(1).ToUpper() + What.Mid(1);
	Announce(Points, FString::Printf(TEXT("%s|x%.1f speed"), *What, Mult)); // the HUD splits it at the bar
	UBLSounds::Play(this, bHeadshot ? TEXT("KillHead") : TEXT("Kill"), 0.45f);
}

void ABLCharacter::AddAssist()
{
	const float Mult = GetSpeedMultiplier();
	const int32 Points = FMath::RoundToInt32(PointsPerAssist * Mult);
	++Stats.Assists;
	Stats.Score += Points;
	Announce(Points, FString::Printf(TEXT("Assist|x%.1f speed"), Mult));
}

void ABLCharacter::ScoreSpeed(float DeltaSeconds)
{
	const float Speed = static_cast<float>(GetVelocity().Size());
	Stats.TopSpeed = FMath::Max(Stats.TopSpeed, Speed);
	if (UBLProgress* Progress = UBLProgress::Get(this)) { Progress->Best(EBLCount::Top, Speed); }
	if (Speed < SpeedPointsFrom) { return; }

	// Paid in whole points. Uses the real speed, not the slowly fading one.
	SpeedPointsPart += SpeedPointsPerSecond * (Speed / SpeedPointsFrom) * DeltaSeconds;
	const int32 Whole = FMath::FloorToInt32(SpeedPointsPart);
	SpeedPointsPart -= static_cast<float>(Whole);
	Stats.SpeedPoints += Whole;
	Stats.Score += Whole;
}

void ABLCharacter::Die()
{
	const int32 Lost = FMath::Min(Stats.Score, PointsLostOnDeath); // the score never goes below zero
	++Stats.Deaths;
	Streak = 0;
	Stats.Score -= Lost;
	Respawn();
	Announce(-Lost, TEXT("You died"));
	UBLSounds::Play(this, TEXT("Die"), 0.5f);
}

void ABLCharacter::ResetForMatch()
{
	Stats = FBLStats();
	SpeedPointsPart = 0.f;
	LastScoreTime = LastHitTime = LastHurtTime = -10.0;
	HitNotes.Reset();
	Streak = 0;
	ReleaseAllInput();
	ABLGear::Clean(GetWorld());
	ABLGraffiti::Clean(GetWorld());
	Respawn();
}

void ABLCharacter::ReleaseAllInput()
{
	bFiring = false;
	bAiming = false;
	bSprintHeld = false;
	ForwardInput = 0.f;
	CookSlot = -1;
	StopJumping();
	Kit->SetJumpHeld(false);
	Kit->SetSlideHeld(false);
	Kit->StopGrapple();
}

// ---------------------------------------------------------------- health

float ABLCharacter::TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer)
{
	const ABLPlayerController* PC = Cast<ABLPlayerController>(GetController());
	if (PC && !PC->IsMatchRunning()) { return 0.f; } // the arena goes on behind the main menu
	const float Taken = Super::TakeDamage(Damage, FDamageEvent(), EventInstigator, Causer);
	Health -= Taken;
	LastHurtTime = GetWorld()->GetTimeSeconds();
	if (Causer) { HurtYaw = static_cast<float>((Causer->GetActorLocation() - GetActorLocation()).Rotation().Yaw); }
	UBLSounds::Play(this, TEXT("Hurt"), 0.4f);
	if (Health <= 0.f)
	{
		if (ABLBot* Killer = Cast<ABLBot>(Causer)) { Killer->CreditKill(); }
		Die();
	}
	return Taken;
}

void ABLCharacter::Respawn()
{
	Kit->LeaveCover();
	CoverView = Noticed = 0.f;
	PeekShown = FVector::ZeroVector;
	Kit->StopGrapple();
	Kit->StopMovementImmediately();
	Kit->SetMovementMode(MOVE_Falling); // also ends a wall run or a mantle
	SetActorLocation(SpawnTransform.GetLocation(), false, nullptr, ETeleportType::ResetPhysics);
	if (Controller) { Controller->SetControlRotation(SpawnTransform.Rotator()); }
	EquipFrame();
	Momentum = 0.f;
}
