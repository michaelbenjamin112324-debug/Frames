#if defined(_MSC_VER) && !defined(DLLEXPORT)
#define DLLEXPORT __declspec(dllexport) // Unreal's word, which its build tool puts into FRAMESPHYSICS_API. Its headers stay out of here
#endif
#include "BLPhysics.h"

#include "Jolt/Jolt.h"
#include "Jolt/Core/Factory.h"
#include "Jolt/Core/JobSystemSingleThreaded.h"
#include "Jolt/Core/TempAllocator.h"
#include "Jolt/Physics/Body/BodyCreationSettings.h"
#include "Jolt/Physics/Body/BodyLockMulti.h"
#include "Jolt/Physics/Collision/GroupFilter.h"
#include "Jolt/Physics/Collision/Shape/BoxShape.h"
#include "Jolt/Physics/Collision/Shape/CapsuleShape.h"
#include "Jolt/Physics/Collision/Shape/ConvexHullShape.h"
#include "Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h"
#include "Jolt/Physics/Constraints/SwingTwistConstraint.h"
#include "Jolt/Physics/PhysicsSystem.h"
#include "Jolt/RegisterTypes.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

using namespace JPH;

namespace
{
	constexpr float Cm = 0.01f; // Jolt counts in metres
	enum : ObjectLayer { Fixed, Loose, Walker, Ghost, NumLayers }; // Ghost: loose, but nobody can kick it

	struct FLayers final : BroadPhaseLayerInterface, ObjectVsBroadPhaseLayerFilter, ObjectLayerPairFilter
	{
		uint GetNumBroadPhaseLayers() const override { return 2; }
		BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer Layer) const override { return BroadPhaseLayer(Layer == Fixed ? 0 : 1); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
		const char* GetBroadPhaseLayerName(BroadPhaseLayer Layer) const override { return Layer == BroadPhaseLayer(0) ? "fixed" : "loose"; }
#endif
		bool ShouldCollide(ObjectLayer A, BroadPhaseLayer B) const override { return A == Loose || A == Ghost || (A == Walker && B == BroadPhaseLayer(1)); }
		bool ShouldCollide(ObjectLayer A, ObjectLayer B) const override { return (A == Walker && B == Ghost) || (A == Ghost && B == Walker) ? false : A == Loose || A == Ghost || B == Loose || B == Ghost; }
	};

	/** The limbs of one man never push each other: in the pose he falls from, they overlap. */
	struct FOwnLimbs final : GroupFilter
	{
		bool CanCollide(const CollisionGroup& A, const CollisionGroup& B) const override { return A.GetGroupID() != B.GetGroupID(); }
	};

	struct FBlows final : ContactListener
	{
		std::map<BodyID, float> Hardest; // one thread does the steps, so no lock
		void OnContactAdded(const Body& A, const Body& B, const ContactManifold& Where, ContactSettings&) override
		{
			const RVec3 At = Where.GetWorldSpaceContactPointOn1(0);
			const float Hard = std::fabs((A.GetPointVelocity(At) - B.GetPointVelocity(At)).Dot(Where.mWorldSpaceNormal)) / Cm;
			for (const Body* One : { &A, &B }) { if (One->IsDynamic()) { float& Most = Hardest[One->GetID()]; Most = std::max(Most, Hard); } }
		}
	};

	Vec3 V(const float* P) { return Vec3(P[0], P[1], P[2]); }
	RVec3 Metres(const double* P) { return RVec3(Real(P[0] * 0.01), Real(P[1] * 0.01), Real(P[2] * 0.01)); }
	Quat Q(const float* P) { return Quat(P[0], P[1], P[2], P[3]).Normalized(); }
	void TraceNothing(const char*, ...) {}

	void StartJolt()
	{
		static const bool bOnce = [] { RegisterDefaultAllocator(); Trace = TraceNothing; Factory::sInstance = new Factory; RegisterTypes(); return true; }();
		(void)bOnce;
	}
	struct FStarter { FStarter() { StartJolt(); } };
}

struct FBLPhysics::FInside : FStarter
{
	FLayers Layers;
	FBlows Blows;
	TempAllocatorImpl Scratch{ 8 * 1024 * 1024 };
	JobSystemSingleThreaded Jobs{ cMaxPhysicsJobs };
	PhysicsSystem World;
	Ref<FOwnLimbs> OwnLimbs = new FOwnLimbs;
	std::vector<BodyID> Bodies;                               // by our numbers; invalid when gone
	struct FMan { int Count = 0; std::vector<Ref<SwingTwistConstraint>> Joints; std::vector<Quat> Axes; };
	std::map<int, FMan> Men;
	/** A shin that starts inside a thin floor gets pushed out below it, and the floor then holds the whole man by his leg. Such a limb goes back to its joint. */
	void Mend()
	{
		BodyInterface& Here = World.GetBodyInterfaceNoLock();
		for (auto& One : Men)
		{
			for (const Ref<SwingTwistConstraint>& Joint : One.second.Joints) // parents come first
			{
				if (!Joint) { continue; }
				const Body &Above = *Joint->GetBody1(), &Limb = *Joint->GetBody2();
				const Vec3 Gap = Vec3(Above.GetCenterOfMassTransform() * Joint->GetLocalSpacePosition1() - Limb.GetCenterOfMassTransform() * Joint->GetLocalSpacePosition2());
				if (Gap.LengthSq() < 0.08f * 0.08f) { continue; }
				Here.SetPosition(Limb.GetID(), Limb.GetPosition() + Gap, EActivation::Activate);
				Here.SetLinearAndAngularVelocity(Limb.GetID(), Above.GetLinearVelocity(), Above.GetAngularVelocity());
			}
		}
	}
	uint32 NextGroup = 1;

	BodyInterface& Do() { return World.GetBodyInterfaceNoLock(); }
	int Keep(BodyID Body)
	{
		Bodies.push_back(Body);
		return static_cast<int>(Bodies.size()) - 1;
	}
	BodyID Id(int Body) const { return Body >= 0 && Body < static_cast<int>(Bodies.size()) ? Bodies[Body] : BodyID(); }
	void Fix(const Shape* Form, const FBLPlace& Place)
	{
		BodyCreationSettings Made(Form, Metres(Place.At), Q(Place.Turn), EMotionType::Static, Fixed);
		Made.mFriction = 0.75f;
		Do().CreateAndAddBody(Made, EActivation::DontActivate);
	}
	void Drop(int Body)
	{
		const BodyID One = Id(Body);
		if (One.IsInvalid()) { return; }
		Blows.Hardest.erase(One);
		Do().RemoveBody(One);
		Do().DestroyBody(One);
		Bodies[Body] = BodyID();
	}
};

FBLPhysics::FBLPhysics() : In(new FInside)
{
	In->World.Init(16384, 0, 8192, 4096, In->Layers, In->Layers, In->Layers);
	In->World.SetGravity(Vec3(0, 0, -9.81f));
	In->World.SetContactListener(&In->Blows);
}

FBLPhysics::~FBLPhysics()
{
	while (!In->Men.empty()) { RemoveMan(In->Men.begin()->first); }
	delete In;
}

static Ref<Shape> BoxOf(const float Half[3])
{
	const Vec3 Size(std::max(Half[0] * Cm, 0.005f), std::max(Half[1] * Cm, 0.005f), std::max(Half[2] * Cm, 0.005f));
	return new BoxShape(Size, std::min(0.02f, Size.ReduceMin() * 0.4f));
}

void FBLPhysics::AddWall(const FBLPlace& Place, const float Half[3]) { In->Fix(BoxOf(Half), Place); }

void FBLPhysics::AddRock(const FBLPlace& Place, const float* Points, int Count)
{
	Array<Vec3> All;
	for (int I = 0; I < Count; ++I) { All.push_back(V(Points + I * 3) * Cm); }
	const ShapeSettings::ShapeResult Made = ConvexHullShapeSettings(All, 0.01f).Create();
	if (Made.IsValid()) { In->Fix(Made.Get(), Place); }
}

void FBLPhysics::Ready() { In->World.OptimizeBroadPhase(); }

int FBLPhysics::AddBox(const FBLPlace& Place, const float Half[3], float Mass, float Bounce)
{
	BodyCreationSettings Made(BoxOf(Half), Metres(Place.At), Q(Place.Turn), EMotionType::Dynamic, Loose);
	Made.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
	Made.mMassPropertiesOverride.mMass = Mass;
	Made.mFriction = 0.6f;
	Made.mRestitution = Bounce;
	Made.mAngularDamping = 0.3f;
	Made.mMotionQuality = EMotionQuality::LinearCast; // thin walls and fast things
	return In->Keep(In->Do().CreateAndAddBody(Made, EActivation::Activate));
}

void FBLPhysics::Remove(int Body) { In->Drop(Body); }

FBLPlace FBLPhysics::Where(int Body) const
{
	FBLPlace Out;
	const BodyID One = In->Id(Body);
	if (One.IsInvalid()) { return Out; }
	RVec3 At; Quat Turn;
	In->Do().GetPositionAndRotation(One, At, Turn);
	for (int I = 0; I < 3; ++I) { Out.At[I] = static_cast<double>(At[I]) * 100.0; }
	Out.Turn[0] = Turn.GetX(); Out.Turn[1] = Turn.GetY(); Out.Turn[2] = Turn.GetZ(); Out.Turn[3] = Turn.GetW();
	return Out;
}

void FBLPhysics::Put(int Body, const FBLPlace& Place)
{
	const BodyID One = In->Id(Body);
	if (!One.IsInvalid()) { In->Do().SetPositionAndRotation(One, Metres(Place.At), Q(Place.Turn), EActivation::Activate); }
}

void FBLPhysics::Speed(int Body, float Out[3]) const
{
	const BodyID One = In->Id(Body);
	const Vec3 Now = One.IsInvalid() ? Vec3::sZero() : In->Do().GetLinearVelocity(One) / Cm;
	for (int I = 0; I < 3; ++I) { Out[I] = Now[I]; }
}

void FBLPhysics::SetSpeed(int Body, const float Cms[3])
{
	const BodyID One = In->Id(Body);
	if (!One.IsInvalid()) { In->Do().SetLinearVelocity(One, V(Cms) * Cm); }
}

void FBLPhysics::Push(int Body, const float Cms[3], const double* At)
{
	const BodyID One = In->Id(Body);
	if (One.IsInvalid()) { return; }
	BodyInterface& Do = In->Do();
	if (!At) { Do.AddLinearVelocity(One, V(Cms) * Cm); return; }
	BodyLockWrite Lock(In->World.GetBodyLockInterfaceNoLock(), One);
	const float Mass = Lock.Succeeded() && Lock.GetBody().IsDynamic() ? 1.f / Lock.GetBody().GetMotionProperties()->GetInverseMass() : 0.f;
	Do.AddImpulse(One, V(Cms) * (Cm * Mass), Metres(At));
}

void FBLPhysics::Spin(int Body, const float RadPerSecond[3])
{
	const BodyID One = In->Id(Body);
	if (!One.IsInvalid()) { In->Do().SetAngularVelocity(One, V(RadPerSecond)); }
}

void FBLPhysics::Blast(const double At[3], float Reach, float Cms)
{
	BodyInterface& Do = In->Do();
	for (const BodyID One : In->Bodies)
	{
		if (One.IsInvalid() || Do.GetMotionType(One) != EMotionType::Dynamic) { continue; }
		const Vec3 Away = Vec3(Do.GetCenterOfMassPosition(One) - Metres(At));
		const float Far = Away.Length() / Cm, Left = 1.f - Far / Reach;
		if (Left <= 0.f) { continue; }
		Do.ActivateBody(One);
		Do.AddLinearVelocity(One, (Away / std::max(0.2f, Away.Length()) + Vec3(0, 0, 0.5f)) * (Cms * Cm * Left));
	}
}

float FBLPhysics::Knock(int Body)
{
	const auto Found = In->Blows.Hardest.find(In->Id(Body));
	if (Found == In->Blows.Hardest.end()) { return 0.f; }
	const float Hard = Found->second;
	In->Blows.Hardest.erase(Found);
	return Hard;
}

int FBLPhysics::AddMan(const FBLLimb* Limbs, int Count, bool bKicked)
{
	const CollisionGroup Group(In->OwnLimbs, In->NextGroup++, 0);
	std::vector<BodyID> Made;
	int First = -1;
	for (int I = 0; I < Count; ++I)
	{
		const FBLLimb& Limb = Limbs[I];
		if (Limb.Mass <= 0.f) { Made.push_back(BodyID()); In->Keep(BodyID()); continue; } // goes along with its parent
		Ref<Shape> Form;
		if (Limb.bRound) // Jolt's capsule stands along Y, ours lies along X
		{
			const float Radius = Limb.Half[1] * Cm;
			Form = new RotatedTranslatedShape(Vec3::sZero(), Quat::sFromTo(Vec3::sAxisY(), Vec3::sAxisX()), new CapsuleShape(std::max(0.01f, Limb.Half[0] * Cm - Radius), Radius));
		}
		else { Form = BoxOf(Limb.Half); }
		BodyCreationSettings Set(Form, Metres(Limb.Place.At), Q(Limb.Place.Turn), EMotionType::Dynamic, bKicked ? Loose : Ghost);
		Set.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
		Set.mMassPropertiesOverride.mMass = Limb.Mass;
		Set.mInertiaMultiplier = 1.6f; // thin forearms would tremble
		Set.mFriction = 0.85f;
		Set.mLinearDamping = 0.08f;
		Set.mAngularDamping = 0.9f;
		Set.mMaxAngularVelocity = 22.f;
		Set.mMotionQuality = EMotionQuality::LinearCast;
		Set.mCollisionGroup = Group;
		const BodyID One = In->Do().CreateAndAddBody(Set, EActivation::Activate);
		Made.push_back(One);
		const int Number = In->Keep(One);
		if (I == 0) { First = Number; }
	}

	FInside::FMan Man;
	Man.Count = Count;
	Man.Joints.resize(Count);
	Man.Axes.resize(Count, Quat::sIdentity());
	for (int I = 1; I < Count; ++I)
	{
		const FBLLimb& Limb = Limbs[I];
		if (Limb.Parent < 0 || Limb.Mass <= 0.f) { continue; }
		SwingTwistConstraintSettings Set;
		Set.mSpace = EConstraintSpace::WorldSpace;
		Set.mPosition1 = Set.mPosition2 = Metres(Limb.Joint);
		const Quat Theirs = Q(Limb.Parents), Own = Q(Limb.Own);
		Set.mTwistAxis1 = Theirs * V(Limb.Axis); Set.mPlaneAxis1 = Theirs * V(Limb.Side);
		Set.mTwistAxis2 = Own * V(Limb.Axis);    Set.mPlaneAxis2 = Own * V(Limb.Side);
		Set.mNormalHalfConeAngle = Limb.LeanOver;
		Set.mPlaneHalfConeAngle = Limb.LeanSide;
		Set.mTwistMinAngle = Limb.TurnFrom;
		Set.mTwistMaxAngle = Limb.TurnTo;
		Set.mMaxFrictionTorque = 1.2f * Limb.Mass * 0.25f;
		for (MotorSettings* Motor : { &Set.mSwingMotorSettings, &Set.mTwistMotorSettings }) { *Motor = MotorSettings(6.f, 1.f); }
		const BodyID Both[] = { Made[Limb.Parent], Made[I] };
		const BodyLockMultiWrite Lock(In->World.GetBodyLockInterfaceNoLock(), Both, 2);
		Ref<SwingTwistConstraint> Joint = static_cast<SwingTwistConstraint*>(Set.Create(*Lock.GetBody(0), *Lock.GetBody(1)));
		Joint->SetNumPositionStepsOverride(4);
		// braces towards the pose he has now
		const Quat Pose = Joint->GetRotationInConstraintSpace();
		Joint->SetTargetOrientationCS(Pose);
		// he may be twisted further than a joint should go (running sideways). It must not snap back in one step
		Quat Swing, Twist;
		Pose.GetSwingTwist(Swing, Twist);
		const auto Angle = [](float Part, float W) { const float Half = std::atan2(Part, W); return 2.f * (Half > JPH_PI * 0.5f ? Half - JPH_PI : Half < -JPH_PI * 0.5f ? Half + JPH_PI : Half); };
		const float Turned = Angle(Twist.GetX(), Twist.GetW()), Aside = std::abs(Angle(Swing.GetY(), Swing.GetW())), Over = std::abs(Angle(Swing.GetZ(), Swing.GetW()));
		Joint->SetTwistMinAngle(std::min(Set.mTwistMinAngle, Turned - 0.03f));
		Joint->SetTwistMaxAngle(std::max(Set.mTwistMaxAngle, Turned + 0.03f));
		Joint->SetPlaneHalfConeAngle(std::min(3.1f, std::max(Set.mPlaneHalfConeAngle, Aside * 1.15f + 0.03f)));
		Joint->SetNormalHalfConeAngle(std::min(3.1f, std::max(Set.mNormalHalfConeAngle, Over * 1.15f + 0.03f)));
		In->World.AddConstraint(Joint);
		Man.Joints[I] = Joint;
		const Vec3 X = V(Limb.Axis).Normalized(), Z = V(Limb.Side).Normalized(); // the joint's own axes, as Jolt lays them
		Man.Axes[I] = Mat44(Vec4(X, 0), Vec4(Z.Cross(X), 0), Vec4(Z, 0), Vec4(0, 0, 0, 1)).GetQuaternion().Normalized();
	}
	In->Men[First] = Man;
	return First;
}

void FBLPhysics::RemoveMan(int First)
{
	const auto Found = In->Men.find(First);
	if (Found == In->Men.end()) { return; }
	for (const Ref<SwingTwistConstraint>& Joint : Found->second.Joints) { if (Joint) { In->World.RemoveConstraint(Joint); } }
	for (int I = 0; I < Found->second.Count; ++I) { In->Drop(First + I); }
	In->Men.erase(Found);
}

void FBLPhysics::Hold(int First, float Grip)
{
	const auto Found = In->Men.find(First);
	if (Found == In->Men.end()) { return; }
	const EMotorState State = Grip > 0.01f ? EMotorState::Position : EMotorState::Off;
	for (const Ref<SwingTwistConstraint>& Joint : Found->second.Joints)
	{
		if (!Joint) { continue; }
		for (MotorSettings* Motor : { &Joint->GetSwingMotorSettings(), &Joint->GetTwistMotorSettings() })
		{
			Motor->mSpringSettings = SpringSettings(ESpringMode::FrequencyAndDamping, 1.f + 7.f * Grip, 1.f);
			Motor->SetTorqueLimit(20.f + 380.f * Grip * Grip); // a strong man's hip gives about 200 Nm
		}
		Joint->SetSwingMotorState(State);
		Joint->SetTwistMotorState(State);
	}
}

void FBLPhysics::Brace(int First, int Limb, const float Turn[4])
{
	const auto Found = In->Men.find(First);
	if (Found == In->Men.end() || Limb <= 0 || Limb >= Found->second.Count) { return; }
	const Quat& Axes = Found->second.Axes[Limb];
	Found->second.Joints[Limb]->SetTargetOrientationCS(Axes.Conjugated() * Q(Turn) * Axes);
}

int FBLPhysics::AddWalker(float Radius, float HalfHeight)
{
	Ref<Shape> Form = new RotatedTranslatedShape(Vec3::sZero(), Quat::sFromTo(Vec3::sAxisY(), Vec3::sAxisZ()), new CapsuleShape(std::max(0.05f, (HalfHeight - Radius) * Cm), Radius * Cm));
	BodyCreationSettings Set(Form, RVec3(0, 0, -50), Quat::sIdentity(), EMotionType::Kinematic, Walker);
	Set.mFriction = 0.1f;
	return In->Keep(In->Do().CreateAndAddBody(Set, EActivation::Activate));
}

void FBLPhysics::Walk(int Walker, const double At[3], const float Cms[3], bool bThere)
{
	const BodyID One = In->Id(Walker);
	if (One.IsInvalid()) { return; }
	const double Away[3] = { 0, 0, -5000 - Walker * 400.0 };
	In->Do().SetPosition(One, Metres(bThere ? At : Away), EActivation::Activate);
	Vec3 Going = V(Cms) * Cm;
	const float Fast = Going.Length();
	if (Fast > 7.f) { Going *= 7.f / Fast; } // at 80 km/h he would bat a body across the map
	In->Do().SetLinearVelocity(One, bThere ? Going : Vec3::sZero());
}

void FBLPhysics::Step(float Seconds)
{
	if (Seconds <= 0.f) { return; }
	Seconds = std::min(Seconds, 0.066f);
	In->World.Update(Seconds, Seconds > 0.0125f ? static_cast<int>(std::ceil(Seconds / 0.0125f)) : 1, &In->Scratch, &In->Jobs);
	In->Mend();
}

int FBLPhysics::Awake() const { return static_cast<int>(In->World.GetNumActiveBodies(EBodyType::RigidBody)); }
