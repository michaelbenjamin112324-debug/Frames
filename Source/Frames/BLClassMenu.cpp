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

int32 SBLClassMenu::ColorNow() const
{
	const UBLLoadouts* Data = Loadouts();
	return Data ? Data->Get().Suit.Color[BLWeapons::BodyChest] : 0;
}

BLWeapons::FWeaponSetup SBLClassMenu::WeaponNow() const
{
	const UBLLoadouts* Data = Loadouts();
	return Data ? Data->Get().Weapons[WeaponSlot] : BLWeapons::FWeaponSetup();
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
		.ContentPadding(FMargin(9.f, 9.f))
		.ButtonColorAndOpacity_Lambda([this, Active]() { return FSlateColor(Active() ? ABLCharacter::FrameAccent(ColorNow()) * 0.8f : ClassCard); })
		.OnClicked_Lambda([Click]() { Click(); return FReply::Handled(); })
		[ Content ];
}

/** An attachment. Greyed out when it does not fit the gun. */
TSharedRef<SButton> SBLClassMenu::PartCard(TFunction<bool()> Active, int32 Slot, int32 Choice, TFunction<void()> Click, const TSharedRef<SWidget>& Content) const
{
	TSharedRef<SButton> Button = Card(Active, Click, Content);
	Button->SetEnabled(TAttribute<bool>::CreateLambda([this, Slot, Choice]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->CanPart(WeaponSlot, Slot, Choice); }));
	return Button;
}

TSharedRef<SWidget> SBLClassMenu::SuitPage()
{
	const auto Label = [this](const FString& Text) { return SNew(SBox).WidthOverride(110.f)[ Words([Text]() { return Text; }, 14, false, ClassGrey) ]; };
	const TSharedRef<SVerticalBox> Page = SNew(SVerticalBox);

	// Whole suits to start from
	for (int32 First = 0; First < BLWeapons::NumSkins; First += 4)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ Label(First == 0 ? TEXT("Skins") : TEXT("")) ];
		for (int32 Skin = First; Skin < First + 4; ++Skin)
		{
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SBox).WidthOverride(190.f).HeightOverride(54.f)
				[
					Card([this, Skin]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get().Suit == BLWeapons::Skins[Skin].Suit; },
						[this, Skin]() { if (UBLLoadouts* Data = Loadouts()) { Data->Dress(BLWeapons::Skins[Skin].Suit); } },
						Words([Skin]() { return FString(BLWeapons::Skins[Skin].Name); }, 15, true, FLinearColor::White))
				]
			];
		}
		Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Row ];
	}
	Page->AddSlot().AutoHeight().Padding(110.f, 4.f, 0.f, 22.f)
	[
		SNew(SBox).WidthOverride(190.f).HAlign(HAlign_Left)
		[
			Card([]() { return false; }, [this]() { if (UBLLoadouts* Data = Loadouts()) { Data->Shuffle(); } }, Words([]() { return FString(TEXT("Shuffle the parts")); }, 15, true, FLinearColor(1.f, 0.45f, 0.12f)))
		]
	];

	// Then every part on its own
	for (int32 Part = 0; Part < BLWeapons::NumBody; ++Part)
	{
		const TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ Label(BLWeapons::BodyNames[Part]) ];
		for (int32 Look = 0; Look < BLWeapons::NumLooks; ++Look)
		{
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)
			[
				SNew(SBox).WidthOverride(146.f).HeightOverride(54.f)
				[
					Card([this, Part, Look]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get().Suit.Look[Part] == Look; },
						[this, Part, Look]() { if (UBLLoadouts* Data = Loadouts()) { Data->Dress(Part, Look, -1); } },
						Words([Look]() { return FString(BLWeapons::Looks[Look]); }, 15, true, FLinearColor::White))
				]
			];
		}
		for (int32 Color = 0; Color < BLWeapons::NumColors; ++Color) // a patch of each colour, the chosen one stands taller
		{
			Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Color == 0 ? 14.f : 0.f, 0.f, 5.f, 0.f)
			[
				SNew(SBox).WidthOverride(50.f).HeightOverride_Lambda([this, Part, Color]() { const UBLLoadouts* Data = Loadouts(); return FOptionalSize(Data && Data->Get().Suit.Color[Part] == Color ? 54.f : 26.f); })
				[
					SNew(SButton).ButtonColorAndOpacity(ABLCharacter::FrameAccent(Color) * 1.6f)
					.OnClicked_Lambda([this, Part, Color]() { if (UBLLoadouts* Data = Loadouts()) { Data->Dress(Part, -1, Color); } return FReply::Handled(); })
				]
			];
		}
		Page->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 8.f)[ Row ];
	}
	Page->AddSlot().AutoHeight().Padding(110.f, 4.f, 0.f, 0.f)[ Words([]() { return FString(TEXT("The chest's colour is also the colour of your gun and your screen. Suits change nothing but the look.")); }, 11, false, ClassGrey) ];
	return Page;
}

TSharedRef<SWidget> SBLClassMenu::WeaponTabs()
{
	// Every gun for both hands. Choosing the one in the other hand makes the two change places.
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Slot = 0; Slot < 2; ++Slot)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(84.f)
			[
				SNew(STextBlock).Text(FText::FromString(Slot == 0 ? TEXT("Gun 1") : TEXT("Gun 2"))).Font(BLFont::Text(14, false))
				.ColorAndOpacity_Lambda([this, Slot]() { return FSlateColor(WeaponSlot == Slot ? FLinearColor::White : ClassGrey); })
			]
		];
		for (int32 Gun = 0; Gun < BLWeapons::NumGuns; ++Gun)
		{
			const FString Name = BLWeapons::Guns[Gun].Name;
			const TSharedRef<SButton> Button = Card([this, Slot, Gun]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get().Weapons[Slot].Gun == Gun; },
				[this, Slot, Gun]() { WeaponSlot = Slot; if (UBLLoadouts* Data = Loadouts()) { Data->SetGun(Slot, Gun); } ShowWeapon(); },
				Words([Name]() { return Name; }, 12, true, FLinearColor::White));
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)[ SNew(SBox).WidthOverride(130.f)[ Button ] ];
		}
		Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Row ];
	}
	Rows->AddSlot().AutoHeight().Padding(84.f, 0.f, 0.f, 0.f)
	[
		Words([this]() { return FString::Printf(TEXT("The attachments below go on gun %d. Click a gun to work on it."), WeaponSlot + 1); }, 11, false, ClassGrey)
	];
	return Rows;
}

TSharedRef<SWidget> SBLClassMenu::TraitCards()
{
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 First = 0; First < BLWeapons::NumTraits; First += 3)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(84.f)[ Words([First]() { return FString(First == 0 ? TEXT("Trait") : TEXT("")); }, 14, false, ClassGrey) ] ];
		for (int32 Trait = First; Trait < FMath::Min(First + 3, static_cast<int32>(BLWeapons::NumTraits)); ++Trait)
		{
			const FString Name = BLWeapons::Traits[Trait].Name, About = BLWeapons::Traits[Trait].About;
			const TSharedRef<SButton> Button = Card([this, Trait]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get().Trait == Trait; },
				[this, Trait]() { if (UBLLoadouts* Data = Loadouts()) { Data->SetTrait(Trait); } },
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words([Name]() { return Name; }, 15, true, FLinearColor::White) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words([About]() { return About; }, 9, false, FLinearColor(0.80f, 0.95f, 0.82f)) ]);
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(292.f)[ Button ] ];
		}
		Rows->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)[ Row ];
	}
	return Rows;
}

TSharedRef<SWidget> SBLClassMenu::GearRows()
{
	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 Place = 0; Place < BLWeapons::NumGear; ++Place)
	{
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center)[ SNew(SBox).WidthOverride(84.f)[ Words([Place]() { return FString::Printf(TEXT("Gear %d"), Place + 1); }, 14, false, ClassGrey) ] ];
		for (int32 Kind = BLWeapons::NoGear + 1; Kind < BLWeapons::NumGearKinds; ++Kind)
		{
			const BLWeapons::FGear& Item = BLWeapons::Gears[Kind];
			const FString Name = Item.Count > 1 ? FString::Printf(TEXT("%s x%d"), Item.Name, Item.Count) : FString(Item.Name), About = Item.About;
			const TSharedRef<SButton> Button = Card([this, Place, Kind]() { const UBLLoadouts* Data = Loadouts(); return Data && Data->Get().Gear[Place] == Kind; },
				[this, Place, Kind]() { if (UBLLoadouts* Data = Loadouts()) { Data->SetGear(Place, Kind); } },
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()[ Words([Name]() { return Name; }, 15, true, FLinearColor::White) ]
				+ SVerticalBox::Slot().AutoHeight()[ Words([About]() { return About; }, 9, false, FLinearColor(0.80f, 0.95f, 0.82f)) ]);
			Row->AddSlot().AutoWidth().Padding(0.f, 0.f, 8.f, 0.f)[ SNew(SBox).WidthOverride(292.f)[ Button ] ];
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
						[this, Slot, Choice]() { if (UBLLoadouts* Data = Loadouts()) { Data->SetPart(WeaponSlot, Slot, Choice); } },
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
				.FillColorAndOpacity_Lambda([this]() { return FSlateColor(ABLCharacter::FrameAccent(ColorNow())); })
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
	Sheet->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, 12.f)[ Words([this]() { const UBLLoadouts* Data = Loadouts(); return FString(BLWeapons::Traits[Data ? Data->Get().Trait : 0].Name); }, 13, true, FLinearColor(1.f, 0.45f, 0.12f)) ];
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
	const FOnClicked Reset = FOnClicked::CreateLambda([this]() { if (UBLLoadouts* Data = Loadouts()) { Data->Reset(); } return FReply::Handled(); });

	const FSlateBrush* Plain = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FLinearColor Dark(0.002f, 0.005f, 0.008f, 0.88f);

	// Two pages: what he carries, and what he wears
	const auto Shown = [this]() { const ABLPlayerController* PC = Owner.Get(); return PC && PC->IsSuitShown(); };
	const TAttribute<EVisibility> SuitOnly = TAttribute<EVisibility>::CreateLambda([Shown]() { return Shown() ? EVisibility::Visible : EVisibility::Collapsed; });
	const TAttribute<EVisibility> GunsOnly = TAttribute<EVisibility>::CreateLambda([Shown]() { return Shown() ? EVisibility::Collapsed : EVisibility::Visible; });
	const auto Tab = [this, Shown](const TCHAR* Name, bool bSuit)
	{
		const FString Text = Name;
		return Card([Shown, bSuit]() { return Shown() == bSuit; }, [this, bSuit]() { if (ABLPlayerController* PC = Owner.Get()) { PC->ShowSuit(bSuit); } }, Words([Text]() { return Text; }, 20, true, FLinearColor::White));
	};
	const TSharedRef<SButton> Guns = Tab(TEXT("Guns and trait"), false);
	FirstButton = Guns;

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
					+ SVerticalBox::Slot().AutoHeight()[ Words([]() { return FString(TEXT("Build your frame")); }, 34, true, FLinearColor::White) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[ Words([]() { return FString(TEXT("Any two guns, any trait, any equipment. Every attachment has a drawback.")); }, 15, true, FLinearColor(1.f, 0.45f, 0.12f)) ]
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 16.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 6.f, 0.f)[ SNew(SBox).WidthOverride(230.f)[ Guns ] ]
						+ SHorizontalBox::Slot().AutoWidth()[ SNew(SBox).WidthOverride(190.f)[ Tab(TEXT("Suit"), true) ] ]
					]
					+ SVerticalBox::Slot().AutoHeight()[ SNew(SBox).Visibility(SuitOnly)[ SuitPage() ] ]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SVerticalBox).Visibility(GunsOnly)
						+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 14.f)[ WeaponTabs() ]
						+ SVerticalBox::Slot().AutoHeight()[ TraitCards() ]
						+ SVerticalBox::Slot().AutoHeight()[ GearRows() ]
						+ SVerticalBox::Slot().AutoHeight()[ PartGrid() ]
					]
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
				SNew(SBorder).Visibility(GunsOnly).BorderImage(Plain).BorderBackgroundColor(Dark).Padding(FMargin(22.f, 16.f))
				[
					SNew(SBox).WidthOverride(430.f)[ StatSheet() ]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right).Padding(0.f, 14.f, 0.f, 0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ Push(TEXT("Deploy"), FLinearColor(1.f, 0.28f, 0.03f), Deploy) ]
				+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, 10.f, 0.f)[ Push(TEXT("Back"), ClassCard, Back) ]
				+ SHorizontalBox::Slot().AutoWidth()[ Push(TEXT("Start over"), ClassCard, Reset) ]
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
