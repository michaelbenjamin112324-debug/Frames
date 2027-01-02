#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BLPlayerController.generated.h"

class ABLCharacter;
class ABLStage;
class SWidget;

/** Owns the menus: main menu, pause menu, and whether the scoreboard is held open. */
UCLASS()
class FRAMES_API ABLPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	double StyleShownUntil = 0.0; // the HUD writes the name of a new style for a moment
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	// Menu buttons
	void StartMatch();
	void ResumeMatch();
	void EndMatch();
	void QuitToDesktop();
	void OpenClasses();
	void CloseClasses();
	void OpenEmblems();
	void OpenControls();
	void OpenSettings();
	void OpenLicences();
	void OpenMaps();
	/** Sets the renderer to the graphics level picked under Settings. */
	void ApplyGraphics();
	/** Leaves for another map of BLMaps.h. Its main menu opens there. */
	void GoToMap(int32 Index);
	/** From one of those pages back to the menu it was opened from. */
	void ClosePage();

	// The match: first side to the limit, or whoever leads when the time is up
	static constexpr int32 KillLimit = 40;
	static constexpr float TimeLimit = 480.f;
	float GetTimeLeft() const { return FMath::Max(0.f, TimeLimit - MatchTime); }
	void GetSides(int32& OutOurs, int32& OutTheirs) const;
	bool IsOver() const { return bOver; }
	/** The class screen says which of the two guns to show. */
	void PreviewWeapon(int32 Slot);
	/** The class screen has two pages: the guns, and the suit with the whole man beside it. */
	void ShowSuit(bool bOn);
	bool IsSuitShown() const { return bSuit; }

	bool IsMenuOpen() const { return Menu.IsValid(); }
	bool IsMatchRunning() const { return bMatchRunning; }
	bool IsScoreboardHeld() const { return bScoreboardHeld; }
	bool HasLastMatch() const { return bHasLastMatch; }
	ABLCharacter* GetFighter() const;

private:
	void PausePressed();
	/** The next art style, while playing. */
	void NextStyle();
	void ScoreboardPressed() { bScoreboardHeld = true; }
	void ScoreboardReleased() { bScoreboardHeld = false; }
	void OpenMenu(bool bMainMenu);
	/** The match freezes behind the pause menu. Behind the main menu the arena goes on, seen from the stage. */
	void ShowWidget(const TSharedRef<SWidget>& Widget, const TSharedPtr<SWidget>& Focus, bool bFreeze);
	ABLStage* Stage();
	void CloseMenu();
	void RemoveMenuWidget();

	UPROPERTY() TObjectPtr<ABLStage> MenuStage;
	TSharedPtr<SWidget> Menu;
	void OpenPage(int32 Page);
	void MapTest();
	float MatchTime = 0.f;
	bool bOver = false;
	bool bMainOpen = false;
	bool bMatchRunning = false;
	bool bScoreboardHeld = false;
	bool bHasLastMatch = false;

	bool bSuit = false;
};
