#include "BLScenery.h"
#include "BLSounds.h"
#include "BLBot.h"
#include "BLGameMode.h"
#include "BLLook.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInterface.h"

static constexpr double SkyRadius = 1000000.0; // 10 km

static FBLUniform Painted(const FLinearColor& Paint, const FLinearColor& Glow)
{
	FBLUniform Out;
	Out.Paint = Paint;
	Out.Glow = Glow;
	return Out;
}

ABLScenery::ABLScenery()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

bool ABLScenery::HasSky() { return BLLook::FindMaterial(TEXT("M_Sky")) != nullptr; }

USceneComponent* ABLScenery::Holder(const FVector& Location, const FRotator& Rotation, double Scale)
{
	USceneComponent* Made = NewObject<USceneComponent>(this);
	Made->SetMobility(EComponentMobility::Movable);
	Made->SetupAttachment(GetRootComponent());
	Made->RegisterComponent();
	Made->SetWorldLocationAndRotation(Location, Rotation);
	Made->SetWorldScale3D(FVector(Scale));
	return Made;
}

UStaticMeshComponent* ABLScenery::Put(const TCHAR* Name, USceneComponent* Parent, const FBLUniform& Uniform)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetupAttachment(Parent);
	if (!BLLook::PlaceModel(Part, Name)) { return nullptr; }
	Part->RegisterComponent();
	BLLook::PaintArmor(Part, Uniform);
	return Part;
}

void ABLScenery::Hang(const TCHAR* Name, const FVector& From, const FVector& Way)
{
	FHitResult Hit;
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLHang), false, this);
	if (!GetWorld()->LineTraceSingleByObjectType(Hit, From, From + Way * 6000.0, FCollisionObjectQueryParams(ECC_WorldStatic), Params) || FMath::Abs(Hit.ImpactNormal.Z) > 0.1) { return; }
	const bool bLamp = FCString::Strcmp(Name, TEXT("SM_Lamp")) == 0;
	Put(Name, Holder(Hit.ImpactPoint, FRotator(0.0, Hit.ImpactNormal.Rotation().Yaw, 0.0)),
		Painted(FLinearColor(0.42f, 0.15f, 0.035f), bLamp ? FLinearColor(5.f, 3.1f, 1.6f) : FLinearColor(0.4f, 3.6f, 4.6f)));
}

void ABLScenery::Dress()
{
	// Sky dome
	if (UMaterialInterface* Sky = BLLook::FindMaterial(TEXT("M_Sky")))
	{
		UStaticMeshComponent* Dome = NewObject<UStaticMeshComponent>(this);
		Dome->SetMobility(EComponentMobility::Movable);
		Dome->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
		Dome->SetMaterial(0, Sky);
		Dome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Dome->SetCastShadow(false);
		Dome->SetupAttachment(GetRootComponent());
		Dome->RegisterComponent();
		Dome->SetWorldScale3D(FVector(SkyRadius / 50.0)); // the engine sphere has a radius of 50 cm
	}

	// Far away: two cranes and the split spire
	const FLinearColor Amber(6.f, 2.2f, 0.6f), Cyan(1.f, 5.2f, 6.6f);
	Put(TEXT("SM_Crane"), Holder(FVector(12800, -7200, -600), FRotator(0, -43, 0)), Painted(FLinearColor(0.50f, 0.17f, 0.03f), Amber));
	Put(TEXT("SM_Crane"), Holder(FVector(7000, 15000, -1400), FRotator(0, 109, 0), 0.9), Painted(FLinearColor(0.05f, 0.23f, 0.26f), Amber));
	Put(TEXT("SM_Spire"), Holder(FVector(28500, -3400, -800), FRotator(0, -20, 0), 1.15), Painted(FLinearColor(0.2f, 0.2f, 0.2f), Cyan));
	Ship = Holder(FVector(4600, 3400, 3300), FRotator(0, -143, 0));
	Put(TEXT("SM_Ship"), Ship, Painted(FLinearColor(0.30f, 0.31f, 0.31f), FLinearColor(1.2f, 4.6f, 6.f)));

	// Walls
	for (int32 Index = 0; Index < 9; ++Index)
	{
		const double X = -3320.0 + Index * 950.0;
		const bool bPipe = Index % 3 == 1;
		for (const double Side : { 1.0, -1.0 })
		{
			Hang(bPipe ? TEXT("SM_Pipes") : TEXT("SM_Vent"), FVector(X - 220.0, 2100.0 * Side, bPipe ? 460.0 : 740.0), FVector(0, Side, 0));
			Hang(TEXT("SM_Lamp"), FVector(X + 220.0, 2100.0 * Side, 610.0), FVector(0, Side, 0));
		}
	}
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const double Y = -1900.0 + Index * 950.0;
		const bool bPipe = Index % 2 == 1;
		for (const double Side : { 1.0, -1.0 })
		{
			Hang(bPipe ? TEXT("SM_Pipes") : TEXT("SM_Vent"), FVector(3600.0 * Side, Y, bPipe ? 460.0 : 760.0), FVector(Side, 0, 0));
			Hang(TEXT("SM_Lamp"), FVector(3600.0 * Side, Y + 300.0, 610.0), FVector(Side, 0, 0));
		}
	}

	// Loose things on the floor
	if (const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>())
	{
		for (int32 Index = 0; Index < 18; ++Index)
		{
			const FVector Spot = Mode->RandomNavPoint() + FVector(FMath::FRandRange(-60.f, 60.f), FMath::FRandRange(-60.f, 60.f), 0.0);
			ABLProp::Drop(GetWorld(), Index % 3 ? TEXT("SM_Canister") : TEXT("SM_Case"), Spot, FMath::FRandRange(0.f, 360.f));
		}
	}
}

void ABLScenery::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (!bDressed) // the arena can be traced once the first frame has run
	{
		bDressed = true;
		Dress();
	}
	if (Ship)
	{
		const double T = Age;
		Ship->SetWorldLocationAndRotation(FVector(4600.0 + FMath::Sin(T * 0.05) * 700.0, 3400.0 + FMath::Cos(T * 0.05) * 500.0, 3300.0 + FMath::Sin(T * 0.4) * 50.0),
			FRotator(FMath::Sin(T * 0.23) * 0.9, -143.0 - FMath::Sin(T * 0.05) * 7.0, FMath::Sin(T * 0.31) * 1.1));
	}
}

// ---------------------------------------------------------------- loose props

ABLProp::ABLProp()
{
	PrimaryActorTick.bCanEverTick = true;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Box->SetCollisionObjectType(ECC_PhysicsBody);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore); // never stops a runner
	Box->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Box->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
	Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(Box);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABLProp::Drop(UWorld* World, const TCHAR* Name, const FVector& Location, float Yaw)
{
	const FBLModelFit* Fit = BLLook::FindFit(Name);
	ABLProp* Prop = Fit && BLLook::FindMesh(Name) ? World->SpawnActor<ABLProp>(Location, FRotator(0.f, Yaw, 0.f)) : nullptr;
	if (!Prop) { return; }
	const bool bCase = FCString::Strcmp(Name, TEXT("SM_Case")) == 0;
	Prop->Home = Location;
	Prop->Box->SetBoxExtent(FVector(Fit->Size[0], Fit->Size[1], Fit->Size[2]) * 0.5);
	BLLook::PlaceModel(Prop->Model, Name);
	BLLook::PaintArmor(Prop->Model, bCase ? Painted(FLinearColor(0.13f, 0.15f, 0.16f), FLinearColor(0.6f, 4.f, 5.f)) : Painted(FLinearColor(0.50f, 0.17f, 0.03f), FLinearColor(6.f, 2.f, 0.4f)));
	Prop->Box->SetSimulatePhysics(true);
	Prop->Box->SetMassOverrideInKg(NAME_None, 14.f, true);
	Prop->Box->SetAngularDamping(0.6f);
	Prop->Box->SetNotifyRigidBodyCollision(true);
}

void ABLProp::NotifyHit(UPrimitiveComponent* MyComp, AActor* Other, UPrimitiveComponent* OtherComp, bool bSelfMoved, FVector HitLocation, FVector HitNormal, FVector NormalImpulse, const FHitResult& Hit)
{
	Super::NotifyHit(MyComp, Other, OtherComp, bSelfMoved, HitLocation, HitNormal, NormalImpulse, Hit);
	const double Time = GetWorld()->GetTimeSeconds(), Hard = NormalImpulse.Size() / 14.0; // change of speed, cm/s
	if (Time < NextClank || Hard < 160.0 || !Mover.IsValid()) { return; } // settling into place at the start is not worth a sound
	NextClank = Time + 0.35;
	UBLSounds::PlayAt(this, TEXT("Bounce"), HitLocation, FMath::Min(0.6f, static_cast<float>(Hard) / 900.f));
	ABLBot::Noise(GetWorld(), HitLocation, 1400.f, Mover.Get(), EBLNoise::Clatter);
}

void ABLProp::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const FVector Here = GetActorLocation();
	if (Here.Z < -1500.0)
	{
		Box->SetPhysicsLinearVelocity(FVector::ZeroVector);
		SetActorLocation(Home, false, nullptr, ETeleportType::ResetPhysics);
		return;
	}
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const FVector Way = Here - It->GetActorLocation();
		const FVector Going = It->GetVelocity();
		if (Way.Size2D() < 62.0 && FMath::Abs(Way.Z) < 110.0 && FVector::DotProduct(Way, Going) > 0.0 && !It->IsHidden())
		{
			Mover = *It;
			Box->SetPhysicsLinearVelocity(Way.GetSafeNormal2D() * FMath::Max(150.0, Going.Size2D() * 1.1) + FVector(0, 0, 90));
		}
	}
}
