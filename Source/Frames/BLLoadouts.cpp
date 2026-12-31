#include "BLLoadouts.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR* LoadoutSlot = TEXT("FramesLoadouts");
static constexpr int32 PerWeapon = 1 + BLWeapons::NumSlots;

void UBLLoadouts::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	for (int32 Index = 0; Index < BLWeapons::NumClasses; ++Index)
	{
		Setups[Index] = BLWeapons::Defaults[Index];
	}
	if (!UGameplayStatics::DoesSaveGameExist(LoadoutSlot, 0))
	{
		return;
	}
	const UBLLoadoutSave* Saved = Cast<UBLLoadoutSave>(UGameplayStatics::LoadGameFromSlot(LoadoutSlot, 0));
	const bool bTrait = Saved && Saved->Version == 4;
	if (!Saved || (Saved->Version != 3 && !bTrait) || Saved->Numbers.Num() != BLWeapons::NumClasses * (2 * PerWeapon + BLWeapons::NumGear + (bTrait ? 1 : 0)) + 1)
	{
		return;
	}
	int32 Next = 0;
	for (int32 Index = 0; Index < BLWeapons::NumClasses; ++Index)
	{
		for (BLWeapons::FWeaponSetup& Weapon : Setups[Index].Weapons)
		{
			Weapon.Gun = Saved->Numbers[Next++];
			for (int& Part : Weapon.Parts) { Part = Saved->Numbers[Next++]; }
		}
		for (int& Kind : Setups[Index].Gear) { Kind = Saved->Numbers[Next++]; }
		if (bTrait) { Setups[Index].Trait = Saved->Numbers[Next++]; }
		Setups[Index] = BLWeapons::Repair(Index, Setups[Index]); // an old or edited file can never break the game
	}
	Selected = FMath::Clamp(Saved->Numbers[Next], 0, BLWeapons::NumClasses - 1);
}

void UBLLoadouts::Save() const
{
	UBLLoadoutSave* File = Cast<UBLLoadoutSave>(UGameplayStatics::CreateSaveGameObject(UBLLoadoutSave::StaticClass()));
	for (const BLWeapons::FClassSetup& Setup : Setups)
	{
		for (const BLWeapons::FWeaponSetup& Weapon : Setup.Weapons)
		{
			File->Numbers.Add(Weapon.Gun);
			for (const int Part : Weapon.Parts) { File->Numbers.Add(Part); }
		}
		for (const int Kind : Setup.Gear) { File->Numbers.Add(Kind); }
		File->Numbers.Add(Setup.Trait);
	}
	File->Numbers.Add(Selected);
	UGameplayStatics::SaveGameToSlot(File, LoadoutSlot, 0);
}

void UBLLoadouts::Select(int32 ClassIndex)
{
	Selected = FMath::Clamp(ClassIndex, 0, BLWeapons::NumClasses - 1);
	Save();
}

void UBLLoadouts::SetGun(int32 ClassIndex, int32 WeaponSlot, int32 Gun)
{
	BLWeapons::FClassSetup& Setup = Setups[ClassIndex];
	if (Setup.Weapons[WeaponSlot].Gun == Gun) { return; }
	if (Setup.Weapons[1 - WeaponSlot].Gun == Gun) { Swap(Setup.Weapons[0], Setup.Weapons[1]); }
	else { Setup.Weapons[WeaponSlot].Gun = Gun; }
	Setups[ClassIndex] = BLWeapons::Repair(ClassIndex, Setups[ClassIndex]); // drops parts that do not fit the new gun
	Save();
}

void UBLLoadouts::SetPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice)
{
	BLWeapons::FWeaponSetup& Weapon = Setups[ClassIndex].Weapons[WeaponSlot];
	if (CanPart(ClassIndex, WeaponSlot, Slot, Choice))
	{
		Weapon.Parts[Slot] = Choice;
		Save();
	}
}

bool UBLLoadouts::CanPart(int32 ClassIndex, int32 WeaponSlot, int32 Slot, int32 Choice) const
{
	return BLWeapons::Fits(Setups[ClassIndex].Weapons[WeaponSlot].Gun, Slot, Choice);
}

void UBLLoadouts::SetTrait(int32 ClassIndex, int32 Trait)
{
	Setups[ClassIndex].Trait = FMath::Clamp(Trait, 0, BLWeapons::NumTraits - 1);
	Save();
}

void UBLLoadouts::SetGear(int32 ClassIndex, int32 Place, int32 Kind)
{
	int (&Gear)[BLWeapons::NumGear] = Setups[ClassIndex].Gear;
	if (Gear[1 - Place] == Kind) { Gear[1 - Place] = Gear[Place]; } // already carried: the two change places
	Gear[Place] = Kind;
	Save();
}

void UBLLoadouts::ResetClass(int32 ClassIndex)
{
	Setups[ClassIndex] = BLWeapons::Defaults[ClassIndex];
	Save();
}
