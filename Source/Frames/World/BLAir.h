#pragma once

#include "CoreMinimal.h"
#include "BLAirDsp.h"
#include "Components/SynthComponent.h"
#include "BLAir.generated.h"

/** Wind that rises with the player's speed, and a heart that beats when little is left. Synthesized live, see BLAirDsp.h. */
UCLASS()
class FRAMES_API UBLAir : public USynthComponent
{
	GENERATED_BODY()

public:
	/** Speed and Strain from 0 to 1. Called every frame. */
	void Set(float Speed, float Strain) { Dsp.Speed = Speed; Dsp.Strain = Strain; }

protected:
	virtual bool Init(int32& SampleRate) override;
	virtual int32 OnGenerateAudio(float* OutAudio, int32 NumSamples) override;

private:
	FBLAirDsp Dsp;
};
