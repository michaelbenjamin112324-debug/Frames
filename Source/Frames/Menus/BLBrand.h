#pragma once

#include "CoreMinimal.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SLeafWidget.h"

/** The Frames mark and the frame counter: same orange, same blocky letters. All drawn in code, so there are no pictures to import. */
namespace BLBrand
{
	inline const FLinearColor Orange(1.f, 0.075f, 0.004f, 1.f);
	inline const FLinearColor Black(0.003f, 0.003f, 0.0035f, 1.f);

	/** Three wide, five tall, row by row. */
	inline const TCHAR* Glyph(TCHAR Letter)
	{
		static const TCHAR* const Digits[] = {
			TEXT("111101101101111"), TEXT("010110010010111"), TEXT("111001111100111"), TEXT("111001111001111"), TEXT("101101111001001"),
			TEXT("111100111001111"), TEXT("111100111101111"), TEXT("111001010010010"), TEXT("111101111101111"), TEXT("111101111001111") };
		if (Letter >= TEXT('0') && Letter <= TEXT('9')) { return Digits[Letter - TEXT('0')]; }
		return Letter == TEXT('F') ? TEXT("111100110100100") : Letter == TEXT('P') ? TEXT("111101111100100") : TEXT("111100111001111"); // else S
	}

	/** Calls Draw(X, Y, Wide, Tall) for every block. Blocks next to each other in a row are joined. */
	template <typename DrawType>
	void Letters(const FString& Text, float X, float Y, float Unit, DrawType Draw)
	{
		for (int32 Index = 0; Index < Text.Len(); ++Index, X += 4.f * Unit)
		{
			const TCHAR* Bits = Glyph(Text[Index]);
			for (int32 Row = 0; Row < 5; ++Row)
			{
				for (int32 Column = 0; Column < 3; ++Column)
				{
					int32 Run = 0;
					while (Column + Run < 3 && Bits[Row * 3 + Column + Run] == TEXT('1')) { ++Run; }
					if (Run > 0) { Draw(X + Column * Unit, Y + Row * Unit, Run * Unit, Unit); Column += Run; }
				}
			}
		}
	}
}

/** Black F with an orange glow and a frame counter in its corner. */
class SBLLogo : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBLLogo) : _Size(150.f) {}
		SLATE_ARGUMENT(float, Size)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs)
	{
		Size = InArgs._Size;
		SetCanTick(false);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D(Size, Size); }

	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override
	{
		// The drawing is 680 units square and starts at 170, 170
		const float K = Size / 680.f;
		const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
		auto Box = [&](int32 Layer, float X, float Y, float Wide, float Tall, const FLinearColor& Color)
		{
			FSlateDrawElement::MakeBox(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(FVector2f(Wide * K, Tall * K), FSlateLayoutTransform(FVector2f((X - 170.f) * K, (Y - 170.f) * K))), White, ESlateDrawEffect::None, Color);
		};
		auto Outline = [&](int32 Layer, TArrayView<const FVector2f> Points, float Thick, float Alpha)
		{
			TArray<FVector2f> Path;
			for (const FVector2f& Point : Points) { Path.Add(FVector2f((Point.X - 170.f) * K, (Point.Y - 170.f) * K)); }
			FLinearColor Color = BLBrand::Orange;
			Color.A = Alpha;
			FSlateDrawElement::MakeLines(OutDrawElements, Layer, AllottedGeometry.ToPaintGeometry(), Path, ESlateDrawEffect::None, Color, true, FMath::Max(1.f, Thick * K));
		};
		static const FVector2f Letter[] = { {226.f, 206.f}, {798.f, 206.f}, {798.f, 316.f}, {336.f, 316.f}, {336.f, 454.f}, {640.f, 454.f}, {640.f, 564.f}, {336.f, 564.f}, {336.f, 818.f}, {226.f, 818.f}, {226.f, 206.f} };

		// Wide faint lines under narrow bright ones make the glow
		static const float Glow[][2] = { {84.f, 0.07f}, {62.f, 0.10f}, {42.f, 0.15f}, {26.f, 0.28f} };
		for (const auto& Ring : Glow)
		{
			Outline(LayerId, MakeArrayView(Letter), Ring[0], Ring[1]);
		}
		Box(LayerId + 1, 226.f, 206.f, 572.f, 110.f, BLBrand::Black);
		Box(LayerId + 1, 226.f, 316.f, 110.f, 502.f, BLBrand::Black);
		Box(LayerId + 1, 336.f, 454.f, 304.f, 110.f, BLBrand::Black);
		Outline(LayerId + 2, MakeArrayView(Letter), 10.f, 1.f);

		auto Block = [&](float X, float Y, float Wide, float Tall) { Box(LayerId + 2, X, Y, Wide, Tall, BLBrand::Orange); };
		BLBrand::Letters(TEXT("144"), 556.f, 708.f, 22.f, Block);
		BLBrand::Letters(TEXT("FPS"), 420.f, 768.f, 10.f, Block);
		Block(780.f, 352.f, 18.f, 96.f);
		Block(780.f, 478.f, 18.f, 96.f);
		Block(780.f, 604.f, 18.f, 66.f);
		return LayerId + 2;
	}

private:
	float Size = 150.f;
};
