#include "BLProgress.h"
#include "BLLook.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/InputSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/SlateBrush.h"

static const TCHAR* ProgressSlot = TEXT("FramesProgress");

static const FBLEmblem GEmblems[] =
{
	{ TEXT("Frames"), false },
	{ TEXT("Raptor"), false },
	{ TEXT("Hopper"), true },
	{ TEXT("Orbit"), false },
	{ TEXT("Framelock"), true },
	{ TEXT("Coil"), false },
	{ TEXT("Scarab"), true },
	{ TEXT("F-Frame"), false },
	{ TEXT("Breakout"), true },
	{ TEXT("Cascade"), true },
	{ TEXT("Builder"), false },
	{ TEXT("Blade"), false },
	{ TEXT("Pin"), true },
	{ TEXT("Melt"), true },
	{ TEXT("Tape"), false },
	{ TEXT("Static"), true },
};
static const FBLPalette GPalettes[] =
{
	{ TEXT("Ember"), FLinearColor(1.0000f, 0.0685f, 0.0030f), FLinearColor(0.0030f, 0.0030f, 0.0033f), FLinearColor(0.5395f, 0.0452f, 0.0030f) },
	{ TEXT("Bone"), FLinearColor(0.8148f, 0.7605f, 0.6308f), FLinearColor(0.0086f, 0.0065f, 0.0048f), FLinearColor(0.3916f, 0.3467f, 0.2542f) },
	{ TEXT("Toxic"), FLinearColor(0.4678f, 0.8714f, 0.0000f), FLinearColor(0.0037f, 0.0060f, 0.0012f), FLinearColor(0.2051f, 0.3813f, 0.0000f) },
	{ TEXT("Coolant"), FLinearColor(0.0097f, 0.6514f, 0.7913f), FLinearColor(0.0012f, 0.0070f, 0.0103f), FLinearColor(0.0048f, 0.2747f, 0.3515f) },
	{ TEXT("Hot tape"), FLinearColor(1.0000f, 0.0284f, 0.2874f), FLinearColor(0.0080f, 0.0012f, 0.0040f), FLinearColor(0.4342f, 0.0123f, 0.1248f) },
	{ TEXT("Hazard"), FLinearColor(1.0000f, 0.5520f, 0.0000f), FLinearColor(0.0070f, 0.0052f, 0.0006f), FLinearColor(0.4851f, 0.2623f, 0.0000f) },
	{ TEXT("Rust"), FLinearColor(0.6867f, 0.1413f, 0.0423f), FLinearColor(0.8070f, 0.7157f, 0.5647f), FLinearColor(0.2664f, 0.0423f, 0.0116f) },
	{ TEXT("Ultraviolet"), FLinearColor(0.3515f, 0.1470f, 1.0000f), FLinearColor(0.0040f, 0.0021f, 0.0091f), FLinearColor(0.1470f, 0.0497f, 0.5520f) },
	{ TEXT("Blood"), FLinearColor(0.8714f, 0.0144f, 0.0232f), FLinearColor(0.8148f, 0.7605f, 0.6308f), FLinearColor(0.3278f, 0.0060f, 0.0097f) },
	{ TEXT("Chrome"), FLinearColor(0.6240f, 0.6867f, 0.7454f), FLinearColor(0.0052f, 0.0075f, 0.0110f), FLinearColor(0.2122f, 0.2623f, 0.3185f) },
	{ TEXT("Acid wash"), FLinearColor(0.2051f, 0.9734f, 0.5520f), FLinearColor(0.0423f, 0.0048f, 0.0844f), FLinearColor(0.0395f, 0.4851f, 0.2542f) },
	{ TEXT("Gold"), FLinearColor(1.0000f, 0.6795f, 0.1441f), FLinearColor(0.0103f, 0.0048f, 0.0006f), FLinearColor(0.5395f, 0.2542f, 0.0130f) },
};
static const FBLAchievement GAchievements[] =
{
	{ TEXT("Signal found"), TEXT("Get your first kill"), EBLCount::Kills, 1.f, 7, -1 },
	{ TEXT("Loud neighbour"), TEXT("Get 50 kills"), EBLCount::Kills, 50.f, 15, -1 },
	{ TEXT("Noise complaint"), TEXT("Get 250 kills"), EBLCount::Kills, 250.f, -1, 11 },
	{ TEXT("Hop to it"), TEXT("Chain 5 slide hops"), EBLCount::Hops, 5.f, 2, -1 },
	{ TEXT("Out of the box"), TEXT("Chain 12 slide hops"), EBLCount::Hops, 12.f, 8, -1 },
	{ TEXT("Off the wall"), TEXT("Chain 3 wall kicks without landing"), EBLCount::Walls, 3.f, 4, -1 },
	{ TEXT("Wall flower"), TEXT("Spend 60 seconds on walls"), EBLCount::WallTime, 60.f, -1, 3 },
	{ TEXT("Drive-by"), TEXT("Get 10 kills on a wall run"), EBLCount::Wall, 10.f, 3, -1 },
	{ TEXT("Low life"), TEXT("Get 10 kills while sliding"), EBLCount::Slide, 10.f, 6, -1 },
	{ TEXT("No fly zone"), TEXT("Get 15 kills in the air"), EBLCount::Air, 15.f, -1, 7 },
	{ TEXT("Snake charmer"), TEXT("Get 5 kills on the grapple"), EBLCount::Grapple, 5.f, 5, -1 },
	{ TEXT("Sharp"), TEXT("Get a kill with a thrown knife"), EBLCount::Knife, 1.f, 11, -1 },
	{ TEXT("Cutlery drawer"), TEXT("Get 15 knife kills"), EBLCount::Knife, 15.f, -1, 8 },
	{ TEXT("Pull the pin"), TEXT("Get 5 grenade kills"), EBLCount::Grenade, 5.f, 12, -1 },
	{ TEXT("Watch your step"), TEXT("Get 5 claymore kills"), EBLCount::Claymore, 5.f, -1, 5 },
	{ TEXT("Above the collar"), TEXT("Get 25 headshots"), EBLCount::Heads, 25.f, 13, -1 },
	{ TEXT("Long distance call"), TEXT("Get a headshot from 40 m"), EBLCount::Far, 40.f, -1, 9 },
	{ TEXT("On repeat"), TEXT("Get 5 kills without dying"), EBLCount::Streak, 5.f, 14, -1 },
	{ TEXT("Broken record"), TEXT("Get 10 kills without dying"), EBLCount::Streak, 10.f, -1, 10 },
	{ TEXT("Speeding ticket"), TEXT("Reach 90 km/h"), EBLCount::Top, 2500.f, -1, 4 },
	{ TEXT("Stacked"), TEXT("Score 5,000 in one match"), EBLCount::Score, 5000.f, 9, -1 },
	{ TEXT("Winner stays"), TEXT("Win a match"), EBLCount::Wins, 1.f, 10, -1 },
	{ TEXT("Regular"), TEXT("Finish 10 matches"), EBLCount::Games, 10.f, -1, 6 },
	{ TEXT("Tagger"), TEXT("Spray your emblem 10 times"), EBLCount::Sprays, 10.f, -1, 2 },
	{ TEXT("Gunsmith"), TEXT("Start a match with 5 attachments on one gun"), EBLCount::Builds, 1.f, -1, 1 },
};
static const FBLControl GControls[] =
{
	{ TEXT("Forward"), TEXT("MoveForward"), 1.f },
	{ TEXT("Back"), TEXT("MoveForward"), -1.f },
	{ TEXT("Left"), TEXT("MoveRight"), -1.f },
	{ TEXT("Right"), TEXT("MoveRight"), 1.f },
	{ TEXT("Jump, wall kick"), TEXT("Jump"), 0.f },
	{ TEXT("Slide, crouch"), TEXT("Slide"), 0.f },
	{ TEXT("Sprint"), TEXT("Sprint"), 0.f },
	{ TEXT("Grapple"), TEXT("Grapple"), 0.f },
	{ TEXT("Fire"), TEXT("Fire"), 0.f },
	{ TEXT("Aim"), TEXT("Aim"), 0.f },
	{ TEXT("Reload"), TEXT("Reload"), 0.f },
	{ TEXT("Switch weapon"), TEXT("OtherWeapon"), 0.f },
	{ TEXT("Weapon 1"), TEXT("Weapon1"), 0.f },
	{ TEXT("Weapon 2"), TEXT("Weapon2"), 0.f },
	{ TEXT("Equipment 1"), TEXT("Gear1"), 0.f },
	{ TEXT("Equipment 2"), TEXT("Gear2"), 0.f },
	{ TEXT("Spray emblem"), TEXT("Spray"), 0.f },
	{ TEXT("Scoreboard"), TEXT("Scoreboard"), 0.f },
	{ TEXT("Pause"), TEXT("PauseMenu"), 0.f },
	{ TEXT("Take cover"), TEXT("Cover"), 0.f }, // new ones last, or saved keys move to other actions
};

TArrayView<const FBLAchievement> UBLProgress::Achievements() { return MakeArrayView(GAchievements); }
TArrayView<const FBLPalette> UBLProgress::Palettes() { return MakeArrayView(GPalettes); }
TArrayView<const FBLEmblem> UBLProgress::Emblems() { return MakeArrayView(GEmblems); }
TArrayView<const FBLControl> UBLProgress::Controls() { return MakeArrayView(GControls); }

UBLProgress* UBLProgress::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UBLProgress>() : nullptr;
}

void UBLProgress::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Actions that older copies of DefaultInput.ini do not know yet
	UInputSettings* Input = UInputSettings::GetInputSettings();
	const auto Ensure = [Input](const TCHAR* Name, std::initializer_list<FKey> Wanted)
	{
		TArray<FInputActionKeyMapping> Found;
		Input->GetActionMappingByName(Name, Found);
		if (!Found.IsEmpty()) { return; }
		for (const FKey& Key : Wanted) { Input->AddActionMapping(FInputActionKeyMapping(Name, Key), false); }
	};
	Ensure(TEXT("Gear1"), { EKeys::G, EKeys::ThumbMouseButton, EKeys::Gamepad_RightShoulder });
	Ensure(TEXT("Gear2"), { EKeys::F, EKeys::ThumbMouseButton2, EKeys::Gamepad_RightThumbstick });
	Ensure(TEXT("Spray"), { EKeys::T, EKeys::Gamepad_DPad_Up });
	Ensure(TEXT("Cover"), { EKeys::E, EKeys::Gamepad_DPad_Down });
	Input->ForceRebuildKeymaps();
	ReadKeys();
	FirstKeys = Keys;
	const UBLProgressSave* File = UGameplayStatics::DoesSaveGameExist(ProgressSlot, 0) ? Cast<UBLProgressSave>(UGameplayStatics::LoadGameFromSlot(ProgressSlot, 0)) : nullptr;
	if (!File) { return; }
	for (int32 Index = 0; Index < FMath::Min(File->Counts.Num(), static_cast<int32>(EBLCount::Num)); ++Index) { Counts[Index] = FMath::Max(0.f, File->Counts[Index]); }
	const TArray<float>& N = File->Numbers;
	if (N.IsValidIndex(12)) { Graphics = FMath::Clamp(FMath::RoundToInt32(N[12]), 0, 2); }
	if (N.IsValidIndex(13)) { Style = FMath::Clamp(FMath::RoundToInt32(N[13]) - 10, 0, BLLook::NumStyles - 1); } // from 10 on since Neon noir became the first: an older pick starts there
	if (N.Num() >= 12)
	{
		MouseSpeed = FMath::Clamp(N[0], 0.1f, 4.f); PadSpeedX = FMath::Clamp(N[1], 0.2f, 3.f); PadSpeedY = FMath::Clamp(N[2], 0.2f, 3.f); FieldOfView = FMath::Clamp(N[3], 80.f, 120.f);
		Effects = FMath::Clamp(N[4], 0.f, 1.f); Skill = FMath::Clamp(FMath::RoundToInt32(N[6]), 0, 2);
		bInvert = N[7] > 0.5f; bAssist = N[8] > 0.5f; bToggleAim = N[9] > 0.5f; bToggleSprint = N[10] > 0.5f; bAlwaysSprint = N[11] > 0.5f;
	}
	if (OwnsEmblem(File->Emblem)) { Emblem = File->Emblem; }
	if (OwnsPalette(File->Palette)) { Palette = File->Palette; }
	if (!File->Keys.IsEmpty() && File->Keys.Num() <= Keys.Num())
	{
		for (int32 Index = 0; Index < File->Keys.Num(); ++Index) { Keys[Index] = FKey(FName(*File->Keys[Index])); }
		for (int32 Index = File->Keys.Num(); Index < Keys.Num(); ++Index) { if (File->Keys.Contains(Keys[Index].GetFName().ToString())) { Keys[Index] = EKeys::Invalid; } } // he uses that key for something else
		WriteKeys();
	}
}

void UBLProgress::Save() const
{
	UBLProgressSave* File = Cast<UBLProgressSave>(UGameplayStatics::CreateSaveGameObject(UBLProgressSave::StaticClass()));
	if (!File) { return; }
	for (const float Count : Counts) { File->Counts.Add(Count); }
	File->Numbers = { MouseSpeed, PadSpeedX, PadSpeedY, FieldOfView, Effects, 0.f /* was the music */, static_cast<float>(Skill), bInvert ? 1.f : 0.f, bAssist ? 1.f : 0.f, bToggleAim ? 1.f : 0.f, bToggleSprint ? 1.f : 0.f, bAlwaysSprint ? 1.f : 0.f, static_cast<float>(Graphics), static_cast<float>(Style + 10) };
	for (const FKey& Key : Keys) { File->Keys.Add(Key.GetFName().ToString()); }
	File->Emblem = Emblem;
	File->Palette = Palette;
	UGameplayStatics::SaveGameToSlot(File, ProgressSlot, 0);
}

// ---------------------------------------------------------------- achievements

void UBLProgress::Add(EBLCount Count, float Amount)
{
	const float Before = Value(Count);
	Counts[static_cast<int32>(Count)] = Before + Amount;
	Check();
}

void UBLProgress::Best(EBLCount Count, float InValue)
{
	if (InValue <= Value(Count)) { return; }
	Counts[static_cast<int32>(Count)] = InValue;
	Check();
}

/** Everything reached since the last look becomes a message. */
void UBLProgress::Check()
{
	static TArray<bool> Known;
	static const UBLProgress* Whose = nullptr;
	const TArrayView<const FBLAchievement> All = Achievements();
	if (Whose != this || Known.Num() != All.Num())
	{
		// First look in this session: only what this very call reached is new. It is found by asking the saved file.
		Whose = this;
		Known.Init(false, All.Num());
		const UBLProgressSave* File = UGameplayStatics::DoesSaveGameExist(ProgressSlot, 0) ? Cast<UBLProgressSave>(UGameplayStatics::LoadGameFromSlot(ProgressSlot, 0)) : nullptr;
		for (int32 Index = 0; File && Index < All.Num(); ++Index)
		{
			const int32 Count = static_cast<int32>(All[Index].Count);
			Known[Index] = File->Counts.IsValidIndex(Count) && File->Counts[Count] >= All[Index].Goal;
		}
	}
	bool bNew = false;
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		if (Known[Index] || !IsDone(All[Index])) { continue; }
		Known[Index] = bNew = true;
		FBLToast Toast;
		Toast.Title = All[Index].Name;
		Toast.Emblem = All[Index].Emblem >= 0 ? All[Index].Emblem : Emblem;
		Toast.Palette = All[Index].Palette >= 0 ? All[Index].Palette : 0;
		Toast.Text = All[Index].Emblem >= 0 ? FString(TEXT("New emblem: ")) + GEmblems[All[Index].Emblem].Name : FString(TEXT("New colours: ")) + GPalettes[All[Index].Palette].Name;
		Toast.Time = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
		Toasts.Add(Toast);
	}
	if (bNew) { Save(); }
}

int32 UBLProgress::CountDone() const
{
	int32 Sum = 0;
	for (const FBLAchievement& Item : Achievements()) { Sum += IsDone(Item) ? 1 : 0; }
	return Sum;
}

bool UBLProgress::OwnsEmblem(int32 Index) const
{
	if (Index == 0 || Index == 1) { return true; }
	for (const FBLAchievement& Item : Achievements()) { if (Item.Emblem == Index && IsDone(Item)) { return true; } }
	return false;
}

bool UBLProgress::OwnsPalette(int32 Index) const
{
	if (Index == 0) { return true; }
	for (const FBLAchievement& Item : Achievements()) { if (Item.Palette == Index && IsDone(Item)) { return true; } }
	return false;
}

void UBLProgress::Wear(int32 InEmblem, int32 InPalette)
{
	if (OwnsEmblem(InEmblem)) { Emblem = InEmblem; }
	if (OwnsPalette(InPalette)) { Palette = InPalette; }
	Save();
}

// ---------------------------------------------------------------- pictures

UMaterialInstanceDynamic* UBLProgress::Picture(int32 InEmblem, int32 InPalette, bool bScreen)
{
	const int32 Id = InEmblem * 1000 + InPalette * 10 + (bScreen ? 1 : 0);
	if (const TObjectPtr<UMaterialInstanceDynamic>* Known = Pictures.Find(Id)) { return *Known; }
	UMaterialInterface* Base = BLLook::FindMaterial(bScreen ? TEXT("M_EmblemUI") : TEXT("M_Emblem"));
	UTexture2D* Mask = BLLook::FindTexture(FString::Printf(TEXT("T_Emblem_%02d"), InEmblem));
	if (!Base || !Mask) { return nullptr; }
	UMaterialInstanceDynamic* Made = UMaterialInstanceDynamic::Create(Base, this);
	const FBLPalette& Colors = GPalettes[InPalette];
	Made->SetTextureParameterValue(TEXT("Picture"), Mask);
	Made->SetVectorParameterValue(TEXT("Main"), Colors.Main);
	Made->SetVectorParameterValue(TEXT("Ground"), Colors.Ground);
	Made->SetVectorParameterValue(TEXT("Shade"), Colors.Shade);
	Made->SetVectorParameterValue(TEXT("Back"), GEmblems[InEmblem].bBright ? Colors.Main : Colors.Ground);
	Pictures.Add(Id, Made);
	return Made;
}

const FSlateBrush* UBLProgress::Brush(int32 InEmblem, int32 InPalette, float Size)
{
	UMaterialInstanceDynamic* Material = Picture(InEmblem, InPalette, true);
	const int32 Id = InEmblem * 100000 + InPalette * 1000 + FMath::RoundToInt32(Size);
	TSharedPtr<FSlateBrush>& Made = Brushes.FindOrAdd(Id);
	if (!Made.IsValid())
	{
		Made = MakeShared<FSlateBrush>();
		Made->ImageSize = FVector2f(Size, Size);
	}
	if (Material) { Made->SetResourceObject(Material); }
	return Made.Get();
}

// ---------------------------------------------------------------- controls

/** Reads the three places of every action from the project's input settings. */
void UBLProgress::ReadKeys()
{
	const UInputSettings* Input = UInputSettings::GetInputSettings();
	Keys.Init(EKeys::Invalid, UE_ARRAY_COUNT(GControls) * 3);
	for (int32 Line = 0; Line < static_cast<int32>(UE_ARRAY_COUNT(GControls)); ++Line)
	{
		const FBLControl& Control = GControls[Line];
		int32 Next = 0;
		const auto Take = [&](const FKey& Key)
		{
			if (Key.IsGamepadKey()) { if (!Keys[Line * 3 + 2].IsValid()) { Keys[Line * 3 + 2] = Key; } }
			else if (Next < 2) { Keys[Line * 3 + Next++] = Key; }
		};
		if (Control.Scale == 0.f)
		{
			TArray<FInputActionKeyMapping> Found;
			Input->GetActionMappingByName(Control.Name, Found);
			for (const FInputActionKeyMapping& Item : Found) { Take(Item.Key); }
		}
		else
		{
			TArray<FInputAxisKeyMapping> Found;
			Input->GetAxisMappingByName(Control.Name, Found);
			for (const FInputAxisKeyMapping& Item : Found) { if (Item.Scale * Control.Scale > 0.f && !Item.Key.IsGamepadKey()) { Take(Item.Key); } }
		}
	}
}

/** Puts them into the running game. The project file stays as it is. */
void UBLProgress::WriteKeys() const
{
	UInputSettings* Input = UInputSettings::GetInputSettings();
	for (const FBLControl& Control : GControls)
	{
		TArray<FInputActionKeyMapping> Actions;
		TArray<FInputAxisKeyMapping> Axes;
		if (Control.Scale == 0.f) { Input->GetActionMappingByName(Control.Name, Actions); }
		else { Input->GetAxisMappingByName(Control.Name, Axes); }
		for (const FInputActionKeyMapping& Item : Actions) { Input->RemoveActionMapping(Item, false); }
		for (const FInputAxisKeyMapping& Item : Axes) { if (!Item.Key.IsGamepadKey()) { Input->RemoveAxisMapping(Item, false); } } // the stick stays
	}
	for (int32 Index = 0; Index < Keys.Num(); ++Index)
	{
		const FBLControl& Control = GControls[Index / 3];
		if (!Keys[Index].IsValid()) { continue; }
		if (Control.Scale == 0.f) { Input->AddActionMapping(FInputActionKeyMapping(Control.Name, Keys[Index]), false); }
		else if (Index % 3 < 2) { Input->AddAxisMapping(FInputAxisKeyMapping(Control.Name, Keys[Index], Control.Scale), false); }
	}
	Input->ForceRebuildKeymaps();
}

FKey UBLProgress::GetKey(const FBLControl& Control, int32 Place) const
{
	const int32 Index = static_cast<int32>(&Control - GControls) * 3 + Place;
	return Keys.IsValidIndex(Index) ? Keys[Index] : FKey(EKeys::Invalid);
}

void UBLProgress::SetKey(const FBLControl& Control, int32 Place, const FKey& Key)
{
	for (FKey& Used : Keys) { if (Used == Key) { Used = EKeys::Invalid; } }
	const int32 Index = static_cast<int32>(&Control - GControls) * 3 + Place;
	if (Keys.IsValidIndex(Index)) { Keys[Index] = Key; }
	WriteKeys();
	Save();
}

void UBLProgress::ResetKeys()
{
	Keys = FirstKeys;
	WriteKeys();
	Save();
}
