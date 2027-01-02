#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLLoadouts.generated.h"

/** What is written to disk: two weapons (a gun and its attachments), the equipment, the trait, then look and colour of each part of his body. */
UCLASS()
class FRAMES_API UBLLoadoutSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 6; // 5 had one look and one colour for all of him, 3 and 4 held three frames and which one was picked; 3 had no trait
	UPROPERTY() TArray<int32> Numbers;
};

/** Holds the player's frame and keeps it between sessions. */
UCLASS()
class FRAMES_API UBLLoadouts : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const BLWeapons::FFrameSetup& Get() const { return Setup; }
	/** The gun that is already in the other hand changes places with this one. */
	void SetGun(int32 WeaponSlot, int32 Gun);
	void SetTrait(int32 Trait);
	/** Part of BLWeapons::EBody, or -1 for all of him. A look or colour of -1 stays as it is. */
	void Dress(int32 Part, int32 Look, int32 Color);
	void Dress(const BLWeapons::FOutfit& Suit);
	void Shuffle();
	void SetPart(int32 WeaponSlot, int32 Slot, int32 Choice);
	/** False when it does not fit this gun. */
	bool CanPart(int32 WeaponSlot, int32 Slot, int32 Choice) const;
	void SetGear(int32 Place, int32 Kind);
	void Reset();

private:
	void Keep(const BLWeapons::FFrameSetup& New);

	BLWeapons::FFrameSetup Setup = BLWeapons::Default;
};
