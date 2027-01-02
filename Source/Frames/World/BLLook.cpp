#include "BLLook.h"
#include "BLProgress.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/Scene.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

#include "BLModels.inl"

namespace
{
	template <typename T>
	T* LoadLook(const TCHAR* Name)
	{
		const FString Package = FString::Printf(TEXT("/Game/Look/%s"), Name);
		if (!FPackageName::DoesPackageExist(Package))
		{
			return nullptr;
		}
		return LoadObject<T>(nullptr, *FString::Printf(TEXT("%s.%s"), *Package, Name));
	}

	void PaintPlain(UStaticMeshComponent* Part, const FLinearColor& Color)
	{
		UMaterialInterface* Basic = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (UMaterialInstanceDynamic* Mat = Part->CreateDynamicMaterialInstance(0, Basic))
		{
			Mat->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}

void BLLook::Paint(UStaticMeshComponent* Part, const FLinearColor& Color, EBLSurface Surface, float Wear)
{
	if (Surface == EBLSurface::Glow)
	{
		Glow(Part, Color, Wear);
		return;
	}
	UMaterialInterface* Material = LoadLook<UMaterialInterface>(TEXT("M_Surface"));
	UMaterialInstanceDynamic* Mat = Material ? Part->CreateDynamicMaterialInstance(0, Material) : nullptr;
	if (!Mat)
	{
		PaintPlain(Part, Color);
		return;
	}

	const FVector Half = Part->GetRelativeScale3D().GetAbs() * 50.0;
	const bool bConcrete = Surface == EBLSurface::Concrete;
	const bool bSteel = Surface == EBLSurface::Steel;
	float Tile = bConcrete ? 400.f : bSteel ? 200.f : 560.f;
	if (Half.GetMax() < 60.0) { Tile = 90.f; }                 // guns and gear
	else if (Half.GetMin() > 340.0 && Half.Z > 800.0) { Tile = 2600.f; } // skyline

	const TCHAR* Set = bConcrete ? TEXT("Concrete") : bSteel ? TEXT("Steel") : TEXT("Panel");
	if (UTexture* Detail = LoadLook<UTexture>(*FString::Printf(TEXT("T_%s_C"), Set))) { Mat->SetTextureParameterValue(TEXT("TexC"), Detail); }
	if (UTexture* Relief = LoadLook<UTexture>(*FString::Printf(TEXT("T_%s_M"), Set))) { Mat->SetTextureParameterValue(TEXT("TexM"), Relief); }

	Mat->SetVectorParameterValue(TEXT("Color"), Color);
	Mat->SetVectorParameterValue(TEXT("HalfSize"), FLinearColor(Half.X, Half.Y, Half.Z));
	Mat->SetVectorParameterValue(TEXT("WornColor"), bConcrete ? Color * 1.5f : FLinearColor(0.30f, 0.29f, 0.28f));
	Mat->SetScalarParameterValue(TEXT("Tile"), Tile);
	Mat->SetScalarParameterValue(TEXT("Wear"), Wear);
	Mat->SetScalarParameterValue(TEXT("WornMetal"), bConcrete ? 0.f : 1.f);
	Mat->SetScalarParameterValue(TEXT("Metal"), bConcrete ? 0.f : bSteel ? 0.75f : 0.1f);
	Mat->SetScalarParameterValue(TEXT("Rough"), 1.f);
}

void BLLook::Glow(UStaticMeshComponent* Part, const FLinearColor& Color, float Strength)
{
	Part->SetCastShadow(false);
	UMaterialInterface* Material = LoadLook<UMaterialInterface>(TEXT("M_Glow"));
	UMaterialInstanceDynamic* Mat = Material ? Part->CreateDynamicMaterialInstance(0, Material) : nullptr;
	if (!Mat)
	{
		PaintPlain(Part, Color);
		return;
	}
	Mat->SetVectorParameterValue(TEXT("Color"), Color);
	Mat->SetScalarParameterValue(TEXT("Strength"), Strength);
}

FBLUniform FBLUniform::ForGun(const FLinearColor& Accent)
{
	FBLUniform Out;
	Out.Paint = Accent * 0.5f;
	Out.Glow = Accent * 2.5f;
	Out.Rim = 0.f;
	return Out;
}

// ---------------------------------------------------------------- soldiers, hands, scenery

FBLUniform FBLUniform::Friend()
{
	FBLUniform Out;
	Out.Paint = FLinearColor(0.02f, 0.24f, 0.30f);
	Out.Shell = FLinearColor(0.34f, 0.36f, 0.37f);
	Out.Glow = FLinearColor(0.7f, 4.6f, 6.4f);
	Out.Trim = FLinearColor(0.75f, 0.80f, 0.82f);
	return Out;
}

FBLUniform FBLUniform::ForFrame(int32 Look, int32 Color)
{
	static const FLinearColor Shells[] = { FLinearColor(0.52f, 0.49f, 0.42f), FLinearColor(0.085f, 0.09f, 0.105f), FLinearColor(0.24f, 0.235f, 0.20f) }; // bone, graphite, ash
	static const FLinearColor Trims[] = { FLinearColor(0.75f, 0.40f, 0.02f), FLinearColor(0.85f, 0.015f, 0.20f), FLinearColor(0.45f, 0.62f, 0.03f) };
	// In the order of GFrameAccents in BLCharacter.cpp: red, cyan, green, violet, yellow, white
	static const FLinearColor Paints[] = { FLinearColor(0.52f, 0.030f, 0.022f), FLinearColor(0.010f, 0.33f, 0.42f), FLinearColor(0.10f, 0.26f, 0.05f), FLinearColor(0.16f, 0.075f, 0.30f), FLinearColor(0.62f, 0.38f, 0.01f), FLinearColor(0.50f, 0.52f, 0.54f) };
	static const FLinearColor Glows[] = { FLinearColor(6.f, 0.9f, 0.2f), FLinearColor(0.2f, 3.4f, 4.f), FLinearColor(2.4f, 4.4f, 0.4f), FLinearColor(2.6f, 0.7f, 5.5f), FLinearColor(5.2f, 3.2f, 0.2f), FLinearColor(3.4f, 3.7f, 4.f) };
	FBLUniform Out;
	Out.Rim = 0.008f; // seen up close in the menu
	Out.Shell = Shells[FMath::Clamp(Look, 0, 2)];
	Out.Trim = Trims[FMath::Clamp(Look, 0, 2)];
	Out.Paint = Paints[FMath::Clamp(Color, 0, 5)];
	Out.Glow = Glows[FMath::Clamp(Color, 0, 5)];
	return Out;
}

UMaterialInterface* BLLook::FindMaterial(const TCHAR* Name) { return LoadLook<UMaterialInterface>(Name); }
UTexture2D* BLLook::FindTexture(const FString& Name) { return LoadLook<UTexture2D>(*Name); }
UStaticMesh* BLLook::FindMesh(const FString& Name) { return LoadLook<UStaticMesh>(*Name); }
USkeletalMesh* BLLook::FindMan(const TCHAR* Name) { return LoadLook<USkeletalMesh>(*FString::Printf(TEXT("SK_%s"), Name)); }

UMaterialInstanceDynamic* BLLook::PaintMan(UMeshComponent* Man, const TCHAR* Name, const FBLUniform& Uniform)
{
	UMaterialInterface* Material = FindMaterial(TEXT("M_Man"));
	UMaterialInstanceDynamic* Mat = Material ? UMaterialInstanceDynamic::Create(Material, Man) : nullptr;
	if (!Mat) { return nullptr; }
	for (const TCHAR* Channel : { TEXT("C"), TEXT("M"), TEXT("N") }) { Mat->SetTextureParameterValue(Channel, FindTexture(FString::Printf(TEXT("T_%s_%s"), Name, Channel))); }
	Mat->SetVectorParameterValue(TEXT("Color"), Uniform.Paint);
	Mat->SetVectorParameterValue(TEXT("Hot"), Uniform.Glow);
	Mat->SetScalarParameterValue(TEXT("RimPower"), Uniform.Rim * 0.35f); // skin and cloth need less than armour did
	Man->SetMaterial(0, Mat);
	return Mat;
}


const FBLModelFit* BLLook::FindFit(const TCHAR* Name)
{
	for (const FBLModelFit& Fit : GModelFits)
	{
		if (FCString::Strcmp(Fit.Name, Name) == 0) { return &Fit; }
	}
	return nullptr;
}

bool BLLook::Place(UStaticMeshComponent* Part, const TCHAR* Name, const float (&Low)[3], const float (&Size)[3])
{
	UStaticMesh* Mesh = FindMesh(Name);
	if (!Mesh) { return false; }
	Part->SetStaticMesh(Mesh);
	const FBox Box = Mesh->GetBoundingBox();
	const FVector Want(Size[0], Size[1], Size[2]), Got = Box.GetSize();
	const double Scale = Want.GetMax() / FMath::Max(0.001, Got.GetMax());
	Part->SetRelativeScale3D(FVector(Scale));
	Part->SetRelativeLocation(FVector(Low[0], Low[1], Low[2]) + Want * 0.5 - Box.GetCenter() * Scale);
	return true;
}

bool BLLook::Attach(UStaticMeshComponent* Part, const TCHAR* Name, const FVector& Location, const FLinearColor& Accent)
{
	UStaticMesh* Mesh = FindMesh(FString::Printf(TEXT("SM_%s"), Name));
	if (!Part || !Mesh) { return false; }
	Part->SetStaticMesh(Mesh);
	Part->SetRelativeLocationAndRotation(Location, FRotator::ZeroRotator);
	Part->SetRelativeScale3D(FVector(1.0));
	PaintMan(Part, Name, FBLUniform::ForGun(Accent));
	return true;
}

bool BLLook::PlaceModel(UStaticMeshComponent* Part, const TCHAR* Name)
{
	const FBLModelFit* Fit = FindFit(Name);
	return Fit && Place(Part, Name, Fit->Low, Fit->Size);
}

TArray<UMaterialInstanceDynamic*> BLLook::PaintArmor(UStaticMeshComponent* Part, const FBLUniform& Uniform, float RimPower, TMap<FName, UMaterialInstanceDynamic*>* Shared)
{
	TArray<UMaterialInstanceDynamic*> Made;
	UMaterialInterface* Material = FindMaterial(TEXT("M_Armor"));
	if (!Material) { return Made; } // keeps the grey it came with
	const TArray<FName> Slots = Part->GetMaterialSlotNames();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (Shared)
		{
			if (UMaterialInstanceDynamic** Had = Shared->Find(Slots[Index])) { Part->SetMaterial(Index, *Had); continue; }
		}
		UMaterialInstanceDynamic* Mat = Part->CreateDynamicMaterialInstance(Index, Material);
		if (!Mat) { continue; }
		if (Shared) { Shared->Add(Slots[Index], Mat); }
		const FString Slot = Slots[Index].ToString();
		FLinearColor Color(0.028f, 0.031f, 0.036f); // Dark
		float Metal = 0.55f, Rough = 0.45f, Self = 0.f;
		if (Slot.Contains(TEXT("Armor")))       { Color = Uniform.Paint; Metal = 0.3f; Rough = 0.46f; }
		else if (Slot.Contains(TEXT("Shell")))  { Color = Uniform.Shell; Metal = 0.2f; Rough = 0.52f; }
		else if (Slot.Contains(TEXT("Trim")))   { Color = Uniform.Trim; Metal = 0.1f; Rough = 0.38f; }
		else if (Slot.Contains(TEXT("Visor")))  { Color = FLinearColor(0.006f, 0.007f, 0.010f); Metal = 0.2f; Rough = 0.06f; }
		else if (Slot.Contains(TEXT("Fabric"))) { Color = Uniform.Paint * 0.42f; Metal = 0.f; Rough = 0.98f; }
		else if (Slot.Contains(TEXT("Cloth")))  { Color = FLinearColor(0.045f, 0.047f, 0.05f); Metal = 0.f; Rough = 0.95f; }
		else if (Slot.Contains(TEXT("Metal")))  { Color = FLinearColor(0.28f, 0.28f, 0.29f); Metal = 0.95f; Rough = 0.32f; }
		else if (Slot.Contains(TEXT("Stone")))  { Color = FLinearColor(0.32f, 0.29f, 0.27f); Metal = 0.f; Rough = 0.9f; }
		else if (Slot.Contains(TEXT("Glow")))   { Color = Uniform.Glow; Metal = 0.f; Rough = 0.8f; Self = 1.f; }
		Mat->SetVectorParameterValue(TEXT("Color"), Color);
		Mat->SetVectorParameterValue(TEXT("Hot"), Uniform.Glow);
		Mat->SetScalarParameterValue(TEXT("Metal"), Metal);
		Mat->SetScalarParameterValue(TEXT("Rough"), Rough);
		Mat->SetScalarParameterValue(TEXT("Self"), Self);
		Mat->SetScalarParameterValue(TEXT("RimPower"), Self > 0.f ? 0.f : RimPower);
		Made.Add(Mat);
	}
	return Made;
}

// ---------------------------------------------------------------- styles

static TAutoConsoleVariable<int32> CVarStyle(TEXT("bl.Style"), -1, TEXT("Test: draws the game in style 0 to 6 whatever the player picked, -1 his own"));
const TCHAR* const BLLook::StyleNames[NumStyles] = { TEXT("Neon noir"), TEXT("Street film"), TEXT("Ink"), TEXT("Brush"), TEXT("Arena"), TEXT("Noir"), TEXT("Poster") };

/** One line per style. The first is the one Mike chose: Street film and Noir in one. The second is the look the game had from the start. */
struct FStyle
{
	float Ink, Width, Toon;             // M_Ink
	float Paint, Dots, Keep, Print, Mute; // M_Style
	float Colour, Contrast, Bloom, Edge, Grain, Light; // saturation, contrast, bloom, vignette, grain, exposure on top of the map's own (stops)
	FVector Dark, Middle, Bright;       // tints
};
static const FStyle GStyles[BLLook::NumStyles] =
{
	{ 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.f, 0.86f, 1.16f, 0.95f, 0.50f, 0.30f, 0.f,   FVector(0.74, 1.04, 1.12), FVector(1.04, 1.0, 0.93), FVector(1.14, 0.99, 0.80) },
	{ 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.86f, 1.16f, 0.95f, 0.50f, 0.30f, 0.f,   FVector(0.74, 1.04, 1.12), FVector(1.04, 1.0, 0.93), FVector(1.14, 0.99, 0.80) },
	{ 1.f, 2.0f, 0.90f, 0.f, 0.95f, 0.f, 0.f, 0.f, 1.40f, 1.22f, 0.30f, 0.f,   0.f,   0.85f, FVector(0.92, 0.94, 1.16), FVector(1.02, 1.0, 1.0),  FVector(1.06, 1.0, 0.92) },
	{ 0.f, 1.f, 0.45f, 1.f, 0.f, 0.f, 0.f, 0.f, 1.28f, 1.12f, 0.90f, 0.25f, 0.f,   0.55f, FVector(0.86, 0.94, 1.18), FVector(1.05, 1.0, 0.95), FVector(1.12, 1.0, 0.86) },
	{ 0.f, 1.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 1.20f, 1.20f, 0.35f, 0.f,   0.f,   1.55f, FVector(0.96, 1.0, 1.06),  FVector(1.0, 1.01, 1.02), FVector(1.02, 1.01, 1.0) },
	{ 0.45f, 1.f, 0.f, 0.f, 0.f, 1.f, 0.f, 0.f, 1.10f, 1.30f, 1.10f, 0.65f, 0.55f, 0.35f, FVector(0.96, 1.0, 1.06),  FVector(1.0, 1.0, 1.0),   FVector(1.06, 1.0, 0.95) },
	{ 1.f, 1.4f, 0.90f, 0.f, 0.f, 0.f, 1.f, 0.f, 1.25f, 1.10f, 0.40f, 0.f,   0.f,   0.80f, FVector(0.95, 1.0, 1.10),  FVector(1.02, 1.0, 1.0),  FVector(1.06, 1.0, 0.94) },
};

void BLLook::Grade(FPostProcessSettings& Look, int32 Style)
{
	const FStyle& It = GStyles[FMath::Clamp(Style, 0, NumStyles - 1)];
	const bool bFilm = Style <= 1;
#define BL_SET(Name, Value) Look.bOverride_##Name = true; Look.Name = Value
	BL_SET(ColorSaturation, FVector4(It.Colour, It.Colour, It.Colour, 1.0));
	BL_SET(ColorContrast, FVector4(It.Contrast, It.Contrast, It.Contrast, 1.0));
	BL_SET(ColorGainShadows, FVector4(It.Dark, 1.0));
	BL_SET(ColorSaturationShadows, bFilm ? FVector4(0.85, 0.85, 0.85, 1.0) : FVector4(1.0, 1.0, 1.0, 1.0));
	BL_SET(ColorOffsetShadows, bFilm ? FVector4(0.0004, 0.0016, 0.0014, 0.0) : FVector4(0.0, 0.0, 0.0, 0.0));
	BL_SET(ColorGainMidtones, FVector4(It.Middle, 1.0));
	BL_SET(ColorGainHighlights, FVector4(It.Bright, 1.0));
	BL_SET(ColorCorrectionShadowsMax, 0.10f);
	BL_SET(ColorCorrectionHighlightsMin, 0.35f);
	BL_SET(BloomIntensity, It.Bloom);
	BL_SET(VignetteIntensity, It.Edge);
	BL_SET(SceneFringeIntensity, bFilm ? 0.35f : 0.f);
	BL_SET(MotionBlurAmount, 0.f);
	BL_SET(FilmGrainIntensity, It.Grain);
	BL_SET(FilmGrainIntensityShadows, 1.f);
	BL_SET(FilmGrainIntensityMidtones, 0.7f);
	BL_SET(FilmGrainIntensityHighlights, 0.25f);
	BL_SET(AutoExposureSpeedUp, 5.f);
	BL_SET(AutoExposureSpeedDown, 3.f);
#undef BL_SET
	Look.WeightedBlendables.Array.RemoveAll([](const FWeightedBlendable& One)
	{
		const UMaterialInstanceDynamic* Mine = Cast<UMaterialInstanceDynamic>(One.Object);
		return Mine && Mine->Parent && (Mine->Parent->GetName() == TEXT("M_Ink") || Mine->Parent->GetName() == TEXT("M_Style"));
	});
	const auto Pass = [&Look](const TCHAR* Name, std::initializer_list<TPair<const TCHAR*, float>> Numbers) // only the passes a style needs: the others cost nothing
	{
		UMaterialInterface* Material = FindMaterial(Name);
		if (!Material) { return; }
		UMaterialInstanceDynamic* Mat = UMaterialInstanceDynamic::Create(Material, GetTransientPackage());
		for (const TPair<const TCHAR*, float>& One : Numbers) { Mat->SetScalarParameterValue(One.Key, One.Value); }
		Look.WeightedBlendables.Array.Add(FWeightedBlendable(1.f, Mat));
	};
	if (It.Ink + It.Toon > 0.f) { Pass(TEXT("M_Ink"), { { TEXT("Ink"), It.Ink }, { TEXT("Width"), It.Width }, { TEXT("Toon"), It.Toon } }); }
	if (It.Paint + It.Dots + It.Keep + It.Print + It.Mute > 0.f) { Pass(TEXT("M_Style"), { { TEXT("Paint"), It.Paint }, { TEXT("Dots"), It.Dots }, { TEXT("Keep"), It.Keep }, { TEXT("Print"), It.Print }, { TEXT("Mute"), It.Mute } }); }
}

void BLLook::SetStyle(UWorld* World, int32 Style)
{
	static TMap<TWeakObjectPtr<APostProcessVolume>, float> Lights; // how bright each map was made
	const UBLProgress* Progress = UBLProgress::Get(World);
	const int32 Forced = CVarStyle.GetValueOnGameThread();
	const int32 Now = FMath::Clamp(Style >= 0 ? Style : Forced >= 0 ? Forced : Progress ? Progress->Style : 0, 0, NumStyles - 1);
	for (TActorIterator<APostProcessVolume> It(World); It; ++It)
	{
		const float* Had = Lights.Find(*It);
		const float Light = Had ? *Had : Lights.Add(*It, It->Settings.bOverride_AutoExposureBias ? It->Settings.AutoExposureBias : 1.f);
		Grade(It->Settings, Now);
		It->Settings.bOverride_AutoExposureBias = true;
		It->Settings.AutoExposureBias = Light + GStyles[Now].Light;
	}
}

void BLLook::OnlyForShow(UStaticMeshComponent* Part, bool bShadow)
{
	Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Part->SetGenerateOverlapEvents(false);
	Part->SetCastShadow(bShadow);
	Part->SetReceivesDecals(false);
	Part->SetAffectDistanceFieldLighting(false);
	Part->SetAffectDynamicIndirectLighting(false);
	Part->IndirectLightingCacheQuality = ILCQ_Off;
}
