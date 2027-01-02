#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"

class UInstancedStaticMeshComponent;

/**
 * What the grapple holds on to: walls and floors, and everything that is only drawn and has nothing to bump into: signs, houses, the railway, drones, traffic.
 * When nothing is straight ahead it looks around the crosshair for something to swing from, the closest first.
 */
struct FBLHooks
{
	bool Look(const AActor* Who, const FVector& From, const FVector& Way, double Range, FHitResult& Out);
	/** Where a place on a part is now. Parts may fly. False when the part is gone. */
	static bool Follow(const UPrimitiveComponent* Part, int32 Item, FTransform& Out);

private:
	struct FSpot
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Copies;
		int32 Index = 0;
		FTransform At;
		FBox Box;       // of the mesh
		FVector Middle; // in the world
		double Round = 0.0;
		bool bMoves = false;
	};
	bool Ray(const AActor* Who, const FVector& From, const FVector& Way, double Range, FHitResult& Out) const;

	TArray<FSpot> Spots;
	TArray<const FSpot*> Near;
	TWeakObjectPtr<const UWorld> Of;
};
