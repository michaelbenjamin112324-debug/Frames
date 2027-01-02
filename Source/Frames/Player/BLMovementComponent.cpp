#include "BLMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "GameFramework/Character.h"

UBLMovementComponent::UBLMovementComponent()
{
	MaxWalkSpeed = 600.f;
	MaxWalkSpeedCrouched = 320.f;
	MaxCustomMovementSpeed = 2500.f;
	MaxAcceleration = 4500.f;
	BrakingDecelerationWalking = 3200.f;
	GroundFriction = DefaultGroundFriction;
	JumpZVelocity = 580.f;
	GravityScale = 1.5f;
	AirControl = 0.55f;
	NavAgentProps.bCanCrouch = true;
	SetCrouchedHalfHeight(48.f);
}

double UBLMovementComponent::Now() const
{
	return GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
}

float UBLMovementComponent::GetGrappleCooldownLeft() const
{
	double Soonest = TNumericLimits<double>::Max();
	for (const double At : HookBackAt) { Soonest = FMath::Min(Soonest, At); }
	return FMath::Max(0.f, static_cast<float>(Soonest - Now()));
}

int32 UBLMovementComponent::GetHooks() const
{
	int32 Ready = 0;
	for (const double At : HookBackAt) { Ready += Now() >= At; }
	return IsGrappling() ? FMath::Max(0, Ready - 1) : Ready; // the one he swings on is out
}

float UBLMovementComponent::GetMaxSpeed() const
{
	if (IsDashing()) { return DashSpeed * 1.5f; }
	if (bSliding && IsMovingOnGround())
	{
		return 0.f; // no input speed while sliding: the slide only coasts and brakes
	}
	if (bSprinting && !bCover && !IsCrouching() && (MovementMode == MOVE_Walking || MovementMode == MOVE_Falling))
	{
		return SprintSpeed * MobilityScale;
	}
	if (bCover) { return CoverSpeed; }
	return Super::GetMaxSpeed() * (MovementMode == MOVE_Walking ? MobilityScale : 1.f);
}

float UBLMovementComponent::GetMaxAcceleration() const
{
	if (bSliding && IsMovingOnGround())
	{
		return 0.f;
	}
	return Super::GetMaxAcceleration() * (MovementMode == MOVE_Falling && Now() < AirControlBackAt ? 0.12f : 1.f);
}

float UBLMovementComponent::GetMaxBrakingDeceleration() const
{
	if (!bSliding || !IsMovingOnGround()) { return Super::GetMaxBrakingDeceleration(); }
	return FMath::Lerp(SlideBraking, SlideBrakingLate, FMath::Clamp((SlideTime - SlideBrakingFrom) / FMath::Max(0.01f, SlideBrakingFull - SlideBrakingFrom), 0.f, 1.f));
}

bool UBLMovementComponent::TraceWorld(const FVector& From, const FVector& To, FHitResult& OutHit) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLMoveTrace), false, CharacterOwner);
	return GetWorld()->LineTraceSingleByObjectType(OutHit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
}

// ---------------------------------------------------------------- state changes

void UBLMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	if (CharacterOwner)
	{
		if (IsDashing())
		{
			FHitResult Wall;
			const bool bLeft = FVector::Dist2D(UpdatedComponent->GetComponentLocation(), DashFrom) > 130.0;
			if (!IsMovingOnGround() || Now() > DashUntil) { DashUntil = -10.0; }
			else if (bLeft && FindCover(Wall)) { DashUntil = -10.0; TakeCover(); }
			else
			{
				const double Fast = FMath::Max(static_cast<double>(DashSpeed), Velocity.Size2D());
				Velocity = FVector(DashWay.X * Fast, DashWay.Y * Fast, Velocity.Z);
				Acceleration = DashWay * GetMaxAcceleration();
			}
		}
		if (bCover) { StepCover(DeltaSeconds); }
		else if (Now() >= CoverLookAt)
		{
			CoverLookAt = Now() + 0.15;
			FHitResult Wall;
			bCoverNear = IsMovingOnGround() && !bSliding && Velocity.Size2D() < 700.0 && FindCover(Wall);
		}

		// Landing: remember how fast he came in, before the floor takes any of it.
		const bool bGround = IsMovingOnGround();
		if (bGround && bWasInAir)
		{
			LandedAt = Now();
			bHopped = false;
			WallChain = 0;
			bWantsToCrouch = bSlideHeld;
		}
		else if (!bGround) { AirSpeed = static_cast<float>(Velocity.Size2D()); }
		bWasInAir = !bGround;
		if (bGround && !bSliding && Now() - LandedAt < HopGrace && (bJumpHeld || Now() < JumpBufferedUntil)) { Hop(false); }
		else if (MovementMode == MOVE_Falling) { Lurch(); AirStrafe(DeltaSeconds); }
		if (bGround && !bSliding && Now() - LandedAt > 0.4) { HopChain = 0; }
		LastWish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D();

		if (bSliding)
		{
			SlideTime += DeltaSeconds;
			if (!IsMovingOnGround() || !bSlideHeld || Velocity.Size2D() < SlideEndSpeed)
			{
				StopSlide();
			}
			else if (CurrentFloor.IsWalkableFloor())
			{
				// Gravity along the slope: faster downhill, slower uphill.
				const FVector N = CurrentFloor.HitResult.ImpactNormal;
				const FVector Downhill = FVector::VectorPlaneProject(FVector::DownVector, N);
				Velocity += FVector(Downhill.X, Downhill.Y, 0.0) * SlideSlopeForce * DeltaSeconds;
				SteerSlide(DeltaSeconds);
			}
		}
		else if (bSlideHeld && !bHopped && !bCover && !IsDashing() && IsMovingOnGround())
		{
			TryStartSlide(); // also catches landing with the slide key held
		}

		if (MovementMode == MOVE_Falling && !(Velocity.Z < 300.0 && TryStartMantle())) // grabs a ledge by itself in the air
		{
			TryStartWallRun();
		}
	}
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);
}

void UBLMovementComponent::SetSlideHeld(bool bOn)
{
	bSlideHeld = bOn;
	bWantsToCrouch = bOn || (bCover && bCoverLow);
	if (bOn && IsOnEdge()) { bDrop = true; }
	if (bOn && IsHanging()) { bLetGo = true; }
}

void UBLMovementComponent::TryStartSlide()
{
	const float Speed = FMath::Max(static_cast<float>(Velocity.Size2D()), KeptSpeed());
	if (Speed < SlideMinStartSpeed)
	{
		return;
	}
	bSliding = true;
	bWantsToCrouch = true;
	GroundFriction = 0.f;
	SlideTime = 0.f;
	float NewSpeed = Speed;

	// The boost has a cooldown so tapping the key is not faster than sprinting.
	if (Now() >= NextSlideBoostTime && Speed < HopMaxSpeed)
	{
		NewSpeed = FMath::Min(HopMaxSpeed, FMath::Max(SlideBoostSpeed, Speed + 80.f));
		NextSlideBoostTime = Now() + SlideBoostCooldown;
	}
	const FVector Dir = Velocity.GetSafeNormal2D();
	Velocity = FVector(Dir.X * NewSpeed, Dir.Y * NewSpeed, Velocity.Z);
}

/** Turns the slide towards the keys without costing speed. */
void UBLMovementComponent::SteerSlide(float DeltaSeconds)
{
	const FVector Wish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D();
	if (Wish.IsNearlyZero() || Velocity.Size2D() < 1.0) { return; }
	const float From = static_cast<float>(Velocity.Rotation().Yaw);
	const float Off = FMath::FindDeltaAngleDegrees(From, static_cast<float>(Wish.Rotation().Yaw));
	if (FMath::Abs(Off) > 115.f) { return; } // pulling back does not turn him round
	const float Step = SlideSteering * DeltaSeconds;
	const FVector Way = FRotator(0.0, From + FMath::Clamp(Off, -Step, Step), 0.0).Vector();
	const double Speed = Velocity.Size2D();
	Velocity = FVector(Way.X * Speed, Way.Y * Speed, Velocity.Z);
}

/** Only a strafe key held: a little speed can always be added sideways, so an arc that turns with it goes faster and faster. */
void UBLMovementComponent::AirStrafe(float DeltaSeconds)
{
	const FVector Wish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D();
	const double Speed = Velocity.Size2D();
	if (FMath::Abs(FVector::DotProduct(Wish, UpdatedComponent->GetRightVector())) < 0.9 || Speed < 700.0 || Speed >= AirTopSpeed) { return; }
	const double Add = AirCap - FVector::DotProduct(Velocity, Wish);
	if (Add > 0.0) { Velocity += Wish * FMath::Min(Add, static_cast<double>(AirPull * DeltaSeconds)); }
}

/** A new direction pressed right after a jump swings the flight towards it. */
void UBLMovementComponent::Lurch()
{
	const FVector Wish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D();
	const double Since = Now() - LastJumpAt;
	if (Since > LurchTime || Wish.IsNearlyZero() || Velocity.Size2D() < 400.0 || FVector::DotProduct(Wish, LastWish) > 0.85) { return; }
	const float From = static_cast<float>(Velocity.Rotation().Yaw);
	const float Off = FMath::Clamp(FMath::FindDeltaAngleDegrees(From, static_cast<float>(Wish.Rotation().Yaw)), -LurchTurn, LurchTurn) * static_cast<float>(1.0 - Since / LurchTime);
	const FVector Way = FRotator(0.0, From + Off, 0.0).Vector();
	const double Speed = Velocity.Size2D() * 0.98;
	Velocity = FVector(Way.X * Speed, Way.Y * Speed, Velocity.Z);
}

bool UBLMovementComponent::IsOnWallOrLate() const
{
	return IsWallRunning() || IsHanging() || (MovementMode == MOVE_Falling && Now() < WallLateUntil);
}

/** Off the wall, half along it and half where he looks, a little faster every time. */
void UBLMovementComponent::KickOff()
{
	const FVector Along = FVector::VectorPlaneProject(Velocity, WallNormal).GetSafeNormal2D();
	const FVector Eyes = UpdatedComponent->GetForwardVector();
	const FVector Free = (Eyes + WallNormal * FMath::Max(0.0, -FVector::DotProduct(Eyes, WallNormal))).GetSafeNormal2D();
	const FVector Way = (Along + Free).GetSafeNormal2D();
	const double Now2D = Velocity.Size2D();
	const double Speed = FMath::Max(Now2D, FMath::Min(static_cast<double>(HopMaxSpeed), Now2D + WallJumpGain));
	Velocity = Way * Speed + WallNormal * WallJumpAway + FVector::UpVector * WallJumpUp;
	LastWallNormal = WallNormal;
	WallRunAllowedAt = Now() + 0.12;
	AirControlBackAt = Now() + 0.5;
	SameWallAllowedAt = Now() + 0.5;
	WallLateUntil = -10.0;
	LastJumpAt = Now();
	++WallChain;
	SetMovementMode(MOVE_Falling);
}

float UBLMovementComponent::KeptSpeed() const
{
	return Now() - LandedAt < HopGrace ? AirSpeed : 0.f;
}

/** About to land: a press now is meant for the hop, not for the double jump. */
bool UBLMovementComponent::FloorSoon() const
{
	if (MovementMode != MOVE_Falling || Velocity.Z > -200.0) { return false; }
	const FVector Feet = UpdatedComponent->GetComponentLocation() - FVector::UpVector * (CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 10.0);
	FHitResult Floor;
	return TraceWorld(Feet, Feet + FVector::UpVector * (Velocity.Z * HopGrace * 0.8 - 10.0), Floor);
}

void UBLMovementComponent::Hop(bool bGain)
{
	float Speed = FMath::Max(static_cast<float>(Velocity.Size2D()), KeptSpeed());
	if (bGain && Speed < HopMaxSpeed) { Speed = FMath::Min(HopMaxSpeed, Speed + HopSpeedGain); }
	const FVector Dir = Velocity.GetSafeNormal2D();
	if (bSliding) { StopSlide(); }
	bWantsToCrouch = false;
	bHopped = true;
	bGainHop = bGain;
	++Hops;
	if (bGain) { ++HopChain; }
	LastJumpAt = Now();
	JumpBufferedUntil = LandedAt = -10.0;
	Velocity = FVector(Dir.X * Speed, Dir.Y * Speed, 0.0);
	CharacterOwner->LaunchCharacter(FVector(0.0, 0.0, HopUp), false, true);
}

void UBLMovementComponent::StopSlide()
{
	bSliding = false;
	GroundFriction = DefaultGroundFriction;
	bWantsToCrouch = bSlideHeld;
}

bool UBLMovementComponent::HandleJump()
{
	if (bCover) // over it when he pushes into it, else out of it at a run
	{
		const FVector Wish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D();
		const bool bInto = FVector::DotProduct(Wish, CoverNormal) < -0.5;
		LeaveCover();
		if (!Wish.IsNearlyZero() && !bInto)
		{
			Velocity = Wish * FMath::Max(static_cast<double>(KickOutSpeed), Velocity.Size2D());
			Hop(false);
			return true;
		}
	}
	if (IsHanging())
	{
		const FVector Eyes = UpdatedComponent->GetForwardVector(), Along = FVector::VectorPlaneProject(Eyes, WallNormal).GetSafeNormal2D();
		Velocity = (Along.IsNearlyZero() ? WallNormal : Along) * HangSpeed; // all he came with goes into the kick
		CharacterOwner->JumpCurrentCount = 1;
		KickOff();
		return true;
	}
	if (IsMantling())
	{
		bLaunchNext = true; // already on the way up: this press is for the launch
		return true;
	}
	if (IsOnEdge())
	{
		return true;
	}
	if (IsOnWallOrLate())
	{
		KickOff();
		return true;
	}
	if (IsGrappling())
	{
		StopGrapple();
		return true;
	}
	if (Now() < LaunchUntil && HoldsForward() && !bSliding)
	{
		LedgeLaunch();
		return true;
	}
	if (!bSliding && TryStartMantle())
	{
		return true; // jump next to an obstacle: climb or vault it
	}
	if (bSliding)
	{
		Hop(SlideTime >= HopSlideTime);
		return true;
	}
	if (IsMovingOnGround() && Now() - LandedAt < HopGrace)
	{
		Hop(false);
		return true;
	}
	if (FloorSoon())
	{
		JumpBufferedUntil = Now() + HopGrace; // hops as soon as he touches down
		return true;
	}
	LastJumpAt = Now();
	return false; // the normal jump handles it
}

// ---------------------------------------------------------------- custom physics

void UBLMovementComponent::PhysCustom(float DeltaTime, int32 Iterations)
{
	switch (CustomMovementMode)
	{
	case EBLMove::WallRun:
		PhysWallRun(DeltaTime, Iterations);
		break;
	case EBLMove::Grapple:
		PhysGrapple(DeltaTime, Iterations);
		break;
	case EBLMove::Mantle:
		PhysMantle(DeltaTime, Iterations);
		break;
	case EBLMove::Peek:
		PhysPeek(DeltaTime, Iterations);
		break;
	case EBLMove::Hang:
		PhysHang(DeltaTime, Iterations);
		break;
	default:
		Super::PhysCustom(DeltaTime, Iterations);
		break;
	}
}

void UBLMovementComponent::MoveAndSlide(const FVector& Delta, FHitResult& OutHit)
{
	SafeMoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), true, OutHit);
	if (OutHit.IsValidBlockingHit())
	{
		const FHitResult First = OutHit;
		HandleImpact(First, 0.f, Delta);
		SlideAlongSurface(Delta, 1.f - First.Time, First.Normal, OutHit, true);
		OutHit = First;
	}
}

void UBLMovementComponent::LeaveToFalling(float RemainingTime, int32 Iterations)
{
	SetMovementMode(MOVE_Falling);
	StartNewPhysics(RemainingTime, Iterations);
}

void UBLMovementComponent::TryStartWallRun()
{
	if (Now() < WallRunAllowedAt || (bSlideHeld && !bHopped) || Velocity.Size2D() < WallRunMinSpeed)
	{
		return;
	}
	const FVector Start = UpdatedComponent->GetComponentLocation();
	const float HalfHeight = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	FHitResult Ground;
	if (TraceWorld(Start, Start - FVector::UpVector * (HalfHeight + WallRunMinHeight), Ground))
	{
		return; // too close to the floor
	}

	const FVector Right = UpdatedComponent->GetRightVector(), Forward = UpdatedComponent->GetForwardVector();
	const FVector Wish = Acceleration.GetSafeNormal2D();
	for (const FVector& Way : { Right, -Right, (Right + Forward).GetSafeNormal(), (Forward - Right).GetSafeNormal() })
	{
		FHitResult Hit;
		if (!TraceWorld(Start, Start + Way * WallReach, Hit) || FMath::Abs(Hit.ImpactNormal.Z) > 0.2)
		{
			continue;
		}
		const FVector Normal = Hit.ImpactNormal.GetSafeNormal2D();
		if (FVector::DotProduct(Normal, LastWallNormal) > 0.95 && Now() < SameWallAllowedAt)
		{
			continue;
		}
		// He has to push forward or into the wall, and must not be moving away from it.
		const bool bPush = FVector::DotProduct(Wish, Forward) > 0.3 || FVector::DotProduct(Wish, Normal) < -0.3;
		const FVector Along = FVector::VectorPlaneProject(Velocity, Normal);
		if (!bPush || Along.Size2D() < WallRunMinSpeed || FVector::DotProduct(Velocity, Normal) > 200.0)
		{
			continue;
		}
		FHitResult High;
		const FVector Chest = Start + FVector::UpVector * 58.0;
		if (!TraceWorld(Chest, Chest - Normal * (WallReach + 25.f), High))
		{
			continue; // too low to run along
		}
		const FVector Go = Along.GetSafeNormal2D() * FMath::Max(Along.Size2D(), Velocity.Size2D() * 0.94);
		WallNormal = Normal;
		WallSide = FVector::DotProduct(Normal, Right) < 0.0 ? 1.f : -1.f;
		WallRunTime = 0.f;
		Velocity = FVector(Go.X, Go.Y, FMath::Clamp(Velocity.Z, -40.0, 300.0));
		SetMovementMode(MOVE_Custom, EBLMove::WallRun);
		return;
	}
}

void UBLMovementComponent::PhysWallRun(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	WallRunTime += DeltaTime;

	const FVector Start = UpdatedComponent->GetComponentLocation();
	FHitResult Wall;
	const bool bWall = TraceWorld(Start, Start - WallNormal * (WallReach + 15.f), Wall) && FMath::Abs(Wall.ImpactNormal.Z) <= 0.2;
	const FVector Wish = Acceleration.GetSafeNormal2D();
	const bool bHolds = FVector::DotProduct(Wish, UpdatedComponent->GetForwardVector()) > 0.1 || FVector::DotProduct(Wish, WallNormal) < -0.3;

	if (!bWall || !bHolds || (bSlideHeld && !bHopped) || WallRunTime > WallRunMaxTime || Velocity.Size2D() < WallRunMinSpeed * 0.7f)
	{
		LastWallNormal = WallNormal;
		WallRunAllowedAt = Now() + 0.2;
		SameWallAllowedAt = Now() + 0.5;
		WallLateUntil = Now() + WallLateTime;
		LeaveToFalling(DeltaTime, Iterations);
		return;
	}
	WallNormal = Wall.ImpactNormal.GetSafeNormal2D();

	FVector Along = FVector::CrossProduct(WallNormal, FVector::UpVector).GetSafeNormal();
	if (FVector::DotProduct(Along, Velocity) < 0.0)
	{
		Along = -Along;
	}
	// Never slow down a player who arrives fast; bring a slow one up to speed.
	const float Current = Velocity.Size2D();
	const float Speed = Current > WallRunSpeed ? FMath::Max(WallRunSpeed, Current - 50.f * DeltaTime) : FMath::Min(WallRunSpeed, Current + WallRunPull * DeltaTime);
	const float Late = WallRunTime - WallRunLevelTime;
	const double Fall = Late < 0.f ? FMath::FInterpTo(static_cast<float>(Velocity.Z), 70.f, DeltaTime, 5.f) : Velocity.Z - (WallRunGravity + 320.f * Late) * DeltaTime;
	Velocity = Along * Speed + FVector::UpVector * Fall;

	// Keep a constant gap to the wall.
	const double Gap = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius() + 8.0;
	const FVector Stick = WallNormal * FMath::Clamp((Gap - Wall.Distance) * 8.0, -250.0, 250.0);

	FHitResult Hit;
	MoveAndSlide((Velocity + Stick) * DeltaTime, Hit);
	if (Hit.IsValidBlockingHit() && IsWalkable(Hit))
	{
		LeaveToFalling(0.f, Iterations);
	}
}

bool UBLMovementComponent::StartGrapple(const FHitResult& Hook)
{
	if (GetHooks() == 0 || IsGrappling() || IsMantling())
	{
		return false;
	}
	LeaveCover();
	for (int32 Each = NumHooks - 1; Each >= 0; --Each) { if (Now() >= HookBackAt[Each]) { HookOut = Each; } }
	// The ground close by, from a standstill or after a double jump: a frame grapple.
	const double Feet = UpdatedComponent->GetComponentLocation().Z - CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const bool bReady = IsMovingOnGround() ? Velocity.Size2D() < FrameStillSpeed : MovementMode == MOVE_Falling && CharacterOwner->JumpCurrentCount >= CharacterOwner->JumpMaxCount;
	bFrame = bReady && Hook.ImpactNormal.Z > 0.7 && Hook.Distance < FrameRange && Hook.ImpactPoint.Z < Feet + 50.0;
	if (bSliding)
	{
		StopSlide();
	}
	GrapplePoint = Hook.ImpactPoint;
	GrappleTime = 0.f;
	if (IsMovingOnGround())
	{
		Velocity.Z = bFrame ? FrameUp : 350.0; // leave the floor cleanly
	}
	SetMovementMode(MOVE_Custom, EBLMove::Grapple);
	return true;
}

void UBLMovementComponent::StopGrapple()
{
	if (IsFrameGrappling())
	{
		bFrame = false;
		++Snaps;
		HookBackAt[HookOut] = Now() + FrameCooldown;
		CharacterOwner->JumpCurrentCount = 1; // one jump left in the air
		SetMovementMode(MOVE_Falling); // keeps all of the speed: the hop at the touchdown is his
	}
	else if (IsGrappling())
	{
		HookBackAt[HookOut] = Now() + GrappleCooldown;
		Velocity.Z = FMath::Max(Velocity.Z, 0.0) + 220.0; // a small lift, so letting go feels good
		SetMovementMode(MOVE_Falling);
	}
}

void UBLMovementComponent::PhysGrapple(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	GrappleTime += DeltaTime;
	const FVector To = GrapplePoint - UpdatedComponent->GetComponentLocation();
	if (To.Size() < 170.0 || GrappleTime > (bFrame ? FrameTime : GrappleMaxTime) || (bFrame && To.Size2D() < 150.0))
	{
		StopGrapple();
		StartNewPhysics(DeltaTime, Iterations);
		return;
	}
	if (bFrame)
	{
		// Bends the flight towards the hook and adds speed, up to what air strafing can reach.
		const FVector Along = To.GetSafeNormal2D();
		const double Had = Velocity.Size2D(), Fast = FMath::Max(Had, FMath::Min(static_cast<double>(AirTopSpeed), Had + FramePull * DeltaTime));
		FVector Way = FMath::VInterpTo(FVector(Velocity.X, Velocity.Y, 0.0), Along * Had, DeltaTime, FrameTurn).GetSafeNormal2D();
		if (Way.IsNearlyZero()) { Way = Along; }
		Velocity = FVector(Way.X * Fast, Way.Y * Fast, FMath::FInterpTo(static_cast<float>(Velocity.Z), -60.f, DeltaTime, 10.f));
		FHitResult Bump;
		MoveAndSlide(Velocity * DeltaTime, Bump);
		if (Bump.IsValidBlockingHit() && !IsWalkable(Bump)) { Velocity = FVector::VectorPlaneProject(Velocity, Bump.Normal); }
		return;
	}
	// Pull toward the hook, let the player steer the swing, keep a little gravity.
	Velocity += (To.GetSafeNormal() * GrapplePull + Acceleration * 0.35 + FVector::UpVector * GetGravityZ() * 0.3) * DeltaTime;
	Velocity = Velocity.GetClampedToMaxSize(GrappleMaxSpeed);

	FHitResult Hit;
	MoveAndSlide(Velocity * DeltaTime, Hit);
	if (Hit.IsValidBlockingHit())
	{
		Velocity = FVector::VectorPlaneProject(Velocity, Hit.Normal);
	}
}

// ---------------------------------------------------------------- mantle and vault

bool UBLMovementComponent::HasRoom(const FVector& CapsuleCenter) const
{
	float Radius = 0.f, HalfHeight = 0.f;
	CharacterOwner->GetClass()->GetDefaultObject<ACharacter>()->GetCapsuleComponent()->GetScaledCapsuleSize(Radius, HalfHeight);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLMantleRoom), false, CharacterOwner);
	return !GetWorld()->OverlapAnyTestByObjectType(CapsuleCenter, FQuat::Identity, FCollisionObjectQueryParams(ECC_WorldStatic),
		FCollisionShape::MakeCapsule(Radius - 2.f, HalfHeight - 2.f), Params);
}

bool UBLMovementComponent::HoldsForward() const
{
	return FVector::DotProduct(Acceleration.GetSafeNormal2D(), UpdatedComponent->GetForwardVector()) > 0.5;
}

bool UBLMovementComponent::TryStartMantle()
{
	const FVector Forward = UpdatedComponent->GetForwardVector();
	if ((bSlideHeld && !bHopped) || !HoldsForward() || Now() < EdgeAllowedAt)
	{
		return false; // only while pushing forward
	}
	const UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Center = UpdatedComponent->GetComponentLocation();
	const FVector Feet = Center - FVector::UpVector * Capsule->GetScaledCapsuleHalfHeight();
	const float StandHalf = CharacterOwner->GetClass()->GetDefaultObject<ACharacter>()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	// 1. An obstacle ahead, looked for at shin, waist and head height.
	FHitResult Face;
	bool bFace = false;
	const bool bAir = MovementMode == MOVE_Falling;
	const double Lowest = bAir ? 6.0 : MantleMinHeight; // in the air even a small lip counts, or he sticks to it
	for (const double Z : { 5.0, 45.0, 95.0, 150.0 })
	{
		if (Z < 45.0 && !bAir) { continue; }
		const FVector From = Feet + FVector::UpVector * Z;
		if (TraceWorld(From, From + Forward * (Radius + MantleReach), Face) && FMath::Abs(Face.ImpactNormal.Z) < 0.3)
		{
			bFace = true;
			break;
		}
	}
	if (!bFace)
	{
		return false;
	}
	const FVector Into = -Face.ImpactNormal.GetSafeNormal2D();
	if (FVector::DotProduct(Into, Forward) < 0.65)
	{
		return false; // passing by, not facing it
	}

	// 2. Its top edge, close enough to reach.
	const FVector Edge = FVector(Face.ImpactPoint.X, Face.ImpactPoint.Y, Feet.Z);
	const FVector Probe = Edge + Into * 12.0;
	FHitResult Top;
	if (!TraceWorld(Probe + FVector::UpVector * (MantleMaxHeight + 5.0), Probe + FVector::UpVector * Lowest, Top)
		|| Top.bStartPenetrating || !IsWalkable(Top))
	{
		return false;
	}
	// Nothing over his own head on the way up, or he would come through a thin floor.
	FHitResult Lid;
	if (Center.Z < Top.ImpactPoint.Z + 20.0 && TraceWorld(Center, FVector(Center.X, Center.Y, Top.ImpactPoint.Z + 20.0), Lid))
	{
		return false;
	}
	const double Height = Top.ImpactPoint.Z - Feet.Z;
	const double Speed = Velocity.Size2D();

	// 3. Vault when it is low and thin with space behind it, otherwise climb on top.
	bool bVault = false;
	if (Height <= VaultMaxHeight && Speed > 300.0)
	{
		const FVector Behind = Edge + Into * (VaultMaxDepth + Radius);
		FHitResult Block;
		const FVector High = Behind + FVector::UpVector * (Height + 30.0);
		// Nothing as high as the obstacle where he would come down.
		if (!TraceWorld(High, Behind + FVector::UpVector * (Height - 25.0), Block))
		{
			MantleTo = Behind + FVector::UpVector * (Height * 0.55 + StandHalf);
			bVault = HasRoom(MantleTo);
		}
	}
	if (!bVault)
	{
		MantleTo = FVector(Probe.X, Probe.Y, Top.ImpactPoint.Z + StandHalf + 4.0) + Into * (Radius + 4.0);
		if (!HasRoom(MantleTo))
		{
			return false;
		}
	}

	MantleFrom = Center;
	MantleOver = FVector(Edge.X, Edge.Y, FMath::Max(Center.Z, Top.ImpactPoint.Z + StandHalf + 14.0)) - Into * (bVault ? -30.0 : Radius);
	MantleTime = 0.f;
	MantleDuration = bVault ? 0.30f : 0.24f + 0.10f * static_cast<float>(Height / 100.0);
	// A vault keeps the speed. A climb gives a short push forward.
	MantleExitVelocity = Into * (bVault ? FMath::Max(Speed, 600.0) : 320.0);
	MantleSpeed = static_cast<float>(Speed);
	bLaunchNext = false;

	// 4. Jump still held at a wall too high to see over: up to the edge first, for a look.
	EdgeInto = Into;
	EdgeTop = Top.ImpactPoint.Z;
	EdgeHang = FVector(Edge.X, Edge.Y, EdgeTop + PeekEyesOver - PeekEyeHeight) - Into * (Radius + 3.0);
	FHitResult Under;
	const FVector Low = Feet + FVector::UpVector * 10.0;
	if (bJumpHeld && TraceWorld(Low, Low - FVector::UpVector * 900.0, Under) && EdgeTop - Under.ImpactPoint.Z >= PeekMinWall && HasRoom(EdgeHang))
	{
		bAtEdge = bDrop = false;
		Velocity = FVector::ZeroVector;
		SetMovementMode(MOVE_Custom, EBLMove::Peek);
		return true;
	}
	SetMovementMode(MOVE_Custom, EBLMove::Mantle);
	return true;
}

/** Lets go of the edge and falls a little away from it. */
void UBLMovementComponent::DropFromEdge()
{
	EdgeAllowedAt = Now() + PeekAgain;
	Velocity = EdgeInto * -120.0;
	SetMovementMode(MOVE_Falling);
}

/** From the edge on over the top. */
void UBLMovementComponent::ClimbOver()
{
	if (!HasRoom(MantleTo))
	{
		DropFromEdge();
		return;
	}
	MantleFrom = UpdatedComponent->GetComponentLocation();
	MantleTime = 0.f;
	bLaunchNext = false;
	SetMovementMode(MOVE_Custom, EBLMove::Mantle);
}

/** Off the top of a climb, fast and flat, where he looks. */
void UBLMovementComponent::LedgeLaunch()
{
	const FVector Eyes = UpdatedComponent->GetForwardVector();
	const FVector Way = FVector::DotProduct(Eyes, EdgeInto) > 0.2 ? Eyes.GetSafeNormal2D() : EdgeInto;
	const float Speed = FMath::Max(LaunchSpeed, FMath::Min(HopMaxSpeed, MantleSpeed + LaunchGain));
	Velocity = Way * Speed + FVector::UpVector * LaunchUp;
	LaunchUntil = -10.0;
	LastJumpAt = Now();
	AirControlBackAt = Now() + 0.4;
	bHopped = true;
	bLaunchNext = false;
	bWantsToCrouch = false;
	++Launches;
	CharacterOwner->JumpCurrentCount = 1; // the double jump is still his
	SetMovementMode(MOVE_Falling);
}

void UBLMovementComponent::PhysPeek(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	Velocity = FVector::ZeroVector;
	const bool bForward = HoldsForward();
	if (bDrop || (bAtEdge && !bForward))
	{
		DropFromEdge();
		return;
	}
	if (!bJumpHeld || !bForward)
	{
		ClimbOver();
		return;
	}

	const FVector Place = UpdatedComponent->GetComponentLocation();
	if (!bAtEdge)
	{
		const FVector Next = FMath::VInterpConstantTo(Place, EdgeHang, DeltaTime, PeekRise);
		MoveUpdatedComponent(Next - Place, UpdatedComponent->GetComponentQuat(), false); // the end point was checked
		bAtEdge = Next.Equals(EdgeHang, 0.5);
		return;
	}

	// Hand over hand, as long as the edge goes on and nothing is in the way.
	const FVector Along = FVector::CrossProduct(FVector::UpVector, EdgeInto).GetSafeNormal();
	const double Side = FVector::DotProduct(Acceleration.GetSafeNormal2D(), UpdatedComponent->GetRightVector());
	if (FMath::Abs(Side) < 0.3) { return; }
	const FVector Way = Along * (FVector::DotProduct(UpdatedComponent->GetRightVector(), Along) * Side > 0.0 ? 1.0 : -1.0);
	const FVector Step = Way * (PeekSideSpeed * DeltaTime);
	const FVector Next = EdgeHang + Step;
	const double Radius = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius();
	const FVector Hands = Next + EdgeInto * (Radius + 20.0) + Way * 30.0;
	FHitResult Edge;
	if (TraceWorld(FVector(Hands.X, Hands.Y, EdgeTop + 30.0), FVector(Hands.X, Hands.Y, EdgeTop - 30.0), Edge)
		&& FMath::Abs(Edge.ImpactPoint.Z - EdgeTop) < 5.0 && HasRoom(Next))
	{
		MoveUpdatedComponent(Next - Place, UpdatedComponent->GetComponentQuat(), false);
		Velocity = Step / DeltaTime;
		EdgeHang = Next;
		MantleTo += Step;
		MantleOver += Step;
	}
}

void UBLMovementComponent::PhysMantle(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME)
	{
		return;
	}
	MantleTime += DeltaTime;
	const double T = FMath::Clamp(static_cast<double>(MantleTime / MantleDuration), 0.0, 1.0);
	// A curve that starts at the player, bends over the edge and ends on the far point.
	const FVector Place = FMath::Lerp(FMath::Lerp(MantleFrom, MantleOver, T), FMath::Lerp(MantleOver, MantleTo, T), T);
	const FVector Delta = Place - UpdatedComponent->GetComponentLocation();
	MoveUpdatedComponent(Delta, UpdatedComponent->GetComponentQuat(), false); // the end point was checked, so no sweep
	Velocity = Delta / DeltaTime;
	if (T >= 1.0)
	{
		Velocity = MantleExitVelocity;
		LaunchUntil = Now() + LaunchLate;
		if (bLaunchNext && HoldsForward()) { LedgeLaunch(); }
		else { SetMovementMode(MOVE_Falling); }
	}
}

// ---------------------------------------------------------------- cover

bool UBLMovementComponent::FindCover(FHitResult& OutWall) const
{
	const FVector Eyes = UpdatedComponent->GetForwardVector(), Right = UpdatedComponent->GetRightVector();
	const FVector Feet = UpdatedComponent->GetComponentLocation() - FVector::UpVector * CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Low = Feet + FVector::UpVector * 45.0;
	double Best = TNumericLimits<double>::Max();
	for (const FVector& Way : { Eyes, (Eyes + Right).GetSafeNormal(), (Eyes - Right).GetSafeNormal(), Right, -Right, -Eyes })
	{
		FHitResult Wall, High;
		if (!TraceWorld(Low, Low + Way * CoverReach, Wall) || Wall.bStartPenetrating || FMath::Abs(Wall.ImpactNormal.Z) > 0.2) { continue; }
		const FVector Into = -Wall.ImpactNormal.GetSafeNormal2D(), From = Feet + FVector::UpVector * CoverLeast;
		if (!TraceWorld(From, From + Into * (CoverReach + 20.0), High)) { continue; }
		const double Far = Wall.Distance * (1.35 - 0.35 * FVector::DotProduct(Way, Eyes)); // rather the one he looks at
		if (Far < Best) { Best = Far; OutWall = Wall; }
	}
	return Best < 1.0e6;
}

bool UBLMovementComponent::TakeCover()
{
	FHitResult Wall;
	if (bCover) { return false; }
	if (!IsMovingOnGround()) { return Hang(); }
	if (!FindCover(Wall)) { return DashToCover(); }
	if (bSliding) { StopSlide(); }
	bCover = true;
	CoverNormal = Wall.ImpactNormal.GetSafeNormal2D();
	CoverAway = 0.f;
	bCoverLow = false;
	Velocity = FVector::VectorPlaneProject(Velocity, CoverNormal).GetClampedToMaxSize2D(CoverSpeed);
	return true;
}

void UBLMovementComponent::LeaveCover()
{
	if (!bCover) { return; }
	bCover = bCoverLow = false;
	CoverLookAt = Now() + 0.3;
	bWantsToCrouch = bSlideHeld;
}

int32 UBLMovementComponent::GetCoverEnd(const FVector& Wish) const
{
	if (!bCover || (!bCoverEnds[0] && !bCoverEnds[1])) { return 0; }
	if (bCoverEnds[0] && bCoverEnds[1]) { return FVector::DotProduct(Wish, GetCoverRight()) < 0.0 ? -1 : 1; }
	return bCoverEnds[1] ? 1 : -1;
}

void UBLMovementComponent::StepCover(float DeltaSeconds)
{
	const UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	const double Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Center = UpdatedComponent->GetComponentLocation(), Feet = Center - FVector::UpVector * Capsule->GetScaledCapsuleHalfHeight();
	const FVector Low = Feet + FVector::UpVector * 45.0;
	FHitResult Wall;
	if (!IsMovingOnGround() || !TraceWorld(Low, Low - CoverNormal * (CoverReach + 25.0), Wall) || FMath::Abs(Wall.ImpactNormal.Z) > 0.25) { LeaveCover(); return; }
	CoverNormal = FMath::VInterpTo(CoverNormal, Wall.ImpactNormal.GetSafeNormal2D(), DeltaSeconds, 14.f).GetSafeNormal2D();

	// Walking away from it lets go
	const FVector Wish = Acceleration.GetSafeNormal2D();
	CoverAway = FVector::DotProduct(Wish, CoverNormal) > 0.75 ? CoverAway + DeltaSeconds : 0.f;
	if (CoverAway > CoverLetGo) { LeaveCover(); return; }

	// How high is it here?
	FHitResult Hit;
	const FVector Tall = Feet + FVector::UpVector * CoverTall;
	bCoverLow = !TraceWorld(Tall, Tall - CoverNormal * (Wall.Distance + 25.0), Hit);
	CoverTop = Feet.Z + CoverTall;
	if (bCoverLow)
	{
		const FVector Over = Wall.ImpactPoint - CoverNormal * 8.0;
		if (TraceWorld(FVector(Over.X, Over.Y, Feet.Z + CoverTall), FVector(Over.X, Over.Y, Feet.Z + 40.0), Hit) && !Hit.bStartPenetrating) { CoverTop = Hit.ImpactPoint.Z; }
		if (CoverTop < Feet.Z + CoverLeast) { LeaveCover(); return; } // runs out into a kerb
	}
	bWantsToCrouch = bSlideHeld || bCoverLow;

	// Does it go on to both sides? Something across the way is no end, only a stop
	const FVector Right = GetCoverRight();
	for (int32 Side = 0; Side < 2; ++Side)
	{
		const FVector Next = Low + Right * ((Side ? 1.0 : -1.0) * (Radius * 0.5 + CoverEnd));
		bCoverEnds[Side] = !TraceWorld(Low, Next, Hit) && !TraceWorld(Next, Next - CoverNormal * (Wall.Distance + 30.0), Hit);
	}

	// Keys and speed only along the wall, and not past its end
	double Push = FVector::DotProduct(Acceleration, Right), Going = FVector::DotProduct(Velocity, Right);
	if (FMath::Abs(FVector::DotProduct(Wish, Right)) < 0.3) { Push = 0.0; } // into the wall is not along it
	const auto Stops = [this](double Way) { return (Way > 0.0 && bCoverEnds[1]) || (Way < 0.0 && bCoverEnds[0]); };
	if (Stops(Push)) { Push = 0.0; }
	if (Stops(Going)) { Going = 0.0; }
	Acceleration = Right * Push;
	Velocity = Right * Going + FVector::UpVector * Velocity.Z;

	const double Off = Wall.Distance * FMath::Max(0.3, FVector::DotProduct(CoverNormal, Wall.ImpactNormal)) - Radius - CoverGap;
	if (FMath::Abs(Off) > 0.3)
	{
		SafeMoveUpdatedComponent(-CoverNormal * (Off * FMath::Min(1.0, DeltaSeconds * 11.0)), UpdatedComponent->GetComponentQuat(), true, Hit);
	}
}

bool UBLMovementComponent::DashToCover()
{
	if (!IsMovingOnGround() || IsDashing()) { return false; }
	const FVector Wish = CharacterOwner->GetLastMovementInputVector().GetSafeNormal2D(), Ahead = Wish.IsNearlyZero() ? UpdatedComponent->GetForwardVector().GetSafeNormal2D() : Wish;
	const FVector Feet = UpdatedComponent->GetComponentLocation() - FVector::UpVector * CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(), Low = Feet + FVector::UpVector * 45.0;
	for (const double Turn : { 0.0, 10.0, -10.0, 20.0, -20.0, 30.0, -30.0 })
	{
		const FVector Way = FRotator(0.0, Turn, 0.0).RotateVector(Ahead);
		FHitResult Wall, High;
		if (!TraceWorld(Low, Low + Way * DashReach, Wall) || Wall.bStartPenetrating || Wall.Distance < 90.f || FMath::Abs(Wall.ImpactNormal.Z) > 0.2) { continue; }
		const FVector Over(Wall.ImpactPoint.X, Wall.ImpactPoint.Y, Feet.Z + CoverLeast);
		if (!TraceWorld(Over - Way * 20.0, Over + Way * 25.0, High)) { continue; }
		if (bSliding) { StopSlide(); }
		DashWay = Way;
		DashFrom = UpdatedComponent->GetComponentLocation();
		DashUntil = Now() + DashTime;
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- wall hang

bool UBLMovementComponent::Hang()
{
	if (IsHanging() || IsMantling() || IsOnEdge() || IsMovingOnGround()) { return false; }
	const FVector Here = UpdatedComponent->GetComponentLocation(), Eyes = UpdatedComponent->GetForwardVector(), Right = UpdatedComponent->GetRightVector();
	FHitResult Wall;
	bool bFound = false;
	if (IsWallRunning()) { bFound = TraceWorld(Here, Here - WallNormal * (WallReach + 20.f), Wall); }
	for (const FVector& Way : { Right, -Right, Eyes, (Eyes + Right).GetSafeNormal(), (Eyes - Right).GetSafeNormal(), -Eyes })
	{
		if (bFound) { break; }
		bFound = TraceWorld(Here, Here + Way * (WallReach + 10.f), Wall) && FMath::Abs(Wall.ImpactNormal.Z) <= 0.2;
	}
	FHitResult High;
	if (!bFound || Wall.bStartPenetrating || !TraceWorld(Here + FVector::UpVector * 75.0, Here + FVector::UpVector * 75.0 - Wall.ImpactNormal * (WallReach + 40.f), High)) { return false; } // nothing to hold on to up there
	if (IsGrappling()) { StopGrapple(); }
	WallNormal = Wall.ImpactNormal.GetSafeNormal2D();
	WallSide = FVector::DotProduct(WallNormal, Right) < 0.0 ? 1.f : -1.f;
	const FVector Along = FVector::VectorPlaneProject(Velocity, WallNormal);
	HangSpeed = FMath::Clamp(static_cast<float>(Velocity.Size2D()), HangLeast, HopMaxSpeed);
	HangTime = 0.f;
	bLetGo = false;
	// He comes to rest a little behind his hand, where he sees it, and the hand goes no further than the wall does
	const FVector Ahead = (Along.SizeSquared2D() > 2500.0 ? Along : FVector::VectorPlaneProject(Eyes, WallNormal)).GetSafeNormal2D(), Up = Here + FVector::UpVector * 75.0;
	const double InFront = 52.0;
	double Far = FMath::Min(Along.Size2D(), 1400.0) / HangStop + InFront;
	FHitResult Hold;
	while (Far > 0.0 && !TraceWorld(Up + Ahead * Far, Up + Ahead * Far - WallNormal * (WallReach + 40.f), Hold)) { Far -= 15.0; }
	HangPoint = (Far > 0.0 ? Hold : High).ImpactPoint - FVector::UpVector * 10.0;
	Velocity = Ahead * (FMath::Max(0.0, Far - InFront) * HangStop) + FVector::UpVector * FMath::Clamp(Velocity.Z, -150.0, 150.0);
	SetMovementMode(MOVE_Custom, EBLMove::Hang);
	return true;
}

void UBLMovementComponent::RunOn()
{
	if (!IsHanging()) { return; }
	const FVector Along = FVector::VectorPlaneProject(UpdatedComponent->GetForwardVector(), WallNormal).GetSafeNormal2D();
	Velocity = Along * HangSpeed + FVector::UpVector * 120.0;
	WallRunTime = WallRunMaxTime * 0.35f; // a shorter run than the first
	SetMovementMode(MOVE_Custom, EBLMove::WallRun);
}

void UBLMovementComponent::PhysHang(float DeltaTime, int32 Iterations)
{
	if (DeltaTime < MIN_TICK_TIME) { return; }
	HangTime += DeltaTime;
	HangSpeed = FMath::Max(HangLeast, HangSpeed - HangLoses * DeltaTime);
	const FVector Here = UpdatedComponent->GetComponentLocation();
	FHitResult Wall;
	if (bLetGo || !TraceWorld(Here, Here - WallNormal * (WallReach + 25.f), Wall))
	{
		LastWallNormal = WallNormal;
		SameWallAllowedAt = WallRunAllowedAt = Now() + 0.4;
		if (!bLetGo) { WallLateUntil = Now() + WallLateTime; }
		CharacterOwner->JumpCurrentCount = 1;
		LeaveToFalling(DeltaTime, Iterations);
		return;
	}
	WallNormal = Wall.ImpactNormal.GetSafeNormal2D();
	const double Keep = FMath::Exp(-HangStop * DeltaTime), Tired = FMath::Clamp((HangTime - HangHold) / 1.5f, 0.f, 1.f);
	Velocity = FVector(Velocity.X * Keep, Velocity.Y * Keep, FMath::Lerp(Velocity.Z * Keep, -static_cast<double>(HangSlip), Tired));
	if (Tired > 0.0) { HangPoint.Z += Velocity.Z * DeltaTime; }
	const double Gap = CharacterOwner->GetCapsuleComponent()->GetScaledCapsuleRadius() + 10.0;
	FHitResult Hit;
	MoveAndSlide(Velocity * DeltaTime + WallNormal * ((Gap - Wall.Distance) * FMath::Min(1.0, DeltaTime * 12.0)), Hit);
	if (Hit.IsValidBlockingHit() && IsWalkable(Hit)) { LeaveToFalling(0.f, Iterations); }
}
