#pragma once

#include "CoreMinimal.h"
#include "BLFootwork.h"
#include "BLMovementComponent.generated.h"

/** Custom movement modes, used with MOVE_Custom. */
namespace EBLMove
{
	constexpr uint8 WallRun = 1;
	constexpr uint8 Grapple = 2;
	constexpr uint8 Mantle = 3;
	constexpr uint8 Peek = 4; // hanging at an edge, looking over it, or on the way up to it
	constexpr uint8 Hang = 5; // on a wall by one arm, the other one shoots
}

/**
 * The shared movement kit: sprint, slide, wall run, wall hang, two grapples, frame grapple, mantle, vault, ledge peek, ledge launch and cover.
 * Every character that uses this component has all of it.
 * Units are centimetres and seconds. Single player only: nothing here is network predicted yet.
 */
UCLASS()
class FRAMES_API UBLMovementComponent : public UBLFootwork
{
	GENERATED_BODY()

public:
	UBLMovementComponent();

	// Speeds
	UPROPERTY(EditAnywhere, Category = "Kit|Sprint") float SprintSpeed = 850.f;

	/** Set by the gun in hand. Only walking and sprinting: slides, wall runs and the grapple are the same for everyone. */
	float MobilityScale = 1.f;

	// Slide
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideMinStartSpeed = 550.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBoostSpeed = 1350.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideEndSpeed = 450.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBraking = 180.f; // at the start: it coasts
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBrakingLate = 520.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBrakingFrom = 0.7f; // seconds: from here the late braking fades in
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBrakingFull = 2.2f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideSteering = 86.f; // degrees per second
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideBoostCooldown = 1.2f;
	UPROPERTY(EditAnywhere, Category = "Kit|Slide") float SlideSlopeForce = 4600.f; // must beat SlideBraking on a 15 degree slope

	// Hops. A jump out of a slide adds speed. Any other hop only keeps the speed he landed with.
	UPROPERTY(EditAnywhere, Category = "Kit|Hop") float HopSpeedGain = 150.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Hop") float HopMaxSpeed = 2100.f; // no hop, boost or air strafe goes past this
	UPROPERTY(EditAnywhere, Category = "Kit|Hop") float HopSlideTime = 0.10f; // he has to slide this long first
	UPROPERTY(EditAnywhere, Category = "Kit|Hop") float HopGrace = 0.12f; // seconds after landing (or a press before it) that still count
	UPROPERTY(EditAnywhere, Category = "Kit|Hop") float HopUp = 520.f;

	// In the air. Only a strafe key: up to AirCap can be added sideways, so turning into the strafe picks up speed.
	UPROPERTY(EditAnywhere, Category = "Kit|Air") float AirCap = 130.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Air") float AirPull = 6000.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Air") float AirTopSpeed = 2400.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Air") float LurchTime = 0.5f; // a fresh direction this soon after a jump bends the flight
	UPROPERTY(EditAnywhere, Category = "Kit|Air") float LurchTurn = 32.f; // degrees

	// Wall run
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunSpeed = 1240.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunPull = 900.f; // how fast a slow player is brought up to it
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunLevelTime = 0.6f; // carried level for this long, then he sinks
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunMinSpeed = 300.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunMaxTime = 2.1f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunGravity = 160.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallReach = 95.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallRunMinHeight = 33.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallJumpAway = 540.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallJumpUp = 610.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallJumpGain = 80.f;
	UPROPERTY(EditAnywhere, Category = "Kit|WallRun") float WallLateTime = 0.2f; // a jump this soon after leaving a wall still kicks off it

	// Grapple
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrappleRange = 3500.f;
	// He who looks at the hook is pulled to it, he who looks past it swings (BLSwing.h). It holds on to whatever it hits and goes along when that flies
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrapplePull = 4200.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrappleMaxSpeed = 2400.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrappleReel = 240.f; // cm a second the rope gets shorter in a swing
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrappleMaxTime = 5.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Grapple") float GrappleCooldown = 2.8f; // for each of the two hooks
	static constexpr int32 NumHooks = 2; // let go of one, and the other is ready at once

	// Frame grapple. Hook the ground close by from a standstill, or after a double jump, and the rope snaps him forward
	// along it instead of pulling him in. A hop at the touchdown keeps the speed.
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameRange = 1400.f;
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameStillSpeed = 200.f; // on the ground, slower than this counts as standing
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FramePull = 6200.f;
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameTurn = 14.f; // how hard the flight bends towards the hook
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameTime = 0.42f;
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameCooldown = 1.6f;
	UPROPERTY(EditAnywhere, Category = "Kit|FrameGrapple") float FrameUp = 420.f; // off the floor

	// Mantle and vault. Heights are measured from the feet.
	UPROPERTY(EditAnywhere, Category = "Kit|Mantle") float MantleMinHeight = 50.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Mantle") float MantleMaxHeight = 230.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Mantle") float VaultMaxHeight = 155.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Mantle") float VaultMaxDepth = 190.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Mantle") float MantleReach = 80.f;

	// Ledge peek: jump and forward held at a wall too high to see over. He hangs there with his gun over the top.
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekMinWall = 160.f; // from the floor to the edge
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekEyesOver = 30.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekEyeHeight = 64.f; // above the middle of the capsule, same as StandEye in BLCharacter.cpp
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekRise = 700.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekSideSpeed = 240.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float PeekAgain = 0.45f; // seconds after dropping before he grabs again

	// Ledge launch: jump again with forward held while climbing over, or right after it
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float LaunchSpeed = 1350.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float LaunchGain = 200.f; // on top of the speed he came with
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float LaunchUp = 500.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Ledge") float LaunchLate = 0.28f;

	// Wall hang: the key held at a wall in the air or in a wall run. His hand brakes him, then he hangs there on one arm for as long as he holds it.
	UPROPERTY(EditAnywhere, Category = "Kit|Hang") float HangBrake = 1500.f;   // cm/s lost per second while his hand drags
	UPROPERTY(EditAnywhere, Category = "Kit|Hang") float HangReach = 165.f;    // from his middle to the wall: further than a wall run, so that it works at speed
	UPROPERTY(EditAnywhere, Category = "Kit|Hang") float HangHold = 4.5f;      // seconds at rest, then his arm gives and he slides down
	UPROPERTY(EditAnywhere, Category = "Kit|Hang") float HangSlip = 260.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Hang") float HangLeast = 820.f;    // a kick off it is never slower than this

	// Dash into cover: a wall further away in front of him pulls him in, also from one cover to the next. Only to a place his whole body fits into and can get to
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float DashReach = 560.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float DashSpeed = 1150.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float DashBrake = 5200.f; // so that he arrives at the wall and not in it
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float KickOutSpeed = 980.f; // jump out of cover with a direction held

	// Cover: his back against a wall, low behind a low one. He slides along it to its end, and looks around or over it while he aims.
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverReach = 130.f;     // from his middle to the wall
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverLeast = 70.f;      // a wall lower than this hides nobody
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverTall = 150.f;      // higher than this he may stand behind it
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverSpeed = 430.f;
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverGap = 4.f;         // between capsule and wall
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverEnd = 14.f;        // how far in front of the end of the wall he stops
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverOut = 62.f;        // how far he leans out of it
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverLetGo = 0.12f;     // seconds of walking away from the wall
	UPROPERTY(EditAnywhere, Category = "Kit|Cover") float CoverRunsOut = 0.3f;    // seconds of pushing past its end

	// Called by the character
	/** One key for walls. On the ground: cover, or a dash to cover further ahead. In the air or in a wall run: hangs on. */
	bool TakeCover();
	/** From cover to cover, or from a run into it. False when there is no wall where he wants to go. */
	bool DashToCover();
	bool IsDashing() const { return DashUntil > 0.0; }
	bool Hang();
	bool IsHanging() const { return MovementMode == MOVE_Custom && CustomMovementMode == EBLMove::Hang; }
	/** The key is held: he grabs the next wall he touches in the air and hangs on until it is let go. */
	void SetCoverHeld(bool bOn);
	/** Nothing in him there, fences nobody sees included. */
	bool IsFree(const FVector& Center) const;
	/** 1 when he has just come to rest, 0 when his arm gives. */
	float GetHangLeft() const { return FMath::Clamp(1.f - HangTime / HangHold, 0.f, 1.f); }
	/** His hand is still dragging along the wall. */
	bool IsHandDragging() const { return IsHanging() && Velocity.Size2D() > 160.0; }
	/** He aims or looks out: pushing past the end of the wall does not let go then. */
	bool bStaysInCover = false;
	/** Where his hand is on the wall, and the way out of it. */
	FVector GetHangPoint() const { return HangPoint; }
	FVector GetWallNormal() const { return WallNormal; }
	/** Hooks that are ready. */
	int32 GetHooks() const;
	void LeaveCover();
	bool IsInCover() const { return bCover; }
	/** A wall is close enough, and he is slow enough. Looked up a few times a second. */
	bool MayTakeCover() const { return bCoverNear; }
	/** The wall is too low to stand behind. */
	bool IsCoverLow() const { return bCoverLow; }
	/** Away from the wall. */
	FVector GetCoverNormal() const { return CoverNormal; }
	/** To the right of somebody who looks at the wall. */
	FVector GetCoverRight() const { return FVector::CrossProduct(CoverNormal, FVector::UpVector); }
	/** The wall ends here: +1 on that right, -1 on the left, 0 nowhere close. At the end of a narrow pillar, the side Wish points to. */
	int32 GetCoverEnd(const FVector& Wish) const;
	/** Top of a low wall, in the world. */
	double GetCoverTop() const { return CoverTop; }
	/** From the floor to the top of the wall he is at, up to 200. */
	double GetCoverHeight() const;
	void SetSprinting(bool bOn) { bSprinting = bOn; }
	void SetSlideHeld(bool bOn);
	bool HandleJump();
	void SetJumpHeld(bool bOn) { bJumpHeld = bOn; }
	/** Counts every hop; the character plays a sound when it changes. */
	int32 GetHops() const { return Hops; }
	bool WasGainHop() const { return bGainHop; }
	/** Slide hops that gained speed, and wall kicks, without a break. */
	int32 GetHopChain() const { return HopChain; }
	int32 GetWallChain() const { return WallChain; }
	/** On a wall, or just off it. */
	bool IsOnWallOrLate() const;
	bool StartGrapple(const FHitResult& Hook);
	void StopGrapple();

	// State, for camera and HUD
	bool IsSliding() const { return bSliding; }
	bool IsWallRunning() const { return MovementMode == MOVE_Custom && CustomMovementMode == EBLMove::WallRun; }
	bool IsGrappling() const { return MovementMode == MOVE_Custom && CustomMovementMode == EBLMove::Grapple; }
	bool IsMantling() const { return MovementMode == MOVE_Custom && CustomMovementMode == EBLMove::Mantle; }
	/** Being snapped forward by a frame grapple. */
	bool IsFrameGrappling() const { return IsGrappling() && bFrame; }
	/** Rising to an edge or hanging at it. */
	bool IsOnEdge() const { return MovementMode == MOVE_Custom && CustomMovementMode == EBLMove::Peek; }
	/** Hanging there, looking over. */
	bool IsPeeking() const { return IsOnEdge() && bAtEdge; }
	/** Count every frame grapple that ran its course and every ledge launch; the character plays a sound when they change. */
	int32 GetSnaps() const { return Snaps; }
	int32 GetLaunches() const { return Launches; }
	/** +1 when the wall is on the right, -1 when it is on the left. */
	float GetWallSide() const { return WallSide; }
	FVector GetGrapplePoint() const { return GrapplePoint; }
	float GetGrappleCooldownLeft() const;

	// UCharacterMovementComponent
	virtual float GetMaxSpeed() const override;
	virtual float GetMaxAcceleration() const override;
	virtual float GetMaxBrakingDeceleration() const override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;

protected:
	virtual void PhysCustom(float DeltaTime, int32 Iterations) override;

private:
	void PhysWallRun(float DeltaTime, int32 Iterations);
	void PhysGrapple(float DeltaTime, int32 Iterations);
	void PhysMantle(float DeltaTime, int32 Iterations);
	void PhysPeek(float DeltaTime, int32 Iterations);
	void PhysHang(float DeltaTime, int32 Iterations);

	void Hop(bool bGain);
	/** The speed he landed with, for as long as a hop or a slide may still use it. */
	float KeptSpeed() const;
	bool FloorSoon() const;
	void SteerSlide(float DeltaSeconds);
	void AirStrafe(float DeltaSeconds);
	void Lurch();
	void KickOff();
	void TryStartSlide();
	void StopSlide();
	void TryStartWallRun();
	bool TryStartMantle();
	void ClimbOver();
	void DropFromEdge();
	void LedgeLaunch();
	bool HoldsForward() const;
	bool HasRoom(const FVector& CapsuleCenter) const;
	bool TraceWorld(const FVector& From, const FVector& To, FHitResult& OutHit) const;
	void MoveAndSlide(const FVector& Delta, FHitResult& OutHit);
	void LeaveToFalling(float RemainingTime, int32 Iterations);
	double Now() const;
	bool FindCover(FHitResult& OutWall) const;
	/** Where his capsule stands when he leans on this wall. False when it does not fit there, has no floor, or cannot get there in a straight line. */
	bool CoverSpot(const FHitResult& Wall, FVector& OutCenter) const;
	void EnterCover(const FVector& Normal);
	void StepDash(float DeltaSeconds);
	void RunOn();
	/** One step behind cover: sticks to the wall, keeps the keys along it, stops at its ends. */
	void StepCover(float DeltaSeconds);

	bool bCover = false, bCoverLow = false, bCoverNear = false;
	bool bCoverEnds[2] = {}; // left and right
	FVector CoverNormal = FVector::ForwardVector;
	double CoverTop = 0.0, CoverLookAt = 0.0;
	float CoverAway = 0.f;

	bool bSprinting = false;
	bool bSlideHeld = false;
	bool bSliding = false;
	float DefaultGroundFriction = 8.f;
	double NextSlideBoostTime = 0.0;
	float SlideTime = 0.f;

	bool bJumpHeld = false;
	bool bWasInAir = false;
	bool bHopped = false; // in a hop the slide key waits for the landing
	bool bGainHop = false;
	int32 Hops = 0;
	float AirSpeed = 0.f;
	double LandedAt = -10.0;
	double JumpBufferedUntil = -10.0;
	int32 HopChain = 0;
	int32 WallChain = 0;
	double LastJumpAt = -10.0;
	double WallLateUntil = -10.0;
	FVector LastWish = FVector::ZeroVector;

	FVector WallNormal = FVector::ZeroVector;
	FVector LastWallNormal = FVector::ZeroVector;
	float WallSide = 0.f;
	float WallRunTime = 0.f;
	double WallRunAllowedAt = 0.0;
	double AirControlBackAt = 0.0; // little steering right after a wall jump, or holding forward cancels the push
	double SameWallAllowedAt = 0.0;

	FVector GrapplePoint = FVector::ZeroVector;
	float GrappleTime = 0.f;
	double HookBackAt[NumHooks] = {};
	int32 HookOut = 0;
	TWeakObjectPtr<UPrimitiveComponent> HookPart; // what it holds on to, and where on it
	int32 HookItem = INDEX_NONE;
	FVector HookLocal = FVector::ZeroVector;
	double RopeLength = 0.0;
	FVector HangPoint = FVector::ZeroVector;
	float HangTime = 0.f;
	bool bLetGo = false, bCoverHeld = false;
	double HangAllowedAt = 0.0, CoverPressedAt = -10.0;
	FVector DashTo = FVector::ZeroVector, DashNormal = FVector::ForwardVector;
	double DashUntil = -10.0, DashNearest = 0.0, DashNearestAt = 0.0;
	FVector CoverSafe = FVector::ZeroVector; // where he stood free the last time
	double CoverCheckAt = 0.0;
	float CoverPast = 0.f;
	bool bFrame = false; // this grapple is a frame grapple
	int32 Snaps = 0;

	FVector MantleFrom = FVector::ZeroVector;
	FVector MantleOver = FVector::ZeroVector;
	FVector MantleTo = FVector::ZeroVector;
	FVector MantleExitVelocity = FVector::ZeroVector;
	float MantleTime = 0.f;
	float MantleDuration = 0.3f;

	FVector EdgeInto = FVector::ForwardVector; // from him into the wall
	FVector EdgeHang = FVector::ZeroVector;
	double EdgeTop = 0.0;
	double EdgeAllowedAt = 0.0;
	double LaunchUntil = -10.0;
	float MantleSpeed = 0.f; // how fast he arrived
	bool bAtEdge = false;
	bool bLaunchNext = false;
	bool bDrop = false;
	int32 Launches = 0;
};
