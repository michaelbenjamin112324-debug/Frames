#include "BLBody.h"
#include "BLFall.h"
#include "BLGunFit.h"
#include "Components/PoseableMeshComponent.h"
#include "Algo/IndexOf.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "ReferenceSkeleton.h"
#include "Misc/ScopeExit.h"
#include "Materials/MaterialInstanceDynamic.h"

static const TCHAR* GMen[] = { TEXT("Plated"), TEXT("Runner"), TEXT("Coat") };
static const TCHAR* GJoints[] = { TEXT("hips"), TEXT("chest"), TEXT("head"), TEXT("armR"), TEXT("foreR"), TEXT("armL"), TEXT("foreL"), TEXT("legR"), TEXT("shinR"), TEXT("footR"), TEXT("legL"), TEXT("shinL"), TEXT("footL"), TEXT("gun") };
static_assert(UE_ARRAY_COUNT(GJoints) == static_cast<int32>(EBLBone::Num));

int32 UBLBody::ParentOf(int32 Bone)
{
	//                                     hips chest head armR foreR armL foreL legR shinR footR legL shinL footL gun
	static const int32 Parents[] = { INDEX_NONE,   0,   1,   1,    3,   1,    5,   0,    7,    8,   0,   10,   11,  1 };
	return Parents[Bone];
}

bool UBLBody::Build(const FBLUniform& InUniform, int32 InKit)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Joints.IsEmpty() ) { return false; }
	USkeletalMesh* Mesh = BLLook::FindMan(GMen[InKit]);
	if (!Mesh) { return false; }
	Uniform = InUniform;
	Kit = InKit;
	for (int32 Bone = 0; Bone < static_cast<int32>(EBLBone::Num); ++Bone)
	{
		const int32 Parent = ParentOf(Bone);
		USceneComponent* Made = NewObject<USceneComponent>(Owner);
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetupAttachment(Parent == INDEX_NONE ? static_cast<USceneComponent*>(this) : Joints[Parent].Get());
		Made->SetRelativeLocation(BLLook::BoneRest(Bone) - (Parent == INDEX_NONE ? FVector::ZeroVector : BLLook::BoneRest(Parent)));
		Made->RegisterComponent();
		Joints.Add(Made);
	}
	Man = NewObject<UPoseableMeshComponent>(Owner);
	Man->SetMobility(EComponentMobility::Movable);
	Man->SetupAttachment(this);
	Man->SetSkinnedAssetAndUpdate(Mesh);
	Man->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Man->SetGenerateOverlapEvents(false);
	Man->SetCanEverAffectNavigation(false);
	Man->bAffectDynamicIndirectLighting = false;
	Man->PrimaryComponentTick.bStartWithTickEnabled = false; // Show() says when
	Man->BoundsScale = 1.4f; // arms and coat swing further than the pose he was modelled in
	Man->RegisterComponent();
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	double Off = 0.0;
	TArray<FTransform> Modelled;
	for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Modelled.Add(Parent == INDEX_NONE ? Skeleton.GetRefBonePose()[Index] : Skeleton.GetRefBonePose()[Index] * Modelled[Parent]);
		const FString Name = Skeleton.GetBoneName(Index).ToString();
		const int32 Bone = Algo::IndexOfByPredicate(GJoints, [&Name](const TCHAR* One) { return Name.Equals(One, ESearchCase::IgnoreCase); });
		Bones.Add(Bone);
		Rest.Add(Bone == INDEX_NONE ? Modelled[Index] : Modelled[Index] * FTransform(-BLLook::BoneRest(Bone)));
		if (Bone != INDEX_NONE) { Off = FMath::Max(Off, FVector::Dist(Modelled[Index].GetLocation(), BLLook::BoneRest(Bone))); }
	}
	static bool bSaid = false;
	if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("BOTLOG soldier %s: %d bones, %.2f cm off, %d simpler copies"), GMen[Kit], Skeleton.GetNum(), Off, Man->GetNumLODs() - 1); }
	// His gun, a little smaller than the player's: he is, too. Its grip sits in the right hand as modelled
	const int32 Carried = Kit == 0 ? 0 : Kit == 1 ? 2 : 4; // assault rifle, SMG, marksman rifle
	const FBLGunFit& Fit = GGunFits[Carried];
	if (UStaticMesh* Model = BLLook::FindMesh(FString::Printf(TEXT("SM_%s"), BLWeapons::Guns[Carried].Model)))
	{
		const FBox Box = Model->GetBoundingBox();
		const double Scale = 0.88 * Fit.Length / FMath::Max(0.01, Box.GetSize().X);
		Gun = NewObject<UStaticMeshComponent>(Owner);
		Gun->SetMobility(EComponentMobility::Movable);
		BLLook::OnlyForShow(Gun, true);
		Gun->SetupAttachment(Joint(EBLBone::Gun));
		Gun->SetStaticMesh(Model);
		Gun->SetRelativeScale3D(FVector(Scale));
		Gun->SetRelativeLocation(FVector(19.0, 0.5, 0.0) + FVector(0.88 * Fit.Back - Box.Min.X * Scale, -Box.GetCenter().Y * Scale, 0.88 * Fit.Bottom - Box.Min.Z * Scale));
		Gun->RegisterComponent();
	}
	Wear(Uniform);
	Show();
	return true;
}

void UBLBody::Show()
{
	if (!Man || Man->BoneSpaceTransforms.Num() != Bones.Num()) { return; }
	const FTransform Here(GetComponentQuat(), Joint(EBLBone::Hips)->GetComponentLocation() - GetComponentQuat().RotateVector(BLLook::BoneRest(0))); // goes along with a body that flies
	Man->SetWorldTransform(Here);
	TArray<FTransform, TInlineAllocator<20>> Now;
	const FReferenceSkeleton& Skeleton = Man->GetSkinnedAsset()->GetRefSkeleton();
	for (int32 Index = 0; Index < Bones.Num(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Now.Add(Bones[Index] == INDEX_NONE ? Rest[Index] : Rest[Index] * Joints[Bones[Index]]->GetComponentTransform().GetRelativeTransform(Here));
		Man->BoneSpaceTransforms[Index] = Parent == INDEX_NONE ? Now[Index] : Now[Index].GetRelativeTransform(Now[Parent]);
	}
	Man->RefreshBoneTransforms();
}

void UBLBody::Wear(const FBLUniform& InUniform)
{
	Uniform = InUniform;
	Paints.Reset();
	if (UMaterialInstanceDynamic* Mat = Man ? BLLook::PaintMan(Man, GMen[Kit], Uniform) : nullptr) { Paints.Add(Mat); }
	if (Gun)
	{
		FBLUniform Dark = Uniform;
		Dark.Glow = Uniform.Glow * 0.5f;
		if (UMaterialInstanceDynamic* Mat = BLLook::PaintMan(Gun, *Gun->GetStaticMesh()->GetName().RightChop(3), Dark)) { Paints.Add(Mat); }
	}
}

/** Angles as in the browser version: X rolls to the right, Y turns, Z tips the front upwards. */
void UBLBody::Turn(EBLBone Bone, double X, double Y, double Z)
{
	Joint(Bone)->SetRelativeRotation(FQuat(FVector::UpVector, -Y) * FQuat(FVector::RightVector, -Z) * FQuat(FVector::ForwardVector, -X));
}

void UBLBody::Pose(const FBLStance& S)
{
	if (Joints.IsEmpty()) { return; }
	ON_SCOPE_EXIT { Show(); };
	const float DeltaSeconds = FMath::Min(GetWorld()->GetDeltaSeconds(), 0.05f);
	Swing(DeltaSeconds);
	const float Stood = static_cast<float>(GetWorld()->GetTimeSeconds() - RoseAt) / BLFall::RiseTime; // 0 on the floor, 1 on his feet
	const bool bRising = IsRising();
	Duck = bRising ? BLFall::Duck * (1.0 - BLFall::Smooth(0.45f, 1.f, Stood)) : 0.0;
	const bool bBack = FMath::Abs(S.Way) > 1.75f; // walks backwards instead of twisting round
	const double Side = bBack ? S.Way - FMath::Sign(S.Way) * UE_DOUBLE_PI : S.Way;
	const double K = FMath::Clamp(S.Speed / 5.5, 0.0, 1.0), F = S.Stride * (3.5 - 1.1 * K) * (bBack ? -1.0 : 1.0);
	const double Hip = FMath::Clamp(Side, -0.95, 0.95) * K, Breathe = FMath::Sin(S.Time * 1.7) * 0.012 * (1.0 - K);
	const double Lean = -(0.03 + 0.17 * K) * (bBack ? -0.4 : 1.0) - Duck * 0.016; // gets up with his chest forward

	Joint(EBLBone::Hips)->SetRelativeLocation(BLLook::BoneRest(0) + FVector(0.0, 0.0, -3.5 * K - 2.0 + FMath::Abs(FMath::Cos(F)) * 5.5 * K));
	Turn(EBLBone::Hips, Jolt.Y * 0.3, -Hip, Lean * 0.5 - Jolt.X * 0.3);
	Turn(EBLBone::Chest, FMath::Sin(F) * 0.03 * K + Jolt.Y, Hip - FMath::Sin(F) * 0.07 * K, S.Aim * 0.75 + Lean * 0.35 + Breathe - Jolt.X);
	Turn(EBLBone::Head, -Jolt.Y * 0.8, 0.0, S.Aim * 0.25 - Lean * 0.6 + Jolt.X * 0.8);

	const auto Leg = [&](EBLBone Thigh, EBLBone Shin, EBLBone Foot, double Phase, double Sign)
	{
		const double Swing = FMath::Sin(Phase), Up = FMath::Max(0.0, FMath::Cos(Phase)), Behind = FMath::Max(0.0, -Swing);
		Turn(Thigh, 0.05 * Sign * (1.0 - K), 0.0, Swing * (0.25 + 0.55 * K) * K + 0.10 + Up * 0.32 * K);
		Turn(Shin, 0.0, 0.0, -(0.17 + Up * 1.15 * K + Behind * 0.3 * K));
		Turn(Foot, 0.0, 0.0, 0.07 - Behind * 0.35 * K);
	};
	Leg(EBLBone::LegR, EBLBone::ShinR, EBLBone::FootR, F, 1.0);
	Leg(EBLBone::LegL, EBLBone::ShinL, EBLBone::FootL, F + UE_DOUBLE_PI, -1.0);
	for (const EBLBone Arm : { EBLBone::ArmR, EBLBone::ArmL }) { Turn(Arm, 0.0, 0.0, FMath::Sin(F * 2.0) * 0.03 * K - Breathe); }
	if (bRising) { for (const EBLBone Kept : { EBLBone::ForeR, EBLBone::ForeL, EBLBone::Gun }) { Turn(Kept, 0.0, 0.0, 0.0); } } // the walk never turns these
	Plant(DeltaSeconds, S.bGround);
	if (!bRising) { return; }
	TArray<FTransform, TInlineAllocator<16>> Goal;
	for (const USceneComponent* One : Joints) { Goal.Add(One->GetComponentTransform()); }
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) // legs under him first, then the chest, head and arms
	{
		const bool bLow = Bone == 0 || (Bone >= static_cast<int32>(EBLBone::LegR) && Bone <= static_cast<int32>(EBLBone::FootL));
		const float Alpha = bLow ? BLFall::Smooth(0.f, 0.6f, Stood) : BLFall::Smooth(0.1f, 0.8f, Stood);
		if (Bone == 0) { Joints[Bone]->SetWorldLocation(FMath::Lerp(Lain[Bone].GetLocation(), Goal[Bone].GetLocation(), Alpha)); }
		Joints[Bone]->SetWorldRotation(FQuat::Slerp(Lain[Bone].GetRotation(), Goal[Bone].GetRotation(), Alpha));
	}
}

void UBLBody::RiseFrom(const UBLBody* Lying)
{
	if (!Lying || Joints.Num() != Lying->Joints.Num()) { return; }
	Lain.Reset();
	for (const USceneComponent* One : Lying->Joints) { Lain.Add(One->GetComponentTransform()); }
	RoseAt = GetWorld()->GetTimeSeconds();
	Jolt = JoltSpeed = FVector::ZeroVector;
}

bool UBLBody::IsRising() const { return !Lain.IsEmpty() && GetWorld()->GetTimeSeconds() - RoseAt < BLFall::RiseTime; }

void UBLBody::Hit(const FVector& Blow)
{
	const FVector Local = GetComponentTransform().InverseTransformVectorNoScale(Blow);
	JoltSpeed = (JoltSpeed + FVector(Local.X, Local.Y, 0.0)).GetClampedToMaxSize(9.0);
}

void UBLBody::Swing(float DeltaSeconds)
{
	if (Jolt.IsNearlyZero(0.001) && JoltSpeed.IsNearlyZero(0.01)) { return; }
	JoltSpeed += (Jolt * -150.0 - JoltSpeed * 15.0) * DeltaSeconds;
	Jolt = (Jolt + JoltSpeed * DeltaSeconds).GetClampedToMaxSize(0.6);
}

void UBLBody::Plant(float DeltaSeconds, bool bGround)
{
	static const EBLBone Legs[2][3] = { { EBLBone::LegR, EBLBone::ShinR, EBLBone::FootR }, { EBLBone::LegL, EBLBone::ShinL, EBLBone::FootL } };
	const FVector Up = FVector::UpVector, Base = GetComponentLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLFeet), false, GetOwner());
	for (int32 Side = 0; Side < 2; ++Side)
	{
		double Want = 0.0;
		FVector Tilt = Up;
		if (bGround)
		{
			const FVector Foot = Joint(Legs[Side][2])->GetComponentLocation();
			FHitResult Floor;
			if (GetWorld()->LineTraceSingleByObjectType(Floor, FVector(Foot.X, Foot.Y, Base.Z + 50.0), FVector(Foot.X, Foot.Y, Base.Z - 36.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params)
				&& !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
			{
				Want = Floor.ImpactPoint.Z - Base.Z;
				Tilt = Floor.ImpactNormal;
			}
		}
		Rise[Side] = FMath::FInterpTo(Rise[Side], Want, static_cast<double>(DeltaSeconds), 16.0);
		Slope[Side] = FMath::VInterpTo(Slope[Side], Tilt, DeltaSeconds, 14.f).GetSafeNormal();
	}
	Sink = FMath::FInterpTo(Sink, FMath::Min3(0.0, Rise[0], Rise[1]), static_cast<double>(DeltaSeconds), 12.0);
	if (Duck <= 0.0 && FMath::Abs(Rise[0]) + FMath::Abs(Rise[1]) < 0.4 && Slope[0].Z + Slope[1].Z > 1.9995) { return; } // level floor: the walk is right as it is

	FVector Ankle[2];
	for (int32 Side = 0; Side < 2; ++Side) { Ankle[Side] = Joint(Legs[Side][2])->GetComponentLocation() + Up * Rise[Side]; }
	Joint(EBLBone::Hips)->AddRelativeLocation(FVector(0.0, 0.0, Sink - Duck));
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent *Thigh = Joint(Legs[Side][0]), *Shin = Joint(Legs[Side][1]), *Sole = Joint(Legs[Side][2]);
		const FQuat Flat = Sole->GetComponentQuat();
		const FVector Hip = Thigh->GetComponentLocation(), Knee = Shin->GetComponentLocation();
		const double Upper = FVector::Dist(Hip, Knee), Lower = FVector::Dist(Knee, Sole->GetComponentLocation());
		const FVector Way = (Ankle[Side] - Hip).GetSafeNormal();
		const double Far = FMath::Clamp(FVector::Dist(Ankle[Side], Hip), FMath::Abs(Upper - Lower) + 4.0, (Upper + Lower) * 0.998);
		FVector Bend = FVector::VectorPlaneProject(Knee - Hip, Way).GetSafeNormal(); // the knee keeps pointing where the walk had it
		if (Bend.IsNearlyZero() || FVector::DotProduct(Bend, GetForwardVector()) < 0.0) { Bend = FVector::VectorPlaneProject(GetForwardVector(), Way).GetSafeNormal(); }
		const double Cos = FMath::Clamp((Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Upper * Far), -1.0, 1.0);
		const FVector Bent = Hip + Way * (Upper * Cos) + Bend * (Upper * FMath::Sqrt(1.0 - Cos * Cos));
		Thigh->SetWorldRotation(FQuat::FindBetweenVectors(Knee - Hip, Bent - Hip) * Thigh->GetComponentQuat());
		const FVector Now = Shin->GetComponentLocation();
		Shin->SetWorldRotation(FQuat::FindBetweenVectors(Sole->GetComponentLocation() - Now, Hip + Way * Far - Now) * Shin->GetComponentQuat());
		Sole->SetWorldRotation(FQuat::FindBetweenNormals(Up, Slope[Side]) * Flat);
	}
}

void UBLBody::CopyPose(const UBLBody* Other)
{
	if (!Other || Joints.Num() != Other->Joints.Num()) { return; }
	SetWorldTransform(Other->GetComponentTransform());
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) { Joints[Bone]->SetRelativeTransform(Other->Joints[Bone]->GetRelativeTransform()); }
	Show();
}

void UBLBody::SetGone(float Value)
{
	if (FMath::IsNearlyEqual(Value, Gone, 0.004f) && (Value > 0.f) == (Gone > 0.f)) { return; }
	Gone = Value;
	for (UMaterialInstanceDynamic* Mat : Paints) { Mat->SetScalarParameterValue(TEXT("Gone"), Gone); }
}
