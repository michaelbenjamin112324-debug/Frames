#include "BLMenu.h"
#include "BLBrand.h"
#include "BLCharacter.h"
#include "BLFont.h"
#include "BLMaps.h"
#include "BLPlayerController.h"
#include "BLProgress.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

/** Shown in the corner of the main menu, so it is clear which copy is running. */
static const TCHAR* const BuildLabel = TEXT("Build 20: people on real skeletons, new guns, a coat that swings");

static const FLinearColor MenuOrange(1.f, 0.28f, 0.03f);

void SBLMenu::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	bMainMenu = InArgs._MainMenu;
	const ABLPlayerController* PC = Owner.Get();
	const bool bOver = !bMainMenu && PC && PC->IsOver();
	int32 Ours = 0, Theirs = 0;
	if (bOver) { PC->GetSides(Ours, Theirs); }
	const FString Heading = bMainMenu ? FString(TEXT("Frames")) : !bOver ? FString(TEXT("Paused")) : FString(Ours > Theirs ? TEXT("You win") : Ours < Theirs ? TEXT("You lose") : TEXT("Draw")) + FString::Printf(TEXT("  %d : %d"), Ours, Theirs);

	TSharedRef<SVerticalBox> Buttons = SNew(SVerticalBox);
	if (bMainMenu)
	{
		AddButton(Buttons, TEXT("Play"), &ABLPlayerController::OpenClasses);
		const int32 Map = BLMaps::Current(PC ? PC->GetWorld() : nullptr);
		AddButton(Buttons, Map == INDEX_NONE ? FString(TEXT("Maps")) : FString::Printf(TEXT("Map: %s"), BLMaps::All()[Map].Name), &ABLPlayerController::OpenMaps);
		const UBLProgress* Progress = UBLProgress::Get(PC);
		AddButton(Buttons, Progress ? FString::Printf(TEXT("Emblems  %d / %d"), Progress->CountDone(), UBLProgress::Achievements().Num()) : FString(TEXT("Emblems")), &ABLPlayerController::OpenEmblems);
	}
	else if (bOver)
	{
		AddButton(Buttons, TEXT("Play again"), &ABLPlayerController::StartMatch);
		AddButton(Buttons, TEXT("Main menu"), &ABLPlayerController::EndMatch);
	}
	else
	{
		AddButton(Buttons, TEXT("Resume"), &ABLPlayerController::ResumeMatch);
		AddButton(Buttons, TEXT("Restart match"), &ABLPlayerController::StartMatch);
		AddButton(Buttons, TEXT("End match"), &ABLPlayerController::EndMatch);
	}
	if (!bOver)
	{
		AddButton(Buttons, TEXT("Controls"), &ABLPlayerController::OpenControls);
		AddButton(Buttons, TEXT("Settings"), &ABLPlayerController::OpenSettings);
	}
	if (bMainMenu) { AddButton(Buttons, TEXT("Licences"), &ABLPlayerController::OpenLicences); }
	AddButton(Buttons, TEXT("Quit game"), &ABLPlayerController::QuitToDesktop);

	TSharedRef<SVerticalBox> Side = SNew(SVerticalBox);
	if (!bMainMenu)
	{
		AddStats(Side, TEXT("This match"));
	}
	else if (PC && PC->HasLastMatch())
	{
		AddStats(Side, TEXT("Last match"));
	}
	else
	{
		AddRow(Side, TEXT("Move"), TEXT("WASD"));
		AddRow(Side, TEXT("Sprint"), TEXT("Shift"));
		AddRow(Side, TEXT("Jump, double jump"), TEXT("Space"));
		AddRow(Side, TEXT("Slide"), TEXT("Ctrl or C"));
		AddRow(Side, TEXT("Cover, or dash into it"), TEXT("E towards a wall"));
		AddRow(Side, TEXT("Wall run, then kick off"), TEXT("Jump at a wall, tap Space"));
		AddRow(Side, TEXT("Hang on by one arm, shoot"), TEXT("E in a wall run"));
		AddRow(Side, TEXT("Equipment"), TEXT("G and F"));
		AddRow(Side, TEXT("Spray your emblem"), TEXT("T"));
		AddRow(Side, TEXT("Slide hop, builds speed"), TEXT("Slide, tap Space, repeat"));
		AddRow(Side, TEXT("Keep your speed"), TEXT("Hold Space"));
		AddRow(Side, TEXT("Climb, vault"), TEXT("W at a ledge"));
		AddRow(Side, TEXT("Look over a ledge"), TEXT("Hold W and Space at it"));
		AddRow(Side, TEXT("Ledge launch"), TEXT("Tap Space as you climb"));
		AddRow(Side, TEXT("Grapple, twice in a row"), TEXT("Hold Q"));
		AddRow(Side, TEXT("Frame grapple"), TEXT("Stand still, Q at the ground"));
		AddRow(Side, TEXT("Switch weapon"), TEXT("1, 2 or wheel"));
		AddRow(Side, TEXT("Scoreboard"), TEXT("Hold Tab"));
		AddRow(Side, TEXT("Pause"), TEXT("P or Esc"));
	}

	ChildSlot
	[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.f, 0.f, 0.f, 0.f)) // the arena goes on behind the menu
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Fill)
		.Padding(FMargin(0.f))
		[
		SNew(SBorder)
		.BorderImage(FCoreStyle::Get().GetBrush("WhiteBrush"))
		.BorderBackgroundColor(FLinearColor(0.002f, 0.005f, 0.008f, bMainMenu ? 0.80f : 0.90f))
		.VAlign(VAlign_Center)
		.Padding(FMargin(90.f, 30.f, 70.f, 30.f))
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left) // small windows shrink it
			[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 10.f)
			[
				SNew(SBLLogo).Size(170.f).Visibility(bMainMenu ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 34.f)
			[
				SNew(STextBlock)
				.Text(FText::FromString(Heading))
				.Font(BLFont::Spray(bMainMenu ? 96 : 58))
				.ColorAndOpacity(bMainMenu ? MenuOrange : FLinearColor(0.82f, 0.77f, 0.66f))
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Left).Padding(0.f, 0.f, 0.f, 30.f)
				[
					SNew(SBox).WidthOverride(320.f)[ Buttons ]
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SBox).WidthOverride(420.f)[ Side ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 24.f, 0.f, 0.f)
			[
				SNew(STextBlock).Text(FText::FromString(BuildLabel)).Font(BLFont::Text(12, false)).ColorAndOpacity(FLinearColor(0.55f, 0.58f, 0.60f))
			]
			]
		]
		]
	];
}

void SBLMenu::AddButton(const TSharedRef<SVerticalBox>& Box, const FString& Label, void (ABLPlayerController::*Action)())
{
	const TWeakObjectPtr<ABLPlayerController> Target = Owner;
	TSharedRef<SButton> Button = SNew(SButton)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Center)
		.ContentPadding(FMargin(22.f, 13.f))
		.ButtonColorAndOpacity(FirstButton.IsValid() ? FLinearColor(0.16f, 0.18f, 0.20f) : MenuOrange)
		.OnClicked_Lambda([Target, Action]()
		{
			if (ABLPlayerController* PC = Target.Get())
			{
				(PC->*Action)();
			}
			return FReply::Handled();
		})
		[
			SNew(STextBlock)
			.Text(FText::FromString(Label))
			.Font(BLFont::Title(24))
			.ColorAndOpacity(FLinearColor::White)
		];
	if (!FirstButton.IsValid())
	{
		FirstButton = Button;
	}
	Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 10.f)[ Button ];
}

void SBLMenu::AddRow(const TSharedRef<SVerticalBox>& Box, const FString& Label, const FString& Value)
{
	Box->AddSlot().AutoHeight().Padding(0.f, 5.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(Label))
			.Font(BLFont::Text(15, false))
			.ColorAndOpacity(FLinearColor(0.72f, 0.74f, 0.76f))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(STextBlock)
			.Text(FText::FromString(Value))
			.Font(BLFont::Text(15, true))
			.ColorAndOpacity(FLinearColor::White)
		]
	];
}

void SBLMenu::AddStats(const TSharedRef<SVerticalBox>& Box, const FString& Title)
{
	const ABLPlayerController* PC = Owner.Get();
	const ABLCharacter* Fighter = PC ? PC->GetFighter() : nullptr;
	if (!Fighter)
	{
		return;
	}
	Box->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(Title))
		.Font(BLFont::Title(28))
		.ColorAndOpacity(MenuOrange)
	];
	const FBLStats& Stats = Fighter->GetStats();
	AddRow(Box, TEXT("Score"), FString::FromInt(Stats.Score));
	AddRow(Box, TEXT("Kills"), FString::FromInt(Stats.Kills));
	AddRow(Box, TEXT("Deaths"), FString::FromInt(Stats.Deaths));
	AddRow(Box, TEXT("Assists"), FString::FromInt(Stats.Assists));
	AddRow(Box, TEXT("Points from speed"), FString::FromInt(Stats.SpeedPoints));
	AddRow(Box, TEXT("Top speed"), FString::Printf(TEXT("%.0f km/h"), Stats.TopSpeed * 0.036f));
}

TSharedPtr<SWidget> SBLMenu::GetFirstButton() const
{
	return FirstButton;
}

FReply SBLMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	const FKey Key = KeyEvent.GetKey();
	const bool bPauseKey = Key == EKeys::Escape || Key == EKeys::P || Key == EKeys::Gamepad_Special_Right;
	if (!bMainMenu && bPauseKey && !KeyEvent.IsRepeat())
	{
		if (ABLPlayerController* PC = Owner.Get())
		{
			PC->ResumeMatch();
		}
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, KeyEvent);
}
