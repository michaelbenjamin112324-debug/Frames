#include "BLClassMenu.h"
#include "BLCharacter.h"
#include "BLFont.h"
#include "BLLoadouts.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

static const FLinearColor ClassGrey(0.62f, 0.64f, 0.66f);
static const FLinearColor ClassCard(0.13f, 0.15f, 0.17f);

// ---------------------------------------------------------------- what is chosen right now

UBLLoadouts* SBLClassMenu::Loadouts() const
{
	const ABLPlayerController* PC = Owner.Get();
	UGameInstance* Game = PC ? PC->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UBLLoadouts>() : nullptr;
}

int32 SBLClassMenu::ClassNow() const
{
	const UBLLoadouts* Data = Loadouts();
	return Data ? Data->GetSelected() : 0;
}

BLWeapons::FWeaponSetup SBLClassMenu::WeaponNow() const
{
	const UBLLoadouts* Data = Loadouts();
	return Data ? Data->Get(ClassNow()).Weapons[WeaponSlot] : BLWeapons::FWeaponSetup();
}

BLWeapons::FStats SBLClassMenu::StatsNow() const
{
	return BLWeapons::Build(WeaponNow());
}

/** Tells the stage which gun to put on the turntable. */
void SBLClassMenu::ShowWeapon() const
{
	if (ABLPlayerController* PC = Owner.Get()) { PC->PreviewWeapon(WeaponSlot); }
}

// ---------------------------------------------------------------- pieces

TSharedRef<SWidget> SBLClassMenu::Words(TFunction<FString()> Get, int32 Size, bool bBold, const FLinearColor& Color) const
{
	return SNew(STextBlock)
		.Text_Lambda([Get]() { return FText::FromString(Get()); })
		.Font(bBold && Size >= 34 ? BLFont::Marker(Size) : bBold && Size == 22 ? BLFont::Spray(Size) : bBold && Size >= 15 ? BLFont::Title(Size + 3) : BLFont::Text(Size, bBold))
		.ColorAndOpacity(Color);
}

TSharedRef<SButton> SBLClassMenu::Card(TFunction<bool()> Active, TFunction<void()> Click, const TSharedRef<SWidget>& Content) const
{
	return SNew(SButton)
		.ContentPadding(FMargin(14.f, 9.f))
		.ButtonColorAndOpacity_Lambda([this, Active]() { return FSlateColor(Active() ? ABLCharacter::ClassAccent(ClassNow()) * 0.8f : ClassCard); })
		.OnClicked_Lambda([Click]() { Click(); return FReply::Handled(); })
		[ Content ];
}

/** An attachment. Greyed out while the points do not allow it. */
TSharedRef<SButton> SBLClassMenu::PartCard(TFunction<bool()> Active, int32 Slot, int32 Choice, TFunction<void()> Click, const TSharedRef<SWidget>& Content) const
{
	TSharedRef<SButton> Button = Card(Active, Click, Content);
	Button->SetEnabled(TAttribute<bool>::CreateLambda([this, Slot, Choice]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->CanPart(ClassNow(), WeaponSlot, Slot, Choice); }));
	return Button;
}

TSharedRef<SWidget> SBLClassMenu::ClassCards()
{
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Index = 0; Index < BLWeapons::NumClasses; ++Index)
	{
		const BLWeapons::FClassInfo& Info = BLWeapons::Classes[Index];
		FString Carries[2];
		for (int32 Slot = 0; Slot < 2; ++Slot)
		{
			Carries[Slot] = BLWeapons::Guns[Info.Options[Slot][0]].Name;
			if (Info.Options[Slot][1] != BLWeapons::None) { Carries[Slot] += FString(TEXT(" or ")) + BLWeapons::Guns[Info.Options[Slot][1]].Name; }
		}
		const FString Name = Info.Name, About = Info.About, Guns = Carries[0] + TEXT("  +  ") + Carries[1];
		const TSharedRef<SButton> Button = Card(
			[this, Index]() { return ClassNow() == Index; },
			[this, Index]() { if (UBLLoadouts* Data = Loadouts()) { Data->Select(Index); } WeaponSlot = 0; ShowWeapon(); },
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()[ Words([Name]() { return Name; }, 22, true, FLinearColor::White) ]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 2.f)[ Words([Guns]() { return Guns; }, 13, true, FLinearColor::White) ]
			+ SVerticalBox::Slot().AutoHeight()[ Words([About]() { return About; }, 12, false, FLinearColor(0.85f, 0.86f, 0.87f)) ]);
		if (Index == 0) { FirstButton = Button; }
		Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 12.f, 0.f)[ SNew(SBox).WidthOverride(296.f)[ Button ] ];
	}
	return Row;
}

TSharedRef<SWidget> SBLClassMenu::WeaponTabs()
{
	// One tab per gun the class can carry. Choosing the second gun of a slot swaps it in.
	TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Slot == 0 ? 0.f : 26.f, 0.f, 10.f, 0.f)[ Words([Slot]() { return FString(Slot == 0 ? TEXT("Weapon 1") : TEXT("Weapon 2")); }, 14, false, ClassGrey) ];
		for (int32 Option = 0; Option < 2; ++Option)
		{
			const auto Gun = [this, Slot, Option]() { return BLWeapons::Classes[ClassNow()].Options[Slot][Option]; };
			const auto Carried = [this, Slot, Gun]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get(ClassNow()).Weapons[Slot].Gun == Gun(); };
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SBox)
				.Visibility_Lambda([Gun]() { return Gun() == BLWeapons::None ? EVisibility::Collapsed : EVisibility::Visible; })
				[
					Card([this, Slot, Carried]() { return WeaponSlot == Slot && Carried(); },
						[this, Slot, Gun]() { WeaponSlot = Slot; if (UBLLoadouts* Data = Loadouts()) { Data->SetGun(ClassNow(), Slot, Gun()); } ShowWeapon(); },
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words([Gun]() { return FString(Gun() == BLWeapons::None ? TEXT("") : BLWeapons::Guns[Gun()].Name); }, 16, true, FLinearColor::White) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words([Carried]() { return FString(Carried() ? TEXT("Carried") : TEXT("Click to carry")); }, 11, false, FLinearColor(0.85f, 0.86f, 0.87f)) ])
				]
			];
		}
	}
	return Row;
}

int32 SBLClassMenu::PointsLeft() const
{
	const UBLLoadouts* Data = Loadouts();
	return Data ? BLWeapons::Points - BLWeapons::Cost(Data->Get(ClassNow())) : 0;
}

TSharedRef<SWidget> SBLClassMenu::GearRows()
{
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Place = 0; Place < BLWeapons::NumGear; ++Place)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(84.f)[ Words([Place]() { return FString::Printf(TEXT("Gear %d"), Place + 1); }, 14, false, ClassGrey) ] ];
		for (int32 Kind = 0; Kind < BLWeapons::NumGearKinds; ++Kind)
		{
			const BLWeapons::FGear& Item = BLWeapons::Gears[Kind];
			const FString Name = Item.Count > 1 ? FString::Printf(TEXT("%s x%d"), Item.Name, Item.Count) : FString(Item.Name), About = Item.About;
			TSharedRef<SButton> Button = Card([this, Place, Kind]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get(ClassNow()).Gear[Place] == Kind; },
				[this, Place, Kind]() { if (UBLLoadouts* Data = Loadouts()) { Data->SetGear(ClassNow(), Place, Kind); } },
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words([Name]() { return Name; }, 15, true, FLinearColor::White) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words([About]() { return About; }, 9, false, FLinearColor(0.80f, 0.95f, 0.82f)) ]);
			Button->SetEnabled(TAttribute<bool>::CreateLambda([this, Place, Kind]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->CanGear(ClassNow(), Place, Kind); }));
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(196.f)[ Button ] ];
		}
		Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 7.f)[ Row ];
	}
	return Rows;
}

TSharedRef<SWidget> SBLClassMenu::PartGrid()
{
	// Everything at once: a row per slot, a card per attachment.
	TSharedRef<SVerticalBox> Grid = SNew(SVerticalBox);
	for (int32 Slot = 0; Slot < BLWeapons::NumSlots; ++Slot)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(84.f)[ Words([Slot]() { return FString(BLWeapons::SlotNames[Slot]); }, 14, false, ClassGrey) ] ];
		for (int32 Choice = 0; Choice < BLWeapons::MaxChoices; ++Choice)
		{
			const BLWeapons::FAttachment& Part = BLWeapons::Attachments[Slot][Choice];
			if (!Part.Name) { break; }
			const FString Name = Part.Name, Good = Choice == 0 ? FString() : FString(Part.Good), Bad = FString(Part.Bad);
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)
			[
				SNew(SBox)
				.WidthOverride(196.f)
				.Visibility_Lambda([this, Slot, Choice]() { return BLWeapons::Fits(WeaponNow().Gun, Slot, Choice) ? EVisibility::Visible : EVisibility::Hidden; })
				[
					PartCard([this, Slot, Choice]() { return WeaponNow().Parts[Slot] == Choice; }, Slot, Choice,
						[this, Slot, Choice]() { if (UBLLoadouts* Data = Loadouts()) { Data->SetPart(ClassNow(), WeaponSlot, Slot, Choice); } },
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[ Words([Name]() { return Name; }, 15, true, FLinearColor::White) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words([Good]() { return Good; }, 10, false, FLinearColor(0.80f, 0.95f, 0.82f)) ]
						+ SVerticalBox::Slot().AutoHeight()[ Words([Bad]() { return Bad; }, 10, false, FLinearColor(1.f, 0.80f, 0.74f)) ])
				]
			];
		}
		Grid->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Row ];
	}
	return Grid;
}

void SBLClassMenu::AddBar(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<float()> Fill, TFunction<FString()> Value) const
{
	Box->AddSlot().AutoHeight().Padding(0.f, 4.f)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(118.f)[ Words([Name]() { return Name; }, 14, false, ClassGrey) ] ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(130.f).HeightOverride(9.f)
			[
				SNew(SProgressBar)
				.FillColorAndOpacity_Lambda([this]() { return FSlateColor(ABLCharacter::ClassAccent(ClassNow())); })
				.Percent_Lambda([Fill]() { return TOptional<float>(FMath::Clamp(Fill(), 0.f, 1.f)); })
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12.f, 0.f, 0.f, 0.f)[ Words(Value, 14, true, FLinearColor::White) ]
	];
}

TSharedRef<SWidget> SBLClassMenu::StatSheet()
{
	// The same code the game shoots with
	TSharedRef<SVerticalBox> Sheet = SNew(SVerticalBox);
	Sheet->AddSlot().AutoHeight()[ Words([this]() { return FString(StatsNow().Gun.Name); }, 20, true, FLinearColor::White) ];
	Sheet->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Words([this]() { return FString(StatsNow().Gun.Role); }, 13, false, ClassGrey) ];
	Sheet->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Words([this]() { return FString::Printf(TEXT("%s: %s"), StatsNow().Gun.Trait, StatsNow().Gun.TraitText); }, 13, true, FLinearColor(1.f, 0.45f, 0.12f)) ];
	Sheet->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 4.f)[ Words([]() { return FString(TEXT("Time to kill, every shot on the body")); }, 14, true, FLinearColor::White) ];
	for (const float Metres : { 4.f, 8.f, 20.f, 45.f })
	{
		AddBar(Sheet, FString::Printf(TEXT("%.0f m"), Metres),
			[this, Metres]() { return 0.18f / FMath::Max(0.05f, StatsNow().TimeToKill(Metres)); },
			[this, Metres]() { const BLWeapons::FStats S = StatsNow(); return FString::Printf(TEXT("%.2f s, %d shots"), S.TimeToKill(Metres), S.ShotsToKill(Metres)); });
	}
	Sheet->AddSlot().AutoHeight().Padding(0.f, 12.f, 0.f, 4.f)[ Words([]() { return FString(TEXT("Handling")); }, 14, true, FLinearColor::White) ];
	AddBar(Sheet, TEXT("Full damage to"), [this]() { return StatsNow().Gun.Range[0] / 70.f; }, [this]() { return FString::Printf(TEXT("%.0f m"), StatsNow().Gun.Range[0]); });
	AddBar(Sheet, TEXT("Steadiness"), [this]() { const BLWeapons::FGun G = StatsNow().Gun; return 1.f - (G.RecoilUp * G.ShotsPerSecond + G.RecoilSide * 2.f) / 11.f; }, [this]() { const BLWeapons::FGun G = StatsNow().Gun; return FString::Printf(TEXT("%.1f deg/s climb"), G.RecoilUp * G.ShotsPerSecond); });
	AddBar(Sheet, TEXT("Hip accuracy"), [this]() { return 1.f - StatsNow().Gun.HipSpread / 7.f; }, [this]() { return FString::Printf(TEXT("%.1f deg"), StatsNow().Gun.HipSpread); });
	AddBar(Sheet, TEXT("Aim speed"), [this]() { return 0.10f / StatsNow().Gun.AimTime; }, [this]() { return FString::Printf(TEXT("%.2f s"), StatsNow().Gun.AimTime); });
	AddBar(Sheet, TEXT("Ground speed"), [this]() { return (StatsNow().Gun.Mobility - 0.8f) / 0.27f; }, [this]() { return FString::Printf(TEXT("%.0f %%"), StatsNow().Gun.Mobility * 100.f); });
	AddBar(Sheet, TEXT("Magazine"), [this]() { return StatsNow().Gun.Magazine / 45.f; }, [this]() { return FString::Printf(TEXT("%d rounds"), StatsNow().Gun.Magazine); });
	AddBar(Sheet, TEXT("Reload"), [this]() { return 0.9f / StatsNow().Gun.Reload; }, [this]() { return FString::Printf(TEXT("%.1f s"), StatsNow().Gun.Reload); });
	return Sheet;
}

// ---------------------------------------------------------------- the screen

void SBLClassMenu::Construct(const FArguments& InArgs)
{
	Owner = InArgs._Owner;
	const auto Push = [](const TCHAR* Text, const FLinearColor& Color, FOnClicked Click)
	{
		return SNew(SButton).ContentPadding(FMargin(26.f, 12.f)).ButtonColorAndOpacity(Color).OnClicked(Click)
			[ SNew(STextBlock).Text(FText::FromString(Text)).Font(BLFont::Title(22)).ColorAndOpacity(FLinearColor::White) ];
	};
	const FOnClicked Deploy = FOnClicked::CreateLambda([this]() { if (ABLPlayerController* PC = Owner.Get()) { PC->StartMatch(); } return FReply::Handled(); });
	const FOnClicked Back = FOnClicked::CreateLambda([this]() { if (ABLPlayerController* PC = Owner.Get()) { PC->CloseClasses(); } return FReply::Handled(); });
	const FOnClicked Reset = FOnClicked::CreateLambda([this]() { if (UBLLoadouts* Data = Loadouts()) { Data->ResetClass(ClassNow()); } return FReply::Handled(); });

	const FSlateBrush* Plain = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Dark(0.002f, 0.005f, 0.008f, 0.88f);

	// Left: everything to choose from. Right: the soldier and the gun on the stage, with the numbers below them.
	ChildSlot
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(0.53f)
		[
			SNew(SBorder).BorderImage(Plain).BorderBackgroundColor(Dark).HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(34.f, 18.f))
			[
				SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Left)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()[ Words([]() { return FString(TEXT("Choose your class")); }, 34, true, FLinearColor::White) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[ Words([this]() { return FString::Printf(TEXT("%d of %d points left. Guns, attachments and equipment cost one each."), PointsLeft(), BLWeapons::Points); }, 15, true, FLinearColor(1.f, 0.45f, 0.12f)) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)[ ClassCards() ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[ WeaponTabs() ]
					+ SVerticalBox::Slot().AutoHeight()[ GearRows() ]
					+ SVerticalBox::Slot().AutoHeight()[ PartGrid() ]
				]
			]
		]
		+ SHorizontalBox::Slot().FillWidth(0.47f).HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 34.f, 28.f)
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).StretchDirection(EStretchDirection::DownOnly).HAlign(HAlign_Right).VAlign(VAlign_Bottom)
			[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
			[
				SNew(SBorder).BorderImage(Plain).BorderBackgroundColor(Dark).Padding(FMargin(22.f, 16.f))
				[
					SNew(SBox).WidthOverride(430.f)[ StatSheet() ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 14.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ Push(TEXT("Deploy"), FLinearColor(1.f, 0.28f, 0.03f), Deploy) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ Push(TEXT("Back"), ClassCard, Back) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Push(TEXT("Reset this class"), ClassCard, Reset) ]
			]
			]
		]
	];
}

TSharedPtr<SWidget> SBLClassMenu::GetFirstButton() const
{
	return FirstButton;
}

FReply SBLClassMenu::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	const FKey Key = KeyEvent.GetKey();
	if ((Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right) && !KeyEvent.IsRepeat())
	{
		if (ABLPlayerController* PC = Owner.Get()) { PC->CloseClasses(); }
		return FReply::Handled();
	}
	return SCompoundWidget::OnKeyDown(Geometry, KeyEvent);
}
