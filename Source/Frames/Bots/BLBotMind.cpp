// The senses and the mind of a bot. Its body is in BLBot.cpp.
#include "BLBot.h"
#include "BLCharacter.h"
#include "BLGameMode.h"
#include "BLGear.h"
#include "BLMovementComponent.h"
#include "BLStreet.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

static TAutoConsoleVariable<int32> CVarThoughts(TEXT("bl.BotThoughts"), 0, TEXT("1 logs every change of mind of the bots, 2 also writes it over their heads"));

// ---- Tuning. Distances in cm, times in seconds.
static constexpr float SightRange = 4500.f;
static constexpr double SharpCos = 0.80;           // about 37 degrees to each side: sees at once
static constexpr double DullCos = 0.26;            // about 75: notices slowly
static constexpr float DullShare = 0.35f;
static constexpr float FeelRange = 350.f;          // somebody this close is noticed even from behind
static constexpr float NoticeNear = 7.f, NoticeFar = 1.1f; // times per second he becomes sure, close by and at the end of his sight
static constexpr float ForgetRate = 0.14f;
static constexpr float WallShare = 0.55f;          // how far a noise carries through a wall
static constexpr float ShoutRange = 2200.f;
static constexpr float FightFar = 2000.f, FightNear = 650.f;
static constexpr float CoverRange = 1800.f, CoverLongest = 6.f;
static constexpr float SearchTime = 9.f, ClueTime = 10.f, KnowLongest = 22.f;
static constexpr float PatrolSpeed = 260.f, WarySpeed = 350.f, HuntSpeed = 480.f, StrafeSpeed = 300.f, CoverSpeed = 640.f;

// ---------------------------------------------------------------- eyes

int32 ABLBot::SideOf(const AActor* Who)
{
	if (const ABLBot* Bot = Cast<ABLBot>(Who)) { return Bot->bAlly ? 1 : 2; }
	return Who && Who->IsA<ABLCharacter>() ? 1 : 0;
}

static bool Clear(const AActor* Eyes, const FVector& From, const FVector& To)
{
	FHitResult Wall;
	return !Eyes->GetWorld()->LineTraceSingleByObjectType(Wall, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLBotSight), false, Eyes));
}

bool ABLBot::HeadOnly(const AActor* Other)
{
	const ABLCharacter* Player = Cast<ABLCharacter>(Other);
	return Player && (Player->GetKit()->IsPeeking() || Player->IsLeaningOut());
}

FVector ABLBot::Shows(const AActor* Other, double Up)
{
	const ABLCharacter* Player = HeadOnly(Other) ? Cast<ABLCharacter>(Other) : nullptr;
	return Player ? Player->EyeAt() - FVector(0, 0, 7) : Other->GetActorLocation() + FVector(0, 0, Up);
}

float ABLBot::SureOf(const AActor* Who) const
{
	if (bSeesTarget && Target.Get() == Who) { return 2.f; }
	const FSuspect* Suspect = Suspects.FindByPredicate([Who](const FSuspect& One) { return One.Who.Get() == Who; });
	return Suspect ? FMath::Min(1.f, Suspect->Sure) : 0.f;
}

bool ABLBot::CanSee(const AActor* Other) const
{
	return Clear(this, GetActorLocation() + FVector(0, 0, 55), Shows(Other, 30.0));
}

float ABLBot::Notice(const AActor* Other) const
{
	const FVector Eye = GetActorLocation() + FVector(0, 0, 55), To = Other->GetActorLocation() - Eye;
	const double Far = To.Size();
	if (Far > SightRange) { return 0.f; }
	const double Front = FVector::DotProduct(To.GetSafeNormal2D(), GetActorForwardVector());
	const float Zone = Front > SharpCos ? 1.f : Front > DullCos ? DullShare : Far < FeelRange ? 0.6f : 0.f;
	if (Zone <= 0.f) { return 0.f; }
	const bool bTop = Clear(this, Eye, Shows(Other, 40.0)), bLow = Clear(this, Eye, Other->GetActorLocation() - FVector(0, 0, 45));
	if (!bTop && !bLow) { return 0.f; }

	const float Speed = static_cast<float>(Other->GetVelocity().Size());
	const ACharacter* Walker = Cast<ACharacter>(Other);
	float Rate = Zone * FMath::Lerp(NoticeNear, NoticeFar, static_cast<float>(Far / SightRange));
	Rate *= (bTop && bLow ? 1.f : 0.6f) * FMath::GetMappedRangeValueClamped(FVector2f(0.f, 700.f), FVector2f(0.75f, 1.4f), Speed);
	if (Walker && Walker->GetCharacterMovement()->IsCrouching()) { Rate *= 0.6f; }
	if (const ABLCharacter* Hidden = Cast<ABLCharacter>(Other); Hidden && Hidden->GetKit()->IsInCover()) { Rate *= Hidden->IsLeaningOut() ? 0.7f : 0.35f; } // flat against the wall he is hard to make out
	if (Far > 700.0) { Rate *= ABLHazard::LightAt(GetWorld(), Other->GetActorLocation()); }
	static const float Sharper[] = { 0.7f, 1.f, 1.4f };
	return Rate * (Other->IsA<ABLCharacter>() ? Sharper[Skill()] : 1.f);
}

void ABLBot::Look(float Passed)
{
	AActor* Best = nullptr;
	double BestFar = TNumericLimits<double>::Max();
	const AActor* Glimpse = nullptr;
	float GlimpseSure = 0.35f; // less than this he does not trust his eyes
	const auto Consider = [&](AActor* Other)
	{
		FSuspect* Suspect = Suspects.FindByPredicate([Other](const FSuspect& One) { return One.Who.Get() == Other; });
		const float Rate = Notice(Other);
		if (Rate <= 0.f)
		{
			if (Suspect) { Suspect->Sure = FMath::Max(0.f, Suspect->Sure - ForgetRate * Passed); }
			return;
		}
		if (!Suspect) { Suspect = &Suspects.AddDefaulted_GetRef(); Suspect->Who = Other; }
		Suspect->Sure = FMath::Min(1.f, Suspect->Sure + Rate * Passed);
		if (Suspect->Sure >= 1.f)
		{
			const double Far = FVector::Dist(Other->GetActorLocation(), GetActorLocation()) * (Target.Get() == Other ? 0.75 : 1.0); // does not flit between two
			if (Far < BestFar) { Best = Other; BestFar = Far; }
		}
		else if (Suspect->Sure > GlimpseSure) { Glimpse = Other; GlimpseSure = Suspect->Sure; }
	};
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (It->IsAlive() && It->bAlly != bAlly) { Consider(*It); } }
	APawn* Player = bAlly ? nullptr : UGameplayStatics::GetPlayerPawn(this, 0);
	if (Player && !Player->IsHidden()) { Consider(Player); } // hidden while the main menu is open
	Suspects.RemoveAll([](const FSuspect& One) { const ABLBot* Bot = Cast<ABLBot>(One.Who.Get()); return !One.Who.IsValid() || One.Sure <= 0.f || (Bot && !Bot->IsAlive()); });

	const bool bSawBefore = bSeesTarget;
	bSeesTarget = Best != nullptr;
	if (Best)
	{
		if (!bSawBefore)
		{
			ShotLeft = FMath::Max(ShotLeft, 0.3f); // he still has to bring the gun up
			BurstLeft = 4;
			ThinkLeft = 0.f;
			if (!bKnowsTarget || GetWorld()->GetTimeSeconds() - LastSeenTime > 4.0) { Noise(GetWorld(), Best->GetActorLocation(), ShoutRange, this, EBLNoise::Shout); }
		}
		Target = Best;
		Learn(Best->GetActorLocation());
		LastGoing = Best->GetVelocity();
	}
	else if (Glimpse && !bKnowsTarget)
	{
		Clue = Glimpse->GetActorLocation();
		ClueWeight = FMath::Max(ClueWeight, GlimpseSure);
		ClueAt = GetWorld()->GetTimeSeconds();
	}
}

// ---------------------------------------------------------------- ears

void ABLBot::Noise(UWorld* World, const FVector& At, float Range, const AActor* By, EBLNoise Kind)
{
	for (TActorIterator<ABLBot> It(World); It; ++It)
	{
		if (It->IsAlive() && *It != By) { It->Hear(At, Range, By, Kind); }
	}
}

void ABLBot::Hear(const FVector& At, float Range, const AActor* By, EBLNoise Kind)
{
	const double Time = GetWorld()->GetTimeSeconds();
	const bool bFriend = By && SideOf(By) == SideOf(this);
	if (Kind == EBLNoise::Shout) // At is where the enemy is, not where the shout comes from
	{
		if (bFriend && !bKnowsTarget && FVector::Dist(By->GetActorLocation(), GetActorLocation()) < Range)
		{
			Learn(At);
			ThinkLeft = FMath::FRandRange(0.3f, 0.8f);
		}
		return;
	}
	if (bFriend) { return; } // he knows the sound of his own people
	double Far = FVector::Dist(At, GetActorLocation());
	if (Far > Range) { return; }
	const bool bWall = !Clear(this, GetActorLocation() + FVector(0, 0, 55), At + FVector(0, 0, 40));
	if (bWall) { Far /= WallShare; }
	if (Far > Range) { return; }

	const float Loud = 1.f - static_cast<float>(Far / Range);
	if (Kind == EBLNoise::Blast) { Suppress(0.45f * Loud); }
	if (bSeesTarget) { return; }
	const FVector Guess = At + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * (Far * (bWall ? 0.12 : 0.05)); // through a wall he can only tell roughly
	if (Kind == EBLNoise::Shot && By) { Learn(Guess); }
	else if (!bKnowsTarget && (Loud >= ClueWeight || Time - ClueAt > 4.0))
	{
		Clue = Guess;
		ClueWeight = FMath::Max(0.25f, Loud);
		ClueAt = Time;
	}
	ThinkLeft = FMath::Min(ThinkLeft, 0.12f);
}

void ABLBot::Learn(const FVector& At)
{
	bKnowsTarget = true;
	bArrived = false;
	LastKnown = At;
	LastSeenTime = GetWorld()->GetTimeSeconds();
}

void ABLBot::Forget()
{
	bKnowsTarget = bSeesTarget = bArrived = false;
	Target.Reset();
	ClueWeight = 0.f;
	ClueAt = -100.0;
}

// ---------------------------------------------------------------- mind

const ABLBot::FDeed& ABLBot::Info(EBLDeed Deed)
{
	static const FDeed Deeds[] =
	{
		{ TEXT("Patrol"),      0.0f, &ABLBot::BeginPatrol,      &ABLBot::StepPatrol },
		{ TEXT("Investigate"), 1.0f, &ABLBot::BeginInvestigate, &ABLBot::StepInvestigate },
		{ TEXT("Search"),      1.5f, &ABLBot::BeginSearch,      &ABLBot::StepSearch },
		{ TEXT("Hunt"),        0.5f, &ABLBot::BeginHunt,        &ABLBot::StepHunt },
		{ TEXT("Flank"),       1.5f, &ABLBot::BeginFlank,       &ABLBot::StepFlank },
		{ TEXT("Fight"),       0.6f, &ABLBot::BeginNothing,     &ABLBot::StepFight },
		{ TEXT("Cover"),       1.2f, &ABLBot::BeginCover,       &ABLBot::StepCover },
		{ TEXT("Regroup"),     1.5f, &ABLBot::BeginRegroup,     &ABLBot::StepRegroup },
		{ TEXT("Dodge"),       0.3f, &ABLBot::BeginNothing,     &ABLBot::StepDodge },
	};
	static_assert(UE_ARRAY_COUNT(Deeds) == static_cast<int32>(EBLDeed::Num));
	return Deeds[static_cast<int32>(Deed)];
}

bool ABLBot::FeelsDanger(FVector& OutAway) const
{
	for (TActorIterator<ABLGear> It(GetWorld()); It; ++It)
	{
		const FVector Away = GetActorLocation() - It->GetActorLocation();
		if (It->IsLiveGrenade() && Away.Size() < 550.0) { OutAway = Away.GetSafeNormal2D(); return true; }
	}
	return ABLHazard::Danger(GetWorld(), GetActorLocation(), OutAway);
}

const ABLBot* ABLBot::ClosestFriend(bool bFighting, double& OutFar) const
{
	const ABLBot* Best = nullptr;
	OutFar = TNumericLimits<double>::Max();
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (*It == this || It->bAlly != bAlly || !It->IsAlive() || (bFighting && !(It->bSeesTarget && FVector::Dist(It->LastKnown, LastKnown) < 700.0))) { continue; }
		const double Far = FVector::Dist2D(It->GetActorLocation(), GetActorLocation());
		if (Far < OutFar) { Best = *It; OutFar = Far; }
	}
	return Best;
}

/** How much the bot wants to do this now. Every number that shapes its character is in here. */
float ABLBot::Want(EBLDeed What) const
{
	const double Time = GetWorld()->GetTimeSeconds();
	const float Hurt = 1.f - Health / 100.f, Fear = FMath::Clamp(Stress * 0.55f + Hurt * 0.5f, 0.f, 1.f) / Bold;
	const bool bAlready = Deed == What && !bDone;
	const double Far = FVector::Dist2D(LastKnown, GetActorLocation());
	FVector Away;
	double FriendFar = 0.0;
	if (bHoldPosition && What != EBLDeed::Patrol && What != EBLDeed::Fight) { return 0.f; } // a marksman keeps his post
	switch (What)
	{
	case EBLDeed::Patrol:      return 0.10f;
	case EBLDeed::Investigate: return !bKnowsTarget && Time - ClueAt < ClueTime ? 0.25f + 0.35f * ClueWeight : 0.f;
	case EBLDeed::Search:      return bKnowsTarget && !bSeesTarget && bArrived ? 0.45f : 0.f;
	case EBLDeed::Hunt:        return bKnowsTarget && !bSeesTarget && !bArrived ? 0.56f * Bold - 0.22f * Fear : 0.f;
	case EBLDeed::Flank: // while a friend keeps him busy
		if (!bKnowsTarget || Time < NextFlankTime || Far < 700.0 || (bSeesTarget && Far < 1300.0) || (!bAlready && !ClosestFriend(true, FriendFar))) { return 0.f; }
		return 0.62f * Bold - 0.15f * Fear + (bSeesTarget ? 0.04f : 0.f);
	case EBLDeed::Fight:       return bSeesTarget ? 0.72f - 0.26f * Fear : 0.f;
	case EBLDeed::Cover:
		if (bAlready) { return 0.90f; }
		if (!bKnowsTarget || Time < NextCoverTime) { return 0.f; }
		return FMath::Min(0.92f, 0.95f * FMath::SmoothStep(0.40f, 0.72f, Hurt) / Bold + 0.60f * FMath::SmoothStep(0.55f, 1.f, Stress) + (ReloadLeft > 0.f && bSeesTarget ? 0.42f : 0.f));
	case EBLDeed::Regroup:
		if (Stress < 0.45f && !bAlready) { return 0.f; }
		return ClosestFriend(false, FriendFar) && FriendFar > 1100.0 ? 0.30f + 0.38f * Fear : 0.f;
	case EBLDeed::Dodge:       return FeelsDanger(Away) ? 3.f : 0.f;
	default:                   return 0.f;
	}
}

void ABLBot::Think()
{
	const double Time = GetWorld()->GetTimeSeconds();
	if (bKnowsTarget && !bSeesTarget && ((bArrived && Time > SearchUntil) || Time - LastSeenTime > KnowLongest)) { Forget(); }

	EBLDeed Best = EBLDeed::Patrol;
	float BestWant = -1.f, Now = 0.f;
	for (int32 Index = 0; Index < static_cast<int32>(EBLDeed::Num); ++Index)
	{
		const EBLDeed What = static_cast<EBLDeed>(Index);
		float Much = Want(What);
		if (What == Deed) { Now = Much; Much += Much > 0.f && !bDone ? 0.07f : 0.f; } // a little loyalty, so it does not dither
		if (Much > BestWant) { Best = What; BestWant = Much; }
	}
	const bool bUrgent = Best == EBLDeed::Dodge || Best == EBLDeed::Cover || (Best == EBLDeed::Fight && Deed != EBLDeed::Cover && Deed != EBLDeed::Flank);
	if (Best != Deed && (bUrgent || bDone || Now <= 0.f || Time - DeedSince >= Info(Deed).Least)) { Change(Best); }
	else if (bDone) { Change(Deed); }
}

void ABLBot::Change(EBLDeed New)
{
	if (CVarThoughts.GetValueOnGameThread() > 0 && New != Deed)
	{
		UE_LOG(LogTemp, Display, TEXT("BOTMIND %.1f %s %s > %s  health %.0f stress %.2f sees %d knows %d"), GetWorld()->GetTimeSeconds(), *Label, Info(Deed).Name, Info(New).Name, Health, Stress, bSeesTarget ? 1 : 0, bKnowsTarget ? 1 : 0);
		if (CVarThoughts.GetValueOnGameThread() > 1) { DrawDebugString(GetWorld(), FVector(0, 0, 120), Info(New).Name, this, bAlly ? FColor::Cyan : FColor::Orange, 4.f, true); }
	}
	if (Deed == EBLDeed::Flank && New != Deed) { NextFlankTime = GetWorld()->GetTimeSeconds() + 6.0; }
	Deed = New;
	DeedSince = GetWorld()->GetTimeSeconds();
	bDone = false;
	Pause = 0.f;
	(this->*Info(New).Begin)();
}

// ---------------------------------------------------------------- the deeds

/** Turns the head from side to side. */
FVector ABLBot::LookAround() const
{
	const double T = GetWorld()->GetTimeSeconds() - DeedSince + Bold * 9.0;
	return FRotator(0.0, GetActorRotation().Yaw + FMath::Sin(T * 1.9) * 55.0, 0.0).Vector();
}

FVector ABLBot::Ahead() const { return Path.IsEmpty() ? GetActorForwardVector() : (Path[0] - GetActorLocation()).GetSafeNormal2D(); }

void ABLBot::BeginPatrol() { Path.Reset(); Pause = bHoldPosition ? 0.f : FMath::FRandRange(0.f, 0.6f); }

FVector ABLBot::StepPatrol(float DeltaSeconds)
{
	if (bHoldPosition)
	{
		const FVector ToHome = Home - GetActorLocation();
		if (ToHome.Size2D() > 40.0) { GetCharacterMovement()->MaxWalkSpeed = PatrolSpeed; AddMovementInput(ToHome.GetSafeNormal2D()); }
		return GetWorld()->GetTimeSeconds() - ClueAt < ClueTime ? Clue - GetActorLocation() : HomeRotation.Vector();
	}
	if (FollowPath(PatrolSpeed)) { return Ahead(); }
	Pause -= DeltaSeconds;
	if (Pause <= 0.f)
	{
		Pause = FMath::FRandRange(0.6f, 2.f);
		if (const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>()) { GoTo(Mode->RandomNavPoint()); }
	}
	return LookAround();
}

void ABLBot::BeginInvestigate() { GoTo(Clue); }

FVector ABLBot::StepInvestigate(float DeltaSeconds)
{
	if (FVector::Dist2D(Heading, Clue) > 300.0) { GoTo(Clue); Pause = 0.f; }
	if (FollowPath(WarySpeed)) { return Ahead(); }
	Pause += DeltaSeconds;
	if (Pause > 2.2f) { ClueWeight = 0.f; ClueAt = -100.0; bDone = true; } // nothing there
	return Pause < 0.7f ? Clue - GetActorLocation() : LookAround();
}

void ABLBot::BeginHunt() { GoTo(LastKnown); }

FVector ABLBot::StepHunt(float DeltaSeconds)
{
	if (FVector::Dist2D(Heading, LastKnown) > 250.0) { GoTo(LastKnown); }
	if (FollowPath(HuntSpeed)) { return Ahead(); }
	bArrived = true;
	SearchUntil = GetWorld()->GetTimeSeconds() + SearchTime;
	return LastKnown - GetActorLocation();
}

/** Looks where he may have gone: first the way he ran, then around. */
void ABLBot::BeginSearch()
{
	const FVector Ran = LastGoing.GetClampedToMaxSize2D(900.0) * 1.3;
	GoTo(LastKnown + Ran + FRotator(0.0, FMath::FRandRange(0.0, 360.0), 0.0).Vector() * FMath::FRandRange(250.0, 800.0));
	LastGoing = FVector::ZeroVector;
}

FVector ABLBot::StepSearch(float DeltaSeconds)
{
	if (FollowPath(WarySpeed)) { return Ahead(); }
	Pause += DeltaSeconds;
	if (Pause > 1.2f) { bDone = true; } // the next spot
	return LookAround();
}

void ABLBot::BeginFlank()
{
	Path.Reset();
	const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>();
	const FVector FromHim = (GetActorLocation() - LastKnown).GetSafeNormal2D();
	FVector Best = FVector::ZeroVector;
	double BestFar = TNumericLimits<double>::Max();
	for (int32 Try = 0; Mode && Try < 24; ++Try)
	{
		const FVector Place = Mode->RandomNavPoint(), Off = Place - LastKnown;
		const double Turn = FVector::DotProduct(Off.GetSafeNormal2D(), FromHim), Far = FVector::Dist2D(Place, GetActorLocation());
		// To the side of him or behind, close enough to matter, with a line to where he stands
		if (Off.Size2D() < 500.0 || Off.Size2D() > 1600.0 || Turn > 0.45 || Far > BestFar || !Clear(this, Place, LastKnown + FVector(0, 0, 30))) { continue; }
		Best = Place;
		BestFar = Far;
	}
	if (BestFar < 1e6) { GoTo(Best); }
	if (Path.IsEmpty()) { NextFlankTime = GetWorld()->GetTimeSeconds() + 4.0; bDone = true; }
}

FVector ABLBot::StepFlank(float DeltaSeconds)
{
	if (FollowPath(HuntSpeed + 90.f)) { return bSeesTarget ? LastKnown - GetActorLocation() : Ahead(); }
	NextFlankTime = GetWorld()->GetTimeSeconds() + 7.0;
	bDone = true;
	return LastKnown - GetActorLocation();
}

FVector ABLBot::StepFight(float DeltaSeconds)
{
	const FVector To = LastKnown - GetActorLocation();
	const double Far = To.Size2D();
	if (!bHoldPosition && Far > FightFar)
	{
		if (FVector::Dist2D(Heading, LastKnown) > 250.0 || Path.IsEmpty()) { GoTo(LastKnown); }
		if (FollowPath(HuntSpeed)) { return To; }
	}
	else { Path.Reset(); }

	StrafeLeft -= DeltaSeconds;
	if (StrafeLeft <= 0.f)
	{
		StrafeLeft = FMath::FRandRange(0.6f, 1.5f);
		StrafeSide = FMath::RandBool() ? 1.f : -1.f;
	}
	const FVector Forward = To.GetSafeNormal2D();
	FVector Step = FVector::CrossProduct(FVector::UpVector, Forward) * StrafeSide;
	if (bHoldPosition)
	{
		const FVector Out = GetActorLocation() - Home;
		if (Out.Size2D() > 110.0) { Step = -Out.GetSafeNormal2D(); } // do not strafe off the roof
	}
	else if (Far < FightNear) { Step -= Forward * 0.9; }
	GetCharacterMovement()->MaxWalkSpeed = StrafeSpeed * FMath::Lerp(1.f, 1.35f, Stress);
	AddMovementInput(Step.GetSafeNormal2D());
	return To;
}

void ABLBot::BeginCover()
{
	Path.Reset();
	const ABLGameMode* Mode = GetWorld()->GetAuthGameMode<ABLGameMode>();
	FVector Spot;
	if (Mode && Mode->FindHiddenPoint(GetActorLocation(), LastKnown, CoverRange, Spot)) { GoTo(Spot); return; }
	NextCoverTime = GetWorld()->GetTimeSeconds() + 3.0; // nowhere to go: stand and fight
	bDone = true;
}

FVector ABLBot::StepCover(float DeltaSeconds)
{
	if (FollowPath(CoverSpeed)) { return Ahead(); }
	const double Time = GetWorld()->GetTimeSeconds();
	if ((Health > 85.f && Stress < 0.35f && ReloadLeft <= 0.f) || Time - DeedSince > CoverLongest) // healed, or hidden for long enough
	{
		NextCoverTime = Time + 4.0;
		bDone = true;
	}
	return LastKnown - GetActorLocation();
}

void ABLBot::BeginRegroup()
{
	double Far = 0.0;
	if (const ABLBot* Friend = ClosestFriend(false, Far)) { GoTo(Friend->GetActorLocation()); }
}

FVector ABLBot::StepRegroup(float DeltaSeconds)
{
	double Far = 0.0;
	const ABLBot* Friend = ClosestFriend(false, Far);
	if (Friend && Far > 450.0 && FollowPath(HuntSpeed)) { return bSeesTarget ? LastKnown - GetActorLocation() : Ahead(); }
	Stress = FMath::Max(0.f, Stress - 0.3f); // not alone any more
	bDone = true;
	return Ahead();
}

FVector ABLBot::StepDodge(float DeltaSeconds)
{
	FVector Away;
	if (!FeelsDanger(Away)) { bDone = true; return GetActorForwardVector(); }
	GetCharacterMovement()->MaxWalkSpeed = CoverSpeed;
	AddMovementInput(Away);
	return Away;
}
