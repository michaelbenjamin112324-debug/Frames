#pragma once

#include "CoreMinimal.h"
#include "../../FramesPhysics/BLPhysics.h"
#include "Subsystems/WorldSubsystem.h"
#include "BLJolt.generated.h"

class ACharacter;

/**
 * The Jolt world next to Unreal's: the arena's blocks, everyone who walks, and all that is loose in it (bodies, canisters).
 * Walking, wall runs and grapples stay with UBLMovementComponent. Here they push things.
 */
UCLASS()
class FRAMES_API UBLJolt : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	static UBLJolt* Get(const UWorld* World) { return World ? World->GetSubsystem<UBLJolt>() : nullptr; }
	FBLPhysics& Things() { return *Physics; }
	/** Throws everything loose away from At. */
	void Blast(const FVector& At, double Reach, double Speed);

	static FBLPlace Place(const FTransform& Where);
	static FTransform Where(const FBLPlace& Place) { return FTransform(FQuat(Place.Turn[0], Place.Turn[1], Place.Turn[2], Place.Turn[3]), FVector(Place.At[0], Place.At[1], Place.At[2])); }

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UBLJolt, STATGROUP_Tickables); }

private:
	void Gather();
	void Solid(class UPrimitiveComponent* Part, const FTransform& At);

	TUniquePtr<FBLPhysics> Physics;
	TMap<TWeakObjectPtr<ACharacter>, int32> Walkers;
	int32 Blocks = 0, Airy = 0;
	bool bGathered = false;
};
