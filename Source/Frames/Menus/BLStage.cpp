#include "BLStage.h"
#include "BLBody.h"
#include "BLCharacter.h"
#include "BLGunFit.h"
#include "BLLoadouts.h"
#include "BLLook.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ABLStage::ABLStage()
{
	PrimaryActorTick.bCanEverTick = true;
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	SetRootComponent(Camera);
	Camera->SetFieldOfView(66.f);
	Camera->bConstrainAspectRatio = false;
	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLight"));
	for (UPointLightComponent* Light : { KeyLight.Get(), RimLight.Get() })
	{
		Light->SetupAttachment(Camera);
		Light->SetAttenuationRadius(900.f);
		Light->SetCastShadows(false);
	}
	KeyLight->SetRelativeLocation(FVector(120, 260, 130));
	KeyLight->SetLightColor(FLinearColor(1.f, 0.62f, 0.34f));
	KeyLight->SetIntensity(6500.f);
	RimLight->SetRelativeLocation(FVector(560, -120, 120));
	RimLight->SetLightColor(FLinearColor(0.18f, 0.62f, 0.85f));
	RimLight->SetIntensity(9000.f);
	Turntable = CreateDefaultSubobject<USceneComponent>(TEXT("Turntable"));
	Turntable->SetupAttachment(Camera);
	Gun = AddPart(TEXT("Gun"));
	Scope = AddPart(TEXT("Scope"));
	for (const TCHAR* Name : { TEXT("LongBarrel"), TEXT("Muzzle"), TEXT("Grip"), TEXT("Magazine") }) { Extras.Add(AddPart(Name)); }
}

UStaticMeshComponent* ABLStage::AddPart(const TCHAR* Name)
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
	Part->SetupAttachment(Turntable);
	Part->SetStaticMesh(Cube.Object);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	return Part;
}

void ABLStage::BeginPlay()
{
	Super::BeginPlay();
	for (int32 Index = 0; Index < BLWeapons::NumLooks; ++Index)
	{
		UBLBody* Body = NewObject<UBLBody>(this);
		Body->SetupAttachment(Camera);
		Body->RegisterComponent();
		if (Index != 1) { Body->Build(FBLUniform::ForFrame(Index, Index), Index); } // the one in the middle is the player
		Squad.Add(Body);
	}
	Show(Showing); // the menu may have asked before this ran
}

void ABLStage::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GEngine) { GEngine->SetMaxFPS(0.f); }
	Super::EndPlay(Reason);
}

void ABLStage::Show(EShow What)
{
	Showing = What;
	SetActorHiddenInGame(What == EShow::Nothing);
	KeyLight->SetVisibility(What != EShow::Nothing);
	RimLight->SetVisibility(What != EShow::Nothing);
	SetActorTickEnabled(What != EShow::Nothing);
	FPostProcessSettings& Lens = Camera->PostProcessSettings; // a wide open lens: the soldiers are sharp, the city behind them is not
	Lens.bOverride_DepthOfFieldFocalDistance = Lens.bOverride_DepthOfFieldFstop = Lens.bOverride_DepthOfFieldSensorWidth = true;
	Lens.DepthOfFieldFocalDistance = What == EShow::Class ? 215.f : What == EShow::Suit ? 318.f : 400.f;
	KeyLight->SetIntensity(What == EShow::Suit ? 10500.f : 6500.f); // to see what he wears
	Lens.DepthOfFieldFstop = What == EShow::Class ? 1.8f : 1.0f;
	Lens.DepthOfFieldSensorWidth = 36.f;
	if (GEngine) { GEngine->SetMaxFPS(What == EShow::Nothing ? 0.f : 60.f); } // the card may rest in the menu
}

/** The same places as ABLCharacter::ShapeGun, without the hands. */
void ABLStage::ShapeGun()
{
	const UBLLoadouts* Data = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBLLoadouts>() : nullptr;
	const int32 Color = Data ? Data->Get().Suit.Color[BLWeapons::BodyChest] : 0;
	const BLWeapons::FWeaponSetup Setup = Data ? Data->Get().Weapons[WeaponSlot] : BLWeapons::Default.Weapons[0];
	FString Now = FString::Printf(TEXT("%d %d"), Color, static_cast<int32>(Setup.Gun));
	for (const int32 Part : Setup.Parts) { Now += FString::Printf(TEXT(" %d"), Part); }
	if (Now == Built) { return; }
	Built = Now;

	const FLinearColor Accent = ABLCharacter::FrameAccent(Color);
	const FBLGunFit& Fit = GGunFits[Setup.Gun];
	UStaticMesh* Mesh = BLLook::FindMesh(FString::Printf(TEXT("SM_%s"), BLWeapons::Guns[Setup.Gun].Model));
	Turntable->SetVisibility(Mesh != nullptr, true);
	if (!Mesh) { return; }
	const auto Set = [](UStaticMeshComponent* Part, UStaticMesh* Model, double Length, const FLinearColor& Color, const TFunctionRef<FVector(const FBox&, double)>& Where)
	{
		const FBox Box = Model->GetBoundingBox();
		const double Scale = Length / FMath::Max(0.01, Box.GetSize().X);
		Part->SetStaticMesh(Model);
		Part->SetRelativeScale3D(FVector(Scale));
		Part->SetRelativeLocation(Where(Box, Scale));
		BLLook::PaintMan(Part, *Model->GetName().RightChop(3), FBLUniform::ForGun(Color)); // without the SM_
	};
	Set(Gun, Mesh, Fit.Length, Accent, [&Fit](const FBox& Box, double Scale) { return FVector(Fit.Back - Box.Min.X * Scale, -Box.GetCenter().Y * Scale, Fit.Bottom - Box.Min.Z * Scale); });

	const auto Block = [this](int32 Index, bool bShow, const FVector& Location, const FVector& Size, float Pitch = 0.f)
	{
		UStaticMeshComponent* Part = Extras[Index];
		Part->SetVisibility(bShow);
		if (!bShow) { return; }
		Part->SetRelativeLocationAndRotation(Location, FRotator(Pitch, 0.f, 0.f));
		Part->SetRelativeScale3D(Size / 100.0);
		BLLook::Paint(Part, FLinearColor(0.045f, 0.05f, 0.056f), EBLSurface::Steel, 0.55f);
	};
	double End = Fit.MuzzleX;
	const bool bLong = Setup.Parts[BLWeapons::Barrel] == 1;
	Block(0, bLong, FVector(End + 5.0, 0, Fit.MuzzleZ), FVector(11, 2.1, 2.1));
	if (bLong) { BLLook::Attach(Extras[0], TEXT("LongBarrel"), FVector(End, 0, Fit.MuzzleZ), Accent); }
	if (bLong) { End += 10.0; }
	const int32 Device = Setup.Parts[BLWeapons::Muzzle];
	const FVector Size = Device == 1 ? FVector(7, 3.6, 3.6) : Device == 2 ? FVector(17, 3.9, 3.9) : FVector(8, 4.8, 3.0);
	Block(1, Device != 0, FVector(End + Size.X / 2 - 0.5, 0, Fit.MuzzleZ), Size);
	if (Device != 0) { BLLook::Attach(Extras[1], GMuzzles[Device], FVector(End, 0, Fit.MuzzleZ), Accent); }
	if (Device != 0) { End += Size.X; }
	const int32 Grip = Setup.Parts[BLWeapons::Grip];
	Block(2, Grip != 0, FVector(Fit.GripX, 0, Fit.Under - (Grip == 2 ? 1.6 : 4.0)), Grip == 2 ? FVector(9.0, 3.4, 4.0) : FVector(3.6, 3.2, 9.0), Grip == 2 ? -24.f : 0.f);
	if (Grip != 0) { BLLook::Attach(Extras[2], GGrips[Grip], FVector(Fit.GripX, 0, Fit.Under), Accent); }
	Block(3, Fit.MagazineX != 0.0 && Setup.Parts[BLWeapons::Magazine] == 1, FVector(Fit.MagazineX, 0, Fit.MagazineBottom - 2.5), FVector(6.2, 3.0, 6.5));

	const int32 Sight = Setup.Parts[BLWeapons::Optic];
	UStaticMesh* Glass = Sight == 0 ? nullptr : BLLook::FindMesh(Sight == 1 ? TEXT("SM_Scope2x") : TEXT("SM_Scope4x"));
	Scope->SetVisibility(Glass != nullptr);
	if (Glass)
	{
		Set(Scope, Glass, Sight == 1 ? 10.7 : 21.6, Accent, [&Fit](const FBox& Box, double Scale) { return FVector(Fit.OpticX - Box.GetCenter().X * Scale, -Box.GetCenter().Y * Scale, Fit.Top - 0.4 - Box.Min.Z * Scale); });
	}
	GunSpan = End + 38.0;
}

void ABLStage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const bool bClass = Showing == EShow::Class, bSuit = Showing == EShow::Suit;
	const UBLLoadouts* Data = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBLLoadouts>() : nullptr;
	const BLWeapons::FOutfit Suit = Data ? Data->Get().Suit : BLWeapons::FOutfit();
	if (Squad.Num() > 1 && (!bDressed || !(Worn == Suit))) { bDressed = true; Worn = Suit; Squad[1]->Dress(Suit); }
	for (int32 Index = 0; Index < Squad.Num(); ++Index)
	{
		UBLBody* Body = Squad[Index];
		const bool bShow = Showing == EShow::Squad || Index == 1;
		if (Body->IsVisible() != bShow) { Body->SetVisibility(bShow, true); }
		const double Off = bClass || bSuit ? 0.0 : Index - 1.0;
		Body->SetRelativeLocationAndRotation(bClass ? FVector(262, 66, -134) : FVector(405 + FMath::Abs(Off) * 74, 64 + Off * 92, -112), FRotator(0.0, 180.0 + (bClass ? -24.0 : 16.0 - Off * 9.0), 0.0));
		if (bSuit) { Body->SetRelativeLocationAndRotation(FVector(318, 96, -94), FRotator(0.0, 155.0 + Age * 26.0, 0.0)); } // turns, to be seen from all sides
		FBLStance Stance;
		Stance.Time = Age + Index * 2.3f;
		Stance.Aim = -0.42f; // gun lowered
		Body->Pose(Stance);
	}
	if (bClass != bGunShown)
	{
		bGunShown = bClass;
		Turntable->SetVisibility(bClass, true);
		Built.Reset(); // the attachments decide again which of them show
	}
	if (bClass)
	{
		ShapeGun();
		Turntable->SetRelativeLocationAndRotation(FVector(160, 40, -1.5), FRotator(2.0, -(102.6 + FMath::Sin(Age * 0.45) * 19.5), 4.0));
		Turntable->SetRelativeScale3D(FVector(0.88 * FMath::Min(1.0, 92.0 / GunSpan)));
	}
}
