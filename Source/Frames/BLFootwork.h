#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BLFootwork.generated.h"

/**
 * Weight on the ground, for the player and the bots alike: a hard push off the line that eases out near top speed,
 * wider turns the faster he goes, and brakes that bite late. Air, slides, walls and the grapple are not touched.
 */
UCLASS()
class FRAMES_API UBLFootwork : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float FullSpeed = 850.f;  // the curves run from standing still to here
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float PushAtStart = 1.f;  // share of MaxAcceleration
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float PushAtTop = 0.34f;
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float GripAtTop = 0.62f;  // share of the friction that turns him, 1 when slow
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float BrakeSlow = 0.85f;  // share of the braking when he lets go of the keys
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float BrakeAtTop = 0.32f;
	UPROPERTY(EditAnywhere, Category = "Kit|Footwork") float BrakeOver = 0.10f;  // faster than his legs, still pushing: the speed bleeds off slowly

	virtual float GetMaxAcceleration() const override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;

private:
	float Curve(float Speed) const { return FMath::SmoothStep(0.f, FullSpeed, Speed); }
};
