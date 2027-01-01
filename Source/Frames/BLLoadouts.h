#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLLoadouts.generated.h"

/** What is written to disk: two weapons (a gun and its attachments), the equipment, the trait, the look and the colour. */
UCLASS()
class FRAMES_API UBLLoadoutSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 5; // 3 and 4 held three frames and which one was picked; 3 had no trait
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
	void SetLook(int32 Look);
	void SetColor(int32 Color);
	void SetPart(int32 WeaponSlot, int32 Slot, int32 Choice);
	/** False when it does not fit this gun. */
	bool CanPart(int32 WeaponSlot, int32 Slot, int32 Choice) const;
	void SetGear(int32 Place, int32 Kind);
	void Reset();

private:
	void Keep(const BLWeapons::FFrameSetup& New);

	BLWeapons::FFrameSetup Setup = BLWeapons::Default;
};
