#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"
#include "GameFramework/Actor.h"
#include "BLBullets.generated.h"

/** One bullet as it leaves the barrel. */
struct FBLShot
{
	TWeakObjectPtr<AActor> By;
	FVector From = FVector::ZeroVector; // where it starts: the eye for the player, so it goes where he aims
	FVector Tip = FVector::ZeroVector;  // where it seems to start
	FVector Way = FVector::ForwardVector;
	BLWeapons::FStats Stats;
	BLWeapons::FFlight Flight;
	int32 Gun = 0;
	int32 Id = 0;                       // the pellets of one trigger pull share it
	float Damage = 0.f;                 // at the muzzle. 0: the table of the gun
	FLinearColor Color = FLinearColor(9.f, 4.2f, 1.2f);
};

/**
 * Every bullet in the air. Each one flies: air slows it, gravity pulls it down, a flat hit on something hard may send it on once.
 * One actor moves them all, so firing spawns nothing. Speed, drag and sight distance of each gun are in BLWeaponData.h (Flights).
 */
UCLASS()
class FRAMES_API ABLBullets : public AActor
{
	GENERATED_BODY()

public:
	ABLBullets();
	virtual void Tick(float DeltaSeconds) override;
	static void Fire(UWorld* World, const FBLShot& Shot);

private:
	struct FRound : FBLShot
	{
		FVector At = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		double Gone = 0.0;    // cm flown
		float Age = 0.f;
		float Keep = 1.f;     // share of the damage left after a bounce
		bool bBounced = false;
		int32 Side = 0;
		TArray<const AActor*, TInlineAllocator<4>> Passed; // everyone who has already ducked
	};

	static ABLBullets* Get(UWorld* World);
	/** False when the bullet is spent. */
	bool Fly(FRound& Round, float DeltaSeconds);
	bool Step(FRound& Round, float DeltaSeconds);
	void Land(FRound& Round, const FHitResult& Hit);
	void NearMiss(FRound& Round, const FVector& To);

	TArray<FRound> Rounds;
};
