#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLRagdoll.generated.h"

class UBLBody;
class UBoxComponent;
class UBLJolt;

/**
 * A soldier who has just fallen: the same body on limbs that Jolt moves (BLJolt.h), with the joints of BLManShape.h.
 * They first hold the pose of the last step, then give way, and brace again while he flies (BLFall.h).
 * A dead one lies there for a moment, burns away, is gone. A living one (Soldier) pulls in his knees as he flies, keeps his gun,
 * passes on what hits him, and waits for the bot to stand up from here.
 */
UCLASS()
class FRAMES_API ABLRagdoll : public AActor
{
	GENERATED_BODY()

public:
	ABLRagdoll();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

	/** Takes over From in its current pose. Push is a change of speed in cm/s and lands on the limb closest to HitAt. */
	static ABLRagdoll* Drop(UWorld* World, const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt, AActor* Living = nullptr);
	/** Another blow while he lies there. */
	void Push(const FVector& Speed, const FVector& HitAt);
	/** A bullet into the limb that Part stands for. */
	void Shot(const UPrimitiveComponent* Part, const FVector& Speed, const FVector& At);
	/** He will not stand up again. */
	void Die() { Soldier = nullptr; AshFrom = Age; }
	bool MayRise() const;
	/** Has been falling or lying for so long that he has to get up whatever is under him. */
	bool MustRise() const { return Age > 9.f; }
	AActor* GetSoldier() const { return Soldier.Get(); }
	const UBLBody* GetBody() const { return Body; }
	FVector HipsAt() const;
	bool IsHead(const UPrimitiveComponent* Part) const;

private:
	bool Assemble(const UBLBody* From, const FVector& Velocity, const FVector& PushSpeed, const FVector& HitAt);
	/** An arm or a leg that reached through a wall as he was hit would throw him about: the whole man moves out of it first. */
	void ClearWalls(const AActor* Of);
	/** Brings the limbs to where Jolt has them. */
	void Follow();
	/** Knees in, chin down: what a man does who knows he is going to land. */
	void Tuck();

	UPROPERTY() TObjectPtr<UBLBody> Body;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Boxes; // for bullets to find
	UPROPERTY() TObjectPtr<UBLJolt> Jolt;
	int32 First = -1; // his hips' number over there
	TWeakObjectPtr<AActor> Soldier; // still alive
	float Age = 0.f, AshFrom = 0.f, Still = 0.f, Grip = -1.f;
	bool bAsh = false, bTucked = false, bGunFree = true;
};
