#include "BLBody.h"
#include "BLFall.h"
#include "BLGunFit.h"
#include "ChaosClothAsset/ClothAssetBase.h"
#include "ChaosClothAsset/ClothComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "ReferenceSkeleton.h"
#include "Misc/ScopeExit.h"
#include "Materials/MaterialInstanceDynamic.h"

static const TCHAR* GMen[] = { TEXT("Plated"), TEXT("Runner"), TEXT("Coat") };
/** Which joint carries a bone. Spine and neck lie between two of them: Share is how far along. */
struct FCarry { EBLBone By, Next; float Share; };
static FCarry Carrier(int32 Bone)
{
	using namespace BLWalk;
	if (Bone == Pelvis) { return { EBLBone::Hips, EBLBone::Hips, 0.f }; }
	if (Bone <= Spine3) { return { EBLBone::Hips, EBLBone::Chest, 0.25f * (Bone - Pelvis) }; }
	if (Bone == Neck1 || Bone == Neck2) { return { EBLBone::Chest, EBLBone::Head, Bone == Neck1 ? 0.35f : 0.7f }; }
	EBLBone By = EBLBone::Chest;
	if (Bone == Head) { By = EBLBone::Head; }
	else if (Bone == UpperL) { By = EBLBone::ArmL; }
	else if (Bone == UpperR) { By = EBLBone::ArmR; }
	else if (Bone >= LowerL && Bone < ClavR) { By = EBLBone::ForeL; }
	else if (Bone >= LowerR && Bone < ThighL) { By = EBLBone::ForeR; }
	else if (Bone == ThighL) { By = EBLBone::LegL; }
	else if (Bone == CalfL) { By = EBLBone::ShinL; }
	else if (Bone == FootL || Bone == BallL) { By = EBLBone::FootL; }
	else if (Bone == ThighR) { By = EBLBone::LegR; }
	else if (Bone == CalfR) { By = EBLBone::ShinR; }
	else if (Bone == FootR || Bone == BallR) { By = EBLBone::FootR; }
	return { By, By, 0.f };
}
/** The bone that sits on each joint, in the order of EBLBone; the gun has none. */
static const int32 GSits[] = { BLWalk::Pelvis, BLWalk::Spine4, BLWalk::Head, BLWalk::UpperR, BLWalk::LowerR, BLWalk::UpperL, BLWalk::LowerL, BLWalk::ThighR, BLWalk::CalfR, BLWalk::FootR, BLWalk::ThighL, BLWalk::CalfL, BLWalk::FootL, INDEX_NONE };
static_assert(UE_ARRAY_COUNT(GSits) == static_cast<int32>(EBLBone::Num));
static const FVector GHold(-12.0, 0.0, -6.6); // the grip, seen from the gun's own origin
static int32 Carried(int32 Kit) { return Kit == 0 ? 0 : Kit == 1 ? 2 : 4; } // assault rifle, SMG, marksman rifle

const FVector& UBLBody::GripAt() { return GHold; }

FVector UBLBody::MiddleOfPalm(const FVector* Home, bool bLeft)
{
	const int32 Hand = bLeft ? BLWalk::HandL : BLWalk::HandR, First = Hand + 1;
	const FVector Long = Home[First + 6] - Home[Hand], Curl = Home[First + 8] - Home[First + 6];
	FVector Out = FVector::CrossProduct(Long, Home[First + 3] - Home[First + 12]).GetSafeNormal();
	if (FVector::DotProduct(Out, Curl) < 0.0) { Out = -Out; }
	return Home[Hand] + Long * 0.85 + Out * 3.2;
}

int32 UBLBody::ParentOf(int32 Bone)
{
	//                                     hips chest head armR foreR armL foreL legR shinR footR legL shinL footL gun
	static const int32 Parents[] = { INDEX_NONE,   0,   1,   1,    3,   1,    5,   0,    7,    8,   0,   10,   11,  1 };
	return Parents[Bone];
}

void UBLBody::Strip()
{
	for (USceneComponent* One : { static_cast<USceneComponent*>(Skirt.Get()), static_cast<USceneComponent*>(Gun.Get()) }) { if (One) { One->DestroyComponent(); } }
	for (UPoseableMeshComponent* One : Men) { One->DestroyComponent(); }
	for (int32 Bone = Joints.Num() - 1; Bone >= 0; --Bone) { Joints[Bone]->DestroyComponent(); }
	Joints.Reset(); Paints.Reset(); Pieces.Reset(); Men.Reset(); Lain.Reset();
	PosedAt = -100.0;
	Gun = nullptr; Skirt = nullptr;
}

void UBLBody::Carry(int32 InGun)
{
	// The grip (GHold, as in the player's hand) sits in the right palm
	GunKind = InGun;
	UStaticMesh* Model = BLLook::FindMesh(FString::Printf(TEXT("SM_%s"), BLWeapons::Guns[GunKind].Model));
	if (!Model || Joints.IsEmpty()) { return; }
	const FBLGunFit& Fit = GGunFits[GunKind];
	const FBox Box = Model->GetBoundingBox();
	const double Scale = Fit.Length / FMath::Max(0.01, Box.GetSize().X);
	const bool bNew = Gun == nullptr;
	if (bNew)
	{
		Gun = NewObject<UStaticMeshComponent>(GetOwner());
		Gun->SetMobility(EComponentMobility::Movable);
		BLLook::OnlyForShow(Gun, true);
		Gun->SetupAttachment(Joint(EBLBone::Gun));
	}
	Gun->SetStaticMesh(Model);
	Gun->SetRelativeScale3D(FVector(Scale));
	Gun->SetRelativeLocation(-GHold + FVector(Fit.Back - Box.Min.X * Scale, -Box.GetCenter().Y * Scale, Fit.Bottom - Box.Min.Z * Scale));
	if (bNew) { Gun->RegisterComponent(); }
}

/** Whether a piece that has these parts shows this bone. The parts overlap by a bone, so that no gap opens between two suits. */
static bool Shows(uint32 Parts, int32 Bone)
{
	using namespace BLWalk;
	const auto Has = [Parts](int32 Part) { return (Parts >> Part & 1) != 0; };
	if (Bone == Pelvis || Bone >= ThighL) { return Has(BLWeapons::BodyLegs); }
	if (Bone <= Spine5) { return Has(BLWeapons::BodyChest) || (Bone <= Spine2 && Has(BLWeapons::BodyLegs)) || (Bone == Spine5 && Has(BLWeapons::BodyHead)); }
	if (Bone <= Neck2) { return Has(BLWeapons::BodyHead) || Has(BLWeapons::BodyChest); }
	if (Bone == Head) { return Has(BLWeapons::BodyHead); }
	const int32 Arm = Bone < ClavR ? BLWeapons::BodyArmL : BLWeapons::BodyArmR;
	return Has(Arm) || ((Bone == ClavL || Bone == ClavR) && Has(BLWeapons::BodyChest));
}
static constexpr uint32 GWhole = (1u << BLWeapons::NumBody) - 1;

bool UBLBody::Build(const FBLUniform& InUniform, int32 InKit)
{
	FPiece All;
	All.Look = InKit;
	All.Parts = GWhole;
	All.Uniform = InUniform;
	return Assemble({ All });
}

bool UBLBody::Dress(const BLWeapons::FOutfit& Suit, float Rim)
{
	Strip();
	TArray<FPiece> Worn;
	for (const int32 Part : { BLWeapons::BodyChest, BLWeapons::BodyHead, BLWeapons::BodyArmL, BLWeapons::BodyArmR, BLWeapons::BodyLegs }) // the chest first: its bones carry the rest
	{
		int32 Same = 0;
		while (Same < Worn.Num() && (Worn[Same].Look != Suit.Look[Part] || Suit.Color[FMath::CountTrailingZeros(Worn[Same].Parts)] != Suit.Color[Part])) { ++Same; }
		if (Same == Worn.Num())
		{
			FPiece& New = Worn.AddDefaulted_GetRef();
			New.Look = Suit.Look[Part];
			New.Uniform = FBLUniform::ForFrame(Suit.Look[Part], Suit.Color[Part]);
			if (Rim > 0.f) { New.Uniform.Rim = Rim; }
		}
		Worn[Same].Parts |= 1u << Part;
	}
	if (Worn[0].Look == 2 && Worn[0].Parts != GWhole) // the tails belong to the coat and swing around legs that may be someone else's
	{
		FPiece Hanger = Worn[0];
		Hanger.Parts = GWhole;
		Hanger.bHidden = true;
		Worn.Add(Hanger);
	}
	return Assemble(MoveTemp(Worn));
}

bool UBLBody::Measure(FPiece& Piece, FVector* Where)
{
	const USkeletalMesh* Mesh = BLLook::FindMan(GMen[Piece.Look]);
	if (!Mesh) { return false; }
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	TArray<FTransform> Modelled;
	int32 Found = 0;
	for (int32 Index = 0; Index < Skeleton.GetNum(); ++Index)
	{
		const int32 Parent = Skeleton.GetParentIndex(Index);
		Modelled.Add(Parent == INDEX_NONE ? Skeleton.GetRefBonePose()[Index] : Skeleton.GetRefBonePose()[Index] * Modelled[Parent]);
		int32 Bone = BLWalk::NumBones - 1;
		while (Bone >= 0 && Skeleton.GetBoneName(Index) != BLWalk::NameOf(Bone)) { --Bone; }
		Piece.Bones.Add(Bone); // INDEX_NONE is -1
		Piece.Rest.Add(Bone < 0 ? Modelled[Index] : FTransform(Modelled[Index].GetRotation(), FVector::ZeroVector, Modelled[Index].GetScale3D()));
		if (Bone >= 0) { Where[Bone] = Modelled[Index].GetLocation(); ++Found; }
	}
	if (Found != BLWalk::NumBones) { UE_LOG(LogTemp, Warning, TEXT("BOTLOG soldier %s has %d of %d bones: an old model?"), GMen[Piece.Look], Found, static_cast<int32>(BLWalk::NumBones)); }
	return Found == BLWalk::NumBones;
}

bool UBLBody::Assemble(TArray<FPiece> InPieces)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Joints.IsEmpty() || !BLWalk::Ready()) { return false; }
	Kit = InPieces[0].Look;
	Uniform = InPieces[0].Uniform;
	FVector Others[BLWalk::NumBones];
	for (int32 Index = 0; Index < InPieces.Num(); ++Index) { if (!Measure(InPieces[Index], Index == 0 ? Home : Others)) { return false; } }
	Pieces = MoveTemp(InPieces);
	for (const bool bLeft : { false, true }) { Palm[bLeft] = MiddleOfPalm(Home, bLeft); }
	for (int32 Bone = 0; Bone < static_cast<int32>(EBLBone::Num); ++Bone)
	{
		const int32 Parent = ParentOf(Bone);
		USceneComponent* Made = NewObject<USceneComponent>(Owner);
		Made->SetMobility(EComponentMobility::Movable);
		Made->SetupAttachment(Parent == INDEX_NONE ? static_cast<USceneComponent*>(this) : Joints[Parent].Get());
		Made->SetRelativeLocation((GSits[Bone] < 0 ? Palm[0] : Home[GSits[Bone]]) - (Parent == INDEX_NONE ? FVector::ZeroVector : Home[GSits[Parent]]));
		Made->RegisterComponent();
		Joints.Add(Made);
	}
	for (int32 Bone = 0; Bone < BLWalk::NumBones; ++Bone)
	{
		const FCarry Carry = Carrier(Bone);
		Hangs[0][Bone] = FTransform(Home[Bone] - Home[GSits[static_cast<int32>(Carry.By)]]);
		Hangs[1][Bone] = FTransform(Home[Bone] - Home[GSits[static_cast<int32>(Carry.Next)]]);
	}
	{
		BLWalk::FPose Standing;
		BLWalk::Blend(BLWalk::FMood(), 0.f, Standing);
		Wrist = FQuat(Standing.Turn[BLWalk::HandR] * BLWalk::Modelled(Kit == 1, BLWalk::HandR)).Inverse(); // he aims straight ahead there
	}
	for (const FPiece& Piece : Pieces)
	{
		UPoseableMeshComponent* Man = NewObject<UPoseableMeshComponent>(Owner);
		Man->SetMobility(EComponentMobility::Movable);
		Man->SetupAttachment(this);
		Man->SetSkinnedAssetAndUpdate(BLLook::FindMan(GMen[Piece.Look]));
		Man->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Man->SetGenerateOverlapEvents(false);
		Man->SetCanEverAffectNavigation(false);
		Man->bAffectDynamicIndirectLighting = false;
		Man->PrimaryComponentTick.bStartWithTickEnabled = false; // Show() says when
		Man->BoundsScale = 1.4f; // arms and coat swing further than the pose he was modelled in
		if (Piece.bHidden) { Man->SetHiddenInGame(true); }
		Man->RegisterComponent();
		Men.Add(Man);
	}
	if (Kit == 2)
	{
		UChaosClothAssetBase* Cloth = LoadObject<UChaosClothAssetBase>(nullptr, TEXT("/Game/Cloth/CA_CoatSkirt.CA_CoatSkirt"), nullptr, LOAD_Quiet | LOAD_NoWarn);
		USkeletalMesh* Stiff = Cloth ? nullptr : BLLook::FindMan(TEXT("CoatSkirt"));
		if (Cloth)
		{
			UChaosClothComponent* Moving = NewObject<UChaosClothComponent>(Owner);
			Moving->SetAsset(Cloth);
			Skirt = Moving;
		}
		else if (Stiff)
		{
			USkeletalMeshComponent* Following = NewObject<USkeletalMeshComponent>(Owner);
			Following->SetSkeletalMeshAsset(Stiff);
			Skirt = Following;
		}
		static bool bCoatSaid = false;
		if (!bCoatSaid) { bCoatSaid = true; UE_LOG(LogTemp, Display, TEXT("BOTLOG coat: %s"), Cloth ? TEXT("cloth") : Stiff ? TEXT("stiff, run Tools\\frames cloth") : TEXT("none")); }
		if (Skirt)
		{
			UPoseableMeshComponent* Hanger = Men.Last(); // the whole man, hidden or not
			Skirt->SetMobility(EComponentMobility::Movable);
			Skirt->SetupAttachment(Hanger);
			Skirt->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Skirt->SetGenerateOverlapEvents(false);
			Skirt->SetCanEverAffectNavigation(false);
			Skirt->bAffectDynamicIndirectLighting = false;
			Skirt->SetLeaderPoseComponent(Hanger);
			Skirt->RegisterComponent();
		}
	}
	static bool bSaid = false;
	if (!bSaid) { bSaid = true; UE_LOG(LogTemp, Display, TEXT("BOTLOG soldier %s: %d bones, %d simpler copies"), GMen[Kit], Pieces[0].Bones.Num(), Men[0]->GetNumLODs() - 1); }
	Carry(Carried(Kit));
	Wear(Uniform);
	Show();
	return true;
}

void UBLBody::Show()
{
	if (Men.IsEmpty()) { return; }
	const FTransform Here(GetComponentQuat(), Joint(EBLBone::Hips)->GetComponentLocation() - GetComponentQuat().RotateVector(Home[BLWalk::Pelvis])); // goes along with a body that flies
	FTransform Carry[static_cast<int32>(EBLBone::Num)];
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) { Carry[Bone] = Joints[Bone]->GetComponentTransform().GetRelativeTransform(Here); }
	FTransform All[BLWalk::NumBones];
	for (int32 Bone = 0; Bone < BLWalk::NumBones; ++Bone)
	{
		const FCarry By = Carrier(Bone);
		All[Bone] = Hangs[0][Bone] * Carry[static_cast<int32>(By.By)];
		if (By.Share > 0.f) { const FTransform Above = Hangs[1][Bone] * Carry[static_cast<int32>(By.Next)]; All[Bone].BlendWith(Above, By.Share); }
	}
	for (int32 Which = 0; Which < Men.Num(); ++Which)
	{
		UPoseableMeshComponent* Man = Men[Which];
		const FPiece& Piece = Pieces[Which];
		if (Man->BoneSpaceTransforms.Num() != Piece.Bones.Num()) { continue; }
		Man->SetWorldTransform(Here);
		const bool bOther = (Piece.Look == 1) != (Kit == 1); // Quinn's arms on Manny, or the other way round
		const FReferenceSkeleton& Skeleton = Man->GetSkinnedAsset()->GetRefSkeleton();
		TArray<FTransform, TInlineAllocator<80>> Now;
		for (int32 Index = 0; Index < Piece.Bones.Num(); ++Index)
		{
			const int32 Parent = Skeleton.GetParentIndex(Index), Bone = Piece.Bones[Index];
			if (Bone < 0) { Now.Add(Piece.Rest[Index]); }
			else
			{
				FTransform At = All[Bone];
				if (bOther) { At.SetRotation(At.GetRotation() * FQuat(BLWalk::Modelled(Kit == 1, Bone).Inverse() * BLWalk::Modelled(Piece.Look == 1, Bone))); }
				if (!Shows(Piece.Parts, Bone)) { At.SetScale3D(FVector(0.001)); }
				Now.Add(Piece.Rest[Index] * At);
			}
			Man->BoneSpaceTransforms[Index] = Parent == INDEX_NONE ? Now[Index] : Now[Index].GetRelativeTransform(Now[Parent]);
		}
		Man->RefreshBoneTransforms();
	}
}

void UBLBody::Wear(const FBLUniform& InUniform)
{
	Uniform = InUniform;
	if (Pieces.Num() == 1) { Pieces[0].Uniform = InUniform; }
	Paints.Reset();
	for (int32 Which = 0; Which < Men.Num(); ++Which)
	{
		UMaterialInstanceDynamic* Mat = BLLook::PaintMan(Men[Which], GMen[Pieces[Which].Look], Pieces[Which].Uniform);
		if (!Mat) { continue; }
		Paints.Add(Mat);
		if (Skirt && Which == 0) { Skirt->SetMaterial(0, Mat); }
	}
	if (Gun)
	{
		FBLUniform Dark = Uniform;
		Dark.Glow = Uniform.Glow * 0.5f;
		if (UMaterialInstanceDynamic* Mat = BLLook::PaintMan(Gun, *Gun->GetStaticMesh()->GetName().RightChop(3), Dark)) { Paints.Add(Mat); }
	}
}

void UBLBody::Reach(TStaticArray<FTransform, BLWalk::NumBones>& All, const FTransform& Grip, double Much) const
{
	using namespace BLWalk;
	const FBLGunFit& Fit = GGunFits[GunKind];
	const FQuat Hand = All[HandL].GetRotation();
	const FVector Wanted = Grip.TransformPositionNoScale(FVector(Fit.GripX, 0.0, Fit.Under - 1.0) - GHold) - Hand.RotateVector(Palm[1] - Home[HandL]);
	const FVector Shoulder = All[UpperL].GetLocation(), Elbow = All[LowerL].GetLocation(), Was = All[HandL].GetLocation(), Goal = FMath::Lerp(Was, Wanted, Much);
	const double Upper = FVector::Dist(Shoulder, Elbow), Lower = FVector::Dist(Elbow, Was);
	const FVector Way = (Goal - Shoulder).GetSafeNormal();
	const double Far = FMath::Clamp(FVector::Dist(Goal, Shoulder), FMath::Abs(Upper - Lower) + 3.0, (Upper + Lower) * 0.995);
	FVector Bend = FVector::VectorPlaneProject(Elbow - Shoulder, Way).GetSafeNormal();
	if (Bend.IsNearlyZero()) { Bend = FVector(0, -0.5, -0.85); }
	const double Cos = FMath::Clamp((Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Upper * Far), -1.0, 1.0);
	const FVector Bent = Shoulder + Way * (Upper * Cos) + Bend * (Upper * FMath::Sqrt(1.0 - Cos * Cos)), There = Shoulder + Way * Far;
	All[UpperL].SetRotation(FQuat::FindBetweenVectors(Elbow - Shoulder, Bent - Shoulder) * All[UpperL].GetRotation());
	All[LowerL] = FTransform(FQuat::FindBetweenVectors(Was - Elbow, There - Bent) * All[LowerL].GetRotation(), Bent);
	const FVector Moved = There - Was;
	for (int32 Bone = HandL; Bone < ClavR; ++Bone) { All[Bone].AddToTranslation(Moved); }
}

void UBLBody::Pose(const FBLStance& S)
{
	using namespace BLWalk;
	if (Joints.IsEmpty()) { return; }
	ON_SCOPE_EXIT { Show(); };
	const double Clock = GetWorld()->GetTimeSeconds();
	const bool bFresh = Clock - PosedAt > 0.4; // was out of sight: nothing to go on from
	const float DeltaSeconds = bFresh ? 0.f : FMath::Min(static_cast<float>(Clock - PosedAt), 0.1f);
	PosedAt = Clock;
	if (bFresh) { Knees = BLSmooth::FSpring(); Low = S.Crouch; Seat = S.Sit; for (BLSmooth::FJoint& One : Joined) { One = BLSmooth::FJoint(); } for (FStand& One : Stands) { One = FStand(); } }
	Swing(DeltaSeconds);
	if (bWasAir && !S.bAir && LastUp < -1.5f) { Knees.Speed += BLSmooth::FSpring::Kick(FMath::Clamp(-LastUp * 3.2f, 5.f, 32.f)); } // the knees take the landing
	bWasAir = S.bAir;
	LastUp = S.bAir ? S.Up : 0.f;
	Knees.Step(DeltaSeconds);
	Low += (S.Crouch - Low) * (1.f - FMath::Exp(-DeltaSeconds * 10.f));
	Seat += (S.Sit - Seat) * (1.f - FMath::Exp(-DeltaSeconds * 10.f));
	GunUp += (FMath::Max(S.Ready, S.bGround && S.Crouch < 0.5f ? GunRoom(S.Aim) : 0.f) - GunUp) * (1.f - FMath::Exp(-DeltaSeconds * 12.f));
	Turned += (S.Look - Turned) * (1.f - FMath::Exp(-DeltaSeconds * 9.f));
	const float Stood = static_cast<float>(GetWorld()->GetTimeSeconds() - RoseAt) / BLFall::RiseTime; // 0 on the floor, 1 on his feet
	const bool bRising = IsRising();
	Duck = bRising ? BLFall::Duck * (1.0 - BLFall::Smooth(0.45f, 1.f, Stood)) : 0.0;
	Advance(Mood, S.Speed, S.Way, FMath::Clamp(S.Stride - Walked, 0.f, 1.5f), S.bAir, S.Up, DeltaSeconds);
	Walked = S.Stride;
	FPose Now;
	Blend(Mood, S.Time, Now);
	if (S.Reload >= 0.f) { LoadPart = S.Reload; }
	Loading += ((S.Reload >= 0.f && S.Reload < 0.93f ? 1.f : 0.f) - Loading) * (1.f - FMath::Exp(-DeltaSeconds * 12.f));
	FPose Hands;
	if (Loading > 0.01f && Act(EAct::Reload, LoadPart, Hands)) { for (int32 Bone = ClavL; Bone < ThighL; ++Bone) { Now.Turn[Bone] = FQuat4f::Slerp(Now.Turn[Bone], Hands.Turn[Bone], Loading); } }

	// From the animation's turns to where every bone is, seen from between his feet
	const double Lean = Duck * 0.012 + Jolt.X + S.Tilt.X, Side = Jolt.Y + S.Tilt.Y; // gets up with his chest forward
	const double Bow = Low * 0.34 * (1.0 - 1.35 * Seat) + Knees.Place * 0.011; // crouched or landing: the back bends, gun and eyes stay level
	TStaticArray<FTransform, NumBones> All;
	for (int32 Bone = 0; Bone < NumBones; ++Bone)
	{
		FQuat Turn(Now.Turn[Bone] * Modelled(Kit == 1, Bone));
		const double Share = Bone == Spine2 ? 0.25 : Bone == Spine3 ? 0.5 : Bone == Spine4 ? 0.75 : Bone >= Spine5 && Bone < ThighL ? 1.0 : 0.0; // the back bends, arms and head go along
		if (Share > 0.0)
		{
			const double Head01 = Bone >= Neck1 && Bone <= Head ? 0.3 : 1.0; // his eyes stay on you
			Turn = FQuat(FVector::RightVector, Share * (Lean - S.Aim) * Head01) * FQuat(FVector::ForwardVector, -Share * Side * Head01) * Turn;
			if (Bone < ClavL && Bone < Neck1) { Turn = FQuat(FVector::RightVector, Share * Bow) * Turn; }
			else if (Bone <= Head && Bone >= Neck1) { Turn = FQuat(FVector::UpVector, Turned * (Bone == Neck1 ? 0.3 : Bone == Neck2 ? 0.6 : 1.0)) * Turn; }
			else if (GunUp > 0.005f && ((Bone >= UpperL && Bone < ClavR) || Bone >= UpperR)) { Turn = FQuat(FVector::RightVector, GunUp * (Bone == UpperL || Bone == UpperR ? 1.05 : -0.80)) * Turn; } // elbows down, muzzle up: the gun comes close to his chest
		}
		const int32 Parent = BLWalk::ParentOf(Bone);
		const FVector At = Parent == INDEX_NONE ? Home[Pelvis] + FVector(Now.Hips) * (Home[Pelvis].Z / 95.9) : All[Parent].GetLocation() + All[Parent].GetRotation().RotateVector(Home[Bone] - Home[Parent]);
		All[Bone] = FTransform(Turn, At);
	}
	const FQuat Hand = All[HandR].GetRotation();
	const FTransform Grip(Hand * Wrist, All[HandR].GetLocation() + Hand.RotateVector(Palm[0] - Home[HandR]));
	if (Gun && Loading < 0.995f) { Reach(All, Grip, 1.0 - Loading); }
	const auto Place = [&](int32 Bone) { return GSits[Bone] < 0 ? Grip : All[GSits[Bone]]; };
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone)
	{
		const int32 Parent = ParentOf(Bone);
		const FTransform Mine = Parent == INDEX_NONE ? Place(Bone) : Place(Bone).GetRelativeTransform(Place(Parent));
		const FQuat Want = Mine.GetRotation();
		float Turn[4] = { static_cast<float>(Want.X), static_cast<float>(Want.Y), static_cast<float>(Want.Z), static_cast<float>(Want.W) };
		Joined[Bone].Follow(Turn, DeltaSeconds);
		Joints[Bone]->SetRelativeLocationAndRotation(Mine.GetLocation(), FQuat(Turn[0], Turn[1], Turn[2], Turn[3]));
	}
	for (int32 Bone = 0; Bone < NumBones; ++Bone)
	{
		const FCarry Carry = Carrier(Bone);
		Hangs[0][Bone] = All[Bone].GetRelativeTransform(Place(static_cast<int32>(Carry.By)));
		if (Carry.Share > 0.f) { Hangs[1][Bone] = All[Bone].GetRelativeTransform(Place(static_cast<int32>(Carry.Next))); }
	}
	Plant(DeltaSeconds, S, Duck + Low * 40.0 + Seat * 34.0 + Knees.Place);
	if (!bRising) { return; }
	TArray<FTransform, TInlineAllocator<16>> Goal;
	for (const USceneComponent* One : Joints) { Goal.Add(One->GetComponentTransform()); }
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) // legs under him first, then the chest, head and arms
	{
		const bool bLow = Bone == 0 || (Bone >= static_cast<int32>(EBLBone::LegR) && Bone <= static_cast<int32>(EBLBone::FootL));
		const float Alpha = bLow ? BLFall::Smooth(0.f, 0.6f, Stood) : BLFall::Smooth(0.1f, 0.8f, Stood);
		if (Bone == 0) { Joints[Bone]->SetWorldLocation(FMath::Lerp(Lain[Bone].GetLocation(), Goal[Bone].GetLocation(), Alpha)); }
		else { Joints[Bone]->SetRelativeLocation(FMath::Lerp(LainOn[Bone], Joints[Bone]->GetRelativeLocation(), Alpha)); }
		Joints[Bone]->SetWorldRotation(FQuat::Slerp(Lain[Bone].GetRotation(), Goal[Bone].GetRotation(), Alpha));
	}
	const float Hanging = BLFall::Smooth(0.f, 0.6f, Stood); // collarbones, spine and fingers too
	for (int32 Part = 0; Part < 2; ++Part) { for (int32 Bone = 0; Bone < NumBones; ++Bone) { Hangs[Part][Bone].Blend(LainHangs[Part][Bone], FTransform(Hangs[Part][Bone]), Hanging); } }
}

void UBLBody::RiseFrom(const UBLBody* Lying)
{
	if (!Lying || Joints.Num() != Lying->Joints.Num()) { return; }
	Lain.Reset();
	LainOn.Reset();
	for (int32 Bone = 0; Bone < Lying->Joints.Num(); ++Bone)
	{
		Lain.Add(Lying->Joints[Bone]->GetComponentTransform());
		const int32 Parent = ParentOf(Bone);
		LainOn.Add(Parent == INDEX_NONE ? FVector::ZeroVector : Lain[Bone].GetRelativeTransform(Lain[Parent]).GetLocation());
	}
	FMemory::Memcpy(LainHangs, Lying->Hangs, sizeof(Hangs));
	PosedAt = -100.0;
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
	const int32 Steps = FMath::Max(1, FMath::CeilToInt32(DeltaSeconds / 0.02f)); // calm at any frame rate
	for (int32 Index = 0; Index < Steps; ++Index)
	{
		JoltSpeed += (Jolt * -150.0 - JoltSpeed * 15.0) * (DeltaSeconds / Steps);
		Jolt = (Jolt + JoltSpeed * (DeltaSeconds / Steps)).GetClampedToMaxSize(0.6);
	}
}

float UBLBody::GunRoom(float Aim) const
{
	const FVector Chest = GetComponentLocation() + FVector(0, 0, 134.0), Way = GetForwardVector() * FMath::Cos(Aim) + FVector(0, 0, FMath::Sin(Aim));
	FHitResult Wall;
	if (!GetWorld()->LineTraceSingleByObjectType(Wall, Chest, Chest + Way * 98.0, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLGunRoom), false, GetOwner()))) { return 0.f; }
	return FMath::Clamp(static_cast<float>(98.0 - Wall.Distance) / 34.f, 0.f, 1.f);
}

void UBLBody::Plant(float DeltaSeconds, const FBLStance& Stance, double Down)
{
	static const EBLBone Legs[2][3] = { { EBLBone::LegR, EBLBone::ShinR, EBLBone::FootR }, { EBLBone::LegL, EBLBone::ShinL, EBLBone::FootL } };
	const FVector Up = FVector::UpVector, Base = GetComponentLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLFeet), false, GetOwner());
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const double Yaw = GetComponentRotation().Yaw;
	const bool bGround = Stance.bGround, bStill = bGround && !Stance.bAir && Stance.Speed < 0.25f && !IsRising();
	bool bBusy = Down > 0.05;
	for (int32 Side = 0; Side < 2; ++Side)
	{
		FStand& Stand = Stands[Side];
		const FVector Foot = Joint(Legs[Side][2])->GetComponentLocation();

		// Standing, the feet stay where they are while he turns, and step after him one at a time
		double Lift = 0.0;
		if (bStill)
		{
			if (!Stand.bOn || FVector::Dist2D(Foot, Stand.At) > 70.0) { Stand.bOn = true; Stand.At = Foot + Stand.Off; Stand.Yaw = Yaw + Stand.OffYaw; Stand.Step = 1.f; }
			const double Far = FVector::Dist2D(Foot, Stand.At), Twist = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, Stand.Yaw));
			if (Stand.Step >= 1.f && Stands[1 - Side].Step >= 1.f && (Far > 13.0 || Twist > 28.0)) { Stand.Step = 0.f; Stand.From = Stand.At; Stand.FromYaw = Stand.Yaw; }
			if (Stand.Step < 1.f)
			{
				Stand.Step = FMath::Min(1.f, Stand.Step + DeltaSeconds / 0.24f);
				const double Part = FMath::SmoothStep(0.0, 1.0, static_cast<double>(Stand.Step));
				Stand.At = FMath::Lerp(Stand.From, Foot, Part);
				Stand.Yaw = Stand.FromYaw + FMath::FindDeltaAngleDegrees(Stand.FromYaw, Yaw) * Part;
				Lift = FMath::Sin(Stand.Step * UE_DOUBLE_PI) * 7.0;
			}
			Stand.Off = FVector(Stand.At.X - Foot.X, Stand.At.Y - Foot.Y, 0.0);
			Stand.OffYaw = FMath::FindDeltaAngleDegrees(Yaw, Stand.Yaw);
		}
		else
		{
			Stand.bOn = false;
			Stand.Step = 1.f;
			const double Keep = FMath::Exp(-DeltaSeconds * 12.0);
			Stand.Off *= Keep;
			Stand.OffYaw *= Keep;
		}

		// No toes in the wall
		FVector Push = FVector::ZeroVector;
		const FVector Place = Foot + Stand.Off;
		if (bGround)
		{
			const FVector From(Base.X, Base.Y, Foot.Z + 12.0), Toes = FVector(Place.X, Place.Y, Foot.Z + 12.0) + Joint(Legs[Side][2])->GetForwardVector().GetSafeNormal2D() * 17.0;
			FHitResult Wall;
			if (GetWorld()->LineTraceSingleByObjectType(Wall, From, Toes, Solid, Params) && !Wall.bStartPenetrating && FMath::Abs(Wall.ImpactNormal.Z) < 0.3)
			{
				Push = Wall.ImpactNormal * (FVector::DotProduct(Wall.ImpactPoint - Toes, Wall.ImpactNormal) + 1.5);
			}
		}
		Stand.Wall = FMath::VInterpTo(Stand.Wall, Push.GetClampedToMaxSize(45.0), DeltaSeconds, 18.f);

		double Want = 0.0;
		FVector Slant = Up;
		if (bGround)
		{
			const FVector Here = Place + Stand.Wall;
			FHitResult Floor;
			if (GetWorld()->LineTraceSingleByObjectType(Floor, FVector(Here.X, Here.Y, Base.Z + 50.0), FVector(Here.X, Here.Y, Base.Z - 36.0), Solid, Params)
				&& !Floor.bStartPenetrating && Floor.ImpactNormal.Z > 0.6)
			{
				Want = Floor.ImpactPoint.Z - Base.Z;
				Slant = Floor.ImpactNormal;
			}
		}
		Rise[Side] = FMath::FInterpTo(Rise[Side], Want, static_cast<double>(DeltaSeconds), 16.0);
		Slope[Side] = FMath::VInterpTo(Slope[Side], Slant, DeltaSeconds, 14.f).GetSafeNormal();
		Lifts[Side] = Lift;
		bBusy |= Lift > 0.0 || Stand.Off.SizeSquared2D() > 0.2 || Stand.Wall.SizeSquared() > 0.2 || FMath::Abs(Stand.OffYaw) > 0.5;
	}
	Sink = FMath::FInterpTo(Sink, FMath::Min3(0.0, Rise[0], Rise[1]), static_cast<double>(DeltaSeconds), 12.0);
	if (!bBusy && FMath::Abs(Rise[0]) + FMath::Abs(Rise[1]) < 0.4 && Slope[0].Z + Slope[1].Z > 1.9995) { return; } // level floor: the walk is right as it is

	FVector Ankle[2];
	for (int32 Side = 0; Side < 2; ++Side) { Ankle[Side] = Joint(Legs[Side][2])->GetComponentLocation() + Up * (Rise[Side] + Lifts[Side]) + Stands[Side].Off + Stands[Side].Wall + GetForwardVector() * (Seat * (Side ? 46.0 : 36.0)); }
	Joint(EBLBone::Hips)->AddRelativeLocation(FVector(-FMath::Min(Down, 44.0) * 0.16, 0.0, Sink - FMath::Min(Down, 52.0 + 24.0 * Seat))); // his seat goes back as it goes down
	for (int32 Side = 0; Side < 2; ++Side)
	{
		USceneComponent *Thigh = Joint(Legs[Side][0]), *Shin = Joint(Legs[Side][1]), *Sole = Joint(Legs[Side][2]);
		const FQuat Flat = Sole->GetComponentQuat();
		const FVector Hip = Thigh->GetComponentLocation(), Knee = Shin->GetComponentLocation();
		const double Upper = FVector::Dist(Hip, Knee), Lower = FVector::Dist(Knee, Sole->GetComponentLocation());
		const FVector Way = (Ankle[Side] - Hip).GetSafeNormal();
		const double Far = FMath::Clamp(FVector::Dist(Ankle[Side], Hip), FMath::Abs(Upper - Lower) + 4.0, (Upper + Lower) * 0.998);
		const FVector Ahead = FVector::VectorPlaneProject(GetForwardVector(), Way).GetSafeNormal();
		FVector Bend = FVector::VectorPlaneProject(Knee - Hip, Way).GetSafeNormal(); // the knee keeps pointing where the walk had it
		if (Bend.IsNearlyZero() || FVector::DotProduct(Bend, GetForwardVector()) < 0.0) { Bend = Ahead; }
		Bend = FMath::Lerp(Bend, Ahead, FMath::Clamp(Down / 30.0, 0.0, 0.7)).GetSafeNormal(); // a deep bend goes forwards
		const double Cos = FMath::Clamp((Upper * Upper + Far * Far - Lower * Lower) / (2.0 * Upper * Far), -1.0, 1.0);
		const FVector Bent = Hip + Way * (Upper * Cos) + Bend * (Upper * FMath::Sqrt(1.0 - Cos * Cos));
		Thigh->SetWorldRotation(FQuat::FindBetweenVectors(Knee - Hip, Bent - Hip) * Thigh->GetComponentQuat());
		const FVector Now = Shin->GetComponentLocation();
		Shin->SetWorldRotation(FQuat::FindBetweenVectors(Sole->GetComponentLocation() - Now, Hip + Way * Far - Now) * Shin->GetComponentQuat());
		Sole->SetWorldRotation(FQuat::FindBetweenNormals(Up, Slope[Side]) * FQuat(Up, FMath::DegreesToRadians(Stands[Side].OffYaw)) * Flat);
	}
}

void UBLBody::CopyPose(const UBLBody* Other)
{
	if (!Other || Joints.Num() != Other->Joints.Num()) { return; }
	SetWorldTransform(Other->GetComponentTransform());
	for (int32 Bone = 0; Bone < Joints.Num(); ++Bone) { Joints[Bone]->SetRelativeTransform(Other->Joints[Bone]->GetRelativeTransform()); }
	FMemory::Memcpy(Hangs, Other->Hangs, sizeof(Hangs));
	Show();
}

void UBLBody::SetGone(float Value)
{
	if (FMath::IsNearlyEqual(Value, Gone, 0.004f) && (Value > 0.f) == (Gone > 0.f)) { return; }
	Gone = Value;
	for (UMaterialInstanceDynamic* Mat : Paints) { Mat->SetScalarParameterValue(TEXT("Gone"), Gone); }
}
