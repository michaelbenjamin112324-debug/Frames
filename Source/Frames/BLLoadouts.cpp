#include "BLLoadouts.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR* LoadoutSlot = TEXT("FramesLoadouts");

void UBLLoadouts::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const UBLLoadoutSave* Saved = UGameplayStatics::DoesSaveGameExist(LoadoutSlot, 0) ? Cast<UBLLoadoutSave>(UGameplayStatics::LoadGameFromSlot(LoadoutSlot, 0)) : nullptr;
	if (!Saved || Saved->Version < 3 || Saved->Version > 5) { return; }
	const TArray<int32>& Numbers = Saved->Numbers;
	const bool bOld = Saved->Version < 5; // three frames in a row, then the one that was picked: that one becomes the frame
	const int32 Guns = 2 * (1 + BLWeapons::NumSlots) + BLWeapons::NumGear, Each = Guns + (Saved->Version == 3 ? 0 : bOld ? 1 : 3);
	if (Numbers.Num() != (bOld ? 3 * Each + 1 : Each)) { return; }
	const int32 Picked = bOld ? FMath::Clamp(Numbers.Last(), 0, 2) : 0;
	int32 Next = Picked * Each;
	BLWeapons::FFrameSetup Read;
	for (BLWeapons::FWeaponSetup& Weapon : Read.Weapons)
	{
		Weapon.Gun = Numbers[Next++];
		for (int& Part : Weapon.Parts) { Part = Numbers[Next++]; }
	}
	for (int& Kind : Read.Gear) { Kind = Numbers[Next++]; }
	if (Saved->Version > 3) { Read.Trait = Numbers[Next++]; }
	Read.Look = bOld ? Picked : Numbers[Next];
	Read.Color = bOld ? Picked : Numbers[Next + 1];
	Setup = BLWeapons::Repair(Read); // an old or edited file can never break the game
}

void UBLLoadouts::Keep(const BLWeapons::FFrameSetup& New)
{
	Setup = BLWeapons::Repair(New); // drops parts that do not fit a new gun
	UBLLoadoutSave* File = Cast<UBLLoadoutSave>(UGameplayStatics::CreateSaveGameObject(UBLLoadoutSave::StaticClass()));
	for (const BLWeapons::FWeaponSetup& Weapon : Setup.Weapons)
	{
		File->Numbers.Add(Weapon.Gun);
		for (const int Part : Weapon.Parts) { File->Numbers.Add(Part); }
	}
	for (const int Kind : Setup.Gear) { File->Numbers.Add(Kind); }
	File->Numbers.Append({ Setup.Trait, Setup.Look, Setup.Color });
	UGameplayStatics::SaveGameToSlot(File, LoadoutSlot, 0);
}

void UBLLoadouts::SetGun(int32 WeaponSlot, int32 Gun)
{
	BLWeapons::FFrameSetup New = Setup;
	if (New.Weapons[1 - WeaponSlot].Gun == Gun) { Swap(New.Weapons[0], New.Weapons[1]); }
	else { New.Weapons[WeaponSlot].Gun = Gun; }
	Keep(New);
}

void UBLLoadouts::SetPart(int32 WeaponSlot, int32 Slot, int32 Choice)
{
	if (!CanPart(WeaponSlot, Slot, Choice)) { return; }
	BLWeapons::FFrameSetup New = Setup;
	New.Weapons[WeaponSlot].Parts[Slot] = Choice;
	Keep(New);
}

bool UBLLoadouts::CanPart(int32 WeaponSlot, int32 Slot, int32 Choice) const { return BLWeapons::Fits(Setup.Weapons[WeaponSlot].Gun, Slot, Choice); }

void UBLLoadouts::SetTrait(int32 Trait) { BLWeapons::FFrameSetup New = Setup; New.Trait = Trait; Keep(New); }
void UBLLoadouts::SetLook(int32 Look) { BLWeapons::FFrameSetup New = Setup; New.Look = Look; Keep(New); }
void UBLLoadouts::SetColor(int32 Color) { BLWeapons::FFrameSetup New = Setup; New.Color = Color; Keep(New); }

void UBLLoadouts::SetGear(int32 Place, int32 Kind)
{
	BLWeapons::FFrameSetup New = Setup;
	if (New.Gear[1 - Place] == Kind) { New.Gear[1 - Place] = New.Gear[Place]; } // already carried: the two change places
	New.Gear[Place] = Kind;
	Keep(New);
}

void UBLLoadouts::Reset()
{
	BLWeapons::FFrameSetup New = BLWeapons::Default;
	New.Look = Setup.Look; // what he looks like is not a mistake to undo
	New.Color = Setup.Color;
	Keep(New);
}
