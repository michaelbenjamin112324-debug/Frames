#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "BLFx.generated.h"

class UInstancedStaticMeshComponent;

enum class EBLBurst : uint8 { Wall, Pellet, Armor, Crit, Prop, Ash, Muzzle, Boost, Land, Hook, Boom, Paint, Splash };

/**
 * Every short-lived effect: bullet streaks, sparks, smoke, jets, shell casings.
 * One actor moves all particles and draws them with three instanced meshes, so firing spawns nothing.
 */
UCLASS()
class FRAMES_API ABLFx : public AActor
{
	GENERATED_BODY()

public:
	ABLFx();
	virtual void Tick(float DeltaSeconds) override;

	static void Tracer(UWorld* World, const FVector& From, const FVector& To, const FLinearColor& Color, float Width = 1.3f);
	/** Color is only used by Ash and Armor. */
	static void Burst(UWorld* World, EBLBurst Kind, const FVector& At, const FVector& Normal, const FLinearColor& Color = FLinearColor(9.f, 1.f, 0.3f));
	static void Casing(UWorld* World, const FVector& At, const FVector& Velocity);
	/** Called every frame while it lasts. */
	static void Scrape(UWorld* World, const FVector& At, const FVector& Way, float DeltaSeconds, bool bDust);
	static void Jet(UWorld* World, const FVector& At, float DeltaSeconds);
	/** A flame about Wide cm across. Called every frame while it burns. */
	static void Flame(UWorld* World, const FVector& At, float DeltaSeconds, float Wide);

private:
	enum class ELook : uint8 { Sliver, Puff, Flare };

	struct FParticle
	{
		ELook Look = ELook::Sliver;
		FVector At = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FVector Size = FVector(1.0); // cm. Puffs and flares only use X
		FLinearColor Color = FLinearColor::White; // A is the strength of a puff or flare
		float Life = 0.3f;
		float Age = 0.f;
		float Gravity = 0.f;
		float Drag = 0.f;
		float Spin = 0.f;
		bool bFixed = false; // a tracer: keeps its direction, fades from the back
	};

	static ABLFx* Get(UWorld* World);
	void Add(const FParticle& Particle);
	void AddSparks(const FVector& At, const FVector& Normal, const FLinearColor& Color, int32 Count, float Slow, float Fast, float Short, float Long, float Wide);
	void AddSmoke(const FVector& At, const FVector& Normal, const FLinearColor& Color, int32 Count, float Small, float Big, float Fast, float Long, float Wide);
	void AddFlare(const FVector& At, const FLinearColor& Color, float Size, float Life);

	UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Meshes; // one per look
	TArray<FParticle> Particles;
	TArray<FTransform> Places[3]; // kept from frame to frame, so drawing asks for no memory
	TArray<FLinearColor> Colors[3];
	int32 Shown[3] = {}; // how many of each look were drawn last time
	float ScrapePart = 0.f;
	float JetPart = 0.f;
};
