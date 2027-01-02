#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"

/** The maps on the menu's Maps page. To add one, add a line. A map whose file is missing is left out. */
struct FBLMapEntry
{
	const TCHAR* Name;
	const TCHAR* Size;
	const TCHAR* About;
	const TCHAR* Path;
};

namespace BLMaps
{
	inline const TArray<FBLMapEntry>& All()
	{
		static const TArray<FBLMapEntry> List = {
			{ TEXT("The Arena"), TEXT("75 x 45 m"), TEXT("The first one. Open air, evening light, room to move."), TEXT("/Engine/Maps/Entry") }, // the game builds it in code
			{ TEXT("Dead Air"), TEXT("80 x 48 m"), TEXT("A relay station between two very different spawns."), TEXT("/Game/ArenaKit/Maps/L_DeadAir") },
			{ TEXT("Low Tide"), TEXT("64 x 40 m"), TEXT("Night market beside a flooded road. Small and fast."), TEXT("/Game/ArenaKit/Maps/L_LowTide") },
			{ TEXT("Last Rites"), TEXT("72 x 48 m"), TEXT("Street church round an altar of dead televisions."), TEXT("/Game/ArenaKit/Maps/L_LastRites") },
			{ TEXT("High Rent"), TEXT("80 x 48 m"), TEXT("Four towers, bridges between them, streets below."), TEXT("/Game/ArenaKit/Maps/L_HighRent") },
			{ TEXT("Dry Dock"), TEXT("72 x 48 m"), TEXT("A ship broken in two. Edges to hang from everywhere."), TEXT("/Game/ArenaKit/Maps/L_DryDock") },
			{ TEXT("Last Train"), TEXT("64 x 40 m"), TEXT("Two stranded trains and open track. Built for speed."), TEXT("/Game/ArenaKit/Maps/L_LastTrain") },
			{ TEXT("High Wire"), TEXT("80 x 48 m"), TEXT("A stage four metres up, and boards that carry you to it."), TEXT("/Game/ArenaKit/Maps/L_HighWire") },
		};
		return List;
	}

	/** The one being played, or INDEX_NONE. */
	inline int32 Current(const UWorld* World)
	{
		const FString Here = World ? UWorld::RemovePIEPrefix(World->GetOutermost()->GetName()) : FString();
		return All().IndexOfByPredicate([&Here](const FBLMapEntry& Map) { return Here == Map.Path; });
	}
}
