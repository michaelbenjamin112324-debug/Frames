#include "BLBullets.h"
#include "BLBot.h"
#include "BLRagdoll.h"
#include "BLCharacter.h"
#include "BLFx.h"
#include "BLScenery.h"
#include "BLSounds.h"
#include "BLStreet.h"
#include "Components/CapsuleComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

static constexpr float LongestStep = 1.f / 120.f;
static constexpr float FirstStep = 1.f / 60.f;      // flown at once, so a point-blank shot lands in the frame it is fired
static constexpr double Reach = 25000.0;            // cm, then it is gone
static constexpr double NearMissAt = 150.0;         // cm
static constexpr double FlatEnough = 0.20;          // sine of the angle to the wall: below it a bullet may bounce

ABLBullets::ABLBullets() { PrimaryActorTick.bCanEverTick = true; }

ABLBullets* ABLBullets::Get(UWorld* World)
{
	static TWeakObjectPtr<ABLBullets> Last;
	if (!World) { return nullptr; }
	if (Last.IsValid() && Last->GetWorld() == World) { return Last.Get(); }
	TActorIterator<ABLBullets> Found(World);
	Last = Found ? *Found : World->SpawnActor<ABLBullets>();
	return Last.Get();
}

void ABLBullets::Fire(UWorld* World, const FBLShot& Shot)
{
	ABLBullets* Air = Get(World);
	if (!Air) { return; }
	FRound Round;
	static_cast<FBLShot&>(Round) = Shot;
	Round.At = Shot.From;
	Round.Side = ABLBot::SideOf(Shot.By.Get());
	// The sights are set so that the bullet falls through the aim point at that distance
	const FVector Level(Shot.Way.X, Shot.Way.Y, 0.0);
	const FVector Way = (Shot.Way + FVector(0.0, 0.0, Shot.Flight.Lift() * Level.Size())).GetSafeNormal();
	Round.Velocity = Way * (Shot.Flight.Speed * 100.0);
	if (Air->Fly(Round, FirstStep)) { Air->Rounds.Add(MoveTemp(Round)); }
}

void ABLBullets::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// A hit can kill, and a death can fire more: work on a copy of the list
	TArray<FRound> Flying = MoveTemp(Rounds);
	Rounds.Reset();
	for (FRound& Round : Flying)
	{
		if (Fly(Round, DeltaSeconds)) { Rounds.Add(MoveTemp(Round)); }
	}
}

bool ABLBullets::Fly(FRound& Round, float DeltaSeconds)
{
	const FVector Before = Round.At;
	const double GoneBefore = Round.Gone;
	const int32 Steps = FMath::Max(1, FMath::CeilToInt32(DeltaSeconds / LongestStep));
	bool bOn = true;
	for (int32 Index = 0; Index < Steps && bOn; ++Index) { bOn = Step(Round, DeltaSeconds / Steps); }

	// The streak runs from the barrel and joins the true path within ten metres
	const FVector Off = Round.Tip - Round.From;
	const auto Seen = [&Off](const FVector& At, double Gone) { return At + Off * FMath::Max(0.0, 1.0 - Gone / 1000.0); };
	if (!Round.bBounced || Round.Gone - GoneBefore > 100.0) { ABLFx::Tracer(GetWorld(), Seen(Before, GoneBefore), Seen(Round.At, Round.Gone), Round.Color * (0.35f + 0.65f * Round.Keep)); }

	if (!bOn)
	{
		if (ABLCharacter* Player = Cast<ABLCharacter>(Round.By.Get())) { Player->ShotSpent(Round.Id); }
	}
	return bOn;
}

bool ABLBullets::Step(FRound& Round, float DeltaSeconds)
{
	Round.Age += DeltaSeconds;
	Round.Velocity -= Round.Velocity * (Round.Velocity.Size() / 100.0 * Round.Flight.Drag * DeltaSeconds);
	Round.Velocity.Z -= BLWeapons::Gravity * 100.0 * DeltaSeconds;
	const FVector From = Round.At;
	FVector To = From + Round.Velocity * DeltaSeconds;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(BLShot), true, Round.By.Get());
	if (!Cast<ABLCharacter>(Round.By.Get())) // a bot's bullet never stops at his own people
	{
		for (TActorIterator<ABLBot> It(GetWorld()); It; ++It) { if (ABLBot::SideOf(*It) == Round.Side) { Params.AddIgnoredActor(*It); } }
	}
	FHitResult Hit;
	const bool bHit = GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params);
	if (bHit) { To = Hit.ImpactPoint; }

	// The player has no blocks that stop bullets, only his capsule
	ABLCharacter* Player = Cast<ABLCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Round.Side == 2 && !Player->IsHidden())
	{
		const FVector Tall(0.0, 0.0, Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - 30.0), Middle = Player->GetActorLocation();
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Middle - Tall, Middle + Tall, A, B);
		bool bStruck = FVector::Dist(A, B) < 33.0;
		if (!bStruck && Player->IsLeaningOut()) // what he sticks out of his cover
		{
			FMath::SegmentDistToSegmentSafe(From, To, Player->EyeAt() - FVector(0, 0, 34), Player->EyeAt() - FVector(0, 0, 4), A, B);
			bStruck = FVector::Dist(A, B) < 17.0;
		}
		if (bStruck)
		{
			Round.Gone += FVector::Dist(From, A);
			Round.At = A;
			FHitResult Body(Player, Player->GetCapsuleComponent(), A, (A - B).GetSafeNormal());
			UGameplayStatics::ApplyPointDamage(Player, Round.Damage * Round.Keep * Round.Flight.Left(static_cast<float>(Round.Gone / 100.0)), Round.Velocity.GetSafeNormal(), Body, nullptr, Round.By.Get(), nullptr);
			return false;
		}
	}
	NearMiss(Round, To);
	Round.Gone += FVector::Dist(From, To);
	Round.At = To;
	if (!bHit) { return Round.Gone < Reach && Round.Age < 3.f && Round.Velocity.SizeSquared() > FMath::Square(4000.0); }

	Land(Round, Hit);
	const FVector Way = Round.Velocity.GetSafeNormal();
	const double Into = -FVector::DotProduct(Way, Hit.ImpactNormal);
	const AActor* Struck = Hit.GetActor();
	const bool bHard = Struck && !Struck->IsA<APawn>() && !Struck->IsA<ABLHazard>() && !Struck->IsA<ABLProp>() && !Struck->IsA<ABLRagdoll>() && Hit.GetComponent();
	if (!bHard || Round.bBounced || Round.Stats.Gun.Pellets > 1 || Into > FlatEnough || FMath::FRand() > 0.6f) { return false; }
	Round.bBounced = true; // goes on at a flat angle with half its force
	Round.Keep *= 0.5f;
	Round.Velocity = (Way + Hit.ImpactNormal * (Into * 1.7) + FMath::VRand() * 0.04).GetSafeNormal() * (Round.Velocity.Size() * 0.6);
	Round.At = To + Hit.ImpactNormal * 1.5;
	UBLSounds::PlayAt(this, TEXT("Clink"), To, 0.35f);
	return true;
}

void ABLBullets::Land(FRound& Round, const FHitResult& Hit)
{
	AActor* Struck = Hit.GetActor();
	if (const ABLRagdoll* Lying = Cast<ABLRagdoll>(Struck); Lying && Lying->GetSoldier()) { Struck = Lying->GetSoldier(); }
	const FVector Way = Round.Velocity.GetSafeNormal(), At = Hit.ImpactPoint;
	const float Metres = static_cast<float>(Round.Gone / 100.0);
	const bool bPellet = Round.Stats.Gun.Pellets > 1;
	AActor* By = Round.By.Get();
	ABLCharacter* Player = Cast<ABLCharacter>(By);

	if (ABLHazard* Hazard = Cast<ABLHazard>(Struck))
	{
		ABLFx::Burst(GetWorld(), EBLBurst::Prop, At, Hit.ImpactNormal);
		Hazard->Struck(Round.Damage > 0.f ? Round.Damage * 2.f : Round.Stats.DamageAt(Metres) * Round.Keep, By);
	}
	else if (ABLBot* Bot = Cast<ABLBot>(Struck); Bot && Round.Side != 0 && ABLBot::SideOf(Bot) != Round.Side)
	{
		if (Player) { Player->Strike(Bot, Hit, Way, Metres, Round.Keep, Round); }
		else
		{
			ABLFx::Burst(GetWorld(), EBLBurst::Armor, At, Hit.ImpactNormal);
			UGameplayStatics::ApplyPointDamage(Bot, Round.Damage * Round.Keep * Round.Flight.Left(Metres), Way, Hit, nullptr, By, nullptr);
		}
	}
	else if (ABLProp* Prop = Cast<ABLProp>(Struck))
	{
		Prop->Shove((Way + FVector(0, 0, 0.25)) * (bPellet ? 65.0 : 230.0) * Round.Keep, At, By);
		ABLFx::Burst(GetWorld(), EBLBurst::Prop, At, Hit.ImpactNormal);
	}
	else if (ABLRagdoll* Dead = Cast<ABLRagdoll>(Struck))
	{
		Dead->Shot(Hit.GetComponent(), (Way + FVector(0, 0, 0.3)) * (bPellet ? 160.0 : 520.0) * Round.Keep, At);
		ABLFx::Burst(GetWorld(), EBLBurst::Armor, At, Hit.ImpactNormal);
	}
	else { ABLFx::Burst(GetWorld(), bPellet || !Player ? EBLBurst::Pellet : EBLBurst::Wall, At, Hit.ImpactNormal); }
}

/** A bullet that passes close is felt: the player hears it, a bot keeps its head down. */
void ABLBullets::NearMiss(FRound& Round, const FVector& To)
{
	const auto Close = [&](const AActor* Who)
	{
		if (Round.Passed.Contains(Who)) { return false; }
		const FVector Head = Who->GetActorLocation() + FVector(0, 0, Who->IsA<ABLBot>() ? 80 : 45);
		if (FVector::Dist(FMath::ClosestPointOnSegment(Head, Round.At, To), Head) > NearMissAt) { return false; }
		Round.Passed.Add(Who);
		return true;
	};
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (It->IsAlive() && Round.Side != 0 && ABLBot::SideOf(*It) != Round.Side && Close(*It)) { It->Suppress(Round.Stats.Gun.Pellets > 1 ? 0.04f : 0.10f); }
	}
	ABLCharacter* Player = Cast<ABLCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (Player && Round.Side == 2 && !Player->IsHidden() && Round.Gone > 300.0 && Close(Player))
	{
		UBLSounds::PlayAt(this, TEXT("Whiz"), FMath::ClosestPointOnSegment(Player->GetActorLocation(), Round.At, To), 0.5f);
		Player->Shake(0.22f);
	}
}
