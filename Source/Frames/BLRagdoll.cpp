#include "BLRagdoll.h"
#include "BLBody.h"
#include "BLFall.h"
#include "BLFx.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "PhysicsEngine/PhysicsConstraintComponent.h"

namespace
{
	struct FBone
	{
		FVector Middle; // from the joint, at rest
		FVector Half;   // X runs along the limb
		FVector Along;
		float Mass;
	};

	FBone Limb(int32 Bone, const FVector& End, double Radius, float Mass)
	{
		const FVector Way = End - BLLook::BoneRest(Bone);
		return { Way * 0.5, FVector(FMath::Max(3.0, Way.Size() * 0.5 - Radius * 0.35), Radius, Radius), Way.GetSafeNormal(), Mass };
	}

	FBone Describe(int32 Bone)
	{
		const FVector X = FVector::ForwardVector;
		switch (static_cast<EBLBone>(Bone))
		{
		case EBLBone::Hips:  return { FVector(0, 0, 2), FVector(10, 14, 9), X, 14.f };
		case EBLBone::Chest: return { FVector(-2, 0, 13), FVector(12, 17, 13), X, 24.f };
		case EBLBone::Head:  return { FVector(1, 0, 15), FVector(11, 9, 11), X, 6.f };
		case EBLBone::Gun:   return { FVector(8, 0, 0), FVector(33, 2.5, 5), X, 4.f };
		case EBLBone::ArmR:  return Limb(Bone, BLLook::BoneRest(static_cast<int32>(EBLBone::ForeR)), 5.0, 4.f);
		case EBLBone::ArmL:  return Limb(Bone, BLLook::BoneRest(static_cast<int32>(EBLBone::ForeL)), 5.0, 4.f);
		case EBLBone::ForeR: return Limb(Bone, FVector(25, 13, 103), 4.5, 3.f);
		case EBLBone::ForeL: return Limb(Bone, FVector(43, -1, 104), 4.5, 3.f);
		case EBLBone::LegR:  return Limb(Bone, BLLook::BoneRest(static_cast<int32>(EBLBone::ShinR)), 7.0, 9.f);
		case EBLBone::LegL:  return Limb(Bone, BLLook::BoneRest(static_cast<int32>(EBLBone::ShinL)), 7.0, 9.f);
		case EBLBone::ShinR: return Limb(Bone, FVector(-2, 12, 4), 6.0, 6.f);
		case EBLBone::ShinL: return Limb(Bone, FVector(-2, -12, 4), 6.0, 6.f);
		default:             return { FVector::ZeroVector, FVector::ZeroVector, X, 0.f }; // feet stay on the shins
		}
	}

	constexpr float BurnFrom = 2.85f, BurnTime = 0.9f;
	constexpr float HoldSpring = 1100.f, HoldDamp = 42.f; // how hard the joints keep the pose at first
}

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

bool ABLRagdoll::Assemble(const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt)
{
	if (!Body->Build(From->GetUniform(), From->GetKit())) { return false; }
	Body->CopyPose(From);

	constexpr int32 Count = static_cast<int32>(EBLBone::Num);
	FTransform Places[Count];
	for (int32 Bone = 0; Bone < Count; ++Bone) { Places[Bone] = Body->Joint(static_cast<EBLBone>(Bone))->GetComponentTransform(); }

	Boxes.SetNum(Count);
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		const FBone Info = Describe(Bone);
		if (Info.Mass <= 0.f) { continue; }
		UBoxComponent* Box = NewObject<UBoxComponent>(this);
		Box->SetMobility(EComponentMobility::Movable);
		Box->InitBoxExtent(Info.Half);
		Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Box->SetCollisionObjectType(ECC_PhysicsBody);
		Box->SetCollisionResponseToAllChannels(ECR_Ignore);
		Box->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
		Box->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block); // bullets still push it
		Box->SetupAttachment(GetRootComponent());
		Box->RegisterComponent();
		Box->SetWorldLocationAndRotation(Places[Bone].TransformPositionNoScale(Info.Middle), Places[Bone].GetRotation() * FRotationMatrix::MakeFromX(Info.Along).ToQuat());
		Boxes[Bone] = Box;
	}
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		if (Boxes[Bone]) { Body->Joint(static_cast<EBLBone>(Bone))->AttachToComponent(Boxes[Bone], FAttachmentTransformRules::KeepWorldTransform); }
	}
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		UBoxComponent* Box = Boxes[Bone];
		if (!Box) { continue; }
		Box->SetSimulatePhysics(true);
		Box->SetMassOverrideInKg(NAME_None, Describe(Bone).Mass, true);
		Box->SetAngularDamping(2.f);
		Box->SetLinearDamping(0.1f);
	}
	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		const int32 Parent = UBLBody::ParentOf(Bone);
		if (!Boxes[Bone] || Parent == INDEX_NONE || !Boxes[Parent] || (Bone == static_cast<int32>(EBLBone::Gun) && !Soldier.IsValid())) { continue; } // the gun of a dead man flies free
		const bool bKnee = Bone == static_cast<int32>(EBLBone::ShinR) || Bone == static_cast<int32>(EBLBone::ShinL);
		UPhysicsConstraintComponent* Link = NewObject<UPhysicsConstraintComponent>(this);
		Link->SetupAttachment(GetRootComponent());
		Link->RegisterComponent();
		Link->SetWorldLocationAndRotation(Places[Bone].GetLocation(), Places[Parent].GetRotation());
		Link->SetDisableCollision(true);
		Link->SetAngularSwing1Limit(ACM_Limited, bKnee ? 8.f : 40.f);  // sideways
		Link->SetAngularSwing2Limit(ACM_Limited, bKnee ? 70.f : 50.f); // forwards and back
		Link->SetAngularTwistLimit(ACM_Limited, bKnee ? 5.f : 25.f);
		Link->SetConstrainedComponents(Boxes[Parent], NAME_None, Boxes[Bone], NAME_None);
		Link->SetAngularDriveMode(EAngularDriveMode::SLERP);
		Link->SetOrientationDriveSLERP(true);
		Link->SetAngularVelocityDriveSLERP(true);
		Links.Add(Link);
	}
	Hold(1.f);

	for (int32 Bone = 0; Bone < Count; ++Bone)
	{
		UBoxComponent* Box = Boxes[Bone];
		if (!Box) { continue; }
		const EBLBone Name = static_cast<EBLBone>(Bone);
		Box->SetPhysicsLinearVelocity(Velocity);
		if (Name == EBLBone::Chest) { Box->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * 110.0); }
		if (Name == EBLBone::ShinR || Name == EBLBone::ShinL) // the knees give
		{
			Box->SetPhysicsAngularVelocityInRadians(Places[UBLBody::ParentOf(Bone)].GetRotation().GetRightVector() * FMath::FRandRange(3.0, 7.0));
		}
	}
	this->Push(Push, HitAt);
	return true;
}

void ABLRagdoll::Push(const FVector& Speed, const FVector& HitAt)
{
	int32 Struck = static_cast<int32>(EBLBone::Chest);
	double Nearest = TNumericLimits<double>::Max();
	for (int32 Bone = 0; Bone < Boxes.Num(); ++Bone)
	{
		if (!Boxes[Bone] || Bone == static_cast<int32>(EBLBone::Gun)) { continue; }
		const double Far = FVector::DistSquared(Boxes[Bone]->GetComponentLocation(), HitAt);
		if (Far < Nearest) { Nearest = Far; Struck = Bone; }
	}
	for (int32 Bone = 0; Bone < Boxes.Num(); ++Bone)
	{
		const EBLBone Name = static_cast<EBLBone>(Bone);
		const double Share = (Bone == Struck ? 1.2 : 0.0) + (Name == EBLBone::Chest ? 0.55 : Name == EBLBone::Hips ? 0.25 : 0.0);
		if (Boxes[Bone] && Share > 0.0) { Boxes[Bone]->SetPhysicsLinearVelocity(Speed * Share, true); }
	}
	Still = 0.f;
}

bool ABLRagdoll::MayRise() const { return BLFall::MayRise(Age, Still); }

FVector ABLRagdoll::HipsAt() const { return Boxes[static_cast<int32>(EBLBone::Hips)]->GetComponentLocation(); }

bool ABLRagdoll::IsHead(const UPrimitiveComponent* Part) const { return Part && Part == Boxes[static_cast<int32>(EBLBone::Head)].Get(); }

void ABLRagdoll::Hold(float Strength)
{
	for (UPhysicsConstraintComponent* Link : Links) { if (Link) { Link->SetAngularDriveParams(HoldSpring * Strength * Strength, HoldDamp * Strength, 0.f); } }
}

void ABLRagdoll::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	const float Speed = static_cast<float>(Boxes[static_cast<int32>(EBLBone::Chest)]->GetPhysicsLinearVelocity().Size());
	Still = Speed < BLFall::CalmSpeed ? Still + DeltaSeconds : 0.f;
	const float Wish = BLFall::Grip(Age, Speed, Soldier.IsValid());
	if (FMath::Abs(Wish - Grip) > 0.02f || (Wish <= 0.f && Grip > 0.f)) { Grip = Wish; Hold(Grip); } // a body at rest is left alone, so it can sleep
	if (Soldier.IsValid()) { return; }
	const float Lain = Age - AshFrom;
	Body->SetGone(FMath::Clamp((Lain - BurnFrom) / BurnTime, 0.f, 1.f));
	if (Lain > BurnFrom && !bAsh)
	{
		bAsh = true;
		if (const UBoxComponent* Chest = Boxes[static_cast<int32>(EBLBone::Chest)]) { ABLFx::Burst(GetWorld(), EBLBurst::Ash, Chest->GetComponentLocation(), FVector::UpVector, Body->GetUniform().Glow); }
	}
	if (Lain > BurnFrom + BurnTime) { Destroy(); }
}
