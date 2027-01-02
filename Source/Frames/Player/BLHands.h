#pragma once

#include "CoreMinimal.h"
#include "BLLook.h"
#include "BLWalk.h"
#include "Components/SceneComponent.h"
#include "BLHands.generated.h"

class UPoseableMeshComponent;

/**
 * What the player sees of himself: two arms on Epic's skeleton (ArtSource/Blender/make_people.py --hands --bones). Hang it on the camera.
 * The shoulders go with the eyes and the hands with the gun, so elbows bend by themselves whatever the gun does. While he reloads,
 * the left hand does what it does in Epic's rifle animation, seen from the gun.
 */
UCLASS()
class FRAMES_API UBLHands : public USceneComponent
{
	GENERATED_BODY()

public:
	/** False when the models or the animations are missing. */
	bool Build();
	bool IsBuilt() const { return Arm[0] != nullptr; }
	void Wear(const FBLUniform& OnRight, const FBLUniform& OnLeft);
	/** Where the left palm belongs, from the gun's own origin. */
	void Hold(const FVector& InLeft) { Left = InLeft; }
	enum class EMagazine : uint8 { InGun, InHand, Away };
	/** Where the magazine is at this moment of the reload; in the hand, OutMoved is how far it went from its place in the gun. */
	EMagazine Magazine(float Reload, FTransform& OutMoved) const;
	/** The left hand goes to this place on a wall instead of the gun: both seen from the camera. bOn false: back to the gun. */
	void Cling(bool bOn, const FVector& Point, const FVector& Normal, const FVector& Up) { bClings = bOn; if (bOn) { WallPoint = Point; WallOut = Normal; WallUp = Up; } }
	/** Gun: where its origin is, seen from the camera. Reload 0 to 1, or -1. */
	void Pose(const FTransform& Gun, float Reload, float DeltaSeconds);

private:
	/** From turns to places, for the bones of both arms, standing at the origin. */
	/** The left hand at one moment of the reload, seen from the gun's origin. */
	FTransform LeftAt(float Reload) const;
	void Stand(const BLWalk::FPose& Pose, TStaticArray<FTransform, BLWalk::NumBones>& All, FTransform& Grip) const;

	UPROPERTY() TObjectPtr<UPoseableMeshComponent> Arm[2]; // right and left
	TArray<FTransform> Rest[2];
	TArray<int32> Bones[2];
	FVector Home[BLWalk::NumBones];
	FVector Palm[2];
	FQuat Wrist = FQuat::Identity;
	TStaticArray<FTransform, BLWalk::NumBones> Calm; // the pose of a man who aims
	FTransform CalmGrip;
	FVector Left = FVector(20, 0, -2);
	float Busy = 0.f; // how much of the reload animation shows
	float Part = 0.f;
	bool bClings = false;
	float Clings = 0.f;
	FVector WallPoint = FVector::ZeroVector, WallOut = FVector::ForwardVector, WallUp = FVector::UpVector;
};
