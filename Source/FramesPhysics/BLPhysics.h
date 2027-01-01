#pragma once

// The physics of everything that falls: bodies, limbs, canisters. Jolt (MIT, github.com/jrouwe/JoltPhysics) behind a few plain functions.
// Unreal's units and axes go in and out as they are: centimetres, kilograms, Z up. No Unreal in here, so Tests/physics_test.cpp runs without it.
#ifndef FRAMESPHYSICS_API
#define FRAMESPHYSICS_API
#endif

struct FBLPlace
{
	double At[3] = { 0, 0, 0 };
	float Turn[4] = { 0, 0, 0, 1 }; // x y z w
};

/** One limb: a box or a capsule, and the joint that holds it to its parent. */
struct FBLLimb
{
	int Parent = -1;
	FBLPlace Place;                   // middle of the limb, X along it
	float Half[3] = { 10, 5, 5 };     // a capsule when bRound: Half[0] along, Half[1] its radius
	bool bRound = false;
	float Mass = 5.f;
	double Joint[3] = { 0, 0, 0 };    // in the world
	float Parents[4] = { 0, 0, 0, 1 }; // the bones' own turns in the world: equal when the man stands at rest
	float Own[4] = { 0, 0, 0, 1 };
	float Axis[3] = { 1, 0, 0 };      // the joint turns freely around this one (in the bones' space)...
	float Side[3] = { 0, 1, 0 };      // ...and leans around this one and the third
	float TurnFrom = -0.3f, TurnTo = 0.3f, LeanSide = 0.5f, LeanOver = 0.5f; // radians
};

class FRAMESPHYSICS_API FBLPhysics
{
public:
	FBLPhysics();
	~FBLPhysics();
	FBLPhysics(const FBLPhysics&) = delete;
	FBLPhysics& operator=(const FBLPhysics&) = delete;

	// ---- what never moves
	void AddWall(const FBLPlace& Place, const float Half[3]);
	void AddRock(const FBLPlace& Place, const float* Points, int Count); // a convex hull, points relative to Place
	void Ready();                                                        // once, after the last wall

	// ---- loose things. Every function takes the number AddBox returned
	int AddBox(const FBLPlace& Place, const float Half[3], float Mass, float Bounce);
	void Remove(int Body);
	FBLPlace Where(int Body) const;
	void Put(int Body, const FBLPlace& Place);
	void Speed(int Body, float Out[3]) const;
	void SetSpeed(int Body, const float Cms[3]);
	void Push(int Body, const float Cms[3], const double* At = nullptr); // adds speed; off the middle it spins too
	void Spin(int Body, const float RadPerSecond[3]);
	float Knock(int Body);                                               // the hardest blow since the last question, cm/s

	void Blast(const double At[3], float Reach, float Cms);              // away from At, half of it up, less with the distance

	// ---- men. Limbs[0] is the hips; a limb comes after its parent, one without weight gets no body, one without a parent flies free. Returns the number of the first body, the others follow
	int AddMan(const FBLLimb* Limbs, int Count, bool bKicked = true);
	void RemoveMan(int First);
	void Hold(int First, float Grip);                                    // 1 braces hard, 0 hangs loose
	void Brace(int First, int Limb, const float Turn[4]);                // the pose he braces towards: this bone as seen from its parent

	// ---- those who walk push whatever lies in their way
	int AddWalker(float Radius, float HalfHeight);
	void Walk(int Walker, const double At[3], const float Cms[3], bool bThere);

	void Step(float Seconds);
	int Awake() const;

private:
	struct FInside;
	FInside* In;
};
