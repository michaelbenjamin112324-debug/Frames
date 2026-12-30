#include "BLGameMode.h"
#include "BLBot.h"
#include "BLCharacter.h"
#include "BLGraffiti.h"
#include "BLHUD.h"
#include "BLLook.h"
#include "BLPlayerController.h"
#include "BLScenery.h"
#include "BLSounds.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "CollisionShape.h"
#include "GameFramework/PlayerStart.h"
#include "HAL/IConsoleManager.h"
#include "TimerManager.h"
#include "UnrealClient.h"
#include "UObject/ConstructorHelpers.h"

#include "BLArenaPieces.inl"

ABLGameMode::ABLGameMode()
{
	DefaultPawnClass = ABLCharacter::StaticClass();
	HUDClass = ABLHUD::StaticClass();
	PlayerControllerClass = ABLPlayerController::StaticClass();
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	CubeMesh = Cube.Object;
}

AActor* ABLGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (!Start) { BuildArena(); }
	return Start;
}

void ABLGameMode::Block(const FBLPiece& Piece)
{
	const FVector Center(Piece.Center[0], Piece.Center[1], Piece.Center[2]);
	AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(Center, FRotator(Piece.Pitch, 0.f, 0.f));
	if (!Actor) { return; }
	UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
	Mesh->SetMobility(EComponentMobility::Movable);
	Mesh->SetStaticMesh(CubeMesh);
	Actor->SetActorScale3D(FVector(Piece.Size[0], Piece.Size[1], Piece.Size[2]) / 100.0);
	if (!Piece.bSolid)
	{
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision); // trim never catches the player or a wall run
	}
	BLLook::Paint(Mesh, FLinearColor(Piece.Color[0], Piece.Color[1], Piece.Color[2]), Piece.Surface, Piece.Wear);
}

void ABLGameMode::Bot(const FVector& Location, float Yaw, bool bAlly, bool bHold)
{
	// Its side is set before it starts, because it dresses for it
	const FTransform Place(FRotator(0.f, Yaw, 0.f), Location);
	if (ABLBot* Soldier = GetWorld()->SpawnActorDeferred<ABLBot>(ABLBot::StaticClass(), Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn))
	{
		Soldier->bAlly = bAlly;
		Soldier->bHoldPosition = bHold;
		static const TCHAR* const Friends[] = { TEXT("Kestrel"), TEXT("Moss") };
		static const TCHAR* const Foes[] = { TEXT("Vex"), TEXT("Harrow"), TEXT("Sable"), TEXT("Rook"), TEXT("Talon"), TEXT("Wraith") };
		int32 Before = 0;
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (*It != Soldier && It->bAlly == bAlly) { ++Before; } }
		Soldier->Label = bAlly ? Friends[Before % UE_ARRAY_COUNT(Friends)] : Foes[Before % UE_ARRAY_COUNT(Foes)];
		Soldier->FinishSpawning(Place);
	}
}

// ---------------------------------------------------------------- walk grid

void ABLGameMode::BuildNavGrid() const
{
	if (!NavPoints.IsEmpty()) { return; }
	const FCollisionObjectQueryParams Solid(ECC_WorldStatic);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLNavGrid), false);
	const FCollisionShape Body = FCollisionShape::MakeCapsule(48.f, 84.f);
	constexpr double Step = 300.0;

	for (double X = -3750.0; X <= 3750.0; X += Step)
	{
		for (double Y = -2250.0; Y <= 2250.0; Y += Step)
		{
			const FVector Place(X, Y, 95.0);
			if (!GetWorld()->OverlapAnyTestByObjectType(Place, FQuat::Identity, Solid, Body, Params))
			{
				NavPoints.Add(Place);
			}
		}
	}
	NavLinks.SetNum(NavPoints.Num());
	for (int32 A = 0; A < NavPoints.Num(); ++A)
	{
		for (int32 B = A + 1; B < NavPoints.Num(); ++B)
		{
			FHitResult Hit;
			if (FVector::Dist(NavPoints[A], NavPoints[B]) < Step * 1.5
				&& !GetWorld()->SweepSingleByObjectType(Hit, NavPoints[A], NavPoints[B], FQuat::Identity, Solid, Body, Params))
			{
				NavLinks[A].Add(B);
				NavLinks[B].Add(A);
			}
		}
	}
}

int32 ABLGameMode::NearestNavPoint(const FVector& Location) const
{
	int32 Best = INDEX_NONE;
	double BestDistance = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < NavPoints.Num(); ++Index)
	{
		const double Distance = FVector::DistSquared2D(NavPoints[Index], Location);
		if (Distance < BestDistance && !NavLinks[Index].IsEmpty())
		{
			Best = Index;
			BestDistance = Distance;
		}
	}
	return Best;
}

FVector ABLGameMode::RandomNavPoint() const
{
	BuildNavGrid();
	return NavPoints.IsEmpty() ? FVector::ZeroVector : NavPoints[FMath::RandHelper(NavPoints.Num())];
}

void ABLGameMode::FindPath(const FVector& From, const FVector& To, TArray<FVector>& OutPath) const
{
	BuildNavGrid();
	OutPath.Reset();
	const int32 First = NearestNavPoint(From), Last = NearestNavPoint(To);
	if (First == INDEX_NONE || Last == INDEX_NONE) { return; }

	// A* over a few hundred points
	TArray<double> Cost;
	TArray<int32> Previous;
	TArray<bool> Closed;
	Cost.Init(TNumericLimits<double>::Max(), NavPoints.Num());
	Previous.Init(INDEX_NONE, NavPoints.Num());
	Closed.Init(false, NavPoints.Num());
	TArray<int32> Open;
	Open.Add(First);
	Cost[First] = 0.0;
	while (!Open.IsEmpty())
	{
		int32 Slot = 0;
		double Lowest = TNumericLimits<double>::Max();
		for (int32 Index = 0; Index < Open.Num(); ++Index)
		{
			const double Guess = Cost[Open[Index]] + FVector::Dist(NavPoints[Open[Index]], NavPoints[Last]);
			if (Guess < Lowest) { Lowest = Guess; Slot = Index; }
		}
		const int32 Current = Open[Slot];
		Open.RemoveAtSwap(Slot);
		if (Current == Last) { break; }
		if (Closed[Current]) { continue; }
		Closed[Current] = true;
		for (const int32 Next : NavLinks[Current])
		{
			const double NewCost = Cost[Current] + FVector::Dist(NavPoints[Current], NavPoints[Next]);
			if (!Closed[Next] && NewCost < Cost[Next])
			{
				Cost[Next] = NewCost;
				Previous[Next] = Current;
				Open.Add(Next);
			}
		}
	}
	if (First != Last && Previous[Last] == INDEX_NONE) { return; } // not reachable on foot

	for (int32 Index = Last; Index != INDEX_NONE; Index = Previous[Index])
	{
		OutPath.Insert(NavPoints[Index], 0);
	}
	// Drop the first point when it lies behind, so bots do not step back on every new path.
	if (OutPath.Num() > 1 && FVector::Dist2D(From, OutPath[1]) < FVector::Dist2D(OutPath[0], OutPath[1]))
	{
		OutPath.RemoveAt(0);
	}
}

bool ABLGameMode::FindHiddenPoint(const FVector& From, const FVector& Threat, double Range, FVector& OutPoint) const
{
	BuildNavGrid();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLHidden), false);
	double BestDistance = Range;
	bool bFound = false;
	for (const FVector& Place : NavPoints)
	{
		const double Distance = FVector::Dist2D(Place, From);
		FHitResult Wall;
		if (Distance < BestDistance && FVector::Dist2D(Place, Threat) > 500.0
			&& GetWorld()->LineTraceSingleByObjectType(Wall, Threat + FVector::UpVector * 60.0, Place + FVector::UpVector * 40.0, FCollisionObjectQueryParams(ECC_WorldStatic), Params))
		{
			BestDistance = Distance;
			OutPoint = Place;
			bFound = true;
		}
	}
	return bFound;
}

void ABLGameMode::BuildArena()
{
	UWorld* World = GetWorld();
	if (const IConsoleVariable* Test = IConsoleManager::Get().FindConsoleVariable(TEXT("bl.AutoStart")); Test && Test->GetInt() == 1) // for testing: straight into the match
	{
		FTimerHandle Once;
		World->GetTimerManager().SetTimer(Once, FTimerDelegate::CreateWeakLambda(this, [World] { if (ABLPlayerController* Control = Cast<ABLPlayerController>(World->GetFirstPlayerController())) { Control->StartMatch(); } FScreenshotRequest::RequestScreenshot(TEXT("ak_arena"), true, false); }), 4.f, false);
	}
	const bool bPainted = ABLScenery::HasSky(); // the sky from ArtSource/sky.hlsl, or the engine's own

	// Low evening sun, sky, haze
	if (ADirectionalLight* Sun = World->SpawnActor<ADirectionalLight>(FVector::ZeroVector, FRotator(-24.f, 128.f, 0.f)))
	{
		UDirectionalLightComponent* Light = Cast<UDirectionalLightComponent>(Sun->GetLightComponent());
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensity(bPainted ? 5.2f : 8.f);
		Light->SetLightColor(bPainted ? FLinearColor(1.f, 0.44f, 0.15f) : FLinearColor(1.f, 0.80f, 0.60f));
		Light->SetAtmosphereSunLight(!bPainted);
		Light->SetVolumetricScatteringIntensity(1.6f);
	}
	if (!bPainted) { World->SpawnActor<ASkyAtmosphere>(); }
	World->SpawnActor<ABLScenery>();
	World->SpawnActor<ABLGraffiti>();
	World->SpawnActor<ABLMusic>();
	if (ASkyLight* Sky = World->SpawnActor<ASkyLight>())
	{
		USkyLightComponent* Light = Sky->GetLightComponent();
		Light->SetMobility(EComponentMobility::Movable);
		Light->bRealTimeCapture = true;
		Light->SetIntensity(1.15f);
		Light->MarkRenderStateDirty();
	}
	if (AExponentialHeightFog* Fog = World->SpawnActor<AExponentialHeightFog>())
	{
		UExponentialHeightFogComponent* Haze = Fog->GetComponent();
		Haze->SetFogDensity(0.014f);
		Haze->SetFogHeightFalloff(0.10f);
		Haze->SetVolumetricFog(true);
		Haze->SetVolumetricFogScatteringDistribution(0.55f);
		Haze->SetVolumetricFogDistance(7000.f);
		if (bPainted)
		{
			Haze->SetFogInscatteringColor(FLinearColor(0.56f, 0.40f, 0.32f));
			Haze->SetFogCutoffDistance(500000.f); // the painted sky brings its own haze
		}
	}

	// Colour: warm light, cool shadows, some contrast. No film grain, light bloom, so targets stay clear.
	if (APostProcessVolume* Post = World->SpawnActor<APostProcessVolume>())
	{
		Post->bUnbound = true;
		FPostProcessSettings& Look = Post->Settings;
		Look.bOverride_BloomIntensity = true;            Look.BloomIntensity = 0.70f;
		Look.bOverride_VignetteIntensity = true;         Look.VignetteIntensity = 0.30f;
		Look.bOverride_SceneFringeIntensity = true;      Look.SceneFringeIntensity = 0.35f;
		Look.bOverride_MotionBlurAmount = true;          Look.MotionBlurAmount = 0.f;
		Look.bOverride_AutoExposureBias = true;          Look.AutoExposureBias = 0.35f;
		Look.bOverride_AutoExposureSpeedUp = true;       Look.AutoExposureSpeedUp = 5.f;
		Look.bOverride_AutoExposureSpeedDown = true;     Look.AutoExposureSpeedDown = 3.f;
		Look.bOverride_ColorContrast = true;             Look.ColorContrast = FVector4(1.07, 1.07, 1.07, 1.0);
		Look.bOverride_ColorSaturation = true;           Look.ColorSaturation = FVector4(1.04, 1.04, 1.04, 1.0);
		Look.bOverride_ColorGainShadows = true;          Look.ColorGainShadows = FVector4(0.92, 0.99, 1.08, 1.0);
		Look.bOverride_ColorGainHighlights = true;       Look.ColorGainHighlights = FVector4(1.05, 1.00, 0.94, 1.0);
	}

	// The layout is in BLArenaPieces.inl
	for (const FBLPiece& Piece : GPieces) { Block(Piece); }
	for (const FBLLamp& Lamp : GLamps)
	{
		if (APointLight* Point = World->SpawnActor<APointLight>(FVector(Lamp.Center[0], Lamp.Center[1], Lamp.Center[2]), FRotator::ZeroRotator))
		{
			UPointLightComponent* Light = Point->PointLightComponent;
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetIntensity(Lamp.Power * 4.f);
			Light->SetLightColor(FLinearColor(Lamp.Color[0], Lamp.Color[1], Lamp.Color[2]));
			Light->SetAttenuationRadius(Lamp.Radius);
			Light->SetCastShadows(false);
		}
	}

	// Four on the ground, two on the roofs
	Bot(FVector(1100, 600, 95), 180.f, false);
	Bot(FVector(1900, -900, 95), 180.f, false);
	Bot(FVector(3600, 900, 95), 180.f, false);
	Bot(FVector(3600, -800, 95), 180.f, false);
	Bot(FVector(2700, -1500, 435), 180.f, false, true);
	Bot(FVector(2600, 1500, 1495), 180.f, false, true);

	// Two teammates
	Bot(FVector(-2700, -300, 95), 0.f, true);
	Bot(FVector(-2700, -900, 95), 0.f, true);

	Start = World->SpawnActor<APlayerStart>(FVector(-3550, 900, 520), FRotator::ZeroRotator);
}
