#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BLGameMode.generated.h"

class UStaticMesh;
struct FBLPiece;

/** Builds the test arena in code, so the project needs no map or art to run. */
UCLASS()
class FRAMES_API ABLGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ABLGameMode();
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	// A small walk grid over the yard, so bots find their way without a navmesh.
	void FindPath(const FVector& From, const FVector& To, TArray<FVector>& OutPath) const;
	FVector RandomNavPoint() const;
	/** The closest point within range of From that Threat cannot see. */
	bool FindHiddenPoint(const FVector& From, const FVector& Threat, double Range, FVector& OutPoint) const;

private:
	void BuildArena();
	void Block(const FBLPiece& Piece);
	void Bot(const FVector& Location, float Yaw, bool bAlly, bool bHold = false);
	void BuildNavGrid() const;
	int32 NearestNavPoint(const FVector& Location) const;

	UPROPERTY() TObjectPtr<UStaticMesh> CubeMesh;
	UPROPERTY() TObjectPtr<AActor> Start;

	// Built the first time a bot asks
	mutable TArray<FVector> NavPoints;
	mutable TArray<TArray<int32>> NavLinks;
};
