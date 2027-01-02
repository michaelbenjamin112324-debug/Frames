#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "InputCoreTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLProgress.generated.h"

class UMaterialInstanceDynamic;
struct FSlateBrush;

/** What the achievements count. The order is the order in the save file: only add at the end. */
enum class EBLCount : uint8 { Kills, Heads, Wall, Slide, Air, Grapple, Knife, Grenade, Claymore, Hops, Walls, WallTime, Streak, Top, Score, Far, Wins, Games, Sprays, Builds, Num };

struct FBLAchievement
{
	const TCHAR* Name;
	const TCHAR* Text;
	EBLCount Count;
	float Goal;
	int32 Emblem;  // -1 when it gives a colour scheme
	int32 Palette;
};
struct FBLPalette
{
	const TCHAR* Name;
	FLinearColor Main;
	FLinearColor Ground;
	FLinearColor Shade;
};
struct FBLEmblem
{
	const TCHAR* Name;
	bool bBright; // drawn on the main colour instead of on the ground colour
};
struct FBLToast
{
	FString Title;
	FString Text;
	int32 Emblem = 0;
	int32 Palette = 0;
	double Time = 0.0;
};

/** One line on the controls page. */
struct FBLControl
{
	const TCHAR* Label;
	const TCHAR* Name;  // in DefaultInput.ini
	float Scale;        // 0 for a button, else the direction on an axis
};

/** Settings and progress as written to disk. */
UCLASS()
class FRAMES_API UBLProgressSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY() TArray<float> Counts;
	UPROPERTY() TArray<float> Numbers;
	UPROPERTY() TArray<FString> Keys; // "name|scale|key"
	UPROPERTY() int32 Emblem = 0;
	UPROPERTY() int32 Palette = 0;
};

/** The player's career, emblem, settings and controls. */
UCLASS()
class FRAMES_API UBLProgress : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBLProgress* Get(const UObject* Context);
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	// Counting. Each call looks for new achievements.
	void Add(EBLCount Count, float Amount = 1.f);
	void Best(EBLCount Count, float Value);
	float Value(EBLCount Count) const { return Counts[static_cast<int32>(Count)]; }
	static TArrayView<const FBLAchievement> Achievements();
	static TArrayView<const FBLPalette> Palettes();
	static TArrayView<const FBLEmblem> Emblems();
	bool IsDone(const FBLAchievement& Item) const { return Value(Item.Count) >= Item.Goal; }
	int32 CountDone() const;
	bool OwnsEmblem(int32 Index) const;
	bool OwnsPalette(int32 Index) const;
	void Wear(int32 InEmblem, int32 InPalette);
	int32 GetEmblem() const { return Emblem; }
	int32 GetPalette() const { return Palette; }
	TArray<FBLToast> Toasts;

	/** The emblem as a material: on the screen or on a wall. Null until the pictures are imported. */
	UMaterialInstanceDynamic* Picture(int32 InEmblem, int32 InPalette, bool bScreen);
	/** The same for a menu. Kept alive here. */
	const FSlateBrush* Brush(int32 InEmblem, int32 InPalette, float Size);

	// Settings
	float MouseSpeed = 1.f;
	float PadSpeedX = 1.f;
	float PadSpeedY = 1.f;
	float FieldOfView = 110.f;
	float Effects = 0.8f;
	int32 Skill = 1; // 0 easy, 1 normal, 2 hard
	bool bInvert = false;
	bool bAssist = true;
	bool bToggleAim = false;
	bool bToggleSprint = false;
	bool bAlwaysSprint = false;
	int32 Graphics = 0; // 0 for 120 pictures a second, 1 balanced, 2 best picture
	float Brightness = 0.f; // stops on top of the map's own exposure, -1.5 to 1.5
	void Save() const;

	// Controls
	static TArrayView<const FBLControl> Controls();
	/** Place 0 and 1 are keyboard and mouse, 2 is the controller. */
	FKey GetKey(const FBLControl& Control, int32 Place) const;
	/** Gives the action this key. Whatever used it before loses it. */
	void SetKey(const FBLControl& Control, int32 Place, const FKey& Key);
	void ResetKeys();

private:
	void Check();
	void ReadKeys();
	void WriteKeys() const;

	float Counts[static_cast<int32>(EBLCount::Num)] = {};
	int32 Emblem = 0;
	int32 Palette = 0;
	/** Three keys for every line of the controls page. */
	TArray<FKey> Keys;
	TArray<FKey> FirstKeys;
	UPROPERTY() TMap<int32, TObjectPtr<UMaterialInstanceDynamic>> Pictures;
	TMap<int32, TSharedPtr<FSlateBrush>> Brushes;
};
