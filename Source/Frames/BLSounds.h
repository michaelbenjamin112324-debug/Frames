#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLSounds.generated.h"

class UAudioComponent;
class USoundAttenuation;
class USoundWave;

/** Plays the sounds in /Game/Look by name: Play(this, TEXT("Kill")) plays S_Kill. A missing sound is silence. */
UCLASS()
class FRAMES_API UBLSounds : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static void Play(const UObject* Context, const TCHAR* Name, float Volume = 1.f, float Pitch = 1.f);
	static void PlayAt(const UObject* Context, const TCHAR* Name, const FVector& Location, float Volume = 1.f);
	static UBLSounds* Get(const UObject* Context);
	static float EffectsVolume(const UObject* Context);

	USoundWave* Find(const FString& Name);
	bool bMusic = true;

private:
	UPROPERTY() TMap<FString, TObjectPtr<USoundWave>> Loaded;
	UPROPERTY() TObjectPtr<USoundAttenuation> Fade;
};

/** The score: five layers of the same length, always running together. Speed and combat decide how loud each one is. */
UCLASS()
class FRAMES_API ABLMusic : public AActor
{
	GENERATED_BODY()

public:
	ABLMusic();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY() TArray<TObjectPtr<UAudioComponent>> Stems;
	float Levels[5] = {};
	float Heat = 0.f;
};
