#pragma once

#include "CoreMinimal.h"
#include "BLPlayerController.h"
#include "InputCoreTypes.h"
#include "Widgets/DeclarativeSyntaxSupport.h"
#include "Widgets/SCompoundWidget.h"

class SButton;
class SVerticalBox;
class UBLProgress;

/** The pages behind the menu buttons: emblems and achievements, controls, settings, licences, maps. */
class SBLPages : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SBLPages) : _Page(0) {}
		SLATE_ARGUMENT(TWeakObjectPtr<ABLPlayerController>, Owner)
		SLATE_ARGUMENT(int32, Page)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);
	TSharedPtr<SWidget> GetFirstButton() const;

	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
	virtual FReply OnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnMouseWheel(const FGeometry& Geometry, const FPointerEvent& MouseEvent) override;
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	UBLProgress* Data() const;
	TSharedRef<SWidget> Words(const FString& Text, int32 Size, const FLinearColor& Color, bool bMarker = false) const;
	TSharedRef<SWidget> Live(TFunction<FString()> Get, int32 Size, const FLinearColor& Color) const;
	TSharedRef<SButton> Push(const TSharedRef<SWidget>& Content, TFunction<void()> Click, TFunction<bool()> Lit) const;
	TSharedRef<SWidget> Picture(int32 Emblem, TFunction<int32()> Palette, float Size) const;
	TSharedRef<SWidget> Emblems();
	TSharedRef<SWidget> Controls();
	TSharedRef<SWidget> Settings();
	TSharedRef<SWidget> Licences();
	TSharedRef<SWidget> Maps();
	/** A line with a minus and a plus button. */
	void AddNumber(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<float&()> Value, float Low, float High, float Step, TFunction<FString(float)> Show) const;
	void AddSwitch(const TSharedRef<SVerticalBox>& Box, const FString& Name, TFunction<bool&()> Value) const;
	/** Takes the key that was waited for. True when one was waited for. */
	bool Give(const FKey& Key);
	void Close();

	TWeakObjectPtr<ABLPlayerController> Owner;
	TSharedPtr<SButton> FirstButton;
	int32 WaitLine = -1; // the control and the place that wait for a key
	int32 WaitPlace = 0;
};
