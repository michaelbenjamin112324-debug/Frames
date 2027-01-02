#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLScenery.generated.h"

class UBoxComponent;
class UStaticMeshComponent;

/** The painted sky, the far landmarks, the hovering gunship, and vents, pipes and lamps on the arena walls. Nothing here blocks anyone. */
UCLASS()
class FRAMES_API ABLScenery : public AActor
{
	GENERATED_BODY()

public:
	ABLScenery();
	virtual void Tick(float DeltaSeconds) override;
	static bool HasSky();

private:
	void Dress();
	/** Looks for a high wall along Way and hangs the model there. */
	void Hang(const TCHAR* Name, const FVector& From, const FVector& Way);
	UStaticMeshComponent* Put(const TCHAR* Name, USceneComponent* Parent, const struct FBLUniform& Uniform);
	USceneComponent* Holder(const FVector& Location, const FRotator& Rotation, double Scale = 1.0);

	UPROPERTY() TObjectPtr<USceneComponent> Ship;
	bool bDressed = false;
	float Age = 0.f;
};

/** A canister or a case: Jolt moves it (BLJolt.h), pushed by bullets, blasts and whoever walks into it. */
UCLASS()
class FRAMES_API ABLProp : public AActor
{
	GENERATED_BODY()

public:
	ABLProp();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	static void Drop(UWorld* World, const TCHAR* Name, const FVector& Location, float Yaw);
	/** Speed in cm/s, by someone whom the bots will come looking for. */
	void Shove(const FVector& Speed, const FVector& At, AActor* By);

private:
	TWeakObjectPtr<AActor> Mover; // whoever shot or kicked it last. Bots who hear it land come and look
	double NextClank = 0.0;
	UPROPERTY() TObjectPtr<UBoxComponent> Box;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Model;
	FVector Home = FVector::ZeroVector;
	int32 Number = -1;
};
