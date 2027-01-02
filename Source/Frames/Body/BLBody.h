#pragma once

#include "CoreMinimal.h"
#include "BLLook.h"
#include "BLSmooth.h"
#include "BLWalk.h"
#include "BLWeaponData.h"
#include "Components/SceneComponent.h"
#include "BLBody.generated.h"

class UMaterialInstanceDynamic;
class UPoseableMeshComponent;

enum class EBLBone : uint8 { Hips, Chest, Head, ArmR, ForeR, ArmL, ForeL, LegR, ShinR, FootR, LegL, ShinL, FootL, Gun, Num };

/** What the walk needs to know. */
struct FBLStance
{
	float Speed = 0.f;  // m/s
	float Way = 0.f;    // direction of travel relative to the facing, radians
	float Stride = 0.f; // metres walked so far
	float Aim = 0.f;    // up or down, radians
	float Time = 0.f;
	bool bGround = false; // stands on real ground: plants the feet on it
	bool bAir = false;
	float Up = 0.f;        // m/s, for the way he flies and how hard he lands
	float Crouch = 0.f;    // 0 upright, 1 low
	float Sit = 0.f;       // 1 sits on the ground with his legs out, behind something very low
	float Ready = 0.f;     // 1 holds the gun up in front of his chest, as behind cover
	float Reload = -1.f;   // 0 to 1 while he puts in a new magazine
	float Look = 0.f;      // the head turns this far to the right, radians
	FVector2f Tilt = FVector2f::ZeroVector; // leans forwards and to the right, radians: into a start, against a stop
};

/**
 * The soldier: a person with machine parts on the body of Manny or Quinn (ArtSource/Blender/make_people.py). Fourteen joints carry him, which the
 * code and Jolt may turn; fingers, collarbones and spine hang on those. He walks by Epic's animations (BLWalk.h).
 * Put it between the feet, facing +X.
 */
UCLASS()
class FRAMES_API UBLBody : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Class 0 to 2 picks the silhouette. False when the models have not been imported. */
	bool Build(const FBLUniform& InUniform, int32 InKit);
	/** Puts on a suit made of pieces: head, chest, arms and legs from any of the three, each in its own colour. Takes off what he wears. */
	bool Dress(const BLWeapons::FOutfit& Suit, float Rim = 0.f); // Rim above 0: light on his edges, to be seen in the dark
	void Pose(const FBLStance& Stance);
	/** A blow from a bullet or a blast, in radians per second along the way it goes. The upper body gives and swings back. */
	void Hit(const FVector& Blow);
	/** Takes over the exact pose and place of another body. */
	void CopyPose(const UBLBody* Other);
	/** Another gun than the one his suit comes with, BLWeapons::EGun. */
	void Carry(int32 InGun);
	/** Takes everything off, so that Build() can dress him again. */
	void Strip();
	/** Stands up from where the other body lies: Pose() blends from there to the walk for a second. */
	void RiseFrom(const UBLBody* Lying);
	bool IsRising() const;
	/** Other colours on the same man. */
	void Wear(const FBLUniform& InUniform);
	/** Brings the skin to where the joints are now. Pose() and CopyPose() do it themselves. */
	void Show();
	/** 0 whole, 1 burnt away. */
	void SetGone(float Value);

	USceneComponent* Joint(EBLBone Bone) const { return Joints[static_cast<int32>(Bone)]; }
	const FBLUniform& GetUniform() const { return Uniform; }
	int32 GetKit() const { return Kit; }
	static int32 ParentOf(int32 Bone);
	/** Between wrist and knuckles, on the side where the fingers curl. Home: where the bones are as modelled. */
	static FVector MiddleOfPalm(const FVector* Home, bool bLeft);
	/** The grip, seen from a gun's own origin. */
	static const FVector& GripAt();

private:
	/** One of the models, of which only some parts show: the bones of the others are shrunk to nothing inside the body. */
	struct FPiece
	{
		int32 Look = 0;
		uint32 Parts = 0; // a bit for each of BLWeapons::EBody
		bool bHidden = false; // only there for the coat's tails to hang on
		FBLUniform Uniform;
		TArray<FTransform> Rest; // each of the mesh's bones as modelled, turned only, or whole when it is none of ours
		TArray<int32> Bones;     // BLWalk's number for each of the mesh's bones, or none
	};
	bool Assemble(TArray<FPiece> InPieces);
	/** Reads the skeleton of a piece; where its bones are goes to Where. */
	static bool Measure(FPiece& Piece, FVector* Where);
	/** The left hand goes to the fore-end, whatever gun it is. */
	void Reach(TStaticArray<FTransform, BLWalk::NumBones>& All, const FTransform& Grip, double Much) const;
	void Swing(float DeltaSeconds);
	/** Inverse kinematics: finds the ground under each foot, keeps the foot out of walls and where it stands while he stands, bends hip and knee to reach it, tilts the sole. */
	void Plant(float DeltaSeconds, const FBLStance& Stance, double Low);
	/** How far the gun has to come up so that it does not go through the wall in front of him. */
	float GunRoom(float Aim) const;

	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TArray<TObjectPtr<UPoseableMeshComponent>> Men; // one for each piece
	TArray<FPiece> Pieces;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Gun;
	int32 GunKind = 0;
	UPROPERTY() TObjectPtr<class USkinnedMeshComponent> Skirt; // the long coat's lower half: cloth (Tools/make_cloth.py), or stiff without it
	FVector Home[BLWalk::NumBones];      // where they are as modelled
	FTransform Hangs[2][BLWalk::NumBones]; // how they sit on the joint that carries them, and on the next one for spine and neck
	FVector Palm[2];                     // right and left, as modelled
	FQuat Wrist = FQuat::Identity;       // from the right hand's turn to the gun's
	BLWalk::FMood Mood;
	float Walked = 0.f;
	FBLUniform Uniform;
	int32 Kit = 0;
	float Gone = 0.f;

	FVector Jolt = FVector::ZeroVector, JoltSpeed = FVector::ZeroVector; // relative to the facing: X forwards, Y right
	double Lifts[2] = {};
	double Rise[2] = {};     // ground under the right and left foot, against the floor he stands on
	FVector Slope[2] = { FVector::UpVector, FVector::UpVector };
	TArray<FTransform> Lain; // the joints as they lay on the floor
	TArray<FVector> LainOn;  // and where each sat on its parent
	FTransform LainHangs[2][BLWalk::NumBones];
	BLSmooth::FJoint Joined[static_cast<int32>(EBLBone::Num)]; // no joint jumps, whatever happens to him
	BLSmooth::FSpring Knees; // cm the hips go down after a landing
	double PosedAt = -100.0;
	float LastUp = 0.f, Low = 0.f, Seat = 0.f, GunUp = 0.f, Turned = 0.f, Loading = 0.f, LoadPart = 0.f;
	bool bWasAir = false;
	struct FStand { FVector At = FVector::ZeroVector, From = FVector::ZeroVector, Off = FVector::ZeroVector, Wall = FVector::ZeroVector; double Yaw = 0.0, FromYaw = 0.0, OffYaw = 0.0; float Step = 1.f; bool bOn = false; };
	FStand Stands[2]; // right and left: where a foot stands in the world, and how it gets to the next place
	double RoseAt = -100.0, Duck = 0.0;
	double Sink = 0.0;       // the hips come down until the lower foot reaches
};
