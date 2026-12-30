#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLRagdoll.generated.h"

class UBLBody;
class UBoxComponent;
class UPhysicsConstraintComponent;

/**
 * A soldier who has just fallen: the same plates on jointed boxes. The joints first hold the pose of the last step,
 * then give way within half a second. Lies there for a moment, burns away, is gone.
 */
UCLASS()
class FRAMES_API ABLRagdoll : public AActor
{
	GENERATED_BODY()

public:
	ABLRagdoll();
	virtual void Tick(float DeltaSeconds) override;

	/** Takes over From in its current pose. Push is a change of speed in cm/s and lands on the limb closest to HitAt. */
	static void Drop(UWorld* World, const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt);

private:
	bool Assemble(const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt);
	/** 1 the joints keep the pose, 0 they hang loose. */
	void Hold(float Strength);

	UPROPERTY() TObjectPtr<UBLBody> Body;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Boxes;
	UPROPERTY() TArray<TObjectPtr<UPhysicsConstraintComponent>> Links;
	int32 Struck = 1;
	float Age = 0.f;
	bool bAsh = false;
	bool bLoose = false;
};
