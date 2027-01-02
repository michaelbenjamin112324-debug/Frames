#pragma once

#include "CoreMinimal.h"
#include "BLHooks.h"
#include "BLWeaponData.h"
#include "GameFramework/Character.h"
#include "BLCharacter.generated.h"

class UBLBody;
class UBLHands;
class UBLMovementComponent;
class UCRRecoilComponent;
class UCRRecoilPattern;
class UBLAir;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** The class being played, as the HUD needs it. The numbers come from BLWeaponData.h. */
struct FBLOperator
{
	const TCHAR* Name = TEXT("");
	const TCHAR* Gun = TEXT("");
	int32 Magazine = 30;
	float Health = 100.f;
	FLinearColor Accent = FLinearColor::White;
};

/** Everything the scoreboard shows for one match. */
struct FBLStats
{
	int32 Score = 0;
	int32 Kills = 0;
	int32 Deaths = 0;
	int32 Assists = 0;
	int32 SpeedPoints = 0;
	float TopSpeed = 0.f; // cm/s
};

/** A number that floats off an enemy when it is hit. */
struct FBLHitNote
{
	FVector At = FVector::ZeroVector;
	int32 Amount = 0;
	bool bHead = false;
	double Time = 0.0;
	float Side = 0.f;
	const AActor* Who = nullptr; // only compared, never used
};

UCLASS()
class FRAMES_API ABLCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit ABLCharacter(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual float TakeDamage(float Damage, const FDamageEvent& Event, AController* EventInstigator, AActor* Causer) override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** Scores a kill: base points times the speed multiplier. */
	void AddKill(bool bHeadshot);
	/** Scores an assist: a teammate finished an enemy this player had hurt. */
	void AddAssist();
	/** Back to the start with zero stats. */
	void ResetForMatch();
	/** Lets go of every held key, used when a menu opens. */
	void ReleaseAllInput();
	static FLinearColor FrameAccent(int32 Color);

	// Read by the HUD
	UBLMovementComponent* GetKit() const { return Kit; }
	const FBLOperator& GetOperator() const { return Current; }
	float GetHealth() const { return Health; }
	int32 GetAmmo() const { return Ammo; }
	const FBLStats& GetStats() const { return Stats; }
	int32 GetLastPoints() const { return LastPoints; }
	const FString& GetLastEvent() const { return LastEvent; }
	double GetLastScoreTime() const { return LastScoreTime; }
	float GetSpeedMultiplier() const;
	bool IsSprintHeld() const { return bSprintHeld; }
	bool IsReloading() const { return ReloadLeft > 0.f; }
	bool IsAiming() const { return bAiming; }
	/** 0 without a scope view, 1 for the 2x and 2 for the 4x. */
	int32 GetScopeView() const;
	/** One of the two guns he carries. */
	const TCHAR* GetHeldName(int32 Slot) const { return Held[Slot].Stats.Gun.Name; }
	int32 GetHeldAmmo(int32 Slot) const { return Slot == InHand ? Ammo : Held[Slot].Ammo; }
	int32 GetInHand() const { return InHand; }
	const TCHAR* GetTrait() const { return BLWeapons::Traits[Trait].Name; }
	/** The trait he picked is working right now. */
	bool IsTraitOn() const;

	// Equipment
	struct FGearSlot { int32 Kind = 0; int32 Left = 0; float Wait = 0.f; };
	const FGearSlot& GetGear(int32 Slot) const { return Gear[Slot]; }
	/** Seconds a grenade has been cooking, below 0 when none is. */
	float GetCookTime() const { return CookSlot >= 0 ? CookTime : -1.f; }
	bool TakeBackKnife();
	/** Damage from a knife, a grenade or a claymore. */
	void HurtWith(AActor* Target, float Damage, int32 Kind, bool bHead, const FVector& From = FVector::ZeroVector);
	/** One of his bullets reached an enemy. Keep is the share of the damage left after a bounce. */
	void Strike(class ABLBot* Bot, const FHitResult& Hit, const FVector& Way, float Metres, float Keep, const struct FBLShot& Shot);
	/** One of his bullets is gone. */
	void ShotSpent(int32 Id) { if (Id != StruckShot) { HeadRow = 0; } }
	void Shake(float Strength) { Shaking = FMath::Max(Shaking, FMath::Clamp(Strength, 0.f, 1.f)); }
	double GetLastHitTime() const { return LastHitTime; }
	double GetLastHurtTime() const { return LastHurtTime; }
	bool WasHeadHit() const { return bHeadHit; }
	/** Where the last damage came from, as a yaw in the world. */
	float GetHurtYaw() const { return HurtYaw; }
	/** His own eyes. The camera may be behind his shoulder while he is in cover. */
	FVector EyeAt() const { return GetActorLocation() + EyeOff; }
	/** Leaning out of cover: his head can be seen and hit there. */
	bool IsLeaningOut() const;
	/** Where the grapple would hold on right now. */
	bool GetHookSpot(FVector& Out) const { Out = HookSeen; return bHookSeen; }
	/** 0 through his eyes, 1 from behind his shoulder. */
	float GetCoverView() const { return CoverView; }
	/** How sure the surest enemy is of him: 0 nobody knows, 1 recognised, 2 somebody is looking at him. */
	float GetNoticed() const { return Noticed; }
	float GetViewRoll() const { return ViewRoll; }
	float GetReloadFraction() const { return 1.f - ReloadLeft / FMath::Max(0.1f, ReloadLong); }
	float GetHipSpread() const { return Weapon.Gun.HipSpread; }
	const TArray<FBLHitNote>& GetHitNotes() const { return HitNotes; }

private:
	void MoveForward(float Value);
	void MoveRight(float Value);
	void TurnRate(float Value);
	void LookUpRate(float Value);
	void JumpPressed();
	void JumpReleased();
	void SprintPressed();
	void SprintReleased();
	void SlidePressed();
	void SlideReleased();
	void GrapplePressed();
	void GrappleReleased();
	void Gear1Pressed() { GearPressed(0); }
	void Gear2Pressed() { GearPressed(1); }
	void Gear1Released() { GearReleased(0); }
	void Gear2Released() { GearReleased(1); }
	void GearPressed(int32 Slot);
	void GearReleased(int32 Slot);
	void UpdateGear(float DeltaSeconds);
	void ThrowGear(int32 Slot, float Fuse);
	void SprayPressed();
	void CoverPressed();
	void CoverReleased();
	/** Where the camera is: in his head, leaning out of cover, or behind his shoulder. */
	void PlaceCamera(float DeltaSeconds);
	/** His own body, seen from behind while he is in cover. */
	void ShowSelf(float DeltaSeconds);
	void AddHitNote(AActor* Target, float Damage, bool bHead);
	float BaseFov() const;
	/** With a controller the view slows down while the sight is on an enemy. */
	float PadSlow() const;
	void FirePressed();
	void FireReleased() { bFiring = false; }
	void AimPressed();
	void AimReleased();
	void Reload();
	void TakeWeapon1() { SwapTo(0); }
	void TakeWeapon2() { SwapTo(1); }
	void TakeOther() { SwapTo(1 - InHand); }
	void SwapTo(int32 Slot);
	/** Loads the class chosen before the match. It stays the same until the match is over. */
	void EquipFrame();
	void TakeInHand(int32 Slot);
	void ShapeGun();
	void Turn(float Value);
	void LookUp(float Value);
	float LookScale() const;
	UStaticMeshComponent* FindGunPart(const TCHAR* Name) const;
	void SetGunPart(const TCHAR* Name, const FVector& Location, const FVector& SizeCm, bool bShow = true);

	void FireShot();
	UCRRecoilPattern* MakeRecoilPattern(const BLWeapons::FGun& Gun);
	void UpdateView(float DeltaSeconds);
	/** Tests and films only, see BLAutoPlay.cpp. */
	void AutoPlay(float DeltaSeconds);
	void SneakPlay(float DeltaSeconds);
	void HangPlay(float DeltaSeconds);
	void CoverPlay(float DeltaSeconds);
	struct FAuto { float Think = 0.f, Jump = 0.5f, Hook = 2.f, Hang = 0.f, Top = 0.f, Way5 = 0.f, Clock = 0.f, Road = 0.f, Nade = 3.f, Yank = 5.f; TArray<FVector> Path; double Way = 0.0, Next = 0.0; bool bSees = false, bDown = false; TWeakObjectPtr<class ABLBot> Foe; int32 Phase = 0, Covers = 0, Ends = 0, Hangs = 0, Dashes = 0, Tries = 0, Stuck = 0, Inside = 0; FVector Mark = FVector::ZeroVector; float Cling = 0.f; float Since = 0.f; double Side = 1.0; } Auto;
	/** Sounds and particles that follow from how he moves. */
	void UpdateEffects(float DeltaSeconds);
	FVector Feet() const;
	void Respawn();
	void Die();
	void Tackle();
	bool Yank(const FVector& Start, const FVector& Way);
	double YankFrom = 0.0;
	void Announce(int32 Points, const FString& Text);
	void ScoreSpeed(float DeltaSeconds);
	UStaticMeshComponent* AddGunPart(const TCHAR* Name, const FVector& Location, const FVector& SizeCm);

	UPROPERTY() TObjectPtr<UBLMovementComponent> Kit;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCRRecoilComponent> Recoil;
	UPROPERTY() TArray<TObjectPtr<UCRRecoilPattern>> RecoilPatterns; // one for each gun carried
	UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> GunRoot;
	UPROPERTY() TObjectPtr<UBLAir> Air;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> MuzzleFlash;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> GunParts;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> GunAccent;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> SightDot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GunModel;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> ScopeModel;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> MagazineModel; // on its own only while he reloads
	UPROPERTY() TObjectPtr<UStaticMesh> GunWhole;
	UPROPERTY() TObjectPtr<UStaticMesh> GunOpen; // without its magazine
	/** The old magazine out, a new one in. */
	void MoveMagazine();

	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GloveR;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> GloveL;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBLBody> Self;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UBLHands> Hands;
	UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Lens; // speed streaks and the red edge

	FTransform SpawnTransform;
	FBLOperator Current;
	struct FHeld
	{
		BLWeapons::FWeaponSetup Setup;
		BLWeapons::FStats Stats;
		int32 Ammo = 0;
	};
	FHeld Held[2];
	FGearSlot Gear[BLWeapons::NumGear];
	int32 CookSlot = -1;
	float CookTime = 0.f;
	float Throwing = 0.f;
	int32 HurtKind = 0; // 0 the gun, else BLWeapons::EGear
	float LastMetres = 0.f;
	int32 ShotId = 0;        // counts the trigger pulls
	int32 StruckShot = -1;   // the last one that hit somebody
	int32 RefundedShot = -1;
	float Shaking = 0.f;
	double SprayedAt = -10.0;
	int32 Streak = 0;
	float FeedLeft = 0.32f;
	int32 HeadRow = 0;
	int32 Trait = 0;            // BLWeapons::ETrait, picked before the match
	double LoaderUntil = -10.0; // second wind: quick reload
	double RunnerUntil = -10.0; // runner: quick feet
	float ReloadLong = 1.f;
	int32 LastWallKicks = 0;
	int32 LastSnaps = 0, LastLaunches = 0;

	// Springs: a shot throws the gun, a damped spring brings it home
	float BackPlace = 0.f, BackSpeed = 0.f, TiltPlace = 0.f, TiltSpeed = 0.f, SidePlace = 0.f, SideSpeed = 0.f;
	int32 InHand = 0;
	BLWeapons::FStats Weapon; // the gun in hand, attachments included
	float SwapLeft = 0.f;
	FVector AimPlace = FVector(43, 0, -9.4); // brings the sight of this gun to the eye
	float RunFov = 110.f;
	float AimAlpha = 0.f; // 0 from the hip, 1 fully aimed
	float Health = 100.f;
	int32 Ammo = 30;
	bool bFiring = false;
	bool bAiming = false;
	bool bSprintHeld = false;
	float ForwardInput = 0.f;
	float ShotCooldown = 0.f;
	float ReloadLeft = 0.f;
	float Kick = 0.f;
	float CameraZ = 64.f;
	float ViewRoll = 0.f;

	// Cover
	FVector EyeOff = FVector(0, 0, 64), PeekShown = FVector::ZeroVector;
	float CoverView = 0.f, Noticed = 0.f, NoticeLeft = 0.f, CoverShoulder = 1.f;
	bool bWasCovered = false, bWasHanging = false;
	bool bCoverClear = true; // far enough out to shoot
	float SelfBent = 0.f, SelfSits = 0.f;
	FBLHooks Hooks;
	FVector HookSeen = FVector::ZeroVector;
	bool bHookSeen = false;
	float HookLookLeft = 0.f;
	BLWeapons::FOutfit SelfSuit;
	bool bSelfDressed = false;
	int32 SelfGun = -1;
	float SelfYaw = 0.f, SelfSide = 1.f, SelfStride = 0.f;
	double LastHitTime = -10.0;
	double LastHurtTime = -10.0;
	bool bHeadHit = false;
	float HurtYaw = 0.f;
	TArray<FBLHitNote> HitNotes;

	// Weapon sway: the gun hangs behind the view a little and dips on landing
	FRotator LastView = FRotator::ZeroRotator;
	float SwayYaw = 0.f, SwayPitch = 0.f, SwayRise = 0.f, Dip = 0.f;
	FVector GunPlace = FVector(42, 17.5, -17.5);
	FRotator GunTurn = FRotator::ZeroRotator;
	double BobPhase = 0.0;
	float RushShown = 0.f;

	// What he was doing in the last frame
	bool bWasSliding = false, bWasOnWall = false, bWasGrappling = false, bWasMantling = false, bWasInAir = false;
	int32 LastJumps = 0;
	int32 LastHops = 0;
	float StepLeft = 2.f;

	// Score. Momentum follows the speed up at once and falls slowly, so a short landing does not cost the multiplier.
	float Momentum = 0.f;
	FBLStats Stats;
	float SpeedPointsPart = 0.f; // the fraction not yet paid out
	int32 LastPoints = 0;
	FString LastEvent;
	double LastScoreTime = -10.0;
};
