#pragma once

#include "CoreMinimal.h"
#include "Fonts/SlateFontInfo.h"
#include "Misc/Paths.h"

/** The fonts in Content/Fonts (Barlow, SIL Open Font License). They are .ttf files named .font, so the editor does not try to import them. */
namespace BLFont
{
	inline FSlateFontInfo Title(int32 Size) { return FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Fonts/BarlowCondensed-Bold.font"), Size); }
	/** Spray can, marker pen and old terminal: headings, notes and labels. */
	inline FSlateFontInfo Spray(int32 Size) { return FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Fonts/RubikSprayPaint.font"), Size); }
	inline FSlateFontInfo Marker(int32 Size) { return FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Fonts/PermanentMarker.font"), Size); }
	inline FSlateFontInfo Terminal(int32 Size) { return FSlateFontInfo(FPaths::ProjectContentDir() / TEXT("Fonts/VT323.font"), Size); }
	inline FSlateFontInfo Text(int32 Size, bool bBold) { return FSlateFontInfo(FPaths::ProjectContentDir() / (bBold ? TEXT("Fonts/Barlow-SemiBold.font") : TEXT("Fonts/Barlow-Regular.font")), Size); }
}
