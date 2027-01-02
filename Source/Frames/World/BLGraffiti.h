#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLGraffiti.generated.h"

class UStaticMesh;
class UStaticMeshComponent;

/** One picture on a wall or a floor. The table is BLPaintSpots.inl. */
struct FBLPaintSpot
{
	int32 Picture;
	float At[3];
	float Right[3];
	float Up[3];
	float Wide;
	float High;
};

/** All the paint and posters of the arena, and whatever is sprayed or burnt during a match. */
UCLASS()
class FRAMES_API ABLGraffiti : public AActor
{
	GENERATED_BODY()

public:
	ABLGraffiti();
	virtual void BeginPlay() override;

	/** The player's emblem. */
	static void Spray(UWorld* World, const FVector& At, const FVector& Normal);
	/** A burnt patch under an explosion. */
	static void Scorch(UWorld* World, const FVector& At, const FVector& Normal);
	/** A new match starts with fresh walls. */
	static void Clean(UWorld* World);

private:
	static ABLGraffiti* Get(UWorld* World);
	UStaticMeshComponent* Stick(const FVector& At, const FVector& Right, const FVector& Down, const FVector& Normal, double Wide, double High);
	void AddFresh(UStaticMeshComponent* Mark);

	UPROPERTY() TObjectPtr<UStaticMesh> Plane;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Fresh;
};
