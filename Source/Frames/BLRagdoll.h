#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLRagdoll.generated.h"

class UBLBody;
class UBoxComponent;
class UPhysicsConstraintComponent;

/**
 * A soldier who has just fallen: the same plates on jointed boxes. The joints first hold the pose of the last step, then give way,
 * and brace again while he flies (BLFall.h). A dead one lies there for a moment, burns away, is gone.
 * A living one (Soldier) keeps his gun, passes on what hits him, and waits for the bot to stand up from here.
 */
UCLASS()
class FRAMES_API ABLRagdoll : public AActor
{
	GENERATED_BODY()

public:
	ABLRagdoll();
	virtual void Tick(float DeltaSeconds) override;

	/** Takes over From in its current pose. Push is a change of speed in cm/s and lands on the limb closest to HitAt. */
	static ABLRagdoll* Drop(UWorld* World, const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt, AActor* Living = nullptr);
	/** Another blow while he lies there. */
	void Push(const FVector& Speed, const FVector& HitAt);
	/** He will not stand up again. */
	void Die() { Soldier = nullptr; AshFrom = Age; }
	bool MayRise() const;
	AActor* GetSoldier() const { return Soldier.Get(); }
	const UBLBody* GetBody() const { return Body; }
	FVector HipsAt() const;
	bool IsHead(const UPrimitiveComponent* Part) const;

private:
	bool Assemble(const UBLBody* From, const FVector& Velocity, const FVector& Push, const FVector& HitAt);
	/** 1 the joints keep the pose, 0 they hang loose. */
	void Hold(float Strength);

	UPROPERTY() TObjectPtr<UBLBody> Body;
	UPROPERTY() TArray<TObjectPtr<UBoxComponent>> Boxes;
	UPROPERTY() TArray<TObjectPtr<UPhysicsConstraintComponent>> Links;
	TWeakObjectPtr<AActor> Soldier; // still alive
	float Age = 0.f, AshFrom = 0.f, Still = 0.f, Grip = 1.f;
	bool bAsh = false;
};
