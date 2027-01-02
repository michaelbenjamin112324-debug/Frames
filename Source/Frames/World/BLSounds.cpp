#include "BLSounds.h"
#include "BLProgress.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

float UBLSounds::EffectsVolume(const UObject* Context) { const UBLProgress* Progress = UBLProgress::Get(Context); return Progress ? Progress->Effects : 0.8f; }

UBLSounds* UBLSounds::Get(const UObject* Context)
{
	const UWorld* World = Context ? Context->GetWorld() : nullptr;
	UGameInstance* Game = World ? World->GetGameInstance() : nullptr;
	return Game ? Game->GetSubsystem<UBLSounds>() : nullptr;
}

USoundWave* UBLSounds::Find(const FString& Name)
{
	if (const TObjectPtr<USoundWave>* Known = Loaded.Find(Name)) { return *Known; }
	const FString Asset = TEXT("S_") + Name;
	FString Package = TEXT("/Game/Look/") + Asset;
	if (!FPackageName::DoesPackageExist(Package)) { Package = TEXT("/Game/ArenaKit/Sounds/") + Asset; } // the sounds of the street
	USoundWave* Wave = FPackageName::DoesPackageExist(Package) ? LoadObject<USoundWave>(nullptr, *(Package + TEXT(".") + Asset)) : nullptr;
	Loaded.Add(Name, Wave);
	return Wave;
}

void UBLSounds::Play(const UObject* Context, const TCHAR* Name, float Volume, float Pitch)
{
	UBLSounds* Sounds = Get(Context);
	if (USoundWave* Wave = Sounds ? Sounds->Find(Name) : nullptr) { UGameplayStatics::PlaySound2D(Context, Wave, Volume * EffectsVolume(Context), Pitch); }
}

void UBLSounds::PlayAt(const UObject* Context, const TCHAR* Name, const FVector& Location, float Volume)
{
	UBLSounds* Sounds = Get(Context);
	USoundWave* Wave = Sounds ? Sounds->Find(Name) : nullptr;
	if (!Wave) { return; }
	if (!Sounds->Fade)
	{
		Sounds->Fade = NewObject<USoundAttenuation>(Sounds);
		Sounds->Fade->Attenuation.AttenuationShapeExtents = FVector(500.0);
		Sounds->Fade->Attenuation.FalloffDistance = 7000.f;
	}
	UGameplayStatics::PlaySoundAtLocation(Context, Wave, Location, FRotator::ZeroRotator, Volume * EffectsVolume(Context), FMath::FRandRange(0.94f, 1.06f), 0.f, Sounds->Fade);
}
