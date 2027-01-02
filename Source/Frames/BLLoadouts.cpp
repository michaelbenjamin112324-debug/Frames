#include "BLLoadouts.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"

static const TCHAR* LoadoutSlot = TEXT("FramesLoadouts");

void UBLLoadouts::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	const UBLLoadoutSave* Saved = UGameplayStatics::DoesSaveGameExist(LoadoutSlot, 0) ? Cast<UBLLoadoutSave>(UGameplayStatics::LoadGameFromSlot(LoadoutSlot, 0)) : nullptr;
	if (!Saved || Saved->Version < 3 || Saved->Version > 6) { return; }
	const TArray<int32>& Numbers = Saved->Numbers;
	const bool bOld = Saved->Version < 5; // three frames in a row, then the one that was picked: that one becomes the frame
	const int32 Guns = 2 * (1 + BLWeapons::NumSlots) + BLWeapons::NumGear, Each = Guns + (Saved->Version == 3 ? 0 : bOld ? 1 : Saved->Version == 5 ? 3 : 1 + 2 * BLWeapons::NumBody);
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
	if (bOld) { Read.Suit.Set(-1, Picked, Picked); }
	else if (Saved->Version == 5) { Read.Suit.Set(-1, Numbers[Next], Numbers[Next + 1]); }
	else { for (int32 Part = 0; Part < BLWeapons::NumBody; ++Part, Next += 2) { Read.Suit.Look[Part] = Numbers[Next]; Read.Suit.Color[Part] = Numbers[Next + 1]; } }
	Setup = BLWeapons::Repair(Read); // an old or edited file can never break the game
}

void UBLLoadouts::Keep(const BLWeapons::FFrameSetup& New)
{
	Setup = BLWeapons::Repair(New); // drops parts that do not fit a new gun
	if (FCString::Stristr(FCommandLine::Get(), TEXT("PhotoTour"))) { return; } // a film tries everything on: his own frame stays as it was
	UBLLoadoutSave* File = Cast<UBLLoadoutSave>(UGameplayStatics::CreateSaveGameObject(UBLLoadoutSave::StaticClass()));
	for (const BLWeapons::FWeaponSetup& Weapon : Setup.Weapons)
	{
		File->Numbers.Add(Weapon.Gun);
		for (const int Part : Weapon.Parts) { File->Numbers.Add(Part); }
	}
	for (const int Kind : Setup.Gear) { File->Numbers.Add(Kind); }
	File->Numbers.Add(Setup.Trait);
	for (int32 Part = 0; Part < BLWeapons::NumBody; ++Part) { File->Numbers.Append({ Setup.Suit.Look[Part], Setup.Suit.Color[Part] }); }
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
void UBLLoadouts::Dress(int32 Part, int32 Look, int32 Color) { BLWeapons::FFrameSetup New = Setup; New.Suit.Set(Part, Look, Color); Keep(New); }

void UBLLoadouts::Shuffle()
{
	BLWeapons::FFrameSetup New = Setup;
	const int32 One = FMath::RandHelper(BLWeapons::NumColors), Other = FMath::RandHelper(BLWeapons::NumColors); // two colours look meant, five do not
	for (int32 Part = 0; Part < BLWeapons::NumBody; ++Part) { New.Suit.Set(Part, FMath::RandHelper(BLWeapons::NumLooks), FMath::RandBool() ? One : Other); }
	Keep(New);
}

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
	New.Suit = Setup.Suit; // what he looks like is not a mistake to undo
	Keep(New);
}
