#include "BLJolt.h"
#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "PhysicsEngine/BodySetup.h"

bool UBLJolt::ShouldCreateSubsystem(UObject* Outer) const
{
	const UWorld* World = Cast<UWorld>(Outer);
	return World && World->IsGameWorld() && Super::ShouldCreateSubsystem(Outer);
}

void UBLJolt::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Physics = MakeUnique<FBLPhysics>();
}

void UBLJolt::Deinitialize()
{
	Physics.Reset();
	Super::Deinitialize();
}

FBLPlace UBLJolt::Place(const FTransform& Where)
{
	FBLPlace Out;
	const FVector At = Where.GetLocation();
	const FQuat Turn = Where.GetRotation();
	for (int32 Axis = 0; Axis < 3; ++Axis) { Out.At[Axis] = At[Axis]; }
	Out.Turn[0] = static_cast<float>(Turn.X); Out.Turn[1] = static_cast<float>(Turn.Y); Out.Turn[2] = static_cast<float>(Turn.Z); Out.Turn[3] = static_cast<float>(Turn.W);
	return Out;
}

/** The simple collision shapes of one block, the same ones Unreal uses. */
void UBLJolt::Solid(UPrimitiveComponent* Part, const FTransform& At)
{
	UBodySetup* Setup = Part->GetBodySetup();
	if (!Setup) { return; }
	const FVector Scale = At.GetScale3D();
	const auto Box = [this, &At, &Scale](const FVector& Middle, const FQuat& Turn, const FVector& Size)
	{
		const FVector Half = Size * 0.5 * Scale.GetAbs();
		const float Halves[3] = { static_cast<float>(Half.X), static_cast<float>(Half.Y), static_cast<float>(Half.Z) };
		Physics->AddWall(Place(FTransform(At.GetRotation() * Turn, At.TransformPosition(Middle))), Halves);
		++Blocks;
	};
	const FKAggregateGeom& Shapes = Setup->AggGeom;
	for (const FKBoxElem& One : Shapes.BoxElems) { Box(One.Center, One.Rotation.Quaternion(), FVector(One.X, One.Y, One.Z)); }
	for (const FKSphylElem& One : Shapes.SphylElems) { Box(One.Center, One.Rotation.Quaternion(), FVector(One.Radius * 1.8, One.Radius * 1.8, One.Length + One.Radius * 2.0)); }
	for (const FKSphereElem& One : Shapes.SphereElems) { Box(One.Center, FQuat::Identity, FVector(One.Radius * 1.7)); }
	for (const FKConvexElem& One : Shapes.ConvexElems)
	{
		const FTransform Own = One.GetTransform();
		TArray<float> Points;
		for (const FVector& Corner : One.VertexData)
		{
			const FVector Scaled = Own.TransformPosition(Corner) * Scale;
			Points.Append({ static_cast<float>(Scaled.X), static_cast<float>(Scaled.Y), static_cast<float>(Scaled.Z) });
		}
		if (Points.Num() >= 12) { Physics->AddRock(Place(FTransform(At.GetRotation(), At.GetLocation())), Points.GetData(), Points.Num() / 3); ++Blocks; }
	}
	if (Shapes.GetElementCount() == 0)
	{
		// Banners, cables, laundry: people walk through them in Unreal, so bodies fall through them too, and do not lie in the air on a box nobody sees
		if (Setup->GetCollisionTraceFlag() != CTF_UseComplexAsSimple) { ++Airy; return; }
		const FBox Bounds = Part->CalcBounds(FTransform::Identity).GetBox();
		Box(Bounds.GetCenter(), FQuat::Identity, Bounds.GetSize());
	}
}

void UBLJolt::Gather()
{
	bGathered = true;
	const double Began = FPlatformTime::Seconds();
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->IsA<APawn>()) { continue; }
		TInlineComponentArray<UPrimitiveComponent*> Parts(*It);
		for (UPrimitiveComponent* Part : Parts)
		{
			if (Part->GetCollisionObjectType() != ECC_WorldStatic || !Part->IsPhysicsCollisionEnabled() || Part->GetCollisionResponseToChannel(ECC_PhysicsBody) != ECR_Block) { continue; }
			if (const UInstancedStaticMeshComponent* Many = Cast<UInstancedStaticMeshComponent>(Part))
			{
				for (int32 Index = 0; Index < Many->GetInstanceCount(); ++Index)
				{
					FTransform At;
					if (Many->GetInstanceTransform(Index, At, true)) { Solid(Part, At); }
				}
			}
			else { Solid(Part, Part->GetComponentTransform()); }
		}
	}
	Physics->Ready();
	UE_LOG(LogTemp, Display, TEXT("BOTLOG jolt %d blocks, %d things without a body, in %.1f ms"), Blocks, Airy, (FPlatformTime::Seconds() - Began) * 1000.0);
}

void UBLJolt::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!GetWorld()->HasBegunPlay()) { return; }
	if (!bGathered) { Gather(); }
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		const UCapsuleComponent* Capsule = It->GetCapsuleComponent();
		int32* Number = Walkers.Find(*It);
		if (!Number) { Number = &Walkers.Add(*It, Physics->AddWalker(0.55f * Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight())); }
		const FVector At = It->GetActorLocation(), Going = It->GetVelocity();
		const double Here[3] = { At.X, At.Y, At.Z };
		const float Way[3] = { static_cast<float>(Going.X), static_cast<float>(Going.Y), static_cast<float>(Going.Z) };
		Physics->Walk(*Number, Here, Way, !It->IsHidden() && It->GetActorEnableCollision());
	}
	for (auto It = Walkers.CreateIterator(); It; ++It) { if (!It.Key().IsValid()) { Physics->Remove(It.Value()); It.RemoveCurrent(); } }
	Physics->Step(DeltaSeconds);
}

void UBLJolt::Blast(const FVector& At, double Reach, double Speed)
{
	const double Here[3] = { At.X, At.Y, At.Z };
	Physics->Blast(Here, static_cast<float>(Reach), static_cast<float>(Speed));
}
