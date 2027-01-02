#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "BLBot.generated.h"

class ABLHazard;
class UBLBody;
class UStaticMeshComponent;

/** What a bot can hear. */
enum class EBLNoise : uint8 { Step, Shot, Blast, Clatter, Shout };

/** What a bot can be doing. One state each, see ABLBot::Info. */
enum class EBLDeed : uint8 { Patrol, Investigate, Search, Hunt, Flank, Fight, Cover, Regroup, Dodge, Num };

/**
 * A soldier for either team.
 * Senses (BLBotMind.cpp): a sharp cone ahead, a dull one to the sides, ears that walls muffle. Somebody has to be in view for a
 *   moment before he is recognised: longer far away, in the dark, crouched or at the edge of the eye.
 * Mind (BLBotMind.cpp): a few times a second every deed gets a score from what the bot knows and feels, and the best one wins.
 * Deeds: a table of states, each with a start and a step.
 * Body, gun, life and death are in BLBot.cpp.
 * Console:  bl.BotThoughts 1  logs every change of mind,  2  also writes it over their heads.
 */
UCLASS()
class FRAMES_API ABLBot : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ABLBot(const FObjectInitializer& ObjectInitializer);
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;

	// Set right after spawning
	bool bAlly = false;
	bool bHoldPosition = false; // rooftop shooters stay near their post

	bool IsAlive() const { return DeadLeft <= 0.f; }
	/** Knocked off his feet by a blast, or just getting up: alive, but he does nothing. */
	bool IsDown() const;
	/** Takes his feet away. Push in cm/s. */
	void Knock(const FVector& Push, const FVector& HitAt);
	void ResetForMatch();
	/** Drops the planned route; the next step makes a new one from where the bot stands. */
	void ForgetPath() { Path.Reset(); bRepath = true; }
	/** Everyone close enough hears it. Range in cm, in the open. By may be null: a noise nobody made. */
	static void Noise(UWorld* World, const FVector& At, float Range, const AActor* By, EBLNoise Kind);
	/** 1 the player and his team, 2 the enemy, 0 nobody. */
	static int32 SideOf(const AActor* Who);
	/** A bullet passed close by. */
	void Suppress(float Amount) { Stress = FMath::Min(1.f, Stress + Amount); }
	bool IsHead(const UPrimitiveComponent* Part) const;
	const TCHAR* GetDeedName() const { return Info(Deed).Name; }
	float GetStress() const { return Stress; }
	/** 0 knows nothing of Who, 1 has recognised him, 2 is looking at him. */
	float SureOf(const AActor* Who) const;
	// Read by the HUD
	FString Label = TEXT("Soldier");
	int32 Score = 0;
	int32 Kills = 0;
	int32 Deaths = 0;
	int32 Assists = 0;
	void CreditKill() { ++Kills; Score += 100; Stress = FMath::Max(0.f, Stress - 0.35f); }
	float GetHealthFraction() const;
	double GetLastPlayerHit() const { return LastPlayerHit; }

private:
	// ---- Senses
	struct FSuspect
	{
		TWeakObjectPtr<AActor> Who;
		float Sure = 0.f; // 1 recognised
	};
	void Look(float Passed);
	/** How fast this bot becomes sure of Other, per second. 0 when it cannot see him. */
	float Notice(const AActor* Other) const;
	void Hear(const FVector& At, float Range, const AActor* By, EBLNoise Kind);
	bool CanSee(const AActor* Other) const;
	/** Hanging at an edge or leaning out of cover: only his head and gun show. */
	static bool HeadOnly(const AActor* Other);
	/** The part of him to look at and to aim for, Up cm above his middle when he stands free. */
	static FVector Shows(const AActor* Other, double Up);
	/** An enemy is about here. */
	void Learn(const FVector& At);
	void Forget();

	// ---- Mind
	struct FDeed
	{
		const TCHAR* Name;
		float Least; // seconds before it lets go for something that can wait
		void (ABLBot::*Begin)();
		FVector (ABLBot::*Step)(float DeltaSeconds); // returns where to face
	};
	static const FDeed& Info(EBLDeed Deed);
	void Think();
	float Want(EBLDeed Deed) const;
	void Change(EBLDeed New);
	bool FeelsDanger(FVector& OutAway) const;
	const ABLBot* ClosestFriend(bool bFighting, double& OutFar) const;

	void BeginNothing() {}
	void BeginPatrol();
	void BeginInvestigate();
	void BeginSearch();
	void BeginHunt();
	void BeginFlank();
	void BeginCover();
	void BeginRegroup();
	FVector StepPatrol(float DeltaSeconds);
	FVector StepInvestigate(float DeltaSeconds);
	FVector StepSearch(float DeltaSeconds);
	FVector StepHunt(float DeltaSeconds);
	FVector StepFlank(float DeltaSeconds);
	FVector StepFight(float DeltaSeconds);
	FVector StepCover(float DeltaSeconds);
	FVector StepRegroup(float DeltaSeconds);
	FVector StepDodge(float DeltaSeconds);
	FVector LookAround() const;

	// ---- Body
	void GoTo(const FVector& Goal);
	/** False when there is nowhere left to go. */
	bool FollowPath(float Speed);
	FVector Ahead() const;
	void Shoot(float DeltaSeconds);
	/** Now and then a grenade towards somebody who has gone behind something. */
	void Lob(float DeltaSeconds);
	/** 0 easy, 1 normal, 2 hard. Only for enemies of the player. */
	int32 Skill() const;
	void SetAlive(bool bAlive);
	void Revive();
	void Animate(float DeltaSeconds);
	UStaticMeshComponent* AddPart(const TCHAR* Name, const TCHAR* Shape, const FVector& Location, const FVector& SizeCm);

	/** The plates everyone sees. The blocks below it catch the bullets, and are only visible while the models are missing. */
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBLBody> Body;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Head;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Visor;

	// What it knows
	TArray<FSuspect> Suspects;
	TWeakObjectPtr<AActor> Target;
	bool bSeesTarget = false;
	bool bKnowsTarget = false;
	bool bArrived = false;                      // stood at LastKnown and found nobody
	FVector LastKnown = FVector::ZeroVector;
	FVector LastGoing = FVector::ZeroVector;    // which way he ran
	double LastSeenTime = -100.0;
	FVector Clue = FVector::ZeroVector;         // a noise or a glimpse, nothing certain
	float ClueWeight = 0.f;
	double ClueAt = -100.0;

	// What it feels
	float Health = 100.f;
	float Stress = 0.f;                         // 0 calm, 1 pinned down
	float Bold = 1.f;                           // its nature, 0.8 to 1.2
	double LastHurtTime = -100.0;
	double LastPlayerHit = -100.0;

	// What it does
	EBLDeed Deed = EBLDeed::Patrol;
	double DeedSince = 0.0;
	bool bDone = false;                         // this deed has run its course
	double NextCoverTime = 0.0;
	double NextFlankTime = 0.0;
	double SearchUntil = 0.0;
	TArray<FVector> Path;
	FVector Heading = FVector::ZeroVector;
	bool bRepath = false;
	float StuckFor = 0.f;
	float Pause = 0.f;
	FVector Home = FVector::ZeroVector;
	FRotator HomeRotation = FRotator::ZeroRotator;
	float DeadLeft = 0.f;
	/** False while there is no floor under him. */
	bool StandUp();
	/** Puts the blocks that stop bullets on the joints, so they are where the body is. */
	void FitBlocks();
	/** A gust that does not take his feet away: he is lifted, sails and lands. */
	void Stagger(const FVector& Push);
	TWeakObjectPtr<class ABLRagdoll> Fallen; // where he lies while he is down
	FVector KnockedFrom = FVector::ZeroVector;
	float ThinkLeft = 0.f;
	float LookLeft = 0.f;
	float StrafeLeft = 0.f;
	float StrafeSide = 1.f;

	// The gun
	float ShotLeft = 0.5f;
	int32 BurstLeft = 4;
	int32 Rounds = 28;
	float ReloadLeft = 0.f;
	TWeakObjectPtr<ABLHazard> Shortcut;         // a barrel next to the target
	float NadeLeft = 12.f;

	// The walk
	float Stride = 0.f;
	float StepAt = 0.f;
	float ShownSpeed = 0.f;
	float ShownWay = 0.f;
	float ShownAim = 0.f;
	float AirFor = 0.f;
	FVector WasGoing = FVector::ZeroVector, ShownPull = FVector::ZeroVector; // cm/s and cm/s2
	float Gone = 0.f;
};
