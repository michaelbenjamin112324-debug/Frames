#include "BLHooks.h"
#include "BLStreet.h"
#include "BLSwing.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"

bool FBLHooks::Follow(const UPrimitiveComponent* Part, int32 Item, FTransform& Out)
{
	if (!Part) { return false; }
	const UInstancedStaticMeshComponent* Copies = Cast<UInstancedStaticMeshComponent>(Part);
	if (Copies && Copies->IsValidInstance(Item)) { return Copies->GetInstanceTransform(Item, Out, true); }
	Out = Part->GetComponentTransform();
	return true;
}

bool FBLHooks::Ray(const AActor* Who, const FVector& From, const FVector& Way, double Range, FHitResult& Out) const
{
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BLHooks), false, Who);
	const bool bWall = Who->GetWorld()->LineTraceSingleByObjectType(Out, From, From + Way * Range, FCollisionObjectQueryParams(ECC_WorldStatic), Params) && !Out.bStartPenetrating;
	double Best = bWall ? static_cast<double>(Out.Distance) : Range;
	const FSpot* Found = nullptr;
	for (const FSpot* Spot : Near)
	{
		const FVector To = Spot->Middle - From;
		const double Along = To | Way;
		if (Along < -Spot->Round || Along - Spot->Round > Best || To.SizeSquared() - Along * Along > Spot->Round * Spot->Round) { continue; }
		const double Scale = Spot->At.GetScale3D().X; // the map scripts scale evenly
		const double In = BLSwing::EnterBox(Spot->At.InverseTransformPosition(From), Spot->At.GetRotation().UnrotateVector(Way), Spot->Box.Min, Spot->Box.Max) * Scale;
		if (In > 0.0 && In < Best) { Best = In; Found = Spot; }
	}
	if (!Found) { return bWall; }
	Out = FHitResult();
	Out.bBlockingHit = true;
	Out.Distance = static_cast<float>(Best);
	Out.Location = Out.ImpactPoint = From + Way * Best;
	Out.Normal = Out.ImpactNormal = -Way;
	Out.Component = Found->Copies.Get();
	Out.Item = Found->Index;
	return true;
}

bool FBLHooks::Look(const AActor* Who, const FVector& From, const FVector& Way, double Range, FHitResult& Out)
{
	if (Of.Get() != Who->GetWorld()) // once for each match
	{
		Of = Who->GetWorld();
		Spots.Reset();
		for (TActorIterator<ABLBatch> It(Who->GetWorld()); It; ++It)
		{
			UInstancedStaticMeshComponent* Copies = It->Copies;
			const UStaticMesh* Mesh = Copies ? Copies->GetStaticMesh() : nullptr;
			if (!Mesh || Copies->GetCollisionEnabled() != ECollisionEnabled::NoCollision) { continue; } // solid ones are found like walls
			const FString Name = Mesh->GetName();
			static const TCHAR* const Loose[] = { TEXT("Steam"), TEXT("Dust"), TEXT("Holo"), TEXT("Fungi"), TEXT("Grass"), TEXT("Ivy"), TEXT("Laundry"), TEXT("Window"), TEXT("Puddle"), TEXT("Candle"), TEXT("FarCity"), TEXT("Skyline") };
			bool bLoose = false;
			for (const TCHAR* One : Loose) { bLoose |= Name.Contains(One); }
			if (bLoose) { continue; }
			for (int32 Index = 0; Index < Copies->GetInstanceCount(); ++Index)
			{
				FSpot Spot;
				Spot.Copies = Copies;
				Spot.Index = Index;
				Spot.Box = Mesh->GetBoundingBox();
				Spot.bMoves = It->Speed != 0.f;
				Copies->GetInstanceTransform(Index, Spot.At, true);
				Spot.Middle = Spot.At.TransformPosition(Spot.Box.GetCenter());
				Spot.Round = Spot.Box.GetExtent().Size() * Spot.At.GetMaximumAxisScale();
				if (Spot.Round > 60.0 && Spot.Round < 2600.0 && (Spot.bMoves || Spot.Middle.Size2D() < 12000.0)) { Spots.Add(Spot); }
			}
		}
		UE_LOG(LogTemp, Display, TEXT("BOTLOG hook %d things to swing from"), Spots.Num());
	}
	Near.Reset();
	for (FSpot& Spot : Spots)
	{
		if (!Spot.Copies.IsValid()) { continue; }
		if (Spot.bMoves) { Spot.Copies->GetInstanceTransform(Spot.Index, Spot.At, true); Spot.Middle = Spot.At.TransformPosition(Spot.Box.GetCenter()); }
		const FVector To = Spot.Middle - From;
		if (To.SizeSquared() < FMath::Square(Range + Spot.Round) && (To | Way) > -Spot.Round) { Near.Add(&Spot); }
	}
	if (Ray(Who, From, Way, Range, Out)) { return true; }

	// Nothing there: around the crosshair, ring by ring, upwards first. Far off it only takes what hangs above him
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Way).GetSafeNormal(), Up = FVector::CrossProduct(Way, Right);
	for (const double Ring : { 4.0, 8.0, 13.0, 19.0, 26.0, 34.0 })
	{
		const double Out01 = FMath::Tan(FMath::DegreesToRadians(Ring));
		for (const double Turn : { 0.0, 30.0, -30.0, 65.0, -65.0, 100.0, -100.0, 140.0, -140.0, 180.0 })
		{
			if (Ring > 15.0 && FMath::Abs(Turn) > 101.0) { continue; }
			const double Round = FMath::DegreesToRadians(Turn);
			if (Ray(Who, From, (Way + (Up * FMath::Cos(Round) + Right * FMath::Sin(Round)) * Out01).GetSafeNormal(), Range, Out) && Out.Distance > 450.f && (Ring < 9.0 || Out.ImpactPoint.Z > From.Z + 220.0)) { return true; }
		}
	}
	return false;
}
