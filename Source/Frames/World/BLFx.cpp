#include "BLFx.h"
#include "BLLook.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

static constexpr int32 Room[3] = { 600, 160, 60 }; // how many of each look can be alive

ABLFx::ABLFx()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	const TCHAR* Names[3] = { TEXT("Slivers"), TEXT("Puffs"), TEXT("Flares") };
	for (int32 Look = 0; Look < 3; ++Look)
	{
		UInstancedStaticMeshComponent* Mesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Names[Look]);
		Mesh->SetupAttachment(GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Look == 0 ? Cube.Object : Plane.Object);
		BLLook::OnlyForShow(Mesh);
		Mesh->NumCustomDataFloats = 4;
		Meshes.Add(Mesh);
	}
}

ABLFx* ABLFx::Get(UWorld* World)
{
	if (!World) { return nullptr; }
	static TWeakObjectPtr<ABLFx> Last;
	if (Last.IsValid() && Last->GetWorld() == World) { return Last.Get(); }
	for (TActorIterator<ABLFx> It(World); It; ++It) { Last = *It; return *It; }
	ABLFx* Made = World->SpawnActor<ABLFx>(FVector::ZeroVector, FRotator::ZeroRotator);
	if (!Made) { return nullptr; }
	const TCHAR* Materials[3] = { TEXT("M_Spark"), TEXT("M_Puff"), TEXT("M_Flare") };
	for (int32 Look = 0; Look < 3; ++Look)
	{
		UMaterialInterface* Material = BLLook::FindMaterial(Materials[Look]);
		if (Material) { Made->Meshes[Look]->SetMaterial(0, Material); }
		else if (Look > 0) { Made->Meshes[Look]->SetVisibility(false); } // no soft material: leave smoke and flares out
		TArray<FTransform> Empty;
		Empty.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Room[Look]);
		Made->Meshes[Look]->AddInstances(Empty, false);
	}
	Last = Made;
	return Made;
}

void ABLFx::Add(const FParticle& Particle)
{
	if (Particles.Num() > 800) { Particles.RemoveAtSwap(0); }
	Particles.Add(Particle);
}

void ABLFx::AddSparks(const FVector& At, const FVector& Normal, const FLinearColor& Color, int32 Count, float Slow, float Fast, float Short, float Long, float Wide)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FParticle P;
		P.At = At + Normal * 2.0;
		P.Velocity = (Normal + FMath::VRand() * Wide).GetSafeNormal() * FMath::FRandRange(Slow, Fast);
		P.Size = FVector(2.0, FMath::FRandRange(0.7f, 1.7f), 0.0); // the length follows the speed
		P.Color = Color;
		P.Life = FMath::FRandRange(Short, Long);
		P.Gravity = 1300.f;
		Add(P);
	}
}

void ABLFx::AddSmoke(const FVector& At, const FVector& Normal, const FLinearColor& Color, int32 Count, float Small, float Big, float Fast, float Long, float Wide)
{
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FParticle P;
		P.Look = ELook::Puff;
		P.At = At + Normal * 4.0;
		P.Velocity = (Normal + FMath::VRand() * Wide).GetSafeNormal() * FMath::FRandRange(Fast * 0.25f, Fast);
		P.Size.X = FMath::FRandRange(Small, Big);
		P.Color = FLinearColor(Color.R * 0.3f, Color.G * 0.3f, Color.B * 0.3f, Color.A); // smoke gives no light, and it is night
		P.Life = FMath::FRandRange(Long * 0.45f, Long);
		P.Drag = 3.f;
		P.Spin = FMath::FRandRange(0.f, 6.28f);
		Add(P);
	}
}

void ABLFx::AddFlare(const FVector& At, const FLinearColor& Color, float Size, float Life)
{
	FParticle P;
	P.Look = ELook::Flare;
	P.At = At;
	P.Size.X = Size;
	P.Color = Color;
	P.Life = Life;
	Add(P);
}

void ABLFx::Tracer(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width)
{
	ABLFx* Fx = Get(World);
	const FVector Way = To - From;
	if (!Fx || Way.Size() < 100.0) { return; }
	FParticle P;
	P.At = From;
	P.Velocity = Way;
	P.Size = FVector(Way.Size(), Width, 0.0);
	P.Color = Color;
	P.Life = 0.075f;
	P.bFixed = true;
	Fx->Add(P);
}

void ABLFx::Burst(UWorld* World, EBLBurst Kind, const FVector& At, const FVector& N, const FLinearColor& Color)
{
	ABLFx* Fx = Get(World);
	if (!Fx) { return; }
	const FLinearColor Dust(0.42f, 0.37f, 0.33f, 0.45f), Fire(9.f, 3.6f, 1.f, 1.f), Blue(1.3f, 5.f, 10.f, 1.f);
	const FVector Up = FVector::UpVector;
	switch (Kind)
	{
	case EBLBurst::Wall:   Fx->AddSparks(At, N, Fire, 8, 300, 1100, 0.12f, 0.42f, 0.8f); Fx->AddSmoke(At, N, Dust, 4, 18, 50, 180, 0.8f, 0.6f); Fx->AddFlare(At + N * 3.0, FLinearColor(5.f, 2.2f, 0.8f, 1.f), 28, 0.07f); break;
	case EBLBurst::Pellet: Fx->AddSparks(At, N, Fire, 3, 300, 1000, 0.10f, 0.35f, 0.8f); Fx->AddSmoke(At, N, Dust, 1, 20, 40, 100, 0.6f, 0.5f); break;
	case EBLBurst::Armor:  Fx->AddSparks(At, N, Color, 9, 200, 800, 0.12f, 0.42f, 0.9f); Fx->AddFlare(At + N * 3.0, Color * 0.7f, 36, 0.08f); break;
	case EBLBurst::Crit:   Fx->AddSparks(At, N, FLinearColor(10.f, 7.f, 1.6f), 20, 300, 1200, 0.12f, 0.5f, 0.9f); Fx->AddFlare(At + N * 3.0, FLinearColor(9.f, 6.f, 1.6f, 1.f), 65, 0.12f); break;
	case EBLBurst::Prop:   Fx->AddSparks(At, N, FLinearColor(9.f, 5.f, 2.f), 9, 300, 1100, 0.12f, 0.42f, 0.8f); break;
	case EBLBurst::Ash:    Fx->AddSparks(At, Up, Color * 1.4f, 46, 150, 1100, 0.25f, 0.8f, 2.4f); Fx->AddFlare(At, Color * 1.2f, 230, 0.16f); Fx->AddSmoke(At, Up, FLinearColor(0.05f, 0.045f, 0.045f, 0.5f), 8, 40, 110, 200, 1.2f, 2.f); break;
	case EBLBurst::Muzzle: Fx->AddFlare(At, FLinearColor(10.f, 4.4f, 1.3f, 1.f), 34, 0.045f); Fx->AddSparks(At, N, Fire, 4, 700, 1800, 0.04f, 0.10f, 0.25f); Fx->AddSmoke(At, N, FLinearColor(0.55f, 0.52f, 0.49f, 0.14f), 2, 8, 30, 160, 0.55f, 0.25f); break;
	case EBLBurst::Boost:  Fx->AddSparks(At, -Up, Blue, 22, 300, 900, 0.12f, 0.35f, 0.5f); Fx->AddSmoke(At, -Up, FLinearColor(0.5f, 0.58f, 0.66f, 0.26f), 8, 30, 80, 500, 0.7f, 0.9f); Fx->AddFlare(At, Blue, 100, 0.12f); break;
	case EBLBurst::Land:   Fx->AddSmoke(At, Up, FLinearColor(0.42f, 0.37f, 0.33f, 0.30f), 9, 30, 90, 340, 0.8f, 2.2f); break;
	case EBLBurst::Boom:   Fx->AddFlare(At, FLinearColor(14.f, 7.f, 2.4f, 1.f), 700, 0.13f); Fx->AddSparks(At, Up, FLinearColor(12.f, 5.f, 1.2f), 60, 600, 2600, 0.25f, 0.9f, 2.6f);
		Fx->AddSmoke(At, Up, FLinearColor(4.2f, 1.5f, 0.4f, 0.9f), 14, 90, 240, 900, 0.42f, 2.6f); Fx->AddSmoke(At, Up, FLinearColor(0.10f, 0.095f, 0.09f, 0.7f), 20, 120, 340, 700, 2.2f, 2.6f); break;
	case EBLBurst::Paint:  Fx->AddSmoke(At, N, FLinearColor(0.8f, 0.75f, 0.7f, 0.3f), 10, 15, 50, 200, 0.7f, 0.9f); break;
	case EBLBurst::Splash: Fx->AddSparks(At, N, FLinearColor(0.16f, 0.20f, 0.25f), 3, 60, 190, 0.08f, 0.18f, 0.9f); break;
	case EBLBurst::Hook:   Fx->AddSparks(At, N, Blue, 24, 300, 1000, 0.12f, 0.42f, 0.9f); Fx->AddFlare(At, Blue, 90, 0.14f); break;
	}
}

void ABLFx::Casing(UWorld* World, const FVector& At, const FVector& Velocity)
{
	ABLFx* Fx = Get(World);
	if (!Fx) { return; }
	FParticle P;
	P.At = At;
	P.Velocity = Velocity;
	P.Size = FVector(3.4, 1.3, 1.0); // Z set: a solid thing that tumbles
	P.Color = FLinearColor(0.75f, 0.45f, 0.12f);
	P.Life = 0.9f;
	P.Gravity = 1000.f;
	P.Spin = FMath::FRandRange(0.f, 6.28f);
	Fx->Add(P);
}

void ABLFx::Scrape(UWorld* World, const FVector& At, const FVector& Way, float DeltaSeconds, bool bDust)
{
	ABLFx* Fx = Get(World);
	if (!Fx) { return; }
	for (Fx->ScrapePart += DeltaSeconds * 90.f; Fx->ScrapePart >= 1.f; Fx->ScrapePart -= 1.f)
	{
		Fx->AddSparks(At + FMath::VRand() * 10.0, Way, FLinearColor(10.f, 4.f, 1.1f), 1, 200, 700, 0.15f, 0.5f, 0.5f);
		if (bDust && FMath::FRand() < 0.25f) { Fx->AddSmoke(At, Way, FLinearColor(0.42f, 0.37f, 0.33f, 0.26f), 1, 40, 110, 160, 1.f, 0.8f); }
	}
}

void ABLFx::Jet(UWorld* World, const FVector& At, float DeltaSeconds)
{
	ABLFx* Fx = Get(World);
	if (!Fx) { return; }
	for (Fx->JetPart += DeltaSeconds * 60.f; Fx->JetPart >= 1.f; Fx->JetPart -= 1.f)
	{
		Fx->AddSparks(At + FMath::VRand() * 5.0, -FVector::UpVector, FLinearColor(1.3f, 5.f, 10.f), 1, 300, 700, 0.06f, 0.16f, 0.2f);
	}
}

void ABLFx::Flame(UWorld* World, const FVector& At, float DeltaSeconds, float Wide)
{
	ABLFx* Fx = Get(World);
	if (!Fx) { return; }
	const float Chance = DeltaSeconds * 11.f; // by chance, because many burn at once
	if (FMath::FRand() < Chance)
	{
		FParticle P;
		P.Look = ELook::Puff;
		P.At = At + FMath::VRand() * (Wide * 0.35);
		P.Velocity = FVector(FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(-12.f, 12.f), FMath::FRandRange(70.f, 130.f));
		P.Size.X = Wide * FMath::FRandRange(1.6f, 2.8f);
		P.Color = FLinearColor(5.5f, 1.7f, 0.32f, 0.75f);
		P.Life = FMath::FRandRange(0.3f, 0.6f);
		P.Spin = FMath::FRandRange(0.f, 6.28f);
		Fx->Add(P);
	}
	if (FMath::FRand() < Chance * 0.35f) { Fx->AddSmoke(At + FVector(0, 0, Wide * 2.0), FVector::UpVector, FLinearColor(0.05f, 0.047f, 0.045f, 0.3f), 1, Wide * 2.f, Wide * 4.f, 220, 1.6f, 0.3f); }
	if (FMath::FRand() < Chance * 0.3f) { Fx->AddSparks(At, FVector::UpVector, FLinearColor(9.f, 3.2f, 0.7f), 1, 120, 330, 0.3f, 0.7f, 0.5f); }
}

void ABLFx::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerCameraManager* View = UGameplayStatics::GetPlayerCameraManager(this, 0);
	const FVector Eye = View ? View->GetCameraLocation() : FVector::ZeroVector;

	for (int32 Look = 0; Look < 3; ++Look) { Places[Look].Reset(); Colors[Look].Reset(); }
	for (int32 Index = Particles.Num() - 1; Index >= 0; --Index)
	{
		FParticle& P = Particles[Index];
		P.Age += DeltaSeconds;
		if (P.Age >= P.Life) { Particles.RemoveAtSwap(Index); continue; }
		const int32 Look = static_cast<int32>(P.Look);
		if (Places[Look].Num() >= Room[Look]) { continue; }
		const double T = P.Age / P.Life;
		FLinearColor Color = P.Color;
		FTransform Place;
		if (P.bFixed)
		{
			// The streak runs off towards the target
			const double From = FMath::Min(0.92, T * 0.9), Length = P.Size.X * (1.0 - From), Thick = P.Size.Y * (1.0 - T * 0.7);
			Place = FTransform(P.Velocity.ToOrientationQuat(), P.At + P.Velocity * ((From + 1.0) * 0.5), FVector(Length, Thick, Thick) / 100.0);
		}
		else
		{
			P.Velocity.Z -= P.Gravity * DeltaSeconds;
			P.Velocity *= FMath::Max(0.f, 1.f - P.Drag * DeltaSeconds);
			P.At += P.Velocity * DeltaSeconds;
			if (P.Look == ELook::Sliver)
			{
				const bool bSolid = P.Size.Z > 0.0;
				const double Thick = P.Size.Y * (bSolid ? 1.0 : 1.0 - T * T), Length = bSolid ? P.Size.X : FMath::Max(P.Size.X, P.Velocity.Size() * 0.022) * (1.0 - T * 0.5);
				const FQuat Turned = bSolid ? FRotator(P.Age * 900.0 + P.Spin * 57.0, P.Spin * 57.0 + P.Age * 500.0, 0.0).Quaternion() : P.Velocity.ToOrientationQuat();
				Place = FTransform(Turned, P.At, FVector(Length, Thick, Thick) / 100.0);
			}
			else
			{
				const bool bPuff = P.Look == ELook::Puff;
				const double Size = P.Size.X * (bPuff ? 0.35 + 0.65 * FMath::Sqrt(T) : (1.0 - T * T) * FMath::Clamp(FVector::Dist(Eye, P.At) / 250.0, 0.35, 1.0)); // a flash right before his eyes may not hide the enemy
				Color.A *= bPuff ? FMath::Min(1.0, T * 12.0) * (1.0 - T) : 1.0 - T;
				const FVector Facing = (Eye - P.At).GetSafeNormal();
				Place = FTransform(FQuat(Facing, P.Spin) * FRotationMatrix::MakeFromZ(Facing).ToQuat(), P.At, FVector(Size, Size, 1.0) / 100.0);
			}
		}
		Places[Look].Add(Place);
		Colors[Look].Add(Color);
	}
	const FTransform Nowhere(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
	for (int32 Look = 0; Look < 3; ++Look)
	{
		UInstancedStaticMeshComponent* Mesh = Meshes[Look];
		if (Mesh->GetInstanceCount() < Room[Look]) { continue; }
		const int32 Alive = Places[Look].Num(), Touch = FMath::Max(Alive, Shown[Look]); // the places used now, and those to empty from last time
		Shown[Look] = Alive;
		if (Touch == 0) { continue; }
		for (int32 Index = 0; Index < Colors[Look].Num(); ++Index)
		{
			const FLinearColor& C = Colors[Look][Index];
			const float Data[4] = { C.R, C.G, C.B, C.A };
			Mesh->SetCustomData(Index, MakeArrayView(Data, 4), false);
		}
		while (Places[Look].Num() < Touch) { Places[Look].Add(Nowhere); }
		Mesh->BatchUpdateInstancesTransforms(0, Places[Look], true, false, true); // false: only the changed places are sent, the mesh is not set up again
	}
}
