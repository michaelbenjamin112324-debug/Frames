#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"

/** Where things sit on each gun, in centimetres from the hand. Made by ArtSource/Blender/make_guns.py. */
struct FBLGunFit
{
	double Back, Bottom, Length;
	double MuzzleX, MuzzleZ;
	double OpticX, Top;
	double GripX, Under;
	double MagazineX, MagazineBottom;
};
#include "BLGunModels.inl"
/** Models for the choices of these two slots. */
static const TCHAR* const GMuzzles[] = { TEXT(""), TEXT("Compensator"), TEXT("Suppressor"), TEXT("Brake") };
static const TCHAR* const GGrips[] = { TEXT(""), TEXT("ForeGripV"), TEXT("ForeGripA") };

static_assert(UE_ARRAY_COUNT(GGunFits) == BLWeapons::NumGuns, "One fit per gun: run ArtSource/Blender/make_guns.py");
