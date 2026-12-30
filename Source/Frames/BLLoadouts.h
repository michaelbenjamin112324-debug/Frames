#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLLoadouts.generated.h"

/** What is written to disk: for each class two weapons, each a gun and five attachments. The last number is the selected class. */
UCLASS()
class FRAMES_API UBLLoadoutSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() int32 Version = 3;
	UPROPERTY() TArray<int32> Numbers;
};

/** Holds the player's three classes and keeps them between sessions. */
UCLASS()
class FRAMES_API UBLLoadouts : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const BLWeapons::FClassSetup& Get(int32 ClassIndex) const { return Setups[FMath::Clamp(ClassIndex, 0, BLWeapons::NumClasses - 1)]; }
	int32 GetSelected() const { return Selected; }
	void Select(int32 ClassIndex);
	void SetGun(int32 ClassIndex, int32 WeaponSlot, int32 Gun);
	void SetPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice);
	/** False when the class would cost more than it may. */
	bool CanPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice) const;
	bool CanGear(int32 ClassIndex, int32 Place, int32 Kind) const;
	void SetGear(int32 ClassIndex, int32 Place, int32 Kind);
	void ResetClass(int32 ClassIndex);

private:
	void Save() const;

	BLWeapons::FClassSetup Setups[BLWeapons::NumClasses];
	int32 Selected = 0;
};
