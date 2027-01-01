#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
struct FPostProcessSettings;
class UMaterialInterface;
class UTexture2D;
class UStaticMesh;
class UStaticMeshComponent;

enum class EBLSurface : uint8 { Concrete, Panel, Steel, Glow };

/** One block of the arena. The table is in BLArenaPieces.inl. */
struct FBLPiece
{
	float Center[3];
	float Size[3];
	float Pitch;
	float Color[3];
	EBLSurface Surface;
	bool bSolid;
	float Wear; // glow strength for EBLSurface::Glow
};

struct FBLLamp
{
	float Center[3];
	float Color[3];
	float Power;
	float Radius;
};

/** One plate set of the soldier: which bone moves it, which class wears it. From ArtSource/split_models.py. */
struct FBLBodyPart
{
	const TCHAR* Name;
	int32 Bone;
	int32 Kit;
	float Low[3];
	float Size[3];
};

/** Where a model sits relative to its own origin, whatever scale and pivot the import gave it. */
struct FBLModelFit
{
	const TCHAR* Name;
	float Low[3];
	float Size[3];
};

/** The colours of one soldier. */
struct FBLUniform
{
	FLinearColor Paint = FLinearColor(0.46f, 0.05f, 0.02f);
	FLinearColor Shell = FLinearColor(0.12f, 0.108f, 0.10f);
	FLinearColor Glow = FLinearColor(7.f, 1.1f, 0.25f);
	FLinearColor Trim = FLinearColor(0.75f, 0.34f, 0.02f); // painted signs, straps and stripes
	float Rim = 0.11f; // how strongly the edges light up, so a soldier can be made out in the dark

	static FBLUniform Enemy() { return FBLUniform(); }
	static FBLUniform Friend();
	/** Shell and trim come with the look, paint and glow with the colour. */
	static FBLUniform ForFrame(int32 Look, int32 Color);
	/** A stripe of the colour on a dark gun. */
	static FBLUniform ForGun(const FLinearColor& Accent);
};

/**
 * Paints engine cubes with the materials in /Game/Look.
 * When those are missing (the setup script has not run), everything falls back to plain colours.
 */
namespace BLLook
{
	/** For parts that only have to look good while they move: nothing collides with them, and the bounced light does not follow them. */
	void OnlyForShow(UStaticMeshComponent* Part, bool bShadow = false);
	/** Call after the part has its final scale: bevels and texture size follow it. */
	void Paint(UStaticMeshComponent* Part, const FLinearColor& Color, EBLSurface Surface, float Wear = 0.6f);
	void Glow(UStaticMeshComponent* Part, const FLinearColor& Color, float Strength = 6.f);

	/** The colour, grain, bloom and exposure of the whole game. Every map gets it when it starts, so it is tuned in this one place. */
	void Grade(FPostProcessSettings& Look);

	/** Anything in /Game/Look, or null when it has not been imported. */
	UMaterialInterface* FindMaterial(const TCHAR* Name);
	UStaticMesh* FindMesh(const FString& Name);
	UTexture2D* FindTexture(const FString& Name);
	class USkeletalMesh* FindMan(const TCHAR* Name);

	/** Soldiers, guns and hands: their own pictures T_<Name>_C, _M and _N in the colours of the team. */
	UMaterialInstanceDynamic* PaintMan(class UMeshComponent* Man, const TCHAR* Name, const FBLUniform& Uniform);
	/** Hands and scenery: slots are Armor, Shell, Trim, Visor, Fabric, Dark, Cloth, Metal, Glow, Stone. Returns the materials it made.
	 *  Shared: parts painted with the same map use one material per slot name. That is a tenth of the materials for a soldier. */
	TArray<UMaterialInstanceDynamic*> PaintArmor(UStaticMeshComponent* Part, const FBLUniform& Uniform, float RimPower = 0.f, TMap<FName, UMaterialInstanceDynamic*>* Shared = nullptr);
	/** Gives Part its mesh and puts it exactly where the table says, relative to its parent. False when the mesh is missing. */
	bool Place(UStaticMeshComponent* Part, const TCHAR* Name, const float (&Low)[3], const float (&Size)[3]);
	bool PlaceModel(UStaticMeshComponent* Part, const TCHAR* Name);
	/** Something screwed to a gun: a model in real size, its own origin at Location. False when it has not been imported. */
	bool Attach(UStaticMeshComponent* Part, const TCHAR* Name, const FVector& Location, const FLinearColor& Accent);
	const FBLModelFit* FindFit(const TCHAR* Name);

	TArrayView<const FBLBodyPart> BodyParts();
	const FVector& BoneRest(int32 Bone);
}
