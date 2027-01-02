#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLGear.generated.h"

class UPointLightComponent;
class UStaticMeshComponent;

/** A thrown knife, a grenade or a claymore. The numbers are in BLWeaponData.h (Gears). */
UCLASS()
class FRAMES_API ABLGear : public AActor
{
	GENERATED_BODY()

public:
	ABLGear();
	virtual void Tick(float DeltaSeconds) override;

	/** Knives and grenades. Seconds only counts for grenades. */
	static ABLGear* Throw(UWorld* World, int32 InKind, AActor* By, const FVector& From, const FVector& Speed, float Seconds);
	static ABLGear* Plant(UWorld* World, AActor* By, const FVector& Floor, float Yaw);
	/** Clears the arena for a new match. */
	static void Clean(UWorld* World);

	/**
	 * Hurts everyone within Reach (cm) that has a line to At, pushes, scorches, makes noise, sets off barrels.
	 * Front: only that way, as a claymore; zero is all round. A blast of the street spares nobody.
	 */
	static void Blast(UWorld* World, const FVector& At, double Reach, float Damage, float Edge, AActor* By, int32 InKind, const FVector& Front = FVector::ZeroVector);

	bool IsLiveGrenade() const;
	bool IsFoeToPlayer() const { return bFoe; }

private:
	void Shape(int32 InKind);
	UStaticMeshComponent* Box(const FVector& Place, const FVector& Size, const FLinearColor& Color, bool bGlow = false, const FRotator& Turn = FRotator::ZeroRotator);
	void Explode();
	void TickKnife(float DeltaSeconds);
	void TickGrenade(float DeltaSeconds);
	void TickClaymore();
	/** The enemy of the thrower near this line, or null. */
	AActor* StabAlong(const FVector& From, const FVector& To, FVector& OutAt, bool& bOutHead) const;

	UPROPERTY() TObjectPtr<AActor> Thrower;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Lamp;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Beams;
	int32 Kind = 0;
	bool bFoe = false;
	bool bStuck = false;
	FVector Velocity = FVector::ZeroVector;
	float Fuse = 3.f;
	float Age = 0.f;
};
