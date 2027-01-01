#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "BLHUD.generated.h"

class ABLCharacter;

/** Everything on the screen during a match, drawn as if on the inside of a visor. */
UCLASS()
class FRAMES_API ABLHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	enum class EAlign : uint8 { Left, Center, Right };

	// Sizes and places are in pixels of a 1080 line screen; S turns them into real ones.
	/** Returns the width in real pixels. Y is the middle of the line. */
	float Write(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, EAlign Align = EAlign::Left, bool bBold = true, bool bWide = false);
	void Stroke(float X0, float Y0, float X1, float Y1, const FLinearColor& Color, float Thick);
	void Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color);
	/** A bar cut at a slant, leaning like the panel it belongs to. */
	void Slant(float X, float Y, float W, float H, const FLinearColor& Color);
	void Diamond(float X, float Y, float R, const FLinearColor& Fill, const FLinearColor& Rim, float Filled = 1.f);
	void Stroke(float X, float Y, float R, TArrayView<const FVector2f> Points, const FLinearColor& Color);

	void DrawScope(int32 Scope);
	void DrawMarks(const ABLCharacter& Player);
	void DrawSight(const ABLCharacter& Player);
	void DrawPanels(const ABLCharacter& Player);
	void DrawMoves(const ABLCharacter& Player);
	/** Whether they know about him, while he hides, and the key for the wall he stands at. */
	void DrawStealth(const ABLCharacter& Player);
	void DrawPopup(const ABLCharacter& Player);
	void DrawBoard(const ABLCharacter& Player);
	/** Frames per second, top right, in the style of the logo. */
	void DrawFps();
	void DrawMatch();
	void DrawGear(const ABLCharacter& Player);
	void DrawToasts();
	void Emblem(int32 Index, int32 Palette, float X, float Y, float Size);
	enum class EFace : uint8 { Plain, Spray, Marker, Terminal };
	/** Like Write, in one of the graffiti faces. */
	float Scrawl(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, EFace Face, EAlign Align = EAlign::Left, bool bShadow = true);

	float S = 1.f; // screen height / 1080
	float W = 1920.f;
	float H = 1080.f;
	double FpsFrom = 0.0; // when the current half second of counting began
	int32 FpsFrames = 0;
	int32 FpsShown = 0;

	float Lean = 0.f; // the panels tilt a little with the view
};
