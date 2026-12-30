#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLStreet.generated.h"

class UAudioComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EBLHazard : uint8
{
	Barrel,  // fuel: burns when badly hit, then blows up, sets off its neighbours and leaves a fire
	Fusebox, // shorts out when hit: the wet floor at Pool is live for a few seconds
	Lamp,    // can be shot out. Bots notice less in the dark
	Fire,    // a drum somebody keeps warm at. Lights the street, burns whoever stands in it
};

/**
 * Things in a level that obey a few simple rules, the same for everyone. What comes of them is up to the match.
 * Place it, give Model a mesh and Light a colour. Players, bots, blasts and fire all call Struck.
 */
UCLASS()
class FRAMES_API ABLHazard : public AActor
{
	GENERATED_BODY()

public:
	ABLHazard();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard") EBLHazard Kind = EBLHazard::Barrel;
	/** Where the wet floor is, for a fuse box. World place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard") FVector Pool = FVector::ZeroVector;
	/** How far it reaches: live floor of a fuse box, light of a lamp for the bots' eyes. cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard") float Reach = 350.f;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard") TObjectPtr<UStaticMeshComponent> Model;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard") TObjectPtr<UPointLightComponent> Light;

	void Struck(float Damage, AActor* By);

	/** True when something here is about to hurt; OutAway leads out of it. */
	static bool Danger(const UWorld* World, const FVector& At, FVector& OutAway);
	/** 1 in the light of a working lamp or fire, less in the dark. 1 everywhere in a level without lamps. */
	static float LightAt(const UWorld* World, const FVector& At);
	/** A whole barrel close to At, or null. */
	static ABLHazard* BarrelNear(const UWorld* World, const FVector& At, double Range);
	/** Blast at At: every barrel, box and lamp in reach takes it. */
	static void BlastAll(const UWorld* World, const FVector& At, double Range, AActor* By);

private:
	enum class EState : uint8 { Whole, Fuse, Burning, Live, Broken };
	void Turn(EState New, float Seconds);
	void Burn(const FVector& At, double Range, float PerSecond, float DeltaSeconds, bool bFeet);

	EState State = EState::Whole;
	TWeakObjectPtr<AActor> Culprit;
	float Left = 0.f;    // of this state
	float Health = 45.f;
	float Bright = 0.f;
	float HurtLeft = 0.f;
	float Beat = 0.f;
};

/** Rain around the camera and the sound of the street. One per level. Dry and quieter under a roof. */
UCLASS()
class FRAMES_API ABLRain : public AActor
{
	GENERATED_BODY()

public:
	ABLRain();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Rain") TObjectPtr<UStaticMeshComponent> Curtain;

private:
	UPROPERTY() TObjectPtr<UAudioComponent> Drops;
	UPROPERTY() TObjectPtr<UAudioComponent> City;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Look;
	float Open = 1.f;
};
