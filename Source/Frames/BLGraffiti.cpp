#include "BLGraffiti.h"
#include "BLLook.h"
#include "BLProgress.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

#include "BLPaintSpots.inl"

static constexpr int32 ScorchPicture = 27; // the black splash

/** The engine plane is 100 by 100 cm, faces up its own Z, and shows a picture with X to the right and Y down. */
static FTransform Seat(const FVector& At, const FVector& Right, const FVector& Down, const FVector& Normal, double Wide, double High)
{
	return FTransform(FMatrix(Right, Down, Normal, FVector::ZeroVector).ToQuat(), At, FVector(Wide / 100.0, High / 100.0, 1.0));
}

ABLGraffiti::ABLGraffiti()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Found(TEXT("/Engine/BasicShapes/Plane.Plane"));
	Plane = Found.Object;
}

ABLGraffiti* ABLGraffiti::Get(UWorld* World)
{
	if (!World) { return nullptr; }
	for (TActorIterator<ABLGraffiti> It(World); It; ++It) { return *It; }
	return nullptr;
}

void ABLGraffiti::BeginPlay()
{
	Super::BeginPlay();
	UMaterialInterface* Base = BLLook::FindMaterial(TEXT("M_Paint"));
	if (!Base) { return; } // not imported: clean walls
	for (int32 Picture = 0; Picture < GPaintPictures; ++Picture)
	{
		UTexture2D* Texture = BLLook::FindTexture(FString::Printf(TEXT("T_Paint_%02d"), Picture));
		if (!Texture) { continue; }
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
		Mesh->SetupAttachment(GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetStaticMesh(Plane);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCastShadow(false);
		UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, this);
		Paint->SetTextureParameterValue(TEXT("Picture"), Texture);
		Mesh->SetMaterial(0, Paint);
		Mesh->RegisterComponent();
		TArray<FTransform> Places;
		int32 Layer = 0;
		for (const FBLPaintSpot& Spot : GPaintSpots)
		{
			++Layer;
			if (Spot.Picture != Picture) { continue; }
			const FVector Right(Spot.Right[0], Spot.Right[1], Spot.Right[2]), Down(-Spot.Up[0], -Spot.Up[1], -Spot.Up[2]);
			const FVector Normal = FVector::CrossProduct(Right, Down);
			// Each lies a hair above the one before, so they never flicker through each other
			Places.Add(Seat(FVector(Spot.At[0], Spot.At[1], Spot.At[2]) + Normal * (0.4 + Layer * 0.004), Right, Down, Normal, Spot.Wide, Spot.High));
		}
		Mesh->AddInstances(Places, false);
	}
}

UStaticMeshComponent* ABLGraffiti::Stick(const FVector& At, const FVector& Right, const FVector& Down, const FVector& Normal, double Wide, double High)
{
	UStaticMeshComponent* Mark = NewObject<UStaticMeshComponent>(this);
	Mark->SetupAttachment(GetRootComponent());
	Mark->SetMobility(EComponentMobility::Movable);
	Mark->SetStaticMesh(Plane);
	Mark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mark->SetCastShadow(false);
	Mark->SetRelativeTransform(Seat(At, Right, Down, Normal, Wide, High));
	Mark->RegisterComponent();
	return Mark;
}

void ABLGraffiti::AddFresh(UStaticMeshComponent* Mark)
{
	Fresh.Add(Mark);
	if (Fresh.Num() > 24)
	{
		if (Fresh[0]) { Fresh[0]->DestroyComponent(); }
		Fresh.RemoveAt(0);
	}
}

void ABLGraffiti::Spray(UWorld* World, const FVector& At, const FVector& Normal)
{
	ABLGraffiti* Wall = Get(World);
	UBLProgress* Progress = UBLProgress::Get(Wall);
	UMaterialInstanceDynamic* Paint = Progress ? Progress->Picture(Progress->GetEmblem(), Progress->GetPalette(), false) : nullptr;
	if (!Wall || !Paint) { return; }
	const FVector Up = FMath::Abs(Normal.Z) > 0.7 ? FVector::ForwardVector : FVector::UpVector;
	const FVector Down = -FVector::VectorPlaneProject(Up, Normal).GetSafeNormal(), Right = FVector::CrossProduct(Down, Normal);
	UStaticMeshComponent* Mark = Wall->Stick(At + Normal * 2.2, Right, Down, Normal, 135.0, 135.0);
	Mark->SetMaterial(0, Paint);
	Wall->AddFresh(Mark);
}

void ABLGraffiti::Scorch(UWorld* World, const FVector& At, const FVector& Normal)
{
	ABLGraffiti* Wall = Get(World);
	UMaterialInterface* Base = BLLook::FindMaterial(TEXT("M_Paint"));
	UTexture2D* Texture = BLLook::FindTexture(FString::Printf(TEXT("T_Paint_%02d"), ScorchPicture));
	if (!Wall || !Base || !Texture) { return; }
	const FVector Down = FVector::VectorPlaneProject(FMath::VRand(), Normal).GetSafeNormal(), Right = FVector::CrossProduct(Down, Normal);
	UStaticMeshComponent* Mark = Wall->Stick(At + Normal * 2.0, Right, Down, Normal, 320.0, 320.0);
	UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Base, Wall);
	Paint->SetTextureParameterValue(TEXT("Picture"), Texture);
	Mark->SetMaterial(0, Paint);
	Wall->AddFresh(Mark);
}

void ABLGraffiti::Clean(UWorld* World)
{
	ABLGraffiti* Wall = Get(World);
	if (!Wall) { return; }
	for (UStaticMeshComponent* Mark : Wall->Fresh) { if (Mark) { Mark->DestroyComponent(); } }
	Wall->Fresh.Reset();
}
