#pragma once

#include "CoreMinimal.h"
#include "BLGameMode.h"
#include "BLGraffiti.h"
#include "BLMapGameMode.generated.h"

class ABLBot;

/**
 * The same match, played in a level made in the editor. Nothing is built in code.
 * Choose it in the level's World Settings. The level brings its own light, sky and fog, and:
 *   Player Starts with the Player Start Tag West_0, West_1 ... and East_0, East_1 ... (slot 0 is the player's)
 *   optional Target Points with the actor tag HoldWest or HoldEast: posts for enemy marksmen
 *   optional Target Point with the actor tag MenuStage: where the menu camera stands, 106 cm above open floor
 * Bots walk the grid of ABLGameMode: floor at Z 0, X +-3750, Y +-2250.
 *   optional Target Points with the actor tag Loose: a canister or a case that can be kicked and shot about
 *   optional BLHazard actors (fuel, fuse boxes, lamps, fire drums) and one BLRain
 *   optional Target Points with the actor tags BotWay_0, BotWay_1 ...: the way down from a raised spawn, last one on the ground,
 *   because that grid knows nothing above the floor
 * Console, before Play:  bl.Side 1  starts the player on the east side.
 * Console, any time:  bl.PathTracing 1  stops the game and path traces the picture, 0 goes on playing. Needs a graphics card with ray tracing.
 */
UCLASS()
class FRAMES_API ABLMapGameMode : public ABLGameMode
{
	GENERATED_BODY()

public:
	ABLMapGameMode();
	virtual void Tick(float DeltaSeconds) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void Prepare();
	void PhotoMode();
	void StreetTest();
	int32 TestStep = 0;
	TWeakObjectPtr<class ABLBot> TestBot;
	void Tour();
	void FilmFall();
	void FilmMenu();
	FVector FallView = FVector::ZeroVector, FallSeen = FVector::ZeroVector;
	void Soldier(const FTransform& Place, bool bAlly, bool bHold, const TCHAR* Label);
	void OnSpawned(AActor* Actor);

	UPROPERTY() TObjectPtr<AActor> Chosen;
	FDelegateHandle SpawnedHandle;
	bool bPhoto = false;
	int32 BounceBefore = 0; // the project's own choice, put back when the level closes
	int32 Stop = -1; // test tour
	uint64 StopFrame = 0;
	double Slowest = 0.0; // the longest frame since the last line in the log
	double StopClock = 0.0;
	UPROPERTY() TObjectPtr<class ACameraActor> TourCamera;
	TArray<FVector> Ways;
	TMap<TWeakObjectPtr<ABLBot>, int32> Descending; // bots on their way down, and the point each is heading for
};

/** Takes sprays and scorch marks like ABLGraffiti, but leaves out the paint of the built-in arena. */
UCLASS()
class FRAMES_API ABLMapGraffiti : public ABLGraffiti
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
};
