#include "BLRagdoll.h"
#include "BLBody.h"
#include "BLFall.h"
#include "BLFx.h"
#include "BLJolt.h"
#include "BLManShape.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

static constexpr float BurnFrom = 2.85f, BurnTime = 0.9f;
static_assert(BLMan::NumLimbs == static_cast<int32>(EBLBone::Num));

static void Flat(const FVector& From, float (&To)[3]) { To[0] = static_cast<float>(From.X); To[1] = static_cast<float>(From.Y); To[2] = static_cast<float>(From.Z); }
static void Flat(const FQuat& From, float (&To)[4]) { To[0] = static_cast<float>(From.X); To[1] = static_cast<float>(From.Y); To[2] = static_cast<float>(From.Z); To[3] = static_cast<float>(From.W); }

ABLRagdoll::ABLRagdoll()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	Body = CreateDefaultSubobject<UBLBody>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
}

ABLRagdoll* ABLRagdoll::Drop(UWorld* World, const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt, AActor* Living)
{
	if (!World || !From) { return nullptr; }
	ABLRagdoll* Fallen = World->SpawnActor<ABLRagdoll>(From->GetComponentLocation(), FRotator::ZeroRotator);
	if (!Fallen) { return nullptr; }
	Fallen->Soldier = Living;
	if (Fallen->Assemble(From, Velocity, Push, HitAt)) { return Fallen; }
	Fallen->Destroy();
	return nullptr;
}

void ABLRagdoll::ClearWalls(const AActor* Of)
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLClear), false, Of);
	Params.AddIgnoredActor(this);
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const auto End = [this](int32 Bone)
	{
		const BLMan::FPart& Part = BLMan::Parts[Bone];
		return Body->Joint(static_cast<EBLBone>(Bone))->GetComponentTransform().TransformPositionNoScale(FVector(Part.End[0] - Part.Joint[0], Part.End[1] - Part.Joint[1], Part.End[2] - Part.Joint[2]));
	};
	FHitResult Wall;
	for (int32 Try = 0; Try < 3; ++Try) // a corner has two walls
	{
		const FVector Hips = Body->Joint(EBLBone::Hips)->GetComponentLocation();
		FVector Out = FVector::ZeroVector;
		for (int32 Bone = BLMan::Chest; Bone < BLMan::Gun; ++Bone)
		{
			if (BLMan::Parts[Bone].Mass <= 0.f) { continue; }
			const FVector Tip = End(Bone);
			if (!GetWorld()->LineTraceSingleByObjectType(Wall, Hips, Tip, Solid, Params) || Wall.bStartPenetrating) { continue; }
			const FVector Push = Wall.ImpactNormal * (FVector::DotProduct(Wall.ImpactPoint - Tip, Wall.ImpactNormal) + BLMan::Parts[Bone].Half[1] + 1.0);
			if (Push.SizeSquared() > Out.SizeSquared()) { Out = Push; }
		}
		if (Out.IsNearlyZero()) { break; }
		Out = Out.GetClampedToMaxSize(40.0);
		if (GetWorld()->LineTraceSingleByObjectType(Wall, Hips, Hips + Out * 1.6, Solid, Params)) { Out *= 0.5; } // a narrow gap
		Body->AddWorldOffset(Out);
	}
	const FVector Hold = Body->Joint(EBLBone::Gun)->GetComponentLocation();
	bGunFree = !GetWorld()->LineTraceSingleByObjectType(Wall, Body->Joint(EBLBone::Chest)->GetComponentLocation(), Hold + Body->Joint(EBLBone::Gun)->GetForwardVector() * 48.0, Solid, Params);
}

bool ABLRagdoll::Assemble(const UBLBody* From, const FVector& Velocity, const FVector& PushSpeed, const FVector& HitAt)
{
	Jolt = UBLJolt::Get(GetWorld());
	if (!Jolt || !Body->Build(From->GetUniform(), From->GetKit())) { return false; }
	Body->CopyPose(From);
	ClearWalls(From->GetOwner());

	constexpr int32 Count = BLMan::NumLimbs;
	FBLLimb Limbs[Count];
	Boxes.SetNum(Count);
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		const FTransform Now = Body->Joint(static_cast<EBLBone>(Bone))->GetComponentTransform();
		FBLLimb& Limb = Limbs[Bone];
		Limb = BLMan::AtRest(Bone);
		if (Bone == BLMan::Gun && !bGunFree) { Limb.Mass = 0.f; } // in the wall: it stays on his chest
		if (Limb.Mass <= 0.f) { continue; } // feet stay on the shins
		const FTransform Rest = UBLJolt::Where(Limb.Place); // the limb in the pose of rest, where every bone is unturned
		const FVector Off = Rest.GetLocation() - FVector(BLMan::Parts[Bone].Joint[0], BLMan::Parts[Bone].Joint[1], BLMan::Parts[Bone].Joint[2]);
		const FTransform Here(Now.GetRotation() * Rest.GetRotation(), Now.TransformPositionNoScale(Off));
		Limb.Place = UBLJolt::Place(Here);
		Flat(Now.GetRotation(), Limb.Own);
		if (Limb.Parent >= 0) { Flat(Body->Joint(static_cast<EBLBone>(Limb.Parent))->GetComponentQuat(), Limb.Parents); }
		const FVector Joint = Now.GetLocation();
		for (int32 Axis = 0; Axis < 3; ++Axis) { Limb.Joint[Axis] = Joint[Axis]; }
		if (Bone == BLMan::Gun && !Soldier.IsValid()) { Limb.Parent = -1; } // the gun of a dead man flies free

		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetMobility(EComponentMobility::Movable);
		Box->InitBoxExtent(Limb.bRound ? FVector(Limb.Half[0], Limb.Half[1], Limb.Half[1]) : FVector(Limb.Half[0], Limb.Half[1], Limb.Half[2]));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Box->SetCollisionObjectType(ECC_PhysicsBody);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
		Box->SetupAttachment(GetRootComponent());
		Box->RegisterComponent();
		Box->SetWorldTransform(Here);
		Boxes[Bone] = Box;
	}
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		if (Boxes[Bone]) { Body->Joint(static_cast<EBLBone>(Bone))->AttachToComponent(Boxes[Bone], FAttachmentTransformRules::KeepWorldTransform); }
	}

	FBLPhysics& World = Jolt->Things();
	First = World.AddMan(Limbs, Count, !Soldier.IsValid()); // his friends step over him, or they would drag him along
	World.Hold(First, 1.f);
	float Going[3];
	Flat(Velocity, Going);
	for (int32 Bone = 0; Bone < Count; ++Bone) { if (Boxes[Bone]) { World.SetSpeed(First + Bone, Going); } }
	float Turn[3];
	Flat(FMath::VRand() * 1.9, Turn);
	World.Spin(First + BLMan::Chest, Turn);
	for (const int32 Shin : { BLMan::ShinR, BLMan::ShinL }) // the knees give
	{
		Flat(Body->Joint(static_cast<EBLBone>(Shin))->GetRightVector() * FMath::FRandRange(3.0, 7.0), Turn);
		World.Spin(First + Shin, Turn);
	}
	Push(PushSpeed, HitAt);
	return true;
}

void ABLRagdoll::Push(const FVector& Speed, const FVector& HitAt)
{
	int32 Struck = BLMan::Chest;
	double Nearest = TNumericLimits<double>::Max();
	for (int32 Bone = 0; Bone < Boxes.Num(); ++Bone)
	{
		if (!Boxes[Bone] || Bone == BLMan::Gun) { continue; }
		const double Far = FVector::DistSquared(Boxes[Bone]->GetComponentLocation(), HitAt);
		if (Far < Nearest) { Nearest = Far; Struck = Bone; }
	}
	for (int32 Bone = 0; Bone < Boxes.Num(); ++Bone)
	{
		if (!Boxes[Bone] || (Bone == BLMan::Gun && !Soldier.IsValid())) { continue; }
		float Change[3]; // the whole man goes, the struck limb first
		Flat(Speed * ((Bone == Struck ? 0.9 : 0.0) + (Bone == BLMan::Chest ? 0.55 : 0.34)), Change);
		Jolt->Things().Push(First + Bone, Change);
	}
	Still = 0.f;
}

void ABLRagdoll::Shot(const UPrimitiveComponent* Part, const FVector& Speed, const FVector& At)
{
	const int32 Bone = Boxes.IndexOfByPredicate([Part](const TObjectPtr<UBoxComponent>& Box) { return Box && Box.Get() == Part; });
	if (Bone == INDEX_NONE) { return; }
	float Change[3];
	Flat(Speed, Change);
	const double Here[3] = { At.X, At.Y, At.Z };
	Jolt->Things().Push(First + Bone, Change, Here);
	Still = 0.f;
}

bool ABLRagdoll::MayRise() const { return BLFall::MayRise(Age, Still); }

FVector ABLRagdoll::HipsAt() const { return Boxes[BLMan::Hips]->GetComponentLocation(); }

bool ABLRagdoll::IsHead(const UPrimitiveComponent* Part) const { return Part && Part == Boxes[BLMan::Head].Get(); }

void ABLRagdoll::Follow()
{
	for (int32 Bone = 0; Bone < Boxes.Num(); ++Bone)
	{
		if (!Boxes[Bone]) { continue; }
		const FTransform Here = UBLJolt::Where(Jolt->Things().Where(First + Bone));
		Boxes[Bone]->SetWorldLocationAndRotation(Here.GetLocation(), Here.GetRotation());
	}
	Body->Show();
}

void ABLRagdoll::Tuck()
{
	bTucked = true;
	const auto Turn = [this](int32 Bone, double Angle) // around the axis from left to right
	{
		float To[4];
		Flat(FQuat(FVector::RightVector, Angle), To);
		Jolt->Things().Brace(First, Bone, To);
	};
	Turn(BLMan::Chest, 0.45); Turn(BLMan::Head, 0.45);
	Turn(BLMan::LegR, -1.05); Turn(BLMan::LegL, -0.8);
	Turn(BLMan::ShinR, 1.35); Turn(BLMan::ShinL, 1.1);
}

void ABLRagdoll::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	Follow();
	float Going[3];
	Jolt->Things().Speed(First + BLMan::Chest, Going);
	const float Speed = static_cast<float>(FVector(Going[0], Going[1], Going[2]).Size());
	Still = Speed < BLFall::CalmSpeed ? Still + DeltaSeconds : 0.f;
	if (Soldier.IsValid() && !bTucked && Age > 0.2f && Speed > 300.f) { Tuck(); }
	const float Wish = BLFall::Grip(Age, Speed, Soldier.IsValid());
	if (FMath::Abs(Wish - Grip) > 0.03f || (Wish <= 0.f && Grip > 0.f)) { Grip = Wish; Jolt->Things().Hold(First, Grip); }
	if (Soldier.IsValid()) { return; }
	const float Lain = Age - AshFrom;
	Body->SetGone(FMath::Clamp((Lain - BurnFrom) / BurnTime, 0.f, 1.f));
	if (Lain > BurnFrom && !bAsh)
	{
		bAsh = true;
		ABLFx::Burst(GetWorld(), EBLBurst::Ash, Boxes[BLMan::Chest]->GetComponentLocation(), FVector::UpVector, Body->GetUniform().Glow);
	}
	if (Lain > BurnFrom + BurnTime) { Destroy(); }
}

void ABLRagdoll::EndPlay(const EEndPlayReason::Type Reason)
{
	if (First >= 0 && Jolt && UBLJolt::Get(GetWorld()) == Jolt) { Jolt->Things().RemoveMan(First); }
	First = -1;
	Super::EndPlay(Reason);
}
