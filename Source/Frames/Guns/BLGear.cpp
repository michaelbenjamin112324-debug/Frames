#include "BLGear.h"
#include "BLJolt.h"
#include "BLBot.h"
#include "BLCharacter.h"
#include "BLFx.h"
#include "BLGraffiti.h"
#include "BLLook.h"
#include "BLSounds.h"
#include "BLStreet.h"
#include "BLWeaponData.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/WorldSettings.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

static UStaticMesh* GearCube = nullptr;

ABLGear::ABLGear()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	GearCube = Cube.Object;
}

UStaticMeshComponent* ABLGear::Box(const FVector& Place, const FVector& Size, const FLinearColor& Color, bool bGlow, const FRotator& Turn)
{
	UStaticMeshComponent* Part = NewObject<UStaticMeshComponent>(this);
	Part->SetupAttachment(GetRootComponent());
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetStaticMesh(GearCube);
	BLLook::OnlyForShow(Part, true);
	Part->SetRelativeLocation(Place);
	Part->SetRelativeRotation(Turn);
	Part->SetRelativeScale3D(Size / 100.0);
	Part->RegisterComponent();
	if (bGlow) { BLLook::Glow(Part, Color, 10.f); }
	else { BLLook::Paint(Part, Color, EBLSurface::Steel, 0.6f); }
	return Part;
}

/** Drawn along X, in centimetres. */
void ABLGear::Shape(int32 InKind)
{
	Kind = InKind;
	const FLinearColor Steel(0.55f, 0.58f, 0.60f), Black(0.02f, 0.021f, 0.024f), Olive(0.05f, 0.075f, 0.02f), Tape(0.70f, 0.09f, 0.01f);
	if (Kind == BLWeapons::Knife)
	{
		Box(FVector(12, 0, 0), FVector(20, 0.7, 5), Steel);
		Box(FVector(24, 0, 0.6), FVector(6, 0.6, 3), Steel, false, FRotator(24.f, 0.f, 0.f));
		Box(FVector(1, 0, 0), FVector(2, 3, 10), Black);
		Box(FVector(-8, 0, 0), FVector(15, 2.4, 4), Black);
		Box(FVector(-8, 0, 0), FVector(3, 2.8, 4.4), Tape);
	}
	else if (Kind == BLWeapons::Grenade)
	{
		Box(FVector(0, 0, 0), FVector(8.5, 8.5, 11), Olive);
		Box(FVector(0, 0, 0), FVector(8.5, 8.5, 11), Olive, false, FRotator(0.f, 45.f, 0.f));
		Box(FVector(0, 0, 0), FVector(9.2, 9.2, 1.4), Black);
		Box(FVector(0, 0, 8), FVector(3.6, 3.6, 4), Black);
		Box(FVector(4.6, 0, 4), FVector(1.4, 2.2, 11), Steel, false, FRotator(-10.f, 0.f, 0.f));
		Lamp = Box(FVector(0, 0, 11), FVector(2.4, 2.4, 2.4), bFoe ? FLinearColor(1.f, 0.10f, 0.02f) : FLinearColor(0.05f, 0.6f, 1.f), true);
	}
	else
	{
		for (int32 Index = -2; Index <= 2; ++Index)
		{
			const double Bend = Index * 0.2;
			Box(FVector(FMath::Cos(Bend) * 25 - 25, FMath::Sin(Bend) * 25, 14), FVector(4.2, 5.6, 13), Olive, false, FRotator(0.f, static_cast<float>(FMath::RadiansToDegrees(Bend)), 0.f));
		}
		Box(FVector(2.2, 0, 15.5), FVector(0.8, 13, 2.4), Tape);
		for (const double Y : { -9.0, 9.0 }) { Box(FVector(-1, Y, 4), FVector(1, 1, 9), Black); }
		for (const float Turn : { -50.f, 0.f, 50.f })
		{
			const FVector Way = FRotator(0.f, Turn, 0.f).Vector();
			UStaticMeshComponent* Beam = Box(Way * 130.0 + FVector(0, 0, 17), FVector(260, 0.4, 0.4), FLinearColor(1.f, 0.08f, 0.02f), true, FRotator(0.f, Turn, 0.f));
			Beam->SetCastShadow(false);
			Beam->SetVisibility(false);
			Beams.Add(Beam);
		}
	}
}

ABLGear* ABLGear::Throw(UWorld* World, int32 InKind, AActor* By, const FVector& From, const FVector& Speed, float Seconds)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABLGear* Item = World ? World->SpawnActor<ABLGear>(From, Speed.Rotation(), Params) : nullptr;
	if (!Item) { return nullptr; }
	const ABLBot* Bot = Cast<ABLBot>(By);
	Item->Thrower = By;
	Item->bFoe = Bot && !Bot->bAlly;
	Item->Velocity = Speed;
	Item->Fuse = FMath::Max(0.02f, Seconds);
	Item->Shape(InKind);
	return Item;
}

ABLGear* ABLGear::Plant(UWorld* World, AActor* By, const FVector& Floor, float Yaw)
{
	for (TActorIterator<ABLGear> It(World); It; ++It) { if (It->Kind == BLWeapons::Claymore && It->Thrower == By) { It->Destroy(); } } // one at a time
	ABLGear* Item = Throw(World, BLWeapons::Claymore, By, Floor, FRotator(0.f, Yaw, 0.f).Vector(), 1.f);
	if (Item) { Item->Velocity = FVector::ZeroVector; }
	return Item;
}

void ABLGear::Clean(UWorld* World)
{
	if (!World) { return; }
	for (TActorIterator<ABLGear> It(World); It; ++It) { It->Destroy(); }
}

bool ABLGear::IsLiveGrenade() const { return Kind == BLWeapons::Grenade; }

void ABLGear::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Kind == BLWeapons::Knife) { TickKnife(DeltaSeconds); }
	else if (Kind == BLWeapons::Grenade) { TickGrenade(DeltaSeconds); }
	else { TickClaymore(); }
}

static bool TraceArena(const UWorld* World, const FVector& From, const FVector& To, FHitResult& Hit)
{
	return World->LineTraceSingleByObjectType(Hit, From, To, FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BLGear), false));
}

AActor* ABLGear::StabAlong(const FVector& From, const FVector& To, FVector& OutAt, bool& bOutHead) const
{
	AActor* Best = nullptr;
	double Nearest = TNumericLimits<double>::Max();
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (It->bAlly || !It->IsAlive()) { continue; }
		// His body as an upright line, a little generous
		const FVector Low = It->GetActorLocation() - FVector(0, 0, 70), High = It->GetActorLocation() + FVector(0, 0, 68);
		FVector A, B;
		FMath::SegmentDistToSegmentSafe(From, To, Low, High, A, B);
		const double Far = FVector::Dist(From, A);
		if (FVector::Dist(A, B) < 34.0 && Far < Nearest) { Best = *It; Nearest = Far; OutAt = A; bOutHead = B.Z > High.Z - 32.0; }
	}
	return Best;
}

void ABLGear::TickKnife(float DeltaSeconds)
{
	ABLCharacter* Player = Cast<ABLCharacter>(Thrower.Get());
	if (bStuck)
	{
		if (Player && FVector::Dist(Player->GetActorLocation(), GetActorLocation()) < 170.0 && Player->TakeBackKnife()) { Destroy(); }
		else if (Age > 25.f) { Destroy(); }
		return;
	}
	Velocity.Z -= 1470.0 * 0.45 * DeltaSeconds;
	const FVector From = GetActorLocation();
	FVector To = From + Velocity * DeltaSeconds, At;
	FHitResult Wall;
	const bool bWall = TraceArena(GetWorld(), From, To, Wall);
	if (bWall) { To = Wall.ImpactPoint; }
	bool bHead = false;
	AActor* Victim = StabAlong(From, To, At, bHead);
	if (Victim)
	{
		if (Player) { Player->HurtWith(Victim, BLWeapons::Gears[BLWeapons::Knife].Damage, BLWeapons::Knife, bHead); }
		ABLFx::Burst(GetWorld(), EBLBurst::Armor, At, FVector::UpVector);
		UBLSounds::PlayAt(this, TEXT("Stab"), At, 0.8f);
		// It drops where he stood, to be picked up again
		FHitResult Floor;
		SetActorLocation(TraceArena(GetWorld(), Victim->GetActorLocation(), Victim->GetActorLocation() - FVector(0, 0, 400), Floor) ? FVector(Floor.ImpactPoint) + FVector(0, 0, 2) : At);
		SetActorRotation(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 90.f));
		bStuck = true;
		Age = 0.f;
		return;
	}
	if (bWall)
	{
		const FVector Way = Velocity.GetSafeNormal();
		SetActorLocation(FVector(Wall.ImpactPoint) - Way * 14.0);
		SetActorRotation(Way.Rotation());
		ABLFx::Burst(GetWorld(), EBLBurst::Pellet, Wall.ImpactPoint, Wall.ImpactNormal);
		UBLSounds::PlayAt(this, TEXT("Clink"), GetActorLocation(), 0.6f);
		bStuck = true;
		Age = 0.f;
		return;
	}
	SetActorLocation(To);
	SetActorRotation(FRotator(static_cast<float>(Velocity.Rotation().Pitch) - Age * 1400.f, static_cast<float>(Velocity.Rotation().Yaw), 0.f));
	if (Age > 6.f) { Destroy(); }
}

void ABLGear::TickGrenade(float DeltaSeconds)
{
	Fuse -= DeltaSeconds;
	if (Lamp) { Lamp->SetVisibility(FMath::Sin(FMath::Square(3.6f - Fuse) * 5.f) > 0.f); }
	if (Fuse <= 0.f) { Explode(); return; }
	if (bStuck) { return; }
	Velocity.Z -= 1470.0 * DeltaSeconds;
	const FVector From = GetActorLocation(), Way = Velocity.GetSafeNormal();
	const FVector To = From + Velocity * DeltaSeconds;
	FHitResult Wall;
	if (TraceArena(GetWorld(), From, To + Way * 6.0, Wall))
	{
		const FVector N = Wall.ImpactNormal;
		const double Into = FVector::DotProduct(Velocity, N);
		SetActorLocation(FVector(Wall.ImpactPoint) + N * 6.5);
		Velocity = (Velocity - N * (1.42 * Into)) * (N.Z > 0.5 ? 0.72 : 0.8);
		if (Into < -150.0) { UBLSounds::PlayAt(this, TEXT("Bounce"), GetActorLocation(), 0.5f); ABLBot::Noise(GetWorld(), GetActorLocation(), 900.f, Thrower.Get(), EBLNoise::Clatter); }
		if (N.Z > 0.7 && Velocity.Size() < 60.0) { bStuck = true; }
		return;
	}
	SetActorLocation(To);
	AddActorLocalRotation(FRotator(500.f * DeltaSeconds, 0.f, 380.f * DeltaSeconds));
	if (To.Z < -1500.0) { Destroy(); }
}

void ABLGear::TickClaymore()
{
	if (Age < 0.8f) { return; }
	for (UStaticMeshComponent* Beam : Beams) { if (Beam) { Beam->SetVisibility(true); } }
	const FVector Here = GetActorLocation(), Front = GetActorForwardVector();
	for (TActorIterator<ABLBot> It(GetWorld()); It; ++It)
	{
		if (It->bAlly || !It->IsAlive()) { continue; }
		const FVector To = It->GetActorLocation() - Here;
		const double Far = To.Size2D();
		FHitResult Wall;
		if (Far < 340.0 && FMath::Abs(To.Z - 92.0) < 160.0 && (Far < 80.0 || FVector::DotProduct(To.GetSafeNormal2D(), Front) > 0.45)
			&& !TraceArena(GetWorld(), Here + FVector(0, 0, 30), It->GetActorLocation(), Wall))
		{
			Explode();
			return;
		}
	}
}

void ABLGear::Explode()
{
	const BLWeapons::FGear& Item = BLWeapons::Gears[Kind];
	Blast(GetWorld(), GetActorLocation() + FVector(0, 0, 25), Item.Radius * 100.0, Item.Damage, Item.Edge, Thrower.Get(), Kind, Kind == BLWeapons::Claymore ? GetActorForwardVector() : FVector::ZeroVector);
	Destroy();
}

void ABLGear::Blast(UWorld* World, const FVector& At, double Reach, float Damage, float Edge, AActor* By, int32 InKind, const FVector& Front)
{
	ABLFx::Burst(World, EBLBurst::Boom, At, FVector::UpVector);
	UBLSounds::PlayAt(World->GetWorldSettings(), TEXT("Boom"), At, 1.f);
	ABLBot::Noise(World, At, 5000.f, nullptr, EBLNoise::Blast);
	FHitResult Floor;
	if (TraceArena(World, At, At - FVector(0, 0, 160), Floor)) { ABLGraffiti::Scorch(World, Floor.ImpactPoint, Floor.ImpactNormal); }

	const auto Hurt = [&](const AActor* Who) -> float
	{
		const FVector To = Who->GetActorLocation() - At;
		const double Far = To.Size();
		FHitResult Wall;
		if (Far > Reach || TraceArena(World, At, Who->GetActorLocation(), Wall)) { return 0.f; }
		if (!Front.IsZero() && Far > 100.0 && FVector::DotProduct(To.GetSafeNormal2D(), Front) < 0.2) { return 0.f; }
		return FMath::Lerp(Damage, Edge, FMath::Clamp(static_cast<float>((Far - 120.0) / (Reach - 120.0)), 0.f, 1.f));
	};
	const bool bStreet = InKind == BLWeapons::Street;
	const int32 Side = ABLBot::SideOf(By);
	TArray<ABLBot*> Near;
	for (TActorIterator<ABLBot> It(World); It; ++It) { Near.Add(*It); }
	for (ABLBot* Who : Near)
	{
		const bool bOwn = ABLBot::SideOf(Who) == Side;
		if (!Who->IsAlive() || (bOwn && !bStreet)) { continue; }
		const float Taken = Hurt(Who);
		if (Taken <= 0.f) { continue; }
		ABLCharacter* Player = bOwn ? nullptr : Cast<ABLCharacter>(By);
		if (Player) { Player->HurtWith(Who, Taken, InKind, false, At); continue; }
		FRadialDamageEvent Blow;
		Blow.Origin = At;
		Who->TakeDamage(Taken, Blow, nullptr, bOwn ? nullptr : By); // nobody scores with his own people
	}
	if (ABLCharacter* Me = Cast<ABLCharacter>(UGameplayStatics::GetPlayerPawn(World, 0)))
	{
		Me->Shake(static_cast<float>(1.0 - FVector::Dist(Me->GetActorLocation(), At) / 1800.0));
		const float Taken = Me->IsHidden() || (Side == 1 && Me != By && !bStreet) ? 0.f : Hurt(Me) * (Me == By ? 0.45f : 0.62f); // your own hurts less than theirs
		if (Taken > 1.f)
		{
			Me->LaunchCharacter((Me->GetActorLocation() - At).GetSafeNormal2D() * (Taken * 5.0) + FVector(0, 0, Taken * 5.0), false, false);
			UGameplayStatics::ApplyDamage(Me, Taken, nullptr, By, nullptr);
		}
	}
	if (UBLJolt* Jolt = UBLJolt::Get(World)) { Jolt->Blast(At, Reach * 1.25, 700.0); } // bodies and canisters fly too
	ABLHazard::BlastAll(World, At, Reach * 0.8, By); // last: it may set off the next one
}
