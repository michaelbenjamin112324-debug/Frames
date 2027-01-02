#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLWeaponData.h"
#include "BLStage.generated.h"

class UBLBody;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

/** What the camera shows behind the menus: the three classes together, or the chosen one with the gun being built. */
UCLASS()
class FRAMES_API ABLStage : public AActor
{
	GENERATED_BODY()

public:
	ABLStage();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

	enum class EShow : uint8 { Nothing, Squad, Class, Suit };
	void Show(EShow What);
	/** The weapon slot open on the class screen. */
	int32 WeaponSlot = 0;

private:
	void ShapeGun();
	UStaticMeshComponent* AddPart(const TCHAR* Name);

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> KeyLight;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> RimLight;
	UPROPERTY() TArray<TObjectPtr<UBLBody>> Squad;
	BLWeapons::FOutfit Worn; // what the middle one, the player, has on
	bool bDressed = false;
	UPROPERTY() TObjectPtr<USceneComponent> Turntable;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Gun;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Scope;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Extras; // long barrel, muzzle, grip, magazine
	EShow Showing = EShow::Nothing;
	FString Built; // the setup on the turntable
	double GunSpan = 100.0;
	bool bGunShown = true;
	float Age = 0.f;
};
