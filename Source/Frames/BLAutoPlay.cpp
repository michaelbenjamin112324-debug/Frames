#include "BLCharacter.h"
#include "BLBot.h"
#include "BLGameMode.h"
#include "BLMovementComponent.h"
#include "BLPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

// Plays the player's part in tests and films: runs, hops, slides, grapples and shoots with the same functions the keys call.
// A match where the player stands still says little about speed, and nothing about the moves.
static TAutoConsoleVariable<int32> CVarAutoPlay(TEXT("bl.AutoPlay"), 0, TEXT("1: the player runs and fights by himself, for tests and films"));

void ABLCharacter::AutoPlay(float DeltaSeconds)
{
	const ABLPlayerController* Control = Cast<ABLPlayerController>(GetController());
	if (CVarAutoPlay.GetValueOnGameThread() == 0 || !Control || !Control->IsMatchRunning() || Control->IsMenuOpen() || Health <= 0.f || IsHidden()) { return; }
	const FVector Here = GetActorLocation(), Eye = Camera->GetComponentLocation();
	const float Speed = static_cast<float>(GetVelocity().Size());
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLAutoPlay), false, this);
	const FCollisionObjectQueryParams Walls(ECC_WorldStatic);
	FHitResult Hit;

	Auto.Think -= DeltaSeconds;
	if (Auto.Think <= 0.f)
	{
		Auto.Think = 0.12f;
		ABLBot* Near = Auto.Foe.Get(); // stays after the same one, or two at the same distance pull him back and forth
		if (Near && !Near->IsAlive()) { Near = nullptr; }
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
		{
			if (!It->bAlly && It->IsAlive() && (!Near || FVector::DistSquared(It->GetActorLocation(), Here) < 0.3 * FVector::DistSquared(Near->GetActorLocation(), Here))) { Near = *It; }
		}
		Auto.Foe = Near;
		Auto.bSees = Near && !GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Near->GetActorLocation() + FVector(0, 0, 30), Walls, Params);
		if (Near && (Auto.Road -= 0.12f) <= 0.f)
		{
			Auto.Road = 0.9f;
			if (const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>()) { Mode->FindPath(Here, Near->GetActorLocation(), Auto.Path); } // through doors, like the bots
		}
		// He is fast: on to the next point as soon as it can be seen, or he circles around this one
		while (!Auto.Path.IsEmpty() && (FVector::Dist2D(Auto.Path[0], Here) < 120.0 || (Auto.Path.Num() > 1 && FVector::Dist2D(Auto.Path[0], Here) < 350.0
			&& !GetWorld()->LineTraceSingleByObjectType(Hit, Here, Auto.Path[1] + FVector(0, 0, 60), Walls, Params)))) { Auto.Path.RemoveAt(0); }
		const bool bOnRoad = !Auto.bSees && !Auto.Path.IsEmpty();
		// The way with the most room, as close as possible to where he wants to go
		double Wish = Near ? (Near->GetActorLocation() - Here).Rotation().Yaw : Auto.Way;
		if (Auto.bSees && FVector::Dist(Near->GetActorLocation(), Here) < 800.0) { Wish += 100.0; } // close enough: around him, not into him
		double Best = -1.0e9;
		for (const double Turned : { 0.0, 25.0, -25.0, 50.0, -50.0, 80.0, -80.0, 115.0, -115.0, 155.0, -155.0, 180.0 })
		{
			const double Yaw = Wish + Turned;
			const double Room = GetWorld()->LineTraceSingleByObjectType(Hit, Here, Here + FRotator(0.0, Yaw, 0.0).Vector() * 800.0, Walls, Params) ? Hit.Distance : 800.0;
			const double Score = Room - FMath::Abs(Turned) * 2.4 - FMath::Abs(FMath::FindDeltaAngleDegrees(Auto.Way, Yaw)) * 1.3;
			if (Score > Best) { Best = Score; Auto.Next = Yaw; }
		}
		Auto.Way = bOnRoad ? (Auto.Path[0] - Here).Rotation().Yaw : Auto.Next;
	}

	// Eyes: on the enemy when he can be seen, else where the feet go
	FRotator Look(Auto.Hang > 0.f ? 20.0 : -2.0, Auto.Way, 0.0);
	const ABLBot* Foe = Auto.Foe.Get();
	const bool bFight = Auto.bSees && Foe && Auto.Hang <= 0.f;
	if (bFight) { Look = (Foe->GetActorLocation() + FVector(0, 0, Foe->IsDown() ? 0 : 35) - Eye).Rotation(); }
	const FRotator View = FMath::RInterpTo(GetControlRotation(), Look, DeltaSeconds, bFight ? 9.f : 5.f);
	GetController()->SetControlRotation(FRotator(View.Pitch, View.Yaw, 0.0));
	const FVector Go = FRotator(0.0, Auto.Way, 0.0).Vector();
	MoveForward(static_cast<float>(FVector::DotProduct(Go, GetActorForwardVector())));
	MoveRight(static_cast<float>(FVector::DotProduct(Go, GetActorRightVector())));
	if (!bSprintHeld) { SprintPressed(); }

	const bool bOnHim = bFight && FMath::Abs(FMath::FindDeltaAngleDegrees(View.Yaw, Look.Yaw)) < 3.0 && Ammo > 0;
	if (bOnHim && !bFiring) { FirePressed(); } else if (!bOnHim && bFiring) { FireReleased(); }
	if (Ammo == 0 || (!bFight && Ammo < 10)) { Reload(); }

	Auto.Yank -= DeltaSeconds;
	if (bOnHim && Auto.Yank <= 0.f && Yank(Eye, GetControlRotation().Vector())) { Auto.Yank = 7.f; }

	// A grenade now and then, thrown with the same key
	Auto.Nade -= DeltaSeconds;
	if (CookSlot >= 0) { if (CookTime > 1.7f) { GearReleased(CookSlot); } }
	else if (bFight && Auto.Nade <= 0.f && FMath::IsWithin(FVector::Dist(Foe->GetActorLocation(), Here), 500.0, 1700.0))
	{
		for (int32 Slot = 0; Slot < BLWeapons::NumGear; ++Slot) { if (Gear[Slot].Kind == BLWeapons::Grenade && Gear[Slot].Left > 0) { GearPressed(Slot); Auto.Nade = 6.f; break; } }
	}

	// Feet: slide when fast, hop out of it, now and then the hook
	Auto.Jump -= DeltaSeconds;
	if (Auto.Jump <= 0.f)
	{
		Auto.bDown = !Auto.bDown;
		if (Auto.bDown) { if (Speed > 600.f && FVector::DotProduct(GetVelocity().GetSafeNormal2D(), Go) > 0.9) { SlidePressed(); } JumpPressed(); } else { JumpReleased(); if (FMath::FRand() < 0.5f) { SlideReleased(); } }
		Auto.Jump = Auto.bDown ? 0.10f : FMath::FRandRange(0.45f, 1.1f);
	}
	Auto.Hook -= DeltaSeconds;
	if (Auto.Hang > 0.f)
	{
		Auto.Hang -= DeltaSeconds;
		if (Auto.Hang <= 0.f) { GrappleReleased(); }
	}
	else if (Auto.Hook <= 0.f && !bFight)
	{
		Auto.Hook = 1.f;
		const FVector Up = FRotator(20.0, Auto.Way, 0.0).Vector();
		if (GetWorld()->LineTraceSingleByObjectType(Hit, Eye, Eye + Up * Kit->GrappleRange, Walls, Params) && Hit.Distance > 800.f) { Kit->StartGrapple(Hit); Auto.Hang = 0.8f; Auto.Hook = 5.f; }
	}

	Auto.Top = FMath::Max(Auto.Top, Speed); Auto.Way5 += Speed * DeltaSeconds; Auto.Clock += DeltaSeconds;
	if (Auto.Clock >= 5.f)
	{
		UE_LOG(LogTemp, Display, TEXT("BOTLOG me average %.0f km/h  top %.0f km/h  kills %d  deaths %d  at %s  road %d to %s"), Auto.Way5 / Auto.Clock * 0.036f, Auto.Top * 0.036f, Stats.Kills, Stats.Deaths, *Here.ToCompactString(), Auto.Path.Num(), Auto.Path.IsEmpty() ? TEXT("-") : *Auto.Path[0].ToCompactString());
		Auto.Top = Auto.Way5 = Auto.Clock = 0.f;
	}
}
