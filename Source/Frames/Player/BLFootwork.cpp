#include "BLFootwork.h"

float UBLFootwork::GetMaxAcceleration() const
{
	const float Most = Super::GetMaxAcceleration();
	if (!IsMovingOnGround()) { return Most; }
	const float Along = static_cast<float>(FVector::DotProduct(Velocity, Acceleration.GetSafeNormal2D())); // turning back gets the full push again
	return Most * FMath::Lerp(PushAtStart, PushAtTop, Curve(Along));
}

void UBLFootwork::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (IsMovingOnGround() && Friction > 0.f) // a slide has none, and its own brakes
	{
		const float Speed = static_cast<float>(Velocity.Size2D()), T = Curve(Speed);
		if (Acceleration.IsNearlyZero())
		{
			Friction *= FMath::Lerp(BrakeSlow, BrakeAtTop, T);
			BrakingDeceleration *= FMath::Lerp(1.f, 0.35f, T);
		}
		else if (Speed > GetMaxSpeed() * 1.01f)
		{
			Friction *= BrakeOver;
			BrakingDeceleration *= 0.25f;
		}
		else { Friction *= FMath::Lerp(1.f, GripAtTop, T); }
	}
	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}
