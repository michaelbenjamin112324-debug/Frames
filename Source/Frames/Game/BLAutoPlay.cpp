#include "BLCharacter.h"
#include "BLBot.h"
#include "BLGameMode.h"
#include "BLMovementComponent.h"
#include "BLPlayerController.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

// Plays the player's part in tests and films: runs, hops, slides, grapples and shoots with the same functions the keys call.
// A match where the player stands still says little about speed, and nothing about the moves.
static TAutoConsoleVariable<int32> CVarAutoPlay(TEXT("bl.AutoPlay"), 0, TEXT("1: the player runs and fights by himself, for tests and films. 2: he sneaks from cover to cover. 3: wall hangs, then both hooks. 4: thrown at walls all over the map, takes cover and walks away"));

void ABLCharacter::AutoPlay(float DeltaSeconds)
{
	const ABLPlayerController* Control = Cast<ABLPlayerController>(GetController());
	if (CVarAutoPlay.GetValueOnGameThread() == 0 || !Control || !Control->IsMatchRunning() || Control->IsMenuOpen() || Health <= 0.f || IsHidden()) { return; }
	if (CVarAutoPlay.GetValueOnGameThread() == 2) { SneakPlay(DeltaSeconds); return; }
	if (CVarAutoPlay.GetValueOnGameThread() == 3) { HangPlay(DeltaSeconds); return; }
	if (CVarAutoPlay.GetValueOnGameThread() == 4) { CoverPlay(DeltaSeconds); return; }
	const FVector Here = GetActorLocation(), Eye = EyeAt();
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
	if (Ammo == 0 || (!bFight && Ammo < 10 && !Kit->IsHanging())) { Reload(); }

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
	Auto.Cling -= DeltaSeconds;
	if (Kit->IsWallRunning() && Auto.Cling <= 0.f) { CoverPressed(); ++Auto.Hangs; Auto.Cling = 1.6f; }
	else if (Kit->IsHanging() && Auto.Cling <= 0.f) { if (Auto.Hangs % 2) { JumpPressed(); JumpReleased(); } CoverReleased(); Auto.Cling = 2.5f; }
	Auto.Jump -= DeltaSeconds;
	if (Auto.Jump <= 0.f && !Kit->IsHanging())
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
		UE_LOG(LogTemp, Display, TEXT("BOTLOG me average %.0f km/h  top %.0f km/h  hangs %d  kills %d  deaths %d  at %s  road %d to %s"), Auto.Way5 / Auto.Clock * 0.036f, Auto.Top * 0.036f, Auto.Hangs, Stats.Kills, Stats.Deaths, *Here.ToCompactString(), Auto.Path.Num(), Auto.Path.IsEmpty() ? TEXT("-") : *Auto.Path[0].ToCompactString());
		Auto.Top = Auto.Way5 = Auto.Clock = 0.f;
	}
}

/** From cover to cover: walks to a wall, slides along it to its end, leans out, shoots if somebody is there, and goes on. */
void ABLCharacter::SneakPlay(float DeltaSeconds)
{
	const FVector Here = GetActorLocation();
	Auto.Since += DeltaSeconds;
	if (Auto.Phase > 0 && Auto.Phase < 5 && !Kit->IsInCover()) { AimReleased(); FireReleased(); Auto.Phase = 0; Auto.Since = 0.f; }
	const auto Next = [this](int32 Phase) { Auto.Phase = Phase; Auto.Since = 0.f; };
	FVector Look = GetControlRotation().Vector();
	const FVector Normal = Kit->GetCoverNormal(), Along = Kit->GetCoverRight() * Auto.Side;
	switch (Auto.Phase)
	{
	case 0:
	{
		if (Auto.Since > 0.3f && !IsReloading() && Ammo > 5 && Auto.Since < 0.5f) { Ammo = 5; Reload(); } // to be seen doing it
		Auto.Road -= DeltaSeconds;
		if (Auto.Road <= 0.f)
		{
			Auto.Road = 1.5f;
			const ABLBot* Near = nullptr;
			for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (!It->bAlly && It->IsAlive() && (!Near || FVector::DistSquared(It->GetActorLocation(), Here) < FVector::DistSquared(Near->GetActorLocation(), Here))) { Near = *It; } }
			const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>();
			if (Near && Mode) { Mode->FindPath(Here, Near->GetActorLocation(), Auto.Path); }
		}
		while (!Auto.Path.IsEmpty() && FVector::Dist2D(Auto.Path[0], Here) < 90.0) { Auto.Path.RemoveAt(0); }
		if (Auto.Path.IsEmpty()) { break; }
		Look = (Auto.Path[0] - Here).GetSafeNormal2D();
		AddMovementInput(Look);
		if (Auto.Since > 1.6f && !Kit->IsDashing() && !Kit->IsInCover() && (Kit->MayTakeCover() || FMath::Frac(Auto.Since * 3.f) < 0.05f)) { CoverPressed(); CoverReleased(); if (Kit->IsDashing()) { ++Auto.Dashes; } }
		if (Kit->IsInCover()) { ++Auto.Covers; Auto.Side = FMath::RandBool() ? 1.0 : -1.0; Next(1); }
		break;
	}
	case 1: // along the wall
		Look = Along * 0.9 - Normal * 0.45 - FVector(0, 0, 0.12);
		AddMovementInput(Along);
		if (Auto.Since > 0.5f && Kit->GetCoverEnd(Along) != 0) { ++Auto.Ends; Next(2); }
		else if (Auto.Since > 3.5f) { Next(2); }
		break;
	case 2:
		Look = -Normal + Along * 0.35;
		if (Auto.Since > 0.9f) { AimPressed(); Next(3); }
		break;
	case 3:
	{
		Look = -Normal;
		FHitResult Wall;
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
		{
			if (!It->bAlly && It->IsAlive() && !GetWorld()->LineTraceSingleByObjectType(Wall, EyeAt(), It->GetActorLocation() + FVector(0, 0, 30), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLSneak), false, this)))
			{
				Look = (It->GetActorLocation() + FVector(0, 0, 30) - EyeAt()).GetSafeNormal();
				if (!bFiring && Auto.Since > 0.6f) { FirePressed(); }
				break;
			}
		}
		if (Auto.Since > 1.8f) { FireReleased(); AimReleased(); Next(4); }
		break;
	}
	case 4:
		Look = Along * 0.7 - Normal * 0.6 - FVector(0, 0, 0.1);
		if (Auto.Since > 1.1f) { Next(5); }
		break;
	default:
		Look = Normal;
		AddMovementInput(Normal);
		if (Auto.Covers % 2 == 0 && Auto.Since > 0.1f && Kit->IsInCover()) { JumpPressed(); JumpReleased(); } // out of it at a run
		if (Auto.Since > 0.7f) { Next(0); }
		break;
	}
	GetController()->SetControlRotation(FMath::RInterpTo(GetControlRotation(), Look.Rotation(), DeltaSeconds, 4.f));
	if (Ammo == 0) { Reload(); }
	Auto.Clock += DeltaSeconds;
	if (Auto.Clock >= 5.f)
	{
		Auto.Clock = 0.f;
		UE_LOG(LogTemp, Display, TEXT("BOTLOG me covers %d  dashes %d  ends reached %d  now %s%s  noticed %.1f  kills %d  deaths %d  at %s"), Auto.Covers, Auto.Dashes, Auto.Ends, Kit->IsInCover() ? (Kit->IsCoverLow() ? TEXT("behind a low wall") : TEXT("behind a wall")) : TEXT("walking"), IsLeaningOut() ? TEXT(", leaning out") : TEXT(""), Noticed, Stats.Kills, Stats.Deaths, *Here.ToCompactString());
	}
}

/** Starts beside a tall wall with the speed of a wall run, hangs on, shoots, runs on or kicks off, and swings with one hook after the other. */
void ABLCharacter::HangPlay(float DeltaSeconds)
{
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLHangPlay), false, this);
	const FCollisionObjectQueryParams Walls(ECC_WorldStatic);
	const auto Hits = [&](const FVector& From, const FVector& To, FHitResult& Out) { return GetWorld()->LineTraceSingleByObjectType(Out, From, To, Walls, Params); };
	const auto Next = [this](int32 Phase) { Auto.Phase = Phase; Auto.Since = 0.f; };
	FHitResult Hit;
	Health = 100.f; // here to hang, not to fight
	Auto.Since += DeltaSeconds;
	FVector Look = GetControlRotation().Vector();
	const FVector Normal = Kit->GetWallNormal(), Along = FVector::CrossProduct(Normal, FVector::UpVector) * Auto.Side;
	switch (Auto.Phase)
	{
	case 0:
	{
		if (Auto.Since < 0.4f) { break; }
		Auto.Since = 0.35f;
		TArray<FVector> Places;
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { Places.Add(It->GetActorLocation()); }
		if (Places.IsEmpty()) { break; }
		const FVector From = Places[FMath::RandHelper(Places.Num())] + FVector(0, 0, 190), Way = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
		if (!Hits(From, From + Way * 2500.0, Hit) || Hit.bStartPenetrating || Hit.Distance < 300.f || FMath::Abs(Hit.ImpactNormal.Z) > 0.1) { break; }
		const FVector Out = Hit.ImpactNormal.GetSafeNormal2D(), Side = FVector::CrossProduct(Out, FVector::UpVector) * (Auto.Hangs % 2 ? 1.0 : -1.0), At = Hit.ImpactPoint + Out * 46.0;
		if (!Hits(At + FVector(0, 0, 200), At + FVector(0, 0, 200) - Out * 90.0, Hit) || !Hits(At + Side * 350.0, At + Side * 350.0 - Out * 90.0, Hit) || Hits(At, At + Side * 700.0, Hit)) { break; }
		Auto.Side = Auto.Hangs % 2 ? 1.0 : -1.0;
		SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
		GetController()->SetControlRotation(Side.Rotation());
		Kit->SetMovementMode(MOVE_Falling);
		Kit->Velocity = Side * (Auto.Hangs % 2 ? 900.0 : 1700.0);
		Next(1);
		break;
	}
	case 1: // along the wall
		AddMovementInput(GetActorForwardVector());
		if (Auto.Since > 0.3f && !Kit->IsHanging()) { CoverPressed(); }
		if (Kit->IsHanging() || Auto.Since > 0.6f)
		{
			UE_LOG(LogTemp, Display, TEXT("BOTLOG hang %d: %s at %.0f km/h"), Auto.Hangs, Kit->IsHanging() ? TEXT("holds") : TEXT("slipped"), GetVelocity().Size2D() * 0.036);
			if (Kit->IsHanging()) { ++Auto.Hangs; Next(2); } else { CoverReleased(); Next(0); }
		}
		break;
	case 2:
		Look = Auto.Since < 1.f ? (Along + Normal * 0.15).GetSafeNormal() : (Normal * 0.6 + Along - FVector(0, 0, 0.12)).GetSafeNormal();
		if (Auto.Since > 0.5f && Auto.Since < 1.9f && !bFiring) { FirePressed(); }
		if (Auto.Since > 1.9f && bFiring) { FireReleased(); }
		if (Auto.Since > 2.1f) { Look = (Along + Normal * 0.25).GetSafeNormal(); }
		if (!Kit->IsHanging()) { FireReleased(); CoverReleased(); Next(0); }
		else if (Auto.Since > 2.7f) { if (Auto.Hangs % 4 == 0) { CoverReleased(); Next(5); } else { JumpPressed(); JumpReleased(); CoverReleased(); Next(3); } }
		break;
	case 3: // swings on one hook, and while it recharges on the other: up at it to throw it, then ahead
	case 4:
	case 6:
		AddMovementInput(GetActorForwardVector());
		if (Kit->IsGrappling()) { Look = FRotator(4.0, Auto.Way, 0.0).Vector(); }
		else if (Auto.Since < 0.5f)
		{
			FHitResult Open; // the way with the most room
			double Best = 0.0;
			for (double Yaw = 0.0; Yaw < 360.0; Yaw += 30.0) { const FVector To = GetActorLocation() + FRotator(0.0, Yaw, 0.0).Vector() * 3000.0; const double Room = Hits(GetActorLocation(), To, Open) ? Open.Distance : 3000.0; if (Room > Best) { Best = Room; Auto.Way = Yaw; } }
			Look = FRotator(32.0, Auto.Way, 0.0).Vector();
			if (Auto.Since > 0.22f) { GrapplePressed(); if (Kit->IsGrappling()) { UE_LOG(LogTemp, Display, TEXT("BOTLOG hook: %.0f m away, %.0f m up, %d left"), FVector::Dist(Kit->GetGrapplePoint(), GetActorLocation()) * 0.01, (Kit->GetGrapplePoint().Z - GetActorLocation().Z) * 0.01, Kit->GetHooks()); } }
		}
		if (Auto.Since > 1.7f) { UE_LOG(LogTemp, Display, TEXT("BOTLOG let go: %.0f km/h, %.0f m above the ground"), GetVelocity().Size() * 0.036, Hits(GetActorLocation(), GetActorLocation() - FVector(0, 0, 4000), Hit) ? Hit.Distance * 0.01 : 99.0); GrappleReleased(); Next(Auto.Phase == 3 ? 4 : Auto.Phase == 4 ? 6 : 5); }
		break;
	default:
		AddMovementInput(GetActorForwardVector());
		if (Auto.Since > 1.2f) { Next(0); }
		break;
	}
	if (Ammo == 0) { Reload(); }
	GetController()->SetControlRotation(FMath::RInterpTo(GetControlRotation(), Look.Rotation(), DeltaSeconds, 6.f));
}

/** Runs at walls from everywhere and at every speed and presses the cover key. Says how high the cover was and whether he ever got stuck. */
void ABLCharacter::CoverPlay(float DeltaSeconds)
{
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLCoverPlay), false, this);
	const auto Next = [this](int32 Phase) { Auto.Phase = Phase; Auto.Since = 0.f; };
	Health = 100.f;
	Auto.Since += DeltaSeconds;
	const FVector Here = GetActorLocation();
	FHitResult Hit;
	if (Auto.Phase > 0 && !Kit->IsFree(Here)) { ++Auto.Inside; }
	switch (Auto.Phase)
	{
	case 0:
	{
		CoverReleased();
		for (int32 Try = 0; Try < 30; ++Try) // somewhere on the floor, as often at the edge of the map as in the middle
		{
			FVector At(FMath::FRandRange(-4000.0, 4000.0), FMath::FRandRange(-2400.0, 2400.0), 0.0);
			if (!GetWorld()->LineTraceSingleByObjectType(Hit, FVector(At.X, At.Y, 330.0), FVector(At.X, At.Y, -40.0), FCollisionObjectQueryParams(ECC_WorldStatic), Params) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < 0.9) { continue; }
			At = Hit.ImpactPoint + FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3.0);
			FHitResult Roof;
			if (!Kit->IsFree(At) || GetWorld()->LineTraceSingleByObjectType(Roof, At, At + FVector(0, 0, 60), FCollisionObjectQueryParams(ECC_WorldStatic), Params)) { continue; }
			double Edge = 0.0; // inside the outer walls: the city has floors too
			for (const double Yaw : { 0.0, 90.0, 180.0, 270.0 }) { Edge += GetWorld()->LineTraceSingleByObjectType(Roof, At + FVector(0, 0, 90), At + FVector(0, 0, 90) + FRotator(0.0, Yaw, 0.0).Vector() * 9000.0, FCollisionObjectQueryParams(ECC_WorldStatic), Params) ? 1.0 : 0.0; }
			if (Edge < 4.0) { continue; }
			const FVector Way = FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector();
			SetActorLocation(At, false, nullptr, ETeleportType::TeleportPhysics);
			GetController()->SetControlRotation(Way.Rotation());
			Kit->SetMovementMode(MOVE_Walking);
			Kit->Velocity = Way * FMath::FRandRange(400.0, 2200.0);
			Auto.Mark = Way;
			Next(1);
			break;
		}
		break;
	}
	case 1: // on his way
		AddMovementInput(Auto.Mark);
		if (!Kit->IsInCover() && !Kit->IsDashing() && FMath::Frac(Auto.Since * 5.f) < 0.2f) { CoverPressed(); CoverReleased(); if (Kit->IsDashing()) { ++Auto.Dashes; } }
		if (Kit->IsInCover()) { ++Auto.Covers; Next(2); }
		else if (Auto.Since > 1.1f) { Next(3); Auto.Mark = Here; }
		break;
	case 2: // hides, seen from in front of him
		GetController()->SetControlRotation(FMath::RInterpTo(GetControlRotation(), (-Kit->GetCoverNormal() + Kit->GetCoverRight() * 0.9 - FVector(0, 0, 0.15)).Rotation(), DeltaSeconds, 5.f));
		if (Auto.Since > 1.3f) { UE_LOG(LogTemp, Display, TEXT("BOTLOG cover %d: %.0f cm high"), Auto.Covers, Kit->GetCoverHeight()); Auto.Mark = Here; Next(4); }
		break;
	default: // and off: away from the wall, or wherever there is room
	{
		double Best = 0.0;
		if (Auto.Since < 0.05f) { for (double Yaw = 0.0; Yaw < 360.0; Yaw += 30.0) { const FVector One = FRotator(0.0, Yaw, 0.0).Vector(); const double Room = GetWorld()->LineTraceSingleByObjectType(Hit, Here, Here + One * 600.0, FCollisionObjectQueryParams(ECC_WorldStatic), Params) ? Hit.Distance : 600.0; if (Room > Best) { Best = Room; Auto.Way = Yaw; } } }
		AddMovementInput(FRotator(0.0, Auto.Way, 0.0).Vector());
		if (Auto.Since > 0.7f)
		{
			++Auto.Tries;
			if (FVector::Dist2D(Here, Auto.Mark) < 60.0) { ++Auto.Stuck; UE_LOG(LogTemp, Display, TEXT("BOTLOG cover STUCK at %s, in cover %d, dashing %d, free %d"), *Here.ToCompactString(), Kit->IsInCover(), Kit->IsDashing(), Kit->IsFree(Here)); }
			Next(0);
		}
		break;
	}
	}
	Auto.Clock += DeltaSeconds;
	if (Auto.Clock >= 5.f)
	{
		Auto.Clock = 0.f;
		UE_LOG(LogTemp, Display, TEXT("BOTLOG me tries %d  dashes %d  covers %d  stuck %d  frames inside something %d"), Auto.Tries, Auto.Dashes, Auto.Covers, Auto.Stuck, Auto.Inside);
	}
}
