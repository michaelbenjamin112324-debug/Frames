#pragma once

#include "CoreMinimal.h"
#include "BLPlayerController.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SButton;
class SVerticalBox;

/** Main menu and pause menu, written in Slate so the project needs no widget assets. */
class SBLMenu : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBLMenu) : _MainMenu(true) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABLPlayerController>, Owner)
		SLATE_ARGUMENT(bool, MainMenu)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	TSharedPtr<SWidget> GetFirstButton() const;

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	void AddButton(const TSharedRef<SVerticalBox>& Box, const FString& Label, void (ABLPlayerController::*Action)());
	void AddRow(const TSharedRef<SVerticalBox>& Box, const FString& Label, const FString& Value);
	void AddStats(const TSharedRef<SVerticalBox>& Box, const FString& Title);

	TWeakObjectPtr<ABLPlayerController> Owner;
	TSharedPtr<SButton> FirstButton;
	bool bMainMenu = true;
};
