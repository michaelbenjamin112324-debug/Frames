#include "BLSounds.h"
#include "BLCharacter.h"
#include "BLPlayerController.h"
#include "BLProgress.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWave.h"

float UBLSounds::EffectsVolume(const UObject* Context) { const UBLProgress* Progress = UBLProgress::Get(Context); return Progress ? Progress->Effects : 0.8f; }
static float MusicVolume(const UObject* Context) { const UBLProgress* Progress = UBLProgress::Get(Context); return Progress ? Progress->Music : 0.55f; }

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

ABLMusic::ABLMusic()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	for (const TCHAR* Name : { TEXT("Pads"), TEXT("Pulse"), TEXT("Arp"), TEXT("Drums"), TEXT("Horn") })
	{
		UAudioComponent* Layer = CreateDefaultSubobject<UAudioComponent>(Name);
		Layer->SetupAttachment(GetRootComponent());
		Layer->bAutoActivate = false;
		Layer->bAllowSpatialization = false;
		Layer->bIsUISound = true; // goes on in the pause menu
		Stems.Add(Layer);
	}
}

void ABLMusic::BeginPlay()
{
	Super::BeginPlay();
	UBLSounds* Sounds = UBLSounds::Get(this);
	const TCHAR* Names[5] = { TEXT("Music_Pads"), TEXT("Music_Pulse"), TEXT("Music_Arp"), TEXT("Music_Drums"), TEXT("Music_Horn") };
	for (int32 Index = 0; Index < 5; ++Index)
	{
		if (USoundWave* Wave = Sounds ? Sounds->Find(Names[Index]) : nullptr)
		{
			Wave->bLooping = true;
			Wave->VirtualizationMode = EVirtualizationMode::PlayWhenSilent; // silent layers must not fall out of step
			Stems[Index]->SetSound(Wave);
			Stems[Index]->SetVolumeMultiplier(0.002f);
			Stems[Index]->Play();
		}
	}
}

void ABLMusic::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const ABLPlayerController* PC = Cast<ABLPlayerController>(UGameplayStatics::GetPlayerController(this, 0));
	const ABLCharacter* Player = PC ? PC->GetFighter() : nullptr;
	const UBLSounds* Sounds = UBLSounds::Get(this);
	const bool bMatch = PC && PC->IsMatchRunning() && Player;
	float Speed = 0.f, Danger = 0.f;
	if (bMatch)
	{
		Speed = FMath::Clamp((static_cast<float>(Player->GetVelocity().Size()) - 500.f) / 1100.f, 0.f, 1.f);
		Danger = FMath::Clamp(1.f - static_cast<float>(GetWorld()->GetTimeSeconds() - FMath::Max(Player->GetLastHurtTime(), Player->GetLastHitTime())) / 3.f, 0.f, 1.f);
	}
	Heat = FMath::Max(Danger, Heat - DeltaSeconds / 9.f); // falls slowly, so the music does not flicker
	const float Want[5] =
	{
		bMatch ? 0.75f : 1.f,
		bMatch ? 0.35f + 0.5f * FMath::Max(Speed, Heat) : 0.f,
		bMatch ? FMath::Min(1.f, Speed * 1.2f) : 0.4f,
		bMatch ? Heat * 0.8f : 0.f,
		bMatch ? FMath::Max(0.f, Heat - 0.35f) * 0.9f : 0.5f,
	};
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Levels[Index] = FMath::FInterpTo(Levels[Index], !Sounds || Sounds->bMusic ? Want[Index] : 0.f, DeltaSeconds, 1.6f);
		Stems[Index]->SetVolumeMultiplier(FMath::Max(0.002f, Levels[Index] * MusicVolume(this)));
	}
}
