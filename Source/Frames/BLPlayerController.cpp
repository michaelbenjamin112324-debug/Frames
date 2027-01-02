#include "BLPlayerController.h"
#include "BLBot.h"
#include "BLCharacter.h"
#include "BLClassMenu.h"
#include "BLLoadouts.h"
#include "BLMaps.h"
#include "BLMenu.h"
#include "BLPages.h"
#include "BLLook.h"
#include "BLProgress.h"
#include "BLSounds.h"
#include "BLStage.h"
#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UnrealClient.h"

static TAutoConsoleVariable<int32> CVarGraphics(TEXT("bl.Graphics"), -1, TEXT("Test, before Play: graphics level 0 to 2 whatever the player picked, -1 his own"));
static TAutoConsoleVariable<FString> CVarTry(TEXT("bl.Try"), TEXT(""), TEXT("Test, before Play: more settings on top of the level, as name=value;name=value"));
static TAutoConsoleVariable<int32> CVarMapTest(TEXT("bl.MapTest"), 0, TEXT("Test with bl.AutoStart 1: photographs the Maps page, then plays a while on every map in turn"));

void ABLPlayerController::BeginPlay()
{
	Super::BeginPlay();
	ApplyGraphics();
	OpenMenu(true);
	if (CVarMapTest.GetValueOnGameThread() != 0) { MapTest(); }
}

void ABLPlayerController::ApplyGraphics()
{
	// Tuned on an RTX 3060 and a Ryzen 5 5600X, where the processor is the limit. Nanite costs it 0.4 ms here and gives nothing back.
	// Lumen photographs walls again and again to light them: 300 views a frame by default, 1.4 ms of drawing calls. 40 look the same here.
	// The picture grows and shrinks by itself until a frame takes 8 ms, so whatever is saved comes back as sharpness: read "picture %" in the log.
	// Smoothing (TSR) keeps its memory at twice the screen size by default: 1.2 ms. At screen size the picture went from 63 to 75 % and more.
	static const TCHAR* const Levels[3] =
	{
		TEXT("sg.AntiAliasingQuality 2;sg.GlobalIlluminationQuality 2;sg.ReflectionQuality 1;sg.ShadowQuality 1;sg.PostProcessQuality 2;sg.EffectsQuality 1;r.Nanite 0;r.Lumen.HardwareRayTracing 0;r.VolumetricFog 1;r.VolumetricFog.GridPixelSize 16;r.VolumetricFog.GridSizeZ 48;r.FilmGrain 1;r.LumenScene.SurfaceCache.CardCapturesPerFrame 40;r.LumenScene.SurfaceCache.CardCaptureFactor 192;r.LumenScene.SurfaceCache.CardCaptureRefreshFraction 0.03;r.ScreenPercentage 60;r.DynamicRes.FrameTimeBudget 8.0;r.DynamicRes.MinScreenPercentage 50;r.DynamicRes.MaxScreenPercentage 100;r.DynamicRes.OperationMode 2"),
		TEXT("sg.AntiAliasingQuality 3;sg.GlobalIlluminationQuality 2;sg.ReflectionQuality 2;sg.ShadowQuality 2;sg.PostProcessQuality 3;sg.EffectsQuality 2;r.Nanite 0;r.Lumen.HardwareRayTracing 0;r.VolumetricFog 1;r.VolumetricFog.GridPixelSize 12;r.VolumetricFog.GridSizeZ 96;r.LumenScene.SurfaceCache.CardCapturesPerFrame 100;r.LumenScene.SurfaceCache.CardCaptureFactor 96;r.ScreenPercentage 67;r.DynamicRes.FrameTimeBudget 11.0;r.DynamicRes.MinScreenPercentage 50;r.DynamicRes.MaxScreenPercentage 90;r.DynamicRes.OperationMode 2"),
		TEXT("sg.AntiAliasingQuality 3;sg.GlobalIlluminationQuality 2;sg.ReflectionQuality 2;sg.ShadowQuality 2;sg.PostProcessQuality 3;sg.EffectsQuality 3;r.Nanite 1;r.Lumen.HardwareRayTracing 1;r.VolumetricFog 1;r.VolumetricFog.GridPixelSize 8;r.VolumetricFog.GridSizeZ 128;r.LumenScene.SurfaceCache.CardCapturesPerFrame 300;r.LumenScene.SurfaceCache.CardCaptureFactor 64;r.ScreenPercentage 75;r.DynamicRes.OperationMode 0"),
	};
	const UBLProgress* Progress = UBLProgress::Get(this);
	const int32 Forced = CVarGraphics.GetValueOnGameThread();
	const int32 Level = FMath::Clamp(Forced >= 0 ? Forced : Progress ? Progress->Graphics : 0, 0, 2);
	TArray<FString> Settings;
	(FString(Levels[Level]) + TEXT(";") + CVarTry.GetValueOnGameThread().Replace(TEXT("="), TEXT(" "))).ParseIntoArray(Settings, TEXT(";"));
	for (const FString& Setting : Settings) { ConsoleCommand(Setting, false); }
	UE_LOG(LogTemp, Display, TEXT("BOTLOG graphics level %d"), Level);
}

void ABLPlayerController::EndPlay(const EEndPlayReason::Type Reason)
{
	RemoveMenuWidget();
	Super::EndPlay(Reason);
}

void ABLPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	InputComponent->BindKey(EKeys::F6, IE_Pressed, this, &ABLPlayerController::NextStyle);
	InputComponent->BindAction("PauseMenu", IE_Pressed, this, &ABLPlayerController::PausePressed);
	InputComponent->BindAction("Scoreboard", IE_Pressed, this, &ABLPlayerController::ScoreboardPressed);
	InputComponent->BindAction("Scoreboard", IE_Released, this, &ABLPlayerController::ScoreboardReleased);
}

ABLCharacter* ABLPlayerController::GetFighter() const
{
	return Cast<ABLCharacter>(GetPawn());
}

void ABLPlayerController::NextStyle()
{
	UBLProgress* Progress = UBLProgress::Get(this);
	if (!Progress) { return; }
	Progress->Style = (Progress->Style + 1) % BLLook::NumStyles;
	Progress->Save();
	BLLook::SetStyle(GetWorld());
	StyleShownUntil = FPlatformTime::Seconds() + 2.0;
}

void ABLPlayerController::PausePressed()
{
	if (bMatchRunning && !IsMenuOpen())
	{
		OpenMenu(false);
	}
}

void ABLPlayerController::StartMatch()
{
	if (ABLCharacter* Fighter = GetFighter())
	{
		Fighter->ResetForMatch();
	}
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		It->ResetForMatch();
	}
	bMatchRunning = true;
	bOver = false;
	MatchTime = 0.f;
	const UBLLoadouts* Data = GetGameInstance() ? GetGameInstance()->GetSubsystem<UBLLoadouts>() : nullptr;
	if (UBLProgress* Progress = UBLProgress::Get(this); Progress && Data && FMath::Max(BLWeapons::Fitted(Data->Get().Weapons[0]), BLWeapons::Fitted(Data->Get().Weapons[1])) >= 5) { Progress->Add(EBLCount::Builds); }
	CloseMenu();
}

void ABLPlayerController::ResumeMatch()
{
	if (bMatchRunning && !bOver)
	{
		CloseMenu();
	}
}

void ABLPlayerController::EndMatch()
{
	bMatchRunning = false;
	bOver = false;
	if (UBLProgress* Progress = UBLProgress::Get(this)) { Progress->Save(); }
	bHasLastMatch = true; // the main menu shows the result
	OpenMenu(true);
}

void ABLPlayerController::GetSides(int32& OutOurs, int32& OutTheirs) const
{
	const ABLCharacter* Fighter = GetFighter();
	OutOurs = Fighter ? Fighter->GetStats().Kills : 0;
	OutTheirs = 0;
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { (It->bAlly ? OutOurs : OutTheirs) += It->Kills; }
}

void ABLPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!bMatchRunning || bOver || IsMenuOpen()) { return; }
	MatchTime += DeltaTime;
	int32 Ours = 0, Theirs = 0;
	GetSides(Ours, Theirs);
	if (Ours < KillLimit && Theirs < KillLimit && MatchTime < TimeLimit) { return; }
	bOver = true;
	if (UBLProgress* Progress = UBLProgress::Get(this))
	{
		Progress->Add(EBLCount::Games);
		if (Ours > Theirs) { Progress->Add(EBLCount::Wins); }
		Progress->Save();
	}
	UBLSounds::Play(this, Ours > Theirs ? TEXT("Win") : TEXT("Lose"), 0.6f);
	UE_LOG(LogTemp, Display, TEXT("BOTLOG match over after %.0f s: %d to %d"), MatchTime, Ours, Theirs);
	OpenMenu(false);
}

void ABLPlayerController::OpenPage(int32 Page)
{
	const TSharedRef<SBLPages> Pages = SNew(SBLPages).Owner(this).Page(Page);
	ShowWidget(Pages, Pages->GetFirstButton(), !bMainOpen);
}

void ABLPlayerController::OpenEmblems() { OpenPage(0); }
void ABLPlayerController::OpenControls() { OpenPage(1); }
void ABLPlayerController::OpenSettings() { OpenPage(2); }
void ABLPlayerController::OpenLicences() { OpenPage(3); }
void ABLPlayerController::OpenMaps() { OpenPage(4); }

void ABLPlayerController::GoToMap(int32 Index)
{
	if (bMatchRunning || !BLMaps::All().IsValidIndex(Index)) { return; }
	if (Index == BLMaps::Current(GetWorld())) { ClosePage(); return; } // already here
	if (UBLProgress* Progress = UBLProgress::Get(this)) { Progress->Save(); }
	UGameplayStatics::OpenLevel(this, FName(BLMaps::All()[Index].Path)); // from the next frame on
}

void ABLPlayerController::MapTest()
{
	static int32 Visits = 0;
	const int32 Here = BLMaps::Current(GetWorld());
	UE_LOG(LogTemp, Display, TEXT("BOTLOG map test visit %d: %s"), ++Visits, Here == INDEX_NONE ? TEXT("not on the list") : BLMaps::All()[Here].Name);
	FTimerHandle Page, Next;
	GetWorldTimerManager().SetTimer(Page, FTimerDelegate::CreateWeakLambda(this, [this]
	{
		OpenMaps();
		FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("ak_maps_%d"), Visits), true, false);
	}), 1.f, false);
	GetWorldTimerManager().SetTimer(Next, FTimerDelegate::CreateWeakLambda(this, [this, Here]
	{
		int32 Bots = 0;
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { ++Bots; }
		UE_LOG(LogTemp, Display, TEXT("BOTLOG map test leaving: match %d bots %d"), bMatchRunning ? 1 : 0, Bots);
		if (Visits > BLMaps::All().Num() + 1) { UE_LOG(LogTemp, Display, TEXT("BOTLOG map test done")); return; }
		if (bMatchRunning) { EndMatch(); }
		GoToMap((Here + 1) % BLMaps::All().Num());
	}), 9.f, false);
}

void ABLPlayerController::ClosePage() { OpenMenu(bMainOpen); }

void ABLPlayerController::QuitToDesktop()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void ABLPlayerController::OpenMenu(bool bMainMenu)
{
	const TSharedRef<SBLMenu> NewMenu = SNew(SBLMenu).Owner(this).MainMenu(bMainMenu);
	bMainOpen = bMainMenu;
	ShowWidget(NewMenu, NewMenu->GetFirstButton(), !bMainMenu);
	if (bMainMenu && Stage()) { Stage()->Show(ABLStage::EShow::Squad); }
}

void ABLPlayerController::OpenClasses()
{
	if (bMatchRunning) { return; } // one class per match
	const TSharedRef<SBLClassMenu> Classes = SNew(SBLClassMenu).Owner(this);
	ShowWidget(Classes, Classes->GetFirstButton(), false);
	if (Stage()) { Stage()->WeaponSlot = 0; }
	ShowSuit(false);
}

void ABLPlayerController::CloseClasses()
{
	OpenMenu(true); // the class screen only exists before a match
}

ABLStage* ABLPlayerController::Stage()
{
	// Open ground behind the friendly side, looking down the yard
	if (!MenuStage) { MenuStage = GetWorld()->SpawnActor<ABLStage>(FVector(-3600, -450, 106), FRotator(0.f, 4.f, 0.f)); }
	return MenuStage;
}

void ABLPlayerController::ShowSuit(bool bOn)
{
	bSuit = bOn;
	if (Stage()) { Stage()->Show(bOn ? ABLStage::EShow::Suit : ABLStage::EShow::Class); }
}

void ABLPlayerController::PreviewWeapon(int32 Slot)
{
	if (Stage()) { Stage()->WeaponSlot = Slot; }
}

void ABLPlayerController::ShowWidget(const TSharedRef<SWidget>& Widget, const TSharedPtr<SWidget>& Focus, bool bFreeze)
{
	RemoveMenuWidget();
	bScoreboardHeld = false;
	if (ABLCharacter* Fighter = GetFighter())
	{
		Fighter->ReleaseAllInput(); // no stuck keys when the match continues
	}
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport)
	{
		return;
	}
	Menu = Widget;
	Viewport->AddViewportWidgetContent(Widget, 10);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Focus);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
	SetShowMouseCursor(true);
	SetPause(bFreeze);
	if (!bFreeze)
	{
		if (ABLCharacter* Fighter = GetFighter()) { Fighter->SetActorHiddenInGame(true); }
		if (Stage()) { SetViewTarget(Stage()); }
	}
}

void ABLPlayerController::CloseMenu()
{
	RemoveMenuWidget();
	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
	SetPause(false);
	if (MenuStage) { MenuStage->Show(ABLStage::EShow::Nothing); }
	if (ABLCharacter* Fighter = GetFighter())
	{
		Fighter->SetActorHiddenInGame(false);
		SetViewTarget(Fighter);
	}
}

void ABLPlayerController::RemoveMenuWidget()
{
	if (Menu.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld() ? GetWorld()->GetGameViewport() : nullptr)
		{
			Viewport->RemoveViewportWidgetContent(Menu.ToSharedRef());
		}
		Menu.Reset();
	}
}
