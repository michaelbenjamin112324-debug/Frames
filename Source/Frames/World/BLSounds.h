#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BLSounds.generated.h"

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

private:
	UPROPERTY() TMap<FString, TObjectPtr<USoundWave>> Loaded;
	UPROPERTY() TObjectPtr<USoundAttenuation> Fade;
};
