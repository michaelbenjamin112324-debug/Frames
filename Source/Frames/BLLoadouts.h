#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLLoadouts.generated.h"

/** What is written to disk: for each frame two weapons (a gun and its attachments), the equipment and the trait. The last number is the selected frame. */
UCLASS()
class FRAMES_API UBLLoadoutSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 4; // 3 had no trait
	UPROPERTY() TArray<int32> Numbers;
};

/** Holds the player's three frames and keeps them between sessions. */
UCLASS()
class FRAMES_API UBLLoadouts : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const BLWeapons::FClassSetup& Get(int32 ClassIndex) const { return Setups[FMath::Clamp(ClassIndex, 0, BLWeapons::NumClasses - 1)]; }
	int32 GetSelected() const { return Selected; }
	void Select(int32 ClassIndex);
	/** The gun that is already in the other hand changes places with this one. */
	void SetGun(int32 ClassIndex, int32 WeaponSlot, int32 Gun);
	void SetTrait(int32 ClassIndex, int32 Trait);
	void SetPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice);
	/** False when it does not fit this gun. */
	bool CanPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice) const;
	void SetGear(int32 ClassIndex, int32 Place, int32 Kind);
	void ResetClass(int32 ClassIndex);

private:
	void Save() const;

	BLWeapons::FClassSetup Setups[BLWeapons::NumClasses];
	int32 Selected = 0;
};
