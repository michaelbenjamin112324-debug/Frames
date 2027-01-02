#include "BLMapGameMode.h"
#include "BLLook.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BLStreet.h"
#include "BLBot.h"
#include "BLFx.h"
#include "BLJolt.h"
#include "BLLoadouts.h"
#include "BLPlayerController.h"
#include "BLScenery.h"
#include "BLSounds.h"
#include "BLStage.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "DynamicRHI.h"
#include "DynamicResolutionState.h"
#include "Engine/PostProcessVolume.h"
#include "EngineUtils.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/App.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "RenderTimer.h"
#include "TimerManager.h"
#include "UnrealClient.h"

static TAutoConsoleVariable<int32> CVarSide(TEXT("bl.Side"), 0, TEXT("Made levels: 0 the player starts west, 1 east"));
static TAutoConsoleVariable<int32> CVarAutoStart(TEXT("bl.AutoStart"), 0, TEXT("Made levels: 1 skips the menu and logs a line about every bot each 5 seconds, for testing"));
static TAutoConsoleVariable<int32> CVarPathTracing(TEXT("bl.PathTracing"), 0, TEXT("Made levels: 1 stops the game and path traces the picture, 0 goes on playing"));
static TAutoConsoleVariable<int32> CVarTracedBounce(TEXT("bl.TracedBounce"), 1, TEXT("Made levels, before Play: 1 ray traced bounce light, 0 the faster software kind"));
static TAutoConsoleVariable<int32> CVarTourLive(TEXT("bl.PhotoTourLive"), 0, TEXT("Test: 1 runs the photo tour in the live look, to time each view"));
static TAutoConsoleVariable<int32> CVarStats(TEXT("bl.Stats"), 0, TEXT("Test with bl.AutoStart 1: after 22 seconds writes to the log what every thread spends its time on"));
static TAutoConsoleVariable<int32> CVarStreetTest(TEXT("bl.StreetTest"), 0, TEXT("Test with bl.AutoStart 1: sets off a barrel, a fuse box and a lamp, kills a bot, follows some feet; logs and photographs all of it"));
static TAutoConsoleVariable<FString> CVarTour(TEXT("bl.PhotoTour"), TEXT(""), TEXT("Made levels, for testing with bl.AutoStart 1: path traced screenshots from name/x/y/z/yaw/pitch/fov;name/..."));

// The same sides as the built-in arena
static constexpr int32 Allies = 2, Enemies = 4, EnemyMarksmen = 2;

ABLMapGameMode::ABLMapGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // or photo mode could not be left
}

void ABLMapGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Slowest = FMath::Max(Slowest, FApp::GetDeltaTime());
	PhotoMode();
	Tour();
	StreetTest();
	if (Ways.IsEmpty() || GetWorld()->IsPaused()) { return; }
	const FCollisionShape Body = FCollisionShape::MakeCapsule(36.f, 60.f);
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		const FVector At = It->GetActorLocation();
		if (It->bHoldPosition || !It->IsAlive()) { Descending.Remove(*It); continue; }
		int32* Heading = Descending.Find(*It);
		if (!Heading)
		{
			if (At.Z < Ways.Last().Z + 200.0) { continue; } // on the ground, where the grid works
			for (int32 Index = Ways.Num() - 1; Index >= 0; --Index)
			{
				FHitResult Wall;
				if (FVector::Dist(At, Ways[Index]) < 1500.0 && !GetWorld()->SweepSingleByObjectType(Wall, At, Ways[Index], FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic), Body))
				{
					Heading = &Descending.Add(*It, Index);
					break;
				}
			}
			if (!Heading) { continue; }
		}
		if (FVector::Dist2D(At, Ways[*Heading]) < 70.0 && ++*Heading >= Ways.Num())
		{
			Descending.Remove(*It);
			It->ForgetPath(); // it was planned up there, from the wrong side of the walls
			continue;
		}
		It->AddMovementInput((Ways[*Heading] - At).GetSafeNormal2D(), 8.f); // outweighs the bot's own step; the total is capped at full speed
	}
}

void ABLMapGameMode::PhotoMode()
{
	const bool bWanted = CVarPathTracing.GetValueOnGameThread() != 0;
	UGameViewportClient* View = GetWorld()->GetGameViewport();
	if (bWanted == bPhoto || !View) { return; }
	bPhoto = bWanted;
	View->EngineShowFlags.SetPathTracing(bPhoto);
	UGameplayStatics::SetGamePaused(this, bPhoto); // the picture sharpens only while nothing moves
	if (APlayerController* Control = GetWorld()->GetFirstPlayerController(); Control && Control->MyHUD) { Control->MyHUD->bShowHUD = !bPhoto; }
}

void ABLMapGameMode::Tour()
{
	FString Text = CVarTour.GetValueOnGameThread();
	const bool bEyes = Text == TEXT("eyes") || Text == TEXT("styles"); // through the player's eyes, with bl.AutoPlay 1
	const bool bFalls = Text == TEXT("falls"); // soldiers knocked down and standing up, one after the other
	const bool bMenu = Text == TEXT("menu"); // the frame screen, while somebody tries everything on
	const bool bStyles = Text == TEXT("styles"); // the player's eyes again, in another style with every picture: each moment once in all of them
	const bool bFilm = bEyes || bFalls || bMenu || Text == TEXT("film"); // film: a camera path from Saved/Workflow/film.txt, one stop per picture, while the world crawls along
	if (bEyes || bFalls || bMenu) { static FString All; if (All.IsEmpty()) { for (int32 Index = 0; Index < 420; ++Index) { All += FString::Printf(TEXT("%04d;"), Index); } } Text = All; }
	else if (bFilm) { static FString Path; if (Path.IsEmpty()) { FFileHelper::LoadFileToString(Path, *(FPaths::ProjectSavedDir() / TEXT("Workflow/film.txt"))); } Text = Path; }
	if (Text.IsEmpty() || (CVarAutoStart.GetValueOnGameThread() == 0 && !bMenu) || GetWorld()->GetTimeSeconds() < 9.0) { return; }
	TArray<FString> Stops, Part;
	Text.ParseIntoArray(Stops, TEXT(";"));
	if (Stop >= Stops.Num()) { return; }
	const uint64 Frames = GFrameCounter - StopFrame, Last = bFilm ? 11 : 342;
	if (Stop >= 0)
	{
		Stops[Stop].ParseIntoArray(Part, TEXT("/"));
		if (Frames == 12 && !bFilm) { CVarPathTracing->Set(CVarTourLive.GetValueOnGameThread() ? 0 : 1); StopClock = FPlatformTime::Seconds(); } // the camera only moves while the game runs
		if (Frames == Last)
		{
			if (!bFilm) { UE_LOG(LogTemp, Display, TEXT("BOTLOG photo %s: 330 frames in %.1f s"), *Part[0], FPlatformTime::Seconds() - StopClock); }
			FScreenshotRequest::RequestScreenshot(TEXT("ak_photo_") + Part[0], bMenu, false);
		}
		if (Frames < Last + (bFilm ? 2 : 6)) { return; }
	}
	if (++Stop >= Stops.Num()) { CVarPathTracing->Set(0); UE_LOG(LogTemp, Display, TEXT("BOTLOG photo tour done")); return; }
	StopFrame = GFrameCounter;
	CVarPathTracing->Set(0);
	if (bFilm)
	{
		UGameplayStatics::SetGlobalTimeDilation(this, 0.055f); // writing a picture takes 0.6 s, so about a thirtieth of a second between two pictures
		if (APlayerController* Control = GetWorld()->GetFirstPlayerController(); Control && Control->MyHUD) { Control->MyHUD->bShowHUD = false; }
	}
	if (bStyles)
	{
		BLLook::SetStyle(GetWorld(), Stop % BLLook::NumStyles);
		for (TActorIterator<APostProcessVolume> It(GetWorld()); It; ++It) { It->Settings.AutoExposureSpeedUp = It->Settings.AutoExposureSpeedDown = 2000.f; } // time crawls here, his eyes must not
	}
	if (bFalls) { FilmFall(); return; }
	if (bMenu) { FilmMenu(); return; }
	Stops[Stop].ParseIntoArray(Part, TEXT("/"));
	if (Part.Num() < 7) { return; }
	if (!TourCamera) { TourCamera = GetWorld()->SpawnActor<ACameraActor>(); TourCamera->GetCameraComponent()->bConstrainAspectRatio = false; }
	TourCamera->SetActorLocationAndRotation(FVector(FCString::Atod(*Part[1]), FCString::Atod(*Part[2]), FCString::Atod(*Part[3])), FRotator(FCString::Atod(*Part[5]), FCString::Atod(*Part[4]), 0.0));
	TourCamera->GetCameraComponent()->SetFieldOfView(FCString::Atof(*Part[6]));
	if (APlayerController* Control = GetWorld()->GetFirstPlayerController()) { Control->SetViewTarget(TourCamera); }
}

void ABLMapGameMode::FilmMenu()
{
	ABLPlayerController* Control = Cast<ABLPlayerController>(GetWorld()->GetFirstPlayerController());
	UBLLoadouts* Frame = GetGameInstance()->GetSubsystem<UBLLoadouts>();
	if (!Control || !Frame) { return; }
	if (Stop == 0) { Control->OpenClasses(); }
	const int32 Turn = Stop / 14; // about half a second for each choice
	if (Stop % 14 == 0) { Control->ShowSuit(Turn < 14); }
	if (Stop % 14 != 7) { return; }
	if (Turn < 14) // suits first: the ready-made ones, then single parts
	{
		if (Turn < BLWeapons::NumSkins) { Frame->Dress(BLWeapons::Skins[Turn].Suit); }
		else { Frame->Dress(Turn % BLWeapons::NumBody, Turn % BLWeapons::NumLooks, Turn % BLWeapons::NumColors); }
		return;
	}
	switch (Turn % 6)
	{
	case 0: Frame->SetPart(0, BLWeapons::Barrel, Turn / 6 % 3); break;
	case 1: Frame->SetPart(0, BLWeapons::Grip, (Turn / 6 + 1) % 3); break;
	case 2: Frame->SetGun(0, (Turn / 6 * 2 + 3) % BLWeapons::NumGuns); break;
	case 3: Frame->SetPart(0, BLWeapons::Optic, (Turn / 6 + 2) % 3); break;
	case 4: Frame->SetTrait((Turn / 6 + 1) % BLWeapons::NumTraits); break;
	default: Frame->SetPart(0, BLWeapons::Muzzle, (Turn / 6 + 1) % 4); break;
	}
}

void ABLMapGameMode::FilmFall()
{
	UWorld* World = GetWorld();
	const int32 Shot = Stop % 105; // three and a half seconds for each
	if (Shot == 0 || !TestBot.IsValid() || !TestBot->IsAlive())
	{
		FHitResult Wall;
		const ABLBot* Last = TestBot.Get();
		double Best = 0.0;
		for (TActorIterator<ABLBot> It(World); It; ++It)
		{
			if (!It->IsAlive() || It->IsDown() || It->bHoldPosition || *It == Last) { continue; }
			for (int32 Turn = 0; Turn < 12; ++Turn) // the side with the most room for the camera
			{
				const FVector At = It->GetActorLocation(), Way = FRotator(0.0, Turn * 30.0, 0.0).Vector();
				const double Room = World->LineTraceSingleByObjectType(Wall, At, At + Way * 760.0, FCollisionObjectQueryParams(ECC_WorldStatic)) ? Wall.Distance : 760.0;
				if (Room > Best) { Best = Room; TestBot = *It; FallView = At + Way * (Room - 60.0) + FVector(0, 0, 25); FallSeen = At; }
			}
		}
	}
	ABLBot* Bot = TestBot.Get();
	if (!Bot) { return; }
	if (Shot == 10)
	{
		FRadialDamageEvent Blow;
		const FVector Side = FVector::CrossProduct((Bot->GetActorLocation() - FallView).GetSafeNormal2D(), FVector::UpVector);
		Blow.Origin = Bot->GetActorLocation() - Side * (Stop / 105 % 2 ? 150.0 : -150.0);
		ABLFx::Burst(World, EBLBurst::Boom, Blow.Origin, FVector::UpVector);
		Bot->TakeDamage(35.f, Blow, nullptr, nullptr);
		if (UBLJolt* Jolt = UBLJolt::Get(World)) { Jolt->Blast(Blow.Origin, 800.0, 600.0); }
	}
	FallSeen = FMath::Lerp(FallSeen, Bot->GetActorLocation(), 0.15);
	if (!TourCamera) { TourCamera = World->SpawnActor<ACameraActor>(); TourCamera->GetCameraComponent()->bConstrainAspectRatio = false; }
	TourCamera->SetActorLocationAndRotation(FallView, (FallSeen - FVector(0, 0, 25) - FallView).Rotation());
	TourCamera->GetCameraComponent()->SetFieldOfView(62.f);
	if (APlayerController* Control = World->GetFirstPlayerController()) { Control->SetViewTarget(TourCamera); }
}

void ABLMapGameMode::StreetTest()
{
	UWorld* World = GetWorld();
	if (CVarStreetTest.GetValueOnGameThread() == 0 || CVarAutoStart.GetValueOnGameThread() == 0) { return; }
	const double Time = World->GetTimeSeconds() - 9.0;
	const auto Look = [this, World](const FVector& From, const FVector& To, float Fov)
	{
		if (!TourCamera) { TourCamera = World->SpawnActor<ACameraActor>(); TourCamera->GetCameraComponent()->bConstrainAspectRatio = false; }
		TourCamera->SetActorLocationAndRotation(From, (To - From).Rotation());
		TourCamera->GetCameraComponent()->SetFieldOfView(Fov);
		if (APlayerController* Control = World->GetFirstPlayerController()) { Control->SetViewTarget(TourCamera); }
	};
	const auto Shot = [](const TCHAR* Name) { FScreenshotRequest::RequestScreenshot(FString(TEXT("ak_test_")) + Name, false, false); };
	const auto Nearest = [World](EBLHazard Kind, const FVector& At)
	{
		ABLHazard* Best = nullptr;
		for (TActorIterator<ABLHazard> It(World); It; ++It) { if (It->Kind == Kind && (!Best || FVector::Dist(It->GetActorLocation(), At) < FVector::Dist(Best->GetActorLocation(), At))) { Best = *It; } }
		return Best;
	};
	const auto Say = [World](const TCHAR* What, const FVector& At) { FVector Away; UE_LOG(LogTemp, Display, TEXT("BOTLOG test %s: danger %d light %.2f"), What, ABLHazard::Danger(World, At, Away) ? 1 : 0, ABLHazard::LightAt(World, At)); };
	static const FVector Fuel(-1200, 850, 0), Pool(-700, 2210, 0), Post(-2150, 980, 0);
	static const double Times[] = { 0.0, 1.0, 1.75, 3.0, 4.0, 4.7, 6.0, 6.4, 7.0, 7.4, 8.0, 8.12, 8.45, 9.6, 11.5, 13.0, 14.5, 16.0, 17.5 };
	if (TestStep >= UE_ARRAY_COUNT(Times)) { return; }
	if (TestStep >= 10 && TestBot.IsValid())
	{
		static const FVector Ramps[] = { FVector(-1300, 200, 250), FVector(1300, -200, 250), FVector(-3140, 2000, 210), FVector(-2400, -200, 310), FVector(2920, -2000, 160) };
		if (TestStep > 13) { TestBot->SetActorLocation(Ramps[(TestStep - 14) % 5], false, nullptr, ETeleportType::TeleportPhysics); TestBot->GetCharacterMovement()->StopMovementImmediately(); } // held on a slope, to see the feet
		const FVector At = TestBot->GetActorLocation();
		FVector Side = TestStep > 13 ? FVector(0, TestBot->GetActorLocation().Y > 1000.0 ? -240.0 : 240.0, 0) : FVector(210, 150, 0);
		Look(At + Side + FVector(0, 0, TestStep > 13 ? -35 : 40), At - FVector(0, 0, 45), 65.f);
	}
	if (Time < Times[TestStep]) { return; }
	const auto Pick = [this, World](bool bSlope)
	{
		TestBot = nullptr;
		double Best = -1.0;
		for (TActorIterator<ABLBot> It(World); It; ++It)
		{
			if (!It->IsAlive()) { continue; }
			const FFindFloorResult& Floor = It->GetCharacterMovement()->CurrentFloor;
			const double Tilt = Floor.bBlockingHit ? 1.0 - Floor.HitResult.ImpactNormal.Z : 0.0, Score = bSlope ? Tilt * 100.0 + FMath::Min(1.0, It->GetVelocity().Size() / 600.0) : FMath::FRand();
			if (Score > Best) { Best = Score; TestBot = *It; }
		}
	};
	switch (TestStep++)
	{
	case 0: Look(Fuel + FVector(-420, 520, 190), Fuel + FVector(0, 0, 60), 80.f); Say(TEXT("barrel before"), Fuel + FVector(150, 0, 0)); if (ABLHazard* It = Nearest(EBLHazard::Barrel, Fuel)) { It->Struck(30.f, nullptr); } Say(TEXT("barrel burning"), Fuel + FVector(150, 0, 0)); break;
	case 1: Shot(TEXT("1_fuse")); break;
	case 2: Shot(TEXT("2_blast")); break;
	case 3: Shot(TEXT("3_fire")); Say(TEXT("barrel after"), Fuel + FVector(150, 0, 0)); UE_LOG(LogTemp, Display, TEXT("BOTLOG test whole barrels left in the pair: %d"), ABLHazard::BarrelNear(World, Fuel, 150.0) ? 1 : 0); break;
	case 4: Look(Pool + FVector(-560, -330, 210), Pool + FVector(0, 60, 70), 80.f); Say(TEXT("pool before"), Pool); if (ABLHazard* It = Nearest(EBLHazard::Fusebox, Pool)) { It->Struck(30.f, nullptr); } Say(TEXT("pool live"), Pool); break;
	case 5: Shot(TEXT("4_live")); break;
	case 6: Look(Post + FVector(-620, -420, 200), Post + FVector(0, 0, 200), 80.f); Say(TEXT("under the lamp"), Post); break;
	case 7: Shot(TEXT("5_lamp_on")); break;
	case 8: if (ABLHazard* It = Nearest(EBLHazard::Lamp, Post)) { It->Struck(30.f, nullptr); } Say(TEXT("lamp shot"), Post); break;
	case 9: Shot(TEXT("6_lamp_off")); Pick(false); if (TestBot.IsValid()) { TestBot->SetActorLocation(FVector(-2700, 700, 95), false, nullptr, ETeleportType::TeleportPhysics); } break;
	case 10: if (TestBot.IsValid()) { UE_LOG(LogTemp, Display, TEXT("BOTLOG test killing %s at %s"), *TestBot->Label, *TestBot->GetActorLocation().ToCompactString()); UGameplayStatics::ApplyPointDamage(TestBot.Get(), 500.f, FVector(-1, 0, 0), FHitResult(), nullptr, nullptr, nullptr); } break;
	case 11: Shot(TEXT("7_drop_a")); break;
	case 12: Shot(TEXT("7_drop_b")); break;
	case 13: Shot(TEXT("7_drop_c")); Pick(true); break;
	default: Shot(*FString::Printf(TEXT("8_feet_%d"), TestStep)); if (TestBot.IsValid()) { UE_LOG(LogTemp, Display, TEXT("BOTLOG test feet %d: floor tilt %.0f deg"), TestStep, FMath::RadiansToDegrees(FMath::Acos(TestBot->GetCharacterMovement()->CurrentFloor.HitResult.ImpactNormal.Z))); } if (TestStep >= UE_ARRAY_COUNT(Times)) { UE_LOG(LogTemp, Display, TEXT("BOTLOG street test done")); } else { Pick(true); } break;
	}
}

AActor* ABLMapGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (!Chosen) { Prepare(); }
	return Chosen ? Chosen.Get() : AGameModeBase::ChoosePlayerStart_Implementation(Player);
}

void ABLMapGameMode::Prepare()
{
	UWorld* World = GetWorld();
	SpawnedHandle = World->AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &ABLMapGameMode::OnSpawned));
	if (IConsoleVariable* Bounce = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing"))) // ray traced bounce light; cards without it fall back by themselves
	{
		BounceBefore = Bounce->GetInt();
		Bounce->Set(CVarTracedBounce.GetValueOnGameThread(), ECVF_SetByCode);
	}
	World->SpawnActor<ABLMapGraffiti>();
	BLLook::SetStyle(World);

	const bool bEast = CVarSide.GetValueOnGameThread() == 1;
	const FString Ours = bEast ? TEXT("East") : TEXT("West"), Theirs = bEast ? TEXT("West") : TEXT("East");
	TMap<FString, APlayerStart*> Starts;
	for (TActorIterator<APlayerStart> It(World); It; ++It) { Starts.Add(It->PlayerStartTag.ToString(), *It); }
	const auto Find = [&Starts](const FString& Side, int32 Slot) { APlayerStart** Found = Starts.Find(FString::Printf(TEXT("%s_%d"), *Side, Slot)); return Found ? *Found : nullptr; };

	for (bool bMore = true; bMore;)
	{
		bMore = false;
		const FName Tag(*FString::Printf(TEXT("BotWay_%d"), Ways.Num()));
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			if (It->ActorHasTag(Tag)) { Ways.Add(It->GetActorLocation()); bMore = true; break; }
		}
	}

	int32 Things = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("Loose"))) { ABLProp::Drop(World, Things++ % 3 ? TEXT("SM_Canister") : TEXT("SM_Case"), It->GetActorLocation(), static_cast<float>(It->GetActorRotation().Yaw)); }
	}

	Chosen = Find(Ours, 0);
	static const TCHAR* const Friends[] = { TEXT("Kestrel"), TEXT("Moss") };
	static const TCHAR* const Foes[] = { TEXT("Vex"), TEXT("Harrow"), TEXT("Sable"), TEXT("Rook"), TEXT("Talon"), TEXT("Wraith") };
	int32 Named = 0;
	for (int32 Index = 0; Index < Allies; ++Index)
	{
		if (const APlayerStart* Place = Find(Ours, Index + 1)) { Soldier(Place->GetActorTransform(), true, false, Friends[Index % UE_ARRAY_COUNT(Friends)]); }
	}
	for (int32 Index = 0; Index < Enemies; ++Index)
	{
		if (const APlayerStart* Place = Find(Theirs, Index)) { Soldier(Place->GetActorTransform(), false, false, Foes[Named++ % UE_ARRAY_COUNT(Foes)]); }
	}
	int32 Posts = 0;
	for (TActorIterator<AActor> It(World); It && Posts < EnemyMarksmen; ++It)
	{
		if (It->ActorHasTag(FName(*(TEXT("Hold") + Theirs)))) { Soldier(It->GetActorTransform(), false, true, Foes[Named++ % UE_ARRAY_COUNT(Foes)]); ++Posts; }
	}

	if (CVarAutoStart.GetValueOnGameThread() == 1)
	{
		FTimerHandle Once, Often, Menu, Match;
		World->GetTimerManager().SetTimer(Menu, FTimerDelegate::CreateLambda([] { FScreenshotRequest::RequestScreenshot(TEXT("ak_menu"), true, false); }), 1.5f, false);
		World->GetTimerManager().SetTimer(Match, FTimerDelegate::CreateLambda([] { FScreenshotRequest::RequestScreenshot(TEXT("ak_match"), true, false); }), 6.f, false);
		if (CVarStats.GetValueOnGameThread() != 0)
		{
			FTimerHandle Stats;
			World->GetTimerManager().SetTimer(Stats, FTimerDelegate::CreateWeakLambda(this, [World] { GEngine->Exec(World, TEXT("stat dumpave -num=200 -ms=0.08 -depth=12")); }), 22.f, false);
			FTimerHandle Card;
			World->GetTimerManager().SetTimer(Card, FTimerDelegate::CreateWeakLambda(this, [World] { GEngine->Exec(World, TEXT("r.ProfileGPU.ShowUI 0")); GEngine->Exec(World, TEXT("ProfileGPU")); }), 18.f, false);
		}
		World->GetTimerManager().SetTimer(Once, FTimerDelegate::CreateWeakLambda(this, [World]
		{
			if (ABLPlayerController* Control = Cast<ABLPlayerController>(World->GetFirstPlayerController())) { Control->StartMatch(); }
		}), 2.f, false);
		World->GetTimerManager().SetTimer(Often, FTimerDelegate::CreateWeakLambda(this, [this, World, Frames = GFrameCounter, Clock = FPlatformTime::Seconds()]() mutable
		{
			FDynamicResolutionStateInfos Size; // the picture shrinks and grows to keep the frame rate, so a saving shows up here first
			GEngine->GetDynamicResolutionCurrentStateInfos(Size);
			UE_LOG(LogTemp, Display, TEXT("BOTLOG fps %.0f  slowest frame %.1f ms  picture %.0f %%  game %.1f ms  render %.1f ms  rhi %.1f ms  gpu %.1f ms  memory %llu MB"), (GFrameCounter - Frames) / (FPlatformTime::Seconds() - Clock), Slowest * 1000.0, 100.f * Size.ResolutionFractionApproximations[GDynamicPrimaryResolutionFraction], FPlatformTime::ToMilliseconds(GGameThreadTime), FPlatformTime::ToMilliseconds(GRenderThreadTime), FPlatformTime::ToMilliseconds(GRHIThreadTime), FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles()), static_cast<unsigned long long>(FPlatformMemory::GetStats().UsedPhysical >> 20)); Frames = GFrameCounter; Clock = FPlatformTime::Seconds(); Slowest = 0.0;
			for (TActorIterator<ABLBot> It(World); It; ++It)
			{
				const FVector At = It->GetActorLocation();
				UE_LOG(LogTemp, Display, TEXT("BOTLOG t=%.0f %s %s x=%.0f y=%.0f z=%.0f k=%d d=%d alive=%d now=%s stress=%.2f"), World->GetTimeSeconds(), It->bAlly ? TEXT("ally") : TEXT("foe"), *It->Label, At.X, At.Y, At.Z, It->Kills, It->Deaths, It->IsAlive() ? 1 : 0, It->GetDeedName(), It->GetStress());
			}
		}), 5.f, true);
	}
}

void ABLMapGameMode::Soldier(const FTransform& Place, bool bAlly, bool bHold, const TCHAR* Label)
{
	const FTransform Upright(FRotator(0.0, Place.Rotator().Yaw, 0.0), Place.GetLocation());
	if (ABLBot* Bot = GetWorld()->SpawnActorDeferred<ABLBot>(ABLBot::StaticClass(), Upright, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Bot->bAlly = bAlly; // set before it starts, because it dresses for its side
		Bot->bHoldPosition = bHold;
		Bot->Label = Label;
		Bot->FinishSpawning(Upright);
	}
}

void ABLMapGameMode::OnSpawned(AActor* Actor)
{
	// The menu camera has a fixed place in the built-in arena; here the level says where it stands
	if (!Actor || !Actor->IsA<ABLStage>()) { return; }
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (It->ActorHasTag(TEXT("MenuStage"))) { Actor->SetActorLocationAndRotation(It->GetActorLocation(), It->GetActorRotation()); return; }
	}
}

void ABLMapGameMode::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnedHandle);
		if (IConsoleVariable* Bounce = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Lumen.HardwareRayTracing")); Bounce && SpawnedHandle.IsValid()) { Bounce->Set(BounceBefore, ECVF_SetByCode); }
		if (UGameViewportClient* View = World->GetGameViewport(); View && bPhoto) { View->EngineShowFlags.SetPathTracing(false); }
	}
	Super::EndPlay(Reason);
}

void ABLMapGraffiti::BeginPlay()
{
	AActor::BeginPlay(); // not ABLGraffiti's: its pictures belong to the walls of the built-in arena
}
