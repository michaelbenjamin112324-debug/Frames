#include "BLHUD.h"
#include "BLBot.h"
#include "BLBrand.h"
#include "BLCharacter.h"
#include "BLFont.h"
#include "BLGear.h"
#include "BLMovementComponent.h"
#include "BLPlayerController.h"
#include "BLLook.h"
#include "BLProgress.h"
#include "BLSounds.h"
#include "CanvasItem.h"
#include "CanvasTypes.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GlobalRenderResources.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/Paths.h"

static const FLinearColor HudWhite(0.95f, 0.98f, 1.f, 0.95f);
static const FLinearColor HudSoft(0.80f, 0.87f, 0.90f, 0.80f);
static const FLinearColor HudRed(1.f, 0.09f, 0.03f, 1.f);
static const FLinearColor HudGlass(0.004f, 0.016f, 0.024f, 0.55f);

static FSlateFontInfo HudFont(float Pixels, bool bBold, bool bWide)
{
	const TCHAR* File = bWide ? (bBold ? TEXT("Barlow-SemiBold.font") : TEXT("Barlow-Regular.font")) : (bBold ? TEXT("BarlowCondensed-Bold.font") : TEXT("BarlowCondensed-SemiBold.font"));
	return BLFont::Get(File, FMath::Max(6, FMath::RoundToInt32(Pixels * 0.75f))); // Slate counts in points
}

/** Unreal draws no canvas text without a UFont, not even when the font comes from a file. This empty one only says: use the live glyph cache. */
static const UFont* LiveFont()
{
	static UFont* Made = nullptr;
	if (!Made) { Made = NewObject<UFont>(); Made->FontCacheType = EFontCacheType::Runtime; Made->AddToRoot(); }
	return Made;
}

/**
 * The canvas starts a new drawing pass whenever it changes from a box to a line to a word. On shelves of their own all boxes are drawn
 * in one go, then all lines, all words and all emblems. The lowest shelf is drawn last, so it lies on top.
 */
enum EShelf : int32 { Words = -2, Lines = -1, Emblems = -3, Board = -4 };
struct FOnShelf
{
	FCanvas* To;
	FOnShelf(UCanvas* Canvas, int32 Shelf) : To(Canvas->Canvas) { To->PushDepthSortKey(To->TopDepthSortKey() + Shelf); }
	~FOnShelf() { To->PopDepthSortKey(); }
};

void ABLHUD::Stroke(float X0, float Y0, float X1, float Y1, const FLinearColor& Color, float Thick)
{
	const FOnShelf Shelf(Canvas, Lines);
	DrawLine(X0, Y0, X1, Y1, Color, Thick);
}

float ABLHUD::Write(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, EAlign Align, bool bBold, bool bWide)
{
	const FSlateFontInfo Font = HudFont(Size * S, bBold, bWide);
	FVector2D Room(0.0, 0.0);
	if (FSlateApplication::IsInitialized()) { Room = FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font)); }
	const double Left = Align == EAlign::Left ? X : Align == EAlign::Center ? X - Room.X * 0.5 : X - Room.X;
	FCanvasTextItem Item(FVector2D(Left, Y - Room.Y * 0.5), FText::FromString(Text), Font, Color);
	Item.Font = LiveFont();
	Item.EnableShadow(FLinearColor(0.f, 0.02f, 0.03f, 0.7f * Color.A), FVector2D(1.2 * S, 1.2 * S));
	Item.BlendMode = SE_BLEND_Translucent;
	const FOnShelf Shelf(Canvas, Words);
	Canvas->DrawItem(Item);
	return static_cast<float>(Room.X);
}

void ABLHUD::Quad(const FVector2D& A, const FVector2D& B, const FVector2D& C, const FVector2D& D, const FLinearColor& Color)
{
	for (int32 Half = 0; Half < 2; ++Half)
	{
		FCanvasTriangleItem Item(A, Half == 0 ? B : C, Half == 0 ? C : D, GWhiteTexture);
		Item.SetColor(Color);
		Item.BlendMode = SE_BLEND_Translucent;
		Canvas->DrawItem(Item);
	}
}

void ABLHUD::Slant(float X, float Y, float Wide, float Tall, const FLinearColor& Color)
{
	const float Cut = Tall * 0.35f;
	// The left panel climbs towards the middle of the screen, the right one falls away from it
	const float Tilt = (X < W * 0.5f ? 0.05f : -0.05f) + Lean, Rise0 = 0.f, Rise1 = -Wide * Tilt;
	Quad(FVector2D(X + Cut, Y + Rise0), FVector2D(X + Wide + Cut, Y + Rise1), FVector2D(X + Wide, Y + Tall + Rise1), FVector2D(X, Y + Tall + Rise0), Color);
}

void ABLHUD::Diamond(float X, float Y, float R, const FLinearColor& Fill, const FLinearColor& Rim, float Filled)
{
	Quad(FVector2D(X, Y - R), FVector2D(X + R, Y), FVector2D(X, Y + R), FVector2D(X - R, Y), HudGlass);
	if (Filled > 0.f)
	{
		// Fills from the bottom
		const float T = FMath::Clamp(Filled, 0.f, 1.f) * 2.f * R, Low = FMath::Min(T, R), Top = Y + R - T;
		Quad(FVector2D(X, Y + R), FVector2D(X - Low, Y + R - Low), FVector2D(X + Low, Y + R - Low), FVector2D(X, Y + R), Fill);
		if (T > R)
		{
			const float Cap = 2.f * R - T;
			Quad(FVector2D(X - R, Y), FVector2D(X - Cap, Top), FVector2D(X + Cap, Top), FVector2D(X + R, Y), Fill);
		}
	}
	const float Line = 1.6f * S;
	Stroke(X, Y - R, X + R, Y, Rim, Line);
	Stroke(X + R, Y, X, Y + R, Rim, Line);
	Stroke(X, Y + R, X - R, Y, Rim, Line);
	Stroke(X - R, Y, X, Y - R, Rim, Line);
}

/** Icons are lines on a square from -1 to 1. A point beyond 5 lifts the pen. */
void ABLHUD::Stroke(float X, float Y, float R, TArrayView<const FVector2f> Points, const FLinearColor& Color)
{
	for (int32 Index = 1; Index < Points.Num(); ++Index)
	{
		const FVector2f A = Points[Index - 1], B = Points[Index];
		if (A.X < 5.f && B.X < 5.f) { Stroke(X + A.X * R, Y + A.Y * R, X + B.X * R, Y + B.Y * R, Color, 2.2f * S); }
	}
}

// ---------------------------------------------------------------- the whole picture

void ABLHUD::DrawHUD()
{
	Super::DrawHUD();
	const ABLCharacter* Player = Cast<ABLCharacter>(GetOwningPawn());
	const ABLPlayerController* PC = Cast<ABLPlayerController>(GetOwningPlayerController());
	if (!Player || !Canvas || (PC && PC->IsMenuOpen())) { FpsFrom = 0.0; return; }
	W = Canvas->ClipX;
	H = Canvas->ClipY;
	S = H / 1080.f;
	Lean = FMath::Clamp(Player->GetViewRoll() / 13.f, -1.f, 1.f) * 0.03f;

	if (const int32 Scope = Player->GetScopeView()) { DrawScope(Scope); }
	DrawMarks(*Player);
	DrawSight(*Player);
	DrawPanels(*Player);
	DrawMoves(*Player);
	DrawStealth(*Player);
	DrawPopup(*Player);
	DrawFps();
	DrawGear(*Player);
	DrawMatch();
	DrawToasts();
	if (PC && PC->IsScoreboardHeld()) { DrawBoard(*Player); }
}

float ABLHUD::Scrawl(const FString& Text, float X, float Y, float Size, const FLinearColor& Color, EFace Face, EAlign Align, bool bShadow)
{
	const int32 Points = FMath::Max(6, FMath::RoundToInt32(Size * S * 0.75f));
	const FSlateFontInfo Font = Face == EFace::Spray ? BLFont::Spray(Points) : Face == EFace::Marker ? BLFont::Marker(Points) : BLFont::Terminal(Points);
	FVector2D Room(0.0, 0.0);
	if (FSlateApplication::IsInitialized()) { Room = FVector2D(FSlateApplication::Get().GetRenderer()->GetFontMeasureService()->Measure(Text, Font)); }
	const double Left = Align == EAlign::Left ? X : Align == EAlign::Center ? X - Room.X * 0.5 : X - Room.X;
	FCanvasTextItem Item(FVector2D(Left, Y - Room.Y * 0.5), FText::FromString(Text), Font, Color);
	Item.Font = LiveFont();
	if (bShadow) { Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, 0.7f * Color.A), FVector2D(1.5 * S, 1.5 * S)); }
	Item.BlendMode = SE_BLEND_Translucent;
	const FOnShelf Shelf(Canvas, Words);
	Canvas->DrawItem(Item);
	return static_cast<float>(Room.X);
}

/** A taped-on card with the player's mark. */
void ABLHUD::Emblem(int32 Index, int32 Palette, float X, float Y, float Size)
{
	UBLProgress* Progress = UBLProgress::Get(this);
	UMaterialInstanceDynamic* Picture = Progress ? Progress->Picture(Index, Palette, true) : nullptr;
	if (!Picture) { return; }
	DrawRect(FLinearColor(0.72f, 0.65f, 0.50f, 1.f), X - 5.f * S, Y - 5.f * S, Size + 10.f * S, Size + 10.f * S);
	const FOnShelf Shelf(Canvas, Emblems);
	DrawMaterialSimple(Picture, X, Y, Size, Size);
}

/** Both sides' kills and the clock, top centre. */
void ABLHUD::DrawMatch()
{
	const ABLPlayerController* PC = Cast<ABLPlayerController>(GetOwningPlayerController());
	if (!PC) { return; }
	int32 Ours = 0, Theirs = 0;
	PC->GetSides(Ours, Theirs);
	const float Mid = W * 0.5f, Top = 26.f * S, Tall = 52.f * S, Clock = 150.f * S, Side = 86.f * S;
	const FLinearColor Paper(0.72f, 0.65f, 0.50f, 0.95f), Print(0.006f, 0.005f, 0.004f, 1.f);
	Quad(FVector2D(Mid - Clock * 0.5 - Side, Top + 3.0 * S), FVector2D(Mid - Clock * 0.5, Top), FVector2D(Mid - Clock * 0.5, Top + Tall), FVector2D(Mid - Clock * 0.5 - Side + 5.0 * S, Top + Tall - 2.0 * S), FLinearColor(0.01f, 0.47f, 0.57f, 0.95f));
	DrawRect(Paper, Mid - Clock * 0.5f, Top, Clock, Tall);
	Quad(FVector2D(Mid + Clock * 0.5, Top), FVector2D(Mid + Clock * 0.5 + Side, Top + 2.0 * S), FVector2D(Mid + Clock * 0.5 + Side - 4.0 * S, Top + Tall - 2.0 * S), FVector2D(Mid + Clock * 0.5, Top + Tall), BLBrand::Orange);
	const int32 Left = FMath::FloorToInt32(PC->GetTimeLeft());
	Scrawl(FString::FromInt(Ours), Mid - Clock * 0.5f - Side * 0.5f, Top + Tall * 0.5f, 46.f, Print, EFace::Terminal, EAlign::Center, false);
	Scrawl(FString::Printf(TEXT("%d:%02d"), Left / 60, Left % 60), Mid, Top + Tall * 0.5f, 46.f, Print, EFace::Terminal, EAlign::Center, false);
	Scrawl(FString::FromInt(Theirs), Mid + Clock * 0.5f + Side * 0.5f, Top + Tall * 0.5f, 46.f, Print, EFace::Terminal, EAlign::Center, false);
}

/** Equipment above the ammunition, the cooking grenade, and a warning for somebody else's. */
void ABLHUD::DrawGear(const ABLCharacter& Player)
{
	const UBLProgress* Progress = UBLProgress::Get(this);
	const FLinearColor Accent = Player.GetOperator().Accent;
	const float Size = 62.f * S, Row = H - 330.f * S;
	float X = W - 62.f * S - Size;
	for (int32 Slot = BLWeapons::NumGear - 1; Slot >= 0; --Slot)
	{
		const ABLCharacter::FGearSlot& Item = Player.GetGear(Slot);
		if (Item.Kind == BLWeapons::NoGear) { continue; }
		const BLWeapons::FGear& Info = BLWeapons::Gears[Item.Kind];
		const bool bHas = Item.Left > 0;
		const float Fill = bHas ? 1.f : Item.Wait / FMath::Max(0.1f, Info.Recharge);
		const FLinearColor Line = bHas ? HudWhite : FLinearColor(1.f, 1.f, 1.f, 0.35f);
		DrawRect(HudGlass, X, Row, Size, Size);
		DrawRect(FLinearColor(0.8f, 0.72f, 0.56f, 0.22f), X, Row + Size * (1.f - Fill), Size, Size * Fill);
		Stroke(X, Row, X + Size, Row, Line, 2.f * S); Stroke(X + Size, Row, X + Size, Row + Size, Line, 2.f * S);
		Stroke(X + Size, Row + Size, X, Row + Size, Line, 2.f * S); Stroke(X, Row + Size, X, Row, Line, 2.f * S);
		static const FVector2f Knife[] = { {-0.7f, 0.7f}, {-0.2f, 0.2f}, {9.f, 9.f}, {-0.45f, -0.05f}, {0.05f, 0.45f}, {9.f, 9.f}, {-0.1f, 0.1f}, {0.55f, -0.75f}, {0.75f, -0.55f}, {0.1f, 0.3f} };
		static const FVector2f Nade[] = { {-0.45f, 0.f}, {-0.45f, 0.5f}, {-0.2f, 0.75f}, {0.2f, 0.75f}, {0.45f, 0.5f}, {0.45f, 0.f}, {0.2f, -0.25f}, {-0.2f, -0.25f}, {-0.45f, 0.f}, {9.f, 9.f}, {-0.15f, -0.25f}, {-0.15f, -0.6f}, {0.25f, -0.6f}, {0.6f, 0.05f} };
		static const FVector2f Mine[] = { {-0.75f, -0.3f}, {0.f, -0.55f}, {0.75f, -0.3f}, {0.75f, 0.25f}, {0.f, 0.f}, {-0.75f, 0.25f}, {-0.75f, -0.3f}, {9.f, 9.f}, {-0.45f, 0.2f}, {-0.6f, 0.7f}, {9.f, 9.f}, {0.45f, 0.2f}, {0.6f, 0.7f} };
		Stroke(X + Size * 0.5f, Row + Size * 0.5f, Size * 0.42f, Item.Kind == BLWeapons::Knife ? MakeArrayView(Knife) : Item.Kind == BLWeapons::Grenade ? MakeArrayView(Nade) : MakeArrayView(Mine), Line);
		FString Key;
		if (Progress)
		{
			for (const FBLControl& Control : UBLProgress::Controls()) { if (FCString::Strcmp(Control.Name, Slot == 0 ? TEXT("Gear1") : TEXT("Gear2")) == 0) { Key = Progress->GetKey(Control, 0).GetDisplayName(false).ToString().Replace(TEXT("Thumb Mouse Button 2"), TEXT("M5")).Replace(TEXT("Thumb Mouse Button"), TEXT("M4")).Replace(TEXT("Middle Mouse Button"), TEXT("M3")); } }
		}
		Scrawl(FString::Printf(TEXT("%s  %d"), *Key, Item.Left), X + Size * 0.5f, Row + Size + 16.f * S, 27.f, HudWhite, EFace::Terminal, EAlign::Center);
		X -= Size + 20.f * S;
	}
	if (Player.IsTraitOn()) { Scrawl(Player.GetTrait(), W - 62.f * S, Row - 26.f * S, 32.f, Accent, EFace::Marker, EAlign::Right); }

	const float CX = W * 0.5f, CY = H * 0.5f, Cook = Player.GetCookTime();
	if (Cook >= 0.f)
	{
		const float Part = FMath::Clamp(Cook / BLWeapons::Gears[BLWeapons::Grenade].Fuse, 0.f, 1.f);
		for (int32 Tick = 0; Tick < 32; ++Tick)
		{
			const float A = Tick / 32.f * UE_TWO_PI - UE_HALF_PI;
			Stroke(CX + FMath::Cos(A) * 54.f * S, CY + FMath::Sin(A) * 54.f * S, CX + FMath::Cos(A) * 64.f * S, CY + FMath::Sin(A) * 64.f * S, Tick < Part * 32.f ? Accent : FLinearColor(1.f, 1.f, 1.f, 0.25f), 4.f * S);
		}
		Scrawl(FString::Printf(TEXT("%.1f"), BLWeapons::Gears[BLWeapons::Grenade].Fuse - Cook), CX, CY + 88.f * S, 40.f, HudWhite, EFace::Terminal, EAlign::Center);
	}
	for (TActorIterator<ABLGear> It(GetWorld()); It; ++It)
	{
		const FVector To = It->GetActorLocation() - Player.GetActorLocation();
		if (!It->IsLiveGrenade() || !It->IsFoeToPlayer() || To.Size2D() > 900.0) { continue; }
		const float A = FMath::DegreesToRadians(static_cast<float>(To.Rotation().Yaw - Player.GetControlRotation().Yaw)) - UE_HALF_PI;
		const FVector2D Out(FMath::Cos(A), FMath::Sin(A)), Across(-Out.Y, Out.X), Tip = FVector2D(CX, CY) + Out * 150.0 * S, Base = Tip - Out * 26.0 * S;
		Quad(Tip, Tip, Base + Across * 17.0 * S, Base - Across * 17.0 * S, HudRed);
		Scrawl(TEXT("Grenade"), CX, CY + 176.f * S, 36.f, HudRed, EFace::Terminal, EAlign::Center);
		break;
	}
}

/** What was just unlocked, on torn paper. */
void ABLHUD::DrawToasts()
{
	UBLProgress* Progress = UBLProgress::Get(this);
	if (!Progress) { return; }
	const double Time = GetWorld()->GetRealTimeSeconds();
	while (!Progress->Toasts.IsEmpty() && Time - Progress->Toasts[0].Time > 5.0) { Progress->Toasts.RemoveAt(0); }
	float Y = 112.f * S;
	for (const FBLToast& Toast : Progress->Toasts)
	{
		const float In = FMath::Clamp(static_cast<float>(Time - Toast.Time) / 0.15f, 0.f, 1.f), Wide = 470.f * S, Tall = 96.f * S, X = W * 0.5f - Wide * 0.5f, Top = Y - (1.f - In) * 40.f * S;
		Quad(FVector2D(X, Top + 4.0 * S), FVector2D(X + Wide, Top), FVector2D(X + Wide - 6.0 * S, Top + Tall), FVector2D(X + 5.0 * S, Top + Tall - 4.0 * S), FLinearColor(0.72f, 0.65f, 0.50f, In));
		Emblem(Toast.Emblem, Toast.Palette, X + 18.f * S, Top + 16.f * S, 64.f * S);
		Scrawl(Toast.Title, X + 108.f * S, Top + 34.f * S, 36.f, FLinearColor(0.006f, 0.005f, 0.004f, In), EFace::Marker, EAlign::Left, false);
		Scrawl(Toast.Text, X + 108.f * S, Top + 70.f * S, 28.f, FLinearColor(0.05f, 0.04f, 0.03f, In), EFace::Terminal, EAlign::Left, false);
		if (Time - Toast.Time < 0.02) { UBLSounds::Play(this, TEXT("Award"), 0.5f); }
		Y += Tall + 12.f * S;
	}
}

void ABLHUD::DrawFps()
{
	const double Now = FPlatformTime::Seconds();
	if (FpsFrom <= 0.0) { FpsFrom = Now; FpsFrames = 0; }
	else if (++FpsFrames; Now - FpsFrom >= 0.5)
	{
		FpsShown = FMath::Min(999, FMath::RoundToInt32(FpsFrames / (Now - FpsFrom)));
		FpsFrom = Now;
		FpsFrames = 0;
	}

	// Drawn on a card 176 by 82 units
	const float K = 1.1f * S, Left = W - 60.f * S - 176.f * K, Top = 38.f * S;
	auto Block = [&](float X, float Y, float Wide, float Tall) { DrawRect(BLBrand::Orange, Left + X * K, Top + Y * K, Wide * K, Tall * K); };
	for (int32 Ring = 3; Ring > 0; --Ring) // glow around the thick corner
	{
		const float Grow = Ring * 4.f;
		const FLinearColor Soft(1.f, 0.075f, 0.004f, 0.09f);
		DrawRect(Soft, Left - Grow * K, Top - Grow * K, (176.f + 2.f * Grow) * K, (9.f + 2.f * Grow) * K);
		DrawRect(Soft, Left - Grow * K, Top + (9.f + Grow) * K, (9.f + 2.f * Grow) * K, 73.f * K);
	}
	DrawRect(FLinearColor(0.003f, 0.003f, 0.0035f, 0.72f), Left, Top, 176.f * K, 82.f * K);
	Block(0.f, 0.f, 176.f, 9.f);
	Block(0.f, 9.f, 9.f, 73.f);
	Block(172.f, 20.f, 4.f, 18.f);
	Block(172.f, 46.f, 4.f, 36.f);
	Block(152.f, 78.f, 20.f, 4.f);
	Block(74.f, 78.f, 60.f, 4.f);
	Block(24.f, 78.f, 34.f, 4.f);
	BLBrand::Letters(TEXT("FPS"), 17.f, 48.5f, 3.5f, Block);
	if (FpsShown > 0)
	{
		const FString Text = FString::FromInt(FpsShown);
		BLBrand::Letters(Text, 163.f - (Text.Len() * 4 - 1) * 9.f, 21.f, 9.f, Block);
	}
}

/** Black outside a circle, a thin cross inside. */
void ABLHUD::DrawScope(int32 Scope)
{
	const float X = W * 0.5f, Y = H * 0.5f;
	const float Radius = H * (Scope == 2 ? 0.42f : 0.47f), Strip = FMath::Max(2.f, 3.f * S);
	const FLinearColor Black(0.f, 0.003f, 0.005f, 1.f), Hair(0.f, 0.f, 0.f, 0.85f);
	for (float Row = 0.f; Row < H; Row += Strip)
	{
		const float Off = FMath::Abs(Row + Strip * 0.5f - Y);
		const float Half = Off < Radius ? FMath::Sqrt(Radius * Radius - Off * Off) : 0.f;
		DrawRect(Black, 0.f, Row, X - Half, Strip + 1.f);
		DrawRect(Black, X + Half, Row, W - X - Half, Strip + 1.f);
	}
	DrawRect(Hair, X - Radius, Y - 0.75f * S, Radius - 9.f * S, 1.5f * S);
	DrawRect(Hair, X + 9.f * S, Y - 0.75f * S, Radius - 9.f * S, 1.5f * S);
	DrawRect(Hair, X - 0.75f * S, Y + 9.f * S, 1.5f * S, Radius - 9.f * S);
	DrawRect(HudRed, X - 1.5f * S, Y - 1.5f * S, 3.f * S, 3.f * S);
}

/** Damage numbers, the health of whoever was just hit, and arrows over friends. */
void ABLHUD::DrawMarks(const ABLCharacter& Player)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const FVector Right = FRotationMatrix(Player.GetControlRotation()).GetUnitAxis(EAxis::Y);
	for (const FBLHitNote& Note : Player.GetHitNotes())
	{
		const float T = static_cast<float>(Time - Note.Time) / 0.85f;
		if (T > 1.f) { continue; }
		const FVector Place = Project(Note.At + Right * (Note.Side * FMath::Min(1.f, T * 4.f)) + FVector(0, 0, 50.0 * FMath::Sqrt(FMath::Max(0.f, T))));
		if (Place.Z <= 0.0) { continue; }
		FLinearColor Color = Note.bHead ? FLinearColor(1.f, 0.62f, 0.05f) : HudWhite;
		Color.A = FMath::Min(1.f, (1.f - T) * 2.6f);
		Write(FString::FromInt(Note.Amount), Place.X, Place.Y, (Note.bHead ? 44.f : 35.f) * (1.f + 0.55f * FMath::Max(0.f, 1.f - T * 8.f)), Color, EAlign::Center);
	}
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (!It->IsAlive() || (!It->bAlly && Time - It->GetLastPlayerHit() > 2.5)) { continue; }
		const FVector Place = Project(It->GetActorLocation() + FVector(0, 0, 102));
		if (Place.Z <= 0.0) { continue; }
		const float X = Place.X, Y = Place.Y, R = 7.f * S;
		if (It->bAlly) { Quad(FVector2D(X - R, Y - R), FVector2D(X + R, Y - R), FVector2D(X, Y + R * 0.6f), FVector2D(X, Y + R * 0.6f), FLinearColor(0.04f, 0.65f, 0.86f, 0.95f)); }
		else
		{
			const float Bar = 78.f * S;
			DrawRect(FLinearColor(0.f, 0.f, 0.f, 0.6f), X - Bar * 0.5f, Y, Bar, 5.f * S);
			DrawRect(HudRed, X - Bar * 0.5f, Y, Bar * It->GetHealthFraction(), 5.f * S);
		}
	}
}

void ABLHUD::DrawSight(const ABLCharacter& Player)
{
	const float X = W * 0.5f, Y = H * 0.5f;
	const double Time = GetWorld()->GetTimeSeconds();
	if (FVector Spot; Player.GetHookSpot(Spot)) // two small brackets where the hook would hold
	{
		const FVector At = Project(Spot);
		const float R = 11.f * S, Tip = 5.f * S;
		FLinearColor Ink = Player.GetOperator().Accent;
		Ink.A = 0.85f;
		if (At.Z > 0.0) { for (const float Side : { -1.f, 1.f }) { Stroke(At.X + Side * R, At.Y - R, At.X + Side * R, At.Y + R, Ink, 2.2f * S); Stroke(At.X + Side * R, At.Y - R, At.X + Side * (R - Tip), At.Y - R, Ink, 2.2f * S); Stroke(At.X + Side * R, At.Y + R, At.X + Side * (R - Tip), At.Y + R, Ink, 2.2f * S); } }
	}
	// Aimed in, the sight on the gun or the scope does the job
	if (!Player.IsAiming() && Player.GetCoverView() < 0.5f)
	{
		const float Gap = (8.f + 0.009f * static_cast<float>(Player.GetVelocity().Size()) + 4.f * Player.GetHipSpread()) * S;
		Stroke(X - Gap - 13.f * S, Y, X - Gap, Y, HudWhite, 2.4f * S);
		Stroke(X + Gap, Y, X + Gap + 13.f * S, Y, HudWhite, 2.4f * S);
		Stroke(X, Y - Gap - 9.f * S, X, Y - Gap, HudWhite, 2.4f * S);
		Stroke(X, Y + Gap, X, Y + Gap + 9.f * S, HudWhite, 2.4f * S);
		DrawRect(HudWhite, X - 1.5f * S, Y - 1.5f * S, 3.f * S, 3.f * S);
	}
	if (Time - Player.GetLastHitTime() < 0.13)
	{
		const bool bKill = Time - Player.GetLastScoreTime() < 0.13 && Player.GetLastPoints() > 0;
		const float A = (bKill ? 11.f : 8.f) * S, B = (bKill ? 26.f : 18.f) * S;
		const FLinearColor Color = bKill ? HudRed : Player.WasHeadHit() ? FLinearColor(1.f, 0.62f, 0.05f) : FLinearColor::White;
		for (const float I : { -1.f, 1.f }) for (const float J : { -1.f, 1.f }) { Stroke(X + I * A, Y + J * A, X + I * B, Y + J * B, Color, 3.f * S); }
	}
	// An arc towards whoever is shooting
	const float Hurt = 1.f - FMath::Clamp(static_cast<float>(Time - Player.GetLastHurtTime()) / 0.6f, 0.f, 1.f);
	if (Hurt > 0.f)
	{
		const float Turn = FMath::DegreesToRadians(FMath::FindDeltaAngleDegrees(static_cast<float>(Player.GetControlRotation().Yaw), Player.GetHurtYaw())), R = 215.f * S;
		for (int32 Index = -6; Index < 6; ++Index)
		{
			const float A0 = Turn + Index * 0.05f, A1 = A0 + 0.05f, Thick = (13.f - 1.9f * FMath::Abs(Index + 0.5f)) * S;
			const FVector2D D0(FMath::Sin(A0), -FMath::Cos(A0)), D1(FMath::Sin(A1), -FMath::Cos(A1)), Mid(X, Y);
			Quad(Mid + D0 * R, Mid + D1 * R, Mid + D1 * (R + Thick), Mid + D0 * (R + Thick), FLinearColor(1.f, 0.05f, 0.01f, 0.9f * Hurt));
		}
	}
}

/** Score, health, ammunition. */
void ABLHUD::DrawPanels(const ABLCharacter& Player)
{
	const FBLStats& Stats = Player.GetStats();
	const FBLOperator& Op = Player.GetOperator();
	const float Edge = 62.f * S, Tilt = 0.05f + Lean;

	// A dark plate, so the score reads against a bright sky
	Quad(FVector2D(0.0, 34.0 * S), FVector2D(470.0 * S, 34.0 * S), FVector2D(410.0 * S, 206.0 * S), FVector2D(0.0, 206.0 * S), HudGlass);
	Write(TEXT("Score"), Edge, 56.f * S, 22.f, HudSoft, EAlign::Left, false, true);
	Scrawl(FString::FromInt(Stats.Score), Edge, 104.f * S, 74.f, HudWhite, EFace::Spray);
	Write(TEXT("Tab for scoreboard"), Edge, 190.f * S, 18.f, HudSoft, EAlign::Left, false, true);
	float X = Edge;
	struct FCount { const TCHAR* Key; int32 Value; };
	const FCount Counts[] = { { TEXT("Kills"), Stats.Kills }, { TEXT("Deaths"), Stats.Deaths }, { TEXT("Assists"), Stats.Assists } };
	for (const FCount& Count : Counts)
	{
		const float Y = 160.f * S;
		X += Write(Count.Key, X, Y, 22.f, HudSoft, EAlign::Left, false, true) + 8.f * S;
		X += Write(FString::FromInt(Count.Value), X, Y, 22.f, HudWhite, EAlign::Left, true, true) + 24.f * S;
	}

	// Health: ten cells
	const float Fill = FMath::Clamp(Player.GetHealth() / Op.Health, 0.f, 1.f);
	const FLinearColor Life = Fill < 0.35f ? HudRed : HudWhite;
	const float Row = H - 74.f * S;
	if (const UBLProgress* Progress = UBLProgress::Get(this)) { Emblem(Progress->GetEmblem(), Progress->GetPalette(), Edge, Row - 168.f * S, 84.f * S); }
	const float Wide = Write(FString::FromInt(FMath::CeilToInt32(Player.GetHealth())), Edge, Row - 40.f * S, 70.f, Life);
	Scrawl(Op.Name, Edge + Wide + 16.f * S, Row - 32.f * S, 32.f, Op.Accent, EFace::Marker);
	for (int32 Cell = 0; Cell < 10; ++Cell)
	{
		const float CellX = Edge + Cell * 43.f * S, CellY = Row - Cell * 43.f * S * Tilt, Part = FMath::Clamp(Fill * 10.f - Cell, 0.f, 1.f);
		Slant(CellX, CellY, 38.f * S, 20.f * S, HudGlass);
		if (Part > 0.f) { Slant(CellX, CellY, 38.f * S * Part, 20.f * S, Life); }
	}

	// Ammunition: one tick per round
	const float Far = W - Edge, Base = H - 112.f * S;
	const int32 Rounds = Player.GetAmmo(), Full = FMath::Max(1, Op.Magazine);
	const float Small = Write(FString::FromInt(Full), Far, Base - 34.f * S, 38.f, HudSoft, EAlign::Right);
	Write(Player.IsReloading() ? FString(TEXT("--")) : FString::FromInt(Rounds), Far - Small - 12.f * S, Base - 44.f * S, 94.f, Rounds * 4 <= Full ? HudRed : HudWhite, EAlign::Right);
	const float Span = 320.f * S, Each = Span / Full;
	if (Player.IsReloading()) { Slant(Far - Span, Base, Span, 8.f * S, HudGlass); Slant(Far - Span, Base, Span * Player.GetReloadFraction(), 8.f * S, Op.Accent); }
	else
	{
		for (int32 Round = 0; Round < Full; ++Round) { Slant(Far - Span + Round * Each, Base + Round * Each * Tilt, FMath::Max(1.f, Each - 3.f * S), 13.f * S, Round < Rounds ? Op.Accent : FLinearColor(1.f, 1.f, 1.f, 0.18f)); }
	}
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		const bool bInHand = Slot == Player.GetInHand();
		const FString Line = bInHand ? FString::Printf(TEXT("%d  %s"), Slot + 1, Player.GetHeldName(Slot)) : FString::Printf(TEXT("%d  %s   %d"), Slot + 1, Player.GetHeldName(Slot), Player.GetHeldAmmo(Slot));
		Write(Line, Far, Base + (40.f + 27.f * Slot) * S, 22.f, bInHand ? HudWhite : HudSoft, EAlign::Right, bInHand, true);
	}
}

/** Speed, multiplier, and the six moves: lit while in use. */
void ABLHUD::DrawMoves(const ABLCharacter& Player)
{
	const UBLMovementComponent* Kit = Player.GetKit();
	const FBLOperator& Op = Player.GetOperator();
	const float X = W * 0.5f, Mult = Player.GetSpeedMultiplier(), Line = H - 190.f * S;
	Quad(FVector2D(X - 150.0 * S, Line - 30.0 * S), FVector2D(X + 158.0 * S, Line - 30.0 * S), FVector2D(X + 146.0 * S, Line + 30.0 * S), FVector2D(X - 138.0 * S, Line + 30.0 * S), HudGlass); // the gun comes up behind these numbers
	Write(FString::Printf(TEXT("%.0f"), Player.GetVelocity().Size() * 0.036), X - 62.f * S, Line, 40.f, HudWhite, EAlign::Right);
	Write(TEXT("km/h"), X - 54.f * S, Line + 5.f * S, 21.f, HudSoft, EAlign::Left, false, true);
	Write(FString::Printf(TEXT("\u00D7%.1f"), Mult), X + 26.f * S, Line, 50.f, Mult > 1.f ? Op.Accent : HudWhite);
	const float Meter = 440.f * S;
	DrawRect(HudGlass, X - Meter * 0.5f, Line + 30.f * S, Meter, 5.f * S);
	DrawRect(Op.Accent, X - Meter * 0.5f, Line + 30.f * S, Meter * FMath::Clamp((Mult - 1.f) / 3.f, 0.f, 1.f), 5.f * S);

	static const FVector2f Up(9.f, 9.f); // lifts the pen
	static const FVector2f Sprint[] = { { -.7f, -.6f }, { -.1f, 0.f }, { -.7f, .6f }, Up, { .1f, -.6f }, { .7f, 0.f }, { .1f, .6f } };
	static const FVector2f Jump[] = { { -.6f, 0.f }, { 0.f, -.6f }, { .6f, 0.f }, Up, { -.6f, .65f }, { 0.f, .05f }, { .6f, .65f } };
	static const FVector2f Slide[] = { { -.8f, .6f }, { .8f, .6f }, Up, { -.5f, .25f }, { .25f, 0.f }, { .65f, -.5f } };
	static const FVector2f Wall[] = { { -.6f, -.8f }, { -.6f, .8f }, Up, { -.15f, .55f }, { .25f, .1f }, { 0.f, -.25f }, { .45f, -.6f } };
	static const FVector2f Climb[] = { { .7f, -.25f }, { 0.f, -.25f }, { 0.f, .7f }, Up, { -.6f, .7f }, { -.6f, -.6f }, { -.2f, -.6f } };
	static const FVector2f Hook[] = { { -.7f, .7f }, { .5f, -.5f }, Up, { 0.f, -.65f }, { .65f, -.65f }, { .65f, 0.f } };
	struct FMove { const TCHAR* Key; const TCHAR* Name; TArrayView<const FVector2f> Icon; bool bOn; };
	const float Cool = Kit->GetGrappleCooldownLeft();
	const bool bSprint = Player.IsSprintHeld() && Kit->IsMovingOnGround() && !Kit->IsSliding() && !Player.IsAiming() && Player.GetVelocity().Size() > 620.0;
	const FMove Moves[] =
	{
		{ TEXT("Shift"), TEXT("Sprint"),   MakeArrayView(Sprint), bSprint },
		{ TEXT("Space"), TEXT("Jump"),     MakeArrayView(Jump),   Kit->IsFalling() },
		{ TEXT("C"),     TEXT("Slide"),    MakeArrayView(Slide),  Kit->IsSliding() },
		{ Kit->IsWallRunning() || Kit->IsHanging() ? TEXT("E") : TEXT("W"), Kit->IsHanging() ? TEXT("Hold on") : Kit->IsWallRunning() ? TEXT("Hang") : TEXT("Wall run"), MakeArrayView(Wall), Kit->IsWallRunning() || Kit->IsHanging() },
		{ TEXT("W"),     Kit->IsPeeking() ? TEXT("Peek") : TEXT("Climb"), MakeArrayView(Climb), Kit->IsMantling() || Kit->IsOnEdge() },
		{ TEXT("Q"),     Kit->IsFrameGrappling() ? TEXT("Frame") : TEXT("Grapple"), MakeArrayView(Hook),   Kit->IsGrappling() },
	};
	const float Step = 104.f * S, R = 36.f * S, Y = H - 112.f * S;
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const FMove& Move = Moves[Index];
		const bool bWait = Index == 5 && Cool > 0.f;
		const float At = X + (Index - 2.5f) * Step;
		const FLinearColor Ink = Move.bOn ? FLinearColor(0.01f, 0.015f, 0.02f) : bWait ? FLinearColor(1.f, 1.f, 1.f, 0.5f) : HudWhite;
		if (Move.bOn) { Diamond(At, Y, R + 5.f * S, FLinearColor(Op.Accent.R, Op.Accent.G, Op.Accent.B, 0.35f), FLinearColor(0.f, 0.f, 0.f, 0.f)); }
		Diamond(At, Y, R, bWait ? FLinearColor(0.75f, 0.88f, 0.95f, 0.35f) : Op.Accent, Move.bOn ? FLinearColor::White : FLinearColor(0.76f, 0.88f, 0.94f, bWait ? 0.3f : 0.65f), Move.bOn ? 1.f : bWait ? 1.f - Cool / Kit->GrappleCooldown : 0.f);
		Stroke(At, Y, 15.f * S, Move.Icon, Ink);
		if (Index == 5) // one mark for each hook that is ready
		{
			for (int32 One = 0; One < UBLMovementComponent::NumHooks; ++One) { DrawRect(One < Kit->GetHooks() ? Op.Accent : HudGlass, At + (One ? 3.f : -17.f) * S, Y - R - 12.f * S, 14.f * S, 5.f * S); }
		}
		Write(Move.Key, At, Y + 52.f * S, 22.f, HudWhite, EAlign::Center, true, true);
		Write(bWait ? FString::Printf(TEXT("%.1f"), Cool) : FString(Move.Name), At, Y + 76.f * S, 18.f, HudSoft, EAlign::Center, false, true);
	}
}

void ABLHUD::DrawStealth(const ABLCharacter& Player)
{
	const UBLMovementComponent* Kit = Player.GetKit();
	const float X = W * 0.5f, Y = H - 262.f * S;
	if (Kit->IsHanging()) // how long his arm holds out
	{
		const float Left = Kit->GetHangLeft(), Wide = 190.f * S;
		const FLinearColor Arm = Left < 0.25f ? HudRed : Player.GetOperator().Accent;
		Write(Kit->IsHandDragging() ? TEXT("Braking") : TEXT("Hold E"), X, Y - 14.f * S, 24.f, HudWhite, EAlign::Center, true, true);
		DrawRect(HudGlass, X - Wide * 0.5f, Y + 6.f * S, Wide, 6.f * S);
		DrawRect(Arm, X - Wide * 0.5f, Y + 6.f * S, Wide * Left, 6.f * S);
		return;
	}
	const bool bHiding = Kit->IsInCover() || (Kit->IsCrouching() && !Kit->IsSliding());
	if (!bHiding)
	{
		if (!Kit->MayTakeCover() || Player.GetVelocity().Size2D() > 330.0) { return; }
		Write(TEXT("E"), X - 8.f * S, Y, 24.f, Player.GetOperator().Accent, EAlign::Right, true, true);
		Write(TEXT("Take cover"), X + 2.f * S, Y, 22.f, HudSoft, EAlign::Left, false, true);
		return;
	}
	const float Sure = Player.GetNoticed();
	const bool bSeen = Sure > 1.5f;
	const FLinearColor Ink = bSeen ? HudRed : Sure > 0.3f ? BLBrand::Orange : HudWhite;
	Write(bSeen ? TEXT("Seen") : Sure >= 1.f ? TEXT("They know you are near") : Sure > 0.3f ? TEXT("Somebody noticed something") : TEXT("Hidden"), X, Y - 14.f * S, 24.f, Ink, EAlign::Center, true, true);
	const float Long = 190.f * S;
	DrawRect(HudGlass, X - Long * 0.5f, Y + 6.f * S, Long, 5.f * S);
	DrawRect(Ink, X - Long * 0.5f, Y + 6.f * S, Long * FMath::Clamp(Sure, 0.f, 1.f), 5.f * S);
	if (Kit->IsInCover() && !Player.IsLeaningOut() && !Player.IsAiming())
	{
		const int32 End = Kit->GetCoverEnd(Player.GetControlRotation().Vector());
		if (End != 0 || Kit->IsCoverLow()) { Write(End != 0 ? TEXT("Aim to lean out") : TEXT("Aim to look over"), X, Y + 30.f * S, 20.f, HudSoft, EAlign::Center, false, true); }
	}
}

/** Points after a kill, an assist or a death. */
void ABLHUD::DrawPopup(const ABLCharacter& Player)
{
	const float Since = static_cast<float>(GetWorld()->GetTimeSeconds() - Player.GetLastScoreTime());
	if (Since > 1.7f) { return; }
	const bool bGood = Player.GetLastPoints() > 0;
	const float Alpha = FMath::Clamp((1.7f - Since) * 2.5f, 0.f, 1.f), Grow = 1.35f - 0.35f * FMath::Min(1.f, Since / 0.12f);
	const float X = W * 0.5f - 60.f * S, Y = H * 0.5f + 148.f * S;
	FLinearColor Main = bGood ? Player.GetOperator().Accent : HudRed, Bright = HudWhite, Fill = Main;
	Main.A = Bright.A = Alpha;
	Fill.A = 0.45f * Alpha;
	Diamond(X - 60.f * S, Y, 25.f * S * Grow, Fill, Main, bGood ? 1.f : 0.f);
	const float Wide = Write(FString(bGood ? TEXT("+") : TEXT("")) + FString::FromInt(Player.GetLastPoints()), X - 22.f * S, Y, 66.f * Grow, bGood ? Bright : Main);
	FString What = Player.GetLastEvent(), Speed;
	Player.GetLastEvent().Split(TEXT("|"), &What, &Speed);
	const float Next = X - 22.f * S + Wide + 18.f * S;
	Scrawl(What, Next, Y - (Speed.IsEmpty() ? 0.f : 14.f) * S, 27.f, Bright, EFace::Marker);
	if (!Speed.IsEmpty()) { Write(Speed, Next, Y + 15.f * S, 22.f, Main, EAlign::Left, true, true); }
}

/** Everyone in the match, while Tab is held. */
void ABLHUD::DrawBoard(const ABLCharacter& Player)
{
	struct FRow { FString Name; int32 Score; int32 Kills; int32 Deaths; int32 Assists; bool bMe; };
	const FBLStats& Stats = Player.GetStats();
	const FLinearColor Accent = Player.GetOperator().Accent;
	TArray<FRow> Sides[2];
	Sides[0].Add({ TEXT("You"), Stats.Score, Stats.Kills, Stats.Deaths, Stats.Assists, true });
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { Sides[It->bAlly ? 0 : 1].Add({ It->Label, It->Score, It->Kills, It->Deaths, It->Assists, false }); }

	const FOnShelf Shelf(Canvas, Board); // over everything else
	const float Wide = 1080.f * S, Left = (W - Wide) * 0.5f, Line = 54.f * S, Pad = 46.f * S;
	const float Tall = (Sides[0].Num() + Sides[1].Num() + 2) * Line + 150.f * S;
	float Y = FMath::Max(40.f * S, H * 0.44f - Tall * 0.5f);
	DrawRect(FLinearColor(0.003f, 0.008f, 0.012f, 0.93f), Left, Y, Wide, Tall);
	Y += 56.f * S;
	const float Columns[4] = { Left + Wide * 0.52f, Left + Wide * 0.66f, Left + Wide * 0.81f, Left + Wide - Pad };
	const TCHAR* Heads[4] = { TEXT("Score"), TEXT("Kills"), TEXT("Deaths"), TEXT("Assists") };
	for (int32 Side = 0; Side < 2; ++Side)
	{
		Write(Side == 0 ? TEXT("Your side") : TEXT("Enemies"), Left + Pad, Y, 38.f, HudWhite);
		for (int32 Index = 0; Index < 4; ++Index) { Write(Heads[Index], Columns[Index], Y, 22.f, HudSoft, EAlign::Right, true, true); }
		Y += Line;
		Sides[Side].Sort([](const FRow& A, const FRow& B) { return A.Score > B.Score; });
		for (const FRow& Row : Sides[Side])
		{
			const FLinearColor Ink = Row.bMe ? Accent : HudWhite;
			DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.12f), Left + Pad, Y - Line * 0.5f, Wide - Pad * 2.f, 1.f);
			Write(Row.Name, Left + Pad, Y, 26.f, Ink, EAlign::Left, Row.bMe, true);
			const int32 Values[4] = { Row.Score, Row.Kills, Row.Deaths, Row.Assists };
			for (int32 Index = 0; Index < 4; ++Index) { Write(FString::FromInt(Values[Index]), Columns[Index], Y, 26.f, Ink, EAlign::Right, Row.bMe, true); }
			Y += Line;
		}
		Y += 14.f * S;
	}
	Write(FString::Printf(TEXT("K/D %.2f        %d points from speed        Top speed %.0f km/h"), static_cast<float>(Stats.Kills) / FMath::Max(1, Stats.Deaths), Stats.SpeedPoints, Stats.TopSpeed * 0.036f),
		Left + Pad, Y + 6.f * S, 23.f, HudSoft, EAlign::Left, false, true);
}
