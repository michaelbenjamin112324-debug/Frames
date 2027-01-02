#include "BLPages.h"
#include "BLBrand.h"
#include "BLFont.h"
#include "BLMaps.h"
#include "BLLook.h"
#include "BLProgress.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor PageOrange(1.f, 0.075f, 0.004f), PageInk(0.83f, 0.78f, 0.67f), PageDim(0.45f, 0.40f, 0.33f), PageCard(0.09f, 0.08f, 0.07f);

UBLProgress* SBLPages::Data() const { return UBLProgress::Get(Owner.Get()); }

void SBLPages::Close()
{
	if (UBLProgress* Progress = Data()) { Progress->Save(); }
	if (ABLPlayerController* PC = Owner.Get()) { PC->ClosePage(); }
}

// ---------------------------------------------------------------- pieces

TSharedRef<SWidget> SBLPages::Words(const FString& Text, int32 Size, const FLinearColor& Color, bool bMarker) const
{
	return SNew(STextBlock).Text(FText::FromString(Text)).Font(bMarker ? BLFont::Marker(Size) : BLFont::Text(Size, true)).ColorAndOpacity(Color);
}

TSharedRef<SWidget> SBLPages::Live(TFunction<FString()> Get, int32 Size, const FLinearColor& Color) const
{
	return SNew(STextBlock).Text_Lambda([Get]() { return FText::FromString(Get()); }).Font(BLFont::Terminal(Size)).ColorAndOpacity(Color);
}

TSharedRef<SButton> SBLPages::Push(const TSharedRef<SWidget>& Content, TFunction<void()> Click, TFunction<bool()> Lit) const
{
	return SNew(SButton)
		.ContentPadding(FMargin(12.f, 7.f))
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.ButtonColorAndOpacity_Lambda([Lit]() { return FSlateColor(Lit && Lit() ? PageOrange : PageCard); })
		.OnClicked_Lambda([Click]() { Click(); return FReply::Handled(); })
		[ Content ];
}

TSharedRef<SWidget> SBLPages::Picture(int32 Emblem, TFunction<int32()> Palette, float Size) const
{
	return SNew(SBox).WidthOverride(Size).HeightOverride(Size)
		[ SNew(SImage).Image_Lambda([this, Emblem, Palette, Size]() -> const FSlateBrush* { UBLProgress* Progress = Data(); return Progress ? Progress->Brush(Emblem, Palette(), Size) : nullptr; }) ];
}

void SBLPages::AddNumber(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<float&()> Value, float Low, float High, float Step, TFunction<FString(float)> Show) const
{
	const auto Move = [Value, Low, High](float By) { float& V = Value(); V = FMath::Clamp(V + By, Low, High); };
	Box->AddSlot().AutoHeight().Padding(0.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(260.f)[ Words(Name, 16, PageInk) ] ]
		+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(56.f)[ Push(Words(TEXT("-"), 18, PageInk), [Move, Step]() { Move(-Step); }, nullptr) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(110.f).HAlign(HAlign_Center)[ Live([Value, Show]() { return Show(Value()); }, 26, PageInk) ] ]
		+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(56.f)[ Push(Words(TEXT("+"), 18, PageInk), [Move, Step]() { Move(Step); }, nullptr) ] ]
	];
}

void SBLPages::AddSwitch(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<bool&()> Value) const
{
	Box->AddSlot().AutoHeight().Padding(0.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(260.f)[ Words(Name, 16, PageInk) ] ]
		+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(110.f)[ Push(Live([Value]() { return FString(Value() ? TEXT("On") : TEXT("Off")); }, 24, PageInk), [Value]() { bool& V = Value(); V = !V; }, [Value]() { return Value(); }) ] ]
	];
}

// ---------------------------------------------------------------- emblems and achievements

TSharedRef<SWidget> SBLPages::Emblems()
{
	const auto Worn = [this]() { const UBLProgress* Progress = Data(); return Progress ? Progress->GetEmblem() : 0; };
	const auto Color = [this]() { const UBLProgress* Progress = Data(); return Progress ? Progress->GetPalette() : 0; };
	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox);
	Left->AddSlot().AutoHeight()[ Words(TEXT("Emblem"), 26, PageInk, true) ];
	TSharedPtr<SHorizontalBox> Row;
	for (int32 Index = 0; Index < UBLProgress::Emblems().Num(); ++Index)
	{
		if (Index % 6 == 0) { Row = SNew(SHorizontalBox); Left->AddSlot().AutoHeight().Padding(0.f, 5.f)[ Row.ToSharedRef() ]; }
		const UBLProgress* Progress = Data();
		const bool bOwned = Progress && Progress->OwnsEmblem(Index);
		const TSharedRef<SButton> Button = Push(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Picture(Index, Color, 78.f) ]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Live([Index, bOwned]() { return FString(bOwned ? UBLProgress::Emblems()[Index].Name : TEXT("Locked")); }, 16, PageInk) ],
			[this, Index, Color]() { if (UBLProgress* P = Data()) { P->Wear(Index, Color()); } }, [Worn, Index]() { return Worn() == Index; });
		Button->SetEnabled(bOwned);
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(108.f)[ Button ] ];
	}
	Left->AddSlot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)[ Words(TEXT("Colours"), 26, PageInk, true) ];
	for (int32 Index = 0; Index < UBLProgress::Palettes().Num(); ++Index)
	{
		if (Index % 6 == 0) { Row = SNew(SHorizontalBox); Left->AddSlot().AutoHeight().Padding(0.f, 5.f)[ Row.ToSharedRef() ]; }
		const UBLProgress* Progress = Data();
		const bool bOwned = Progress && Progress->OwnsPalette(Index);
		const FBLPalette& Item = UBLProgress::Palettes()[Index];
		const auto Swatch = [](const FLinearColor& Paint, float Wide) { return SNew(SBox).WidthOverride(Wide).HeightOverride(30.f)[ SNew(SBorder).BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush")).BorderBackgroundColor(Paint) ]; };
		const TSharedRef<SButton> Button = Push(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[ Swatch(Item.Main, 40.f) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Swatch(Item.Shade, 14.f) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Swatch(Item.Ground, 24.f) ]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[ Live([Index, bOwned]() { return FString(bOwned ? UBLProgress::Palettes()[Index].Name : TEXT("Locked")); }, 16, PageInk) ],
			[this, Index, Worn]() { if (UBLProgress* P = Data()) { P->Wear(Worn(), Index); } }, [Color, Index]() { return Color() == Index; });
		Button->SetEnabled(bOwned);
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(108.f)[ Button ] ];
	}

	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const UBLProgress* Progress = Data();
	List->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Words(FString::Printf(TEXT("Achievements  %d / %d"), Progress ? Progress->CountDone() : 0, UBLProgress::Achievements().Num()), 26, PageInk, true) ];
	for (const FBLAchievement& Item : UBLProgress::Achievements())
	{
		const float Value = Progress ? FMath::Min(Progress->Value(Item.Count), Item.Goal) : 0.f, Goal = Item.Goal, Scale = Item.Count == EBLCount::Top ? 0.036f : 1.f;
		const bool bDone = Value >= Goal;
		const int32 Shown = Item.Emblem >= 0 ? Item.Emblem : 0, Paint = Item.Palette >= 0 ? Item.Palette : 0;
		List->AddSlot().AutoHeight().Padding(0.f, 5.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 14.f, 0.f)[ Picture(Shown, [Paint]() { return Paint; }, 48.f) ]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SBox).WidthOverride(380.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Words(Item.Name, 16, PageInk) ]
					+ SVerticalBox::Slot().AutoHeight()[ Words(Item.Text, 11, PageDim) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 4.f)[ SNew(SBox).HeightOverride(5.f)[ SNew(SProgressBar).FillColorAndOpacity(FSlateColor(PageOrange)).Percent(TOptional<float>(Value / Goal)) ] ]
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)
			[ Live([bDone, Value, Goal, Scale]() { return bDone ? FString(TEXT("Done")) : FString::Printf(TEXT("%.0f / %.0f"), FMath::FloorToFloat(Value * Scale), Goal * Scale); }, 20, bDone ? PageOrange : PageDim) ]
		];
	}
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 60.f, 0.f)[ Left ]
		+ SHorizontalBox::Slot().AutoWidth()[ List ];
}

// ---------------------------------------------------------------- controls

TSharedRef<SWidget> SBLPages::Controls()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	List->AddSlot().AutoHeight()[ Words(TEXT("Click a box, then press the key or button you want there. Escape cancels."), 14, PageDim) ];
	const TArrayView<const FBLControl> All = UBLProgress::Controls();
	for (int32 Line = 0; Line < All.Num(); ++Line)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(210.f)[ Words(All[Line].Label, 16, PageInk) ] ];
		for (int32 Place = 0; Place < 3; ++Place)
		{
			const bool bStick = Place == 2 && All[Line].Scale != 0.f;
			const TSharedRef<SButton> Button = Push(
				Live([this, Line, Place, bStick]()
				{
					if (bStick) { return FString(TEXT("Left stick")); }
					if (WaitLine == Line && WaitPlace == Place) { return FString(Place == 2 ? TEXT("Press a button") : TEXT("Press a key")); }
					const UBLProgress* Progress = Data();
					const FKey Key = Progress ? Progress->GetKey(UBLProgress::Controls()[Line], Place) : FKey(EKeys::Invalid);
					return Key.IsValid() ? Key.GetDisplayName(false).ToString() : FString(TEXT("-"));
				}, 20, PageInk),
				[this, Line, Place]() { WaitLine = Line; WaitPlace = Place; }, [this, Line, Place]() { return WaitLine == Line && WaitPlace == Place; });
			Button->SetEnabled(!bStick);
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(230.f)[ Button ] ];
		}
		List->AddSlot().AutoHeight().Padding(0.f, 3.f)[ Row ];
	}
	List->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 14.f)[ Push(Words(TEXT("Reset all controls"), 16, PageInk), [this]() { if (UBLProgress* P = Data()) { P->ResetKeys(); } }, nullptr) ];
	return List;
}

bool SBLPages::Give(const FKey& Key)
{
	if (WaitLine < 0) { return false; }
	const bool bRight = Key.IsGamepadKey() == (WaitPlace == 2);
	if (Key != EKeys::Escape && !bRight) { return true; } // a mouse click cannot go into the controller column
	if (UBLProgress* Progress = Data(); Progress && Key != EKeys::Escape) { Progress->SetKey(UBLProgress::Controls()[WaitLine], WaitPlace, Key); }
	WaitLine = -1;
	return true;
}

FReply SBLPages::OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	if (KeyEvent.IsRepeat() && WaitLine >= 0) { return FReply::Handled(); }
	return Give(KeyEvent.GetKey()) ? FReply::Handled() : SCompoundWidget::OnPreviewKeyDown(Geometry, KeyEvent);
}

FReply SBLPages::OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	return Give(MouseEvent.GetEffectingButton()) ? FReply::Handled() : SCompoundWidget::OnPreviewMouseButtonDown(Geometry, MouseEvent);
}

FReply SBLPages::OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent)
{
	return Give(MouseEvent.GetWheelDelta() > 0.f ? EKeys::MouseScrollUp : EKeys::MouseScrollDown) ? FReply::Handled() : SCompoundWidget::OnMouseWheel(Geometry, MouseEvent);
}

FReply SBLPages::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	const FKey Key = KeyEvent.GetKey();
	if ((Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) && !KeyEvent.IsRepeat())
	{
		Close();
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, KeyEvent);
}

// ---------------------------------------------------------------- settings

TSharedRef<SWidget> SBLPages::Settings()
{
	TSharedRef<SVerticalBox> Left = SNew(SVerticalBox), Right = SNew(SVerticalBox);
	UBLProgress* P = Data();
	if (!P) { return Left; }
	const TWeakObjectPtr<UBLProgress> Weak = P;
	// The subsystem lives as long as the game, longer than any menu. The spare only keeps the compiler and a closing editor happy.
	static float SpareNumber = 0.f;
	static bool bSpareSwitch = false;
	const auto Number = [Weak](float UBLProgress::* Field) { return [Weak, Field]() -> float& { UBLProgress* Progress = Weak.Get(); return Progress ? Progress->*Field : SpareNumber; }; };
	const auto Switch = [Weak](bool UBLProgress::* Field) { return [Weak, Field]() -> bool& { UBLProgress* Progress = Weak.Get(); return Progress ? Progress->*Field : bSpareSwitch; }; };
	const auto Plain = [](float V) { return FString::Printf(TEXT("%.1f"), V); };
	const auto Percent = [](float V) { return FString::Printf(TEXT("%.0f %%"), V * 100.f); };
	Left->AddSlot().AutoHeight()[ Words(TEXT("Game"), 26, PageInk, true) ];
	AddNumber(Left, TEXT("Field of view"), Number(&UBLProgress::FieldOfView), 80.f, 120.f, 5.f, [](float V) { return FString::Printf(TEXT("%.0f"), V); });
	AddNumber(Left, TEXT("Effects"), Number(&UBLProgress::Effects), 0.f, 1.f, 0.1f, Percent);
	TSharedRef<SHorizontalBox> Skills = SNew(SHorizontalBox);
	Skills->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(260.f)[ Words(TEXT("Enemies"), 16, PageInk) ] ];
	const TCHAR* const Names[] = { TEXT("Easy"), TEXT("Normal"), TEXT("Hard") };
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Skills->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)[ Push(Words(Names[Index], 15, PageInk), [Weak, Index]() { if (UBLProgress* Progress = Weak.Get()) { Progress->Skill = Index; } }, [Weak, Index]() { const UBLProgress* Progress = Weak.Get(); return Progress && Progress->Skill == Index; }) ];
	}
	Left->AddSlot().AutoHeight().Padding(0.f, 4.f)[ Skills ];
	TSharedRef<SHorizontalBox> Looks = SNew(SHorizontalBox);
	Looks->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(260.f)[ Words(TEXT("Graphics"), 16, PageInk) ] ];
	const TCHAR* const Levels[] = { TEXT("120 fps"), TEXT("Balanced"), TEXT("Best") };
	const TWeakObjectPtr<ABLPlayerController> Control = Owner;
	for (int32 Index = 0; Index < 3; ++Index)
	{
		Looks->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)[ Push(Words(Levels[Index], 15, PageInk), [Weak, Control, Index]() { if (UBLProgress* Progress = Weak.Get()) { Progress->Graphics = Index; } if (ABLPlayerController* PC = Control.Get()) { PC->ApplyGraphics(); } }, [Weak, Index]() { const UBLProgress* Progress = Weak.Get(); return Progress && Progress->Graphics == Index; }) ];
	}
	Left->AddSlot().AutoHeight().Padding(0.f, 4.f)[ Looks ];
	TSharedRef<SHorizontalBox> Light = SNew(SHorizontalBox);
	Light->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(260.f)[ Words(TEXT("Brightness"), 16, PageInk) ] ];
	Light->AddSlot().AutoWidth().VAlign(VAlign_Center)
	[
		SNew(SBox).WidthOverride(260.f).HeightOverride(30.f)
		[
			SNew(SSlider).MinValue(-1.5f).MaxValue(1.5f).StepSize(0.1f).SliderBarColor(PageInk).SliderHandleColor(BLBrand::Orange)
			.Value_Lambda([Weak]() { const UBLProgress* Progress = Weak.Get(); return Progress ? Progress->Brightness : 0.f; })
			.OnValueChanged_Lambda([Weak, Control](float V)
			{
				if (UBLProgress* Progress = Weak.Get()) { Progress->Brightness = FMath::Abs(V) < 0.06f ? 0.f : V; } // the middle is easy to find again
				if (ABLPlayerController* PC = Control.Get()) { BLLook::Dress(PC->GetWorld()); }
			})
		]
	];
	Light->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(14.f, 0.f, 0.f, 0.f)[ Live([Weak]() { const UBLProgress* Progress = Weak.Get(); return FString::Printf(TEXT("%.0f %%"), 100.f + (Progress ? Progress->Brightness : 0.f) * 50.f); }, 16, PageInk) ];
	Left->AddSlot().AutoHeight().Padding(0.f, 4.f)[ Light ];
	Left->AddSlot().AutoHeight().Padding(0.f, 18.f, 0.f, 0.f)[ Words(TEXT("Holding or tapping"), 26, PageInk, true) ];
	AddSwitch(Left, TEXT("Tap to aim"), Switch(&UBLProgress::bToggleAim));
	AddSwitch(Left, TEXT("Tap to sprint"), Switch(&UBLProgress::bToggleSprint));
	AddSwitch(Left, TEXT("Always sprint"), Switch(&UBLProgress::bAlwaysSprint));
	Right->AddSlot().AutoHeight()[ Words(TEXT("Looking around"), 26, PageInk, true) ];
	AddNumber(Right, TEXT("Mouse speed"), Number(&UBLProgress::MouseSpeed), 0.1f, 4.f, 0.1f, Plain);
	AddNumber(Right, TEXT("Controller, left and right"), Number(&UBLProgress::PadSpeedX), 0.2f, 3.f, 0.1f, Plain);
	AddNumber(Right, TEXT("Controller, up and down"), Number(&UBLProgress::PadSpeedY), 0.2f, 3.f, 0.1f, Plain);
	AddSwitch(Right, TEXT("Controller: invert up and down"), Switch(&UBLProgress::bInvert));
	AddSwitch(Right, TEXT("Controller: aim assist"), Switch(&UBLProgress::bAssist));
	return SNew(SHorizontalBox) + SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 80.f, 0.f)[ Left ] + SHorizontalBox::Slot().AutoWidth()[ Right ];
}

// ---------------------------------------------------------------- licences

TSharedRef<SWidget> SBLPages::Licences()
{
	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *(FPaths::ProjectContentDir() / TEXT("Licences/Licences.txt")))) { Text = TEXT("Content/Licences/Licences.txt is missing."); }
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	TArray<FString> Lines;
	Text.ParseIntoArrayLines(Lines, false);
	// A handful of short blocks draws faster than one enormous one
	FString Block;
	int32 Held = 0;
	const auto Flush = [&]()
	{
		if (Block.IsEmpty()) { return; }
		List->AddSlot().AutoHeight()[ SNew(SBox).WidthOverride(1050.f)[ SNew(STextBlock).Text(FText::FromString(Block)).Font(BLFont::Text(12, false)).ColorAndOpacity(PageInk).AutoWrapText(true) ] ];
		Block.Reset();
		Held = 0;
	};
	for (const FString& Line : Lines)
	{
		if (Line.StartsWith(TEXT("# ")))
		{
			Flush();
			List->AddSlot().AutoHeight().Padding(0.f, 16.f, 0.f, 4.f)[ Words(Line.Mid(2), 22, PageInk, true) ];
			continue;
		}
		Block += Line + TEXT("\n");
		if (++Held > 40) { Flush(); }
	}
	Flush();
	return List;
}

// ---------------------------------------------------------------- maps

TSharedRef<SWidget> SBLPages::Maps()
{
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	const TWeakObjectPtr<ABLPlayerController> Target = Owner;
	const int32 Here = BLMaps::Current(Target.IsValid() ? Target->GetWorld() : nullptr);
	for (int32 Index = 0; Index < BLMaps::All().Num(); ++Index)
	{
		const FBLMapEntry& Map = BLMaps::All()[Index];
		if (!FPackageName::DoesPackageExist(Map.Path)) { continue; }
		const bool bHere = Index == Here;
		const TSharedRef<SWidget> Card = SNew(SBox).WidthOverride(820.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(230.f)[ Words(Map.Name, 26, PageInk, true) ] ]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)[ Words(Map.About, 15, PageInk) ]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(16.f, 0.f, 0.f, 0.f)[ Words(bHere ? TEXT("You are here") : Map.Size, 14, bHere ? PageInk : PageDim) ]
		];
		List->AddSlot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 12.f)
		[
			Push(Card, [Target, Index]() { if (ABLPlayerController* PC = Target.Get()) { PC->GoToMap(Index); } }, [bHere]() { return bHere; })
		];
	}
	return List;
}

// ---------------------------------------------------------------- the page

void SBLPages::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	const int32 Page = FMath::Clamp(InArgs._Page, 0, 4);
	const TCHAR* const Titles[] = { TEXT("Emblems"), TEXT("Controls"), TEXT("Settings"), TEXT("Licences"), TEXT("Maps") };
	const TSharedRef<SWidget> Content = Page == 0 ? Emblems() : Page == 1 ? Controls() : Page == 2 ? Settings() : Page == 3 ? Licences() : Maps();
	const TSharedRef<SButton> Back = Push(Words(TEXT("Back"), 18, PageInk), [this]() { Close(); }, nullptr);
	FirstButton = Back;
	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.004f, 0.0035f, 0.003f, 0.94f))
		.Padding(FMargin(70.f, 34.f))
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 20.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, 28.f, 0.f)[ Back ]
				+ SHorizontalBox::Slot().AutoWidth()[ SNew(STextBlock).Text(FText::FromString(Titles[Page])).Font(BLFont::Spray(54)).ColorAndOpacity(PageOrange) ]
			]
			+ SVerticalBox::Slot().FillHeight(1.f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[ Content ]
			]
		]
	];
}

TSharedPtr<SWidget> SBLPages::GetFirstButton() const { return FirstButton; }
