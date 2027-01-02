#include "BLAir.h"

bool UBLAir::Init(int32& SampleRate)
{
	NumChannels = 2;
	Dsp.Start(static_cast<float>(SampleRate));
	return true;
}

int32 UBLAir::OnGenerateAudio(float* OutAudio, int32 NumSamples)
{
	Dsp.Fill(OutAudio, NumSamples);
	return NumSamples;
}
