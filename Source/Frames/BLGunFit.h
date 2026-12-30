#pragma once

#include "CoreMinimal.h"
#include "BLWeaponData.h"

/** Where things sit on each gun, in centimetres from the hand. Made by ArtSource/prepare_guns.py. */
struct FBLGunFit
{
	double Back, Bottom, Length;
	double MuzzleX, MuzzleZ;
	double OpticX, Top;
	double GripX, Under;
	double MagazineX, MagazineBottom;
};
#include "BLGunModels.inl"
static_assert(UE_ARRAY_COUNT(GGunFits) == BLWeapons::NumGuns, "One fit per gun: run ArtSource/prepare_guns.py");
