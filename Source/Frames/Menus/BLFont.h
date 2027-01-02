#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

/** The fonts in Content/Fonts (Barlow, SIL Open Font License). They are .ttf files named .font, so the editor does not try to import them. */
namespace BLFont
{
	/** Made once per file and size. A new one each time would be set up from nothing for every word on the screen, every frame. */
	inline const FSlateFontInfo& Get(const TCHAR* File, int32 Size)
	{
		static TMap<TPair<FName, int32>, FSlateFontInfo> Made;
		const TPair<FName, int32> Key(File, Size);
		if (const FSlateFontInfo* Had = Made.Find(Key)) { return *Had; }
		return Made.Add(Key, FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Fonts") / File, Size));
	}
	inline FSlateFontInfo Title(int32 Size) { return Get(TEXT("BarlowCondensed-Bold.font"), Size); }
	/** Spray can, marker pen and old terminal: headings, notes and labels. */
	inline FSlateFontInfo Spray(int32 Size) { return Get(TEXT("RubikSprayPaint.font"), Size); }
	inline FSlateFontInfo Marker(int32 Size) { return Get(TEXT("PermanentMarker.font"), Size); }
	inline FSlateFontInfo Terminal(int32 Size) { return Get(TEXT("VT323.font"), Size); }
	inline FSlateFontInfo Text(int32 Size, bool bBold) { return Get(bBold ? TEXT("Barlow-SemiBold.font") : TEXT("Barlow-Regular.font"), Size); }
}
