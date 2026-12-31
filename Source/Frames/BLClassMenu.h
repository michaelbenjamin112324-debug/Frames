#pragma once

#include "CoreMinimal.h"
#include "BLPlayerController.h"
#include "BLWeaponData.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SButton;
class SVerticalBox;
class UBLLoadouts;

/**
 * Shown before a match: pick a frame, any two guns, a trait, equipment and attachments, then deploy.
 * The code calls a frame a class. It is fixed until the match ends.
 */
class SBLClassMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBLClassMenu) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABLPlayerController>, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	TSharedPtr<SWidget> GetFirstButton() const;

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	UBLLoadouts* Loadouts() const;
	int32 ClassNow() const;
	void ShowWeapon() const;
	BLWeapons::FWeaponSetup WeaponNow() const;
	BLWeapons::FStats StatsNow() const;

	TSharedRef<SWidget> Words(TFunction<FString()> Get, int32 Size, bool bBold, const FLinearColor& Color) const;
	/** A button that lights up in the class colour while its choice is the active one. */
	TSharedRef<SButton> Card(TFunction<bool()> Active, TFunction<void()> Click, const TSharedRef<SWidget>& Content) const;
	TSharedRef<SButton> PartCard(TFunction<bool()> Active, int32 Slot, int32 Choice, TFunction<void()> Click, const TSharedRef<SWidget>& Content) const;
	TSharedRef<SWidget> ClassCards();
	TSharedRef<SWidget> WeaponTabs();
	TSharedRef<SWidget> PartGrid();
	TSharedRef<SWidget> GearRows();
	TSharedRef<SWidget> TraitCards();
	TSharedRef<SWidget> StatSheet();
	void AddBar(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<float()> Fill, TFunction<FString()> Value) const;

	TWeakObjectPtr<ABLPlayerController> Owner;
	TSharedPtr<SButton> FirstButton;
	int32 WeaponSlot = 0;
};
