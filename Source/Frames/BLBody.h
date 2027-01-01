#pragma once

#include "CoreMinimal.h"
#include "BLLook.h"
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
};

/**
 * The soldier: a person with machine parts (ArtSource/Blender/make_humans.py) on fourteen joints, moved by code. No animation assets.
 * Put it between the feet, facing +X.
 */
UCLASS()
class FRAMES_API UBLBody : public USceneComponent
{
	GENERATED_BODY()

public:
	/** Class 0 to 2 picks the silhouette. False when the models have not been imported. */
	bool Build(const FBLUniform& InUniform, int32 InKit);
	void Pose(const FBLStance& Stance);
	/** A blow from a bullet or a blast, in radians per second along the way it goes. The upper body gives and swings back. */
	void Hit(const FVector& Blow);
	/** Takes over the exact pose and place of another body. */
	void CopyPose(const UBLBody* Other);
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

private:
	void Turn(EBLBone Bone, double X, double Y, double Z);
	void Swing(float DeltaSeconds);
	/** Inverse kinematics: finds the ground under each foot, bends hip and knee to reach it, tilts the sole. */
	void Plant(float DeltaSeconds, bool bGround);

	UPROPERTY() TArray<TObjectPtr<USceneComponent>> Joints;
	UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Paints;
	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Man;
	UPROPERTY() TObjectPtr<class UStaticMeshComponent> Gun;
	TArray<FTransform> Rest;  // from each of the mesh's bones to our joint, as modelled
	TArray<int32> Bones;      // our joint for each of the mesh's bones, or none
	FBLUniform Uniform;
	int32 Kit = 0;
	float Gone = 0.f;

	FVector Jolt = FVector::ZeroVector, JoltSpeed = FVector::ZeroVector; // relative to the facing: X forwards, Y right
	double Rise[2] = {};     // ground under the right and left foot, against the floor he stands on
	FVector Slope[2] = { FVector::UpVector, FVector::UpVector };
	TArray<FTransform> Lain; // the joints as they lay on the floor
	double RoseAt = -100.0, Duck = 0.0;
	double Sink = 0.0;       // the hips come down until the lower foot reaches
};
