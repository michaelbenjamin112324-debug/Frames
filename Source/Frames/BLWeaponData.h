#pragma once

#include <cmath>

// Every weapon number lives here. Plain C++ without engine calls, so Tests/balance_test.cpp can check this very file.
// Distances in metres, times in seconds, angles in degrees. Everyone has 100 health.

namespace BLWeapons
{
	constexpr float FullHealth = 100.f;
	constexpr int NumLooks = 3;     // bodies to choose from. Only the looks differ: everyone plays by the same rules
	constexpr int NumColors = 6;
	constexpr int NumSlots = 8;
	constexpr int NumGear = 2;      // equipment places per class

	enum EGun { AR, Shotgun, SMG, Sniper, DMR, Compact, Pistol, NumGuns, None = -1 };

	struct FGun
	{
		const TCHAR* Name;
		const TCHAR* Model;  // SM_<Model>
		const TCHAR* Role;
		float ShotsPerSecond;
		int Pellets;
		float Damage[3];     // per pellet: near, middle, far
		float Range[2];      // near until, middle until
		float HeadScale;
		int Magazine;
		float Reload;
		float AimTime;
		float SwapTime;      // to bring it up
		float HipSpread;
		float AimSpread;
		float RecoilUp;
		float RecoilSide;
		float RecoilSnap;
		float Mobility;
	};

	// Where each gun is meant to win: shotgun to 5 m, SMG to 12 m, AR to 30 m, DMR beyond that.
	// The sniper kills with one headshot and needs two body shots. Compact SMG and pistol are backups.
	constexpr FGun Guns[NumGuns] =
	{
		//                                                                                         rate  pel  damage                    range           head   mag rel   aim    swap   hip   aim    up     side   snap   move
		{ TEXT("Assault rifle"),  TEXT("AR"),      TEXT("Best from 12 to 30 m"),                   10.5f, 1, { 28.f, 18.f, 15.f }, { 30.f, 48.f }, 1.35f, 30, 1.6f, 0.23f, 0.45f, 2.2f, 0.12f, 0.34f, 0.55f, 0.70f, 1.00f },
		{ TEXT("Mini shotgun"),   TEXT("Shotgun"), TEXT("Best under 5 m, two solid hits"),          5.5f, 8, { 7.5f, 4.f, 1.5f },  { 6.f, 12.f },  1.00f,  6, 1.7f, 0.18f, 0.35f, 3.2f, 2.60f, 1.60f, 0.60f, 0.75f, 1.02f },
		{ TEXT("SMG"),            TEXT("SMG"),     TEXT("Best from 5 to 12 m"),                    15.0f, 1, { 25.f, 18.f, 13.f }, { 12.f, 22.f }, 1.35f, 32, 1.4f, 0.17f, 0.35f, 1.5f, 0.28f, 0.22f, 0.75f, 0.80f, 1.03f },
		{ TEXT("Sniper rifle"),   TEXT("Sniper"),  TEXT("One shot to the head, two to the body"),   1.1f, 1, { 85.f, 85.f, 85.f }, { 60.f, 90.f }, 1.50f,  5, 2.4f, 0.34f, 0.60f, 6.0f, 0.00f, 3.20f, 0.30f, 0.50f, 0.95f },
		{ TEXT("DMR"),            TEXT("DMR"),     TEXT("Best beyond 30 m"),                        3.2f, 1, { 72.f, 55.f, 50.f }, { 60.f, 90.f }, 1.35f, 12, 1.9f, 0.30f, 0.50f, 4.0f, 0.03f, 1.50f, 0.25f, 0.55f, 0.97f },
		{ TEXT("Compact SMG"),    TEXT("Compact"), TEXT("Backup: fast, short range"),              16.5f, 1, { 22.f, 17.f, 12.f }, { 9.f, 18.f },  1.35f, 26, 1.3f, 0.15f, 0.28f, 1.8f, 0.45f, 0.24f, 0.90f, 0.80f, 1.03f },
		{ TEXT("Heavy pistol"),   TEXT("Pistol"),  TEXT("Backup: steady, reaches further"),         8.0f, 1, { 35.f, 26.f, 20.f }, { 14.f, 25.f }, 1.35f, 12, 1.2f, 0.13f, 0.22f, 1.7f, 0.20f, 0.90f, 0.35f, 0.70f, 1.04f },
	};

	/** Pick one. It works with every gun, and none of them touches damage or fire rate. */
	enum ETrait { SecondWind, SlideLoader, Runner, CleanShot, SteadyHand, QuickHands, NumTraits };
	struct FTrait
	{
		const TCHAR* Name;
		const TCHAR* About;
	};
	constexpr FTrait Traits[NumTraits] =
	{
		{ TEXT("Second wind"),  TEXT("A gun kill makes your next reload 40% faster") },
		{ TEXT("Slide loader"), TEXT("Sliding feeds rounds into the gun you hold") },
		{ TEXT("Runner"),       TEXT("A gun kill gives 10% more speed for 5 seconds") },
		{ TEXT("Clean shot"),   TEXT("A headshot puts a round back") },
		{ TEXT("Steady hand"),  TEXT("Each headshot in a row kicks less") },
		{ TEXT("Quick hands"),  TEXT("Empty gun? The other comes up twice as fast") },
	};

	/** How a bullet flies. Air takes the same share of its speed every metre, gravity pulls it down. */
	constexpr float Gravity = 14.7f; // metres per second squared, the same as for everything else that is thrown or jumps
	struct FFlight
	{
		float Speed = 340.f;  // at the muzzle, metres per second
		float Drag = 0.0018f; // share of the speed lost per metre
		float Zero = 25.f;    // the distance the sights are set to

		/** Seconds to fly this far. */
		float Time(float Metres) const { return (std::exp(Drag * Metres) - 1.f) / (Drag * Speed); }
		/** Share of the speed left there. */
		float Left(float Metres) const { return std::exp(-Drag * Metres); }
		/** Metres it falls on the way. */
		float Drop(float Metres) const { const float T = Time(Metres); return 0.5f * Gravity * T * T; }
		/** How far up the barrel points, as a slope, to hit at the distance of the sights. */
		float Lift() const { return Zero > 0.f ? Drop(Zero) / Zero : 0.f; }
	};
	constexpr FFlight Flights[NumGuns] =
	{
		{ 340.f, 0.0018f, 28.f }, // assault rifle
		{ 230.f, 0.0110f,  0.f }, // mini shotgun: light pellets
		{ 260.f, 0.0045f, 14.f }, // SMG
		{ 540.f, 0.0008f, 50.f }, // sniper rifle
		{ 440.f, 0.0012f, 45.f }, // DMR
		{ 240.f, 0.0050f, 12.f }, // compact SMG
		{ 220.f, 0.0036f, 15.f }, // heavy pistol
	};

	/** Multipliers, 1 = no change. No attachment touches body damage or fire rate: that is what keeps kill times fair. */
	struct FAttachment
	{
		const TCHAR* Name;
		const TCHAR* Good;
		const TCHAR* Bad;
		float Range = 1.f;
		float RecoilUp = 1.f;
		float RecoilSide = 1.f;
		float HipSpread = 1.f;
		float AimTime = 1.f;
		float Mobility = 1.f;
		float Magazine = 1.f;
		float Reload = 1.f;
		float Noise = 1.f;
		float AimFov = 0.f; // optics only
		float Head = 1.f;
	};

	enum ESlot { Optic, Muzzle, Barrel, Grip, Magazine, Stock, Laser, Rounds };
	constexpr const TCHAR* SlotNames[NumSlots] = { TEXT("Optic"), TEXT("Muzzle"), TEXT("Barrel"), TEXT("Grip"), TEXT("Magazine"), TEXT("Stock"), TEXT("Laser"), TEXT("Rounds") };
	constexpr int MaxChoices = 4;

	constexpr FAttachment Attachments[NumSlots][MaxChoices] =
	{
		//                                                                                             range  up    side  hip   aim   move  mag   rel   noise fov
		{
			{ TEXT("Red dot"),         TEXT("Clear view"),               TEXT(""),                         1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  75.f },
			{ TEXT("2x scope"),        TEXT("Zoom"),                     TEXT("Slower aim"),               1.f,  1.f,  1.f,  1.f,  1.15f, 1.f, 1.f,  1.f,  1.f,  52.f },
			{ TEXT("4x scope"),        TEXT("Strong zoom"),              TEXT("Much slower aim"),          1.f,  1.f,  1.f,  1.10f, 1.35f, 1.f, 1.f, 1.f,  1.f,  30.f },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("Bare muzzle"),     TEXT("No change"),                TEXT("") },
			{ TEXT("Compensator"),     TEXT("Less climb and sway"),      TEXT("Wider hip fire"),           1.f,  0.82f, 0.90f, 1.15f },
			{ TEXT("Suppressor"),      TEXT("Much quieter, small flash"), TEXT("Shorter range"),           0.88f, 1.f, 1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  0.35f },
			{ TEXT("Muzzle brake"),    TEXT("Much less sway"),           TEXT("More climb, slower aim"),   1.f,  1.05f, 0.70f, 1.f, 1.06f },
		},
		{
			{ TEXT("Standard barrel"), TEXT("No change"),                TEXT("") },
			{ TEXT("Long barrel"),     TEXT("Longer range"),             TEXT("Slower aim, slower walk"),  1.15f, 1.f, 1.f,  1.f,  1.15f, 0.97f },
			{ TEXT("Short barrel"),    TEXT("Faster aim, faster walk"),  TEXT("Shorter range"),            0.85f, 1.f, 1.f,  1.f,  0.85f, 1.02f },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("No grip"),         TEXT("No change"),                TEXT("") },
			{ TEXT("Vertical grip"),   TEXT("Less climb"),               TEXT("Slower walk"),              1.f,  0.88f, 1.f, 1.f,  1.f,  0.98f },
			{ TEXT("Angled grip"),     TEXT("Faster aim"),               TEXT("More climb"),               1.f,  1.08f, 1.f, 1.f,  0.88f },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("Standard mag"),    TEXT("No change"),                TEXT("") },
			{ TEXT("Extended mag"),    TEXT("40% more rounds"),          TEXT("Slower reload and walk"),   1.f,  1.f,  1.f,  1.f,  1.f,  0.97f, 1.4f, 1.2f },
			{ TEXT("Fast mag"),        TEXT("Faster reload"),            TEXT("20% fewer rounds"),         1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  0.8f, 0.75f },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("Standard stock"),  TEXT("No change"),                TEXT("") },
			{ TEXT("Light stock"),     TEXT("Faster on your feet"),      TEXT("More climb"),               1.f,  1.08f, 1.f, 1.f,  1.f,  1.04f },
			{ TEXT("Heavy stock"),     TEXT("Much less climb and sway"), TEXT("Slower walk and aim"),      1.f,  0.85f, 0.85f, 1.f, 1.08f, 0.97f },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("No laser"),        TEXT("No change"),                TEXT("") },
			{ TEXT("Laser sight"),     TEXT("Much tighter hip fire"),    TEXT("Slower aim"),               1.f,  1.f,  1.f,  0.60f, 1.08f },
			{ nullptr, nullptr, nullptr },
			{ nullptr, nullptr, nullptr },
		},
		{
			{ TEXT("Standard rounds"), TEXT("No change"),                TEXT("") },
			{ TEXT("High calibre"),    TEXT("Headshots hurt more"),      TEXT("More climb"),               1.f,  1.10f, 1.f, 1.f,  1.f,  1.f,  1.f,  1.f,  1.f,  0.f, 1.12f },
			{ TEXT("Light rounds"),    TEXT("Less climb, quicker reload"), TEXT("Shorter range"),          0.90f, 0.90f, 1.f, 1.f, 1.f,  1.f,  1.f,  0.92f },
			{ nullptr, nullptr, nullptr },
		},
	};

	/** What fits on which gun. The first choice of every slot always fits. */
	constexpr bool Fits(int Gun, int Slot, int Choice)
	{
		if (Choice < 0 || Choice >= MaxChoices || !Attachments[Slot][Choice].Name) { return false; }
		if (Choice == 0) { return true; }
		if (Slot == Optic && Choice == 2) { return Gun == AR || Gun == Sniper || Gun == DMR; }
		if (Slot == Muzzle && Gun == Shotgun) { return Choice == 2; }
		if (Slot == Grip) { return Gun != Pistol && Gun != Compact; }
		if (Slot == Stock) { return Gun != Pistol; }
		if (Slot == Rounds && Choice == 1) { return Gun != Shotgun && Gun != Sniper && Gun != DMR; } // those already kill in one or two
		return true;
	}

	/** A frame: how he looks and what he starts with. Any frame can carry any two guns, any fitting attachments and any trait. */
	constexpr const TCHAR* Looks[NumLooks] = { TEXT("Plated"), TEXT("Runner"), TEXT("Long coat") };

	/** What can be swapped on him. Each piece has its own look and colour; the chest's colour is also his light, his gun's stripe and his screen. */
	enum EBody { BodyHead, BodyChest, BodyArmL, BodyArmR, BodyLegs, NumBody };
	constexpr const TCHAR* BodyNames[NumBody] = { TEXT("Head"), TEXT("Chest"), TEXT("Left arm"), TEXT("Right arm"), TEXT("Legs") };
	struct FOutfit
	{
		int Look[NumBody] = {};
		int Color[NumBody] = {};
		constexpr bool operator==(const FOutfit& Other) const
		{
			for (int Part = 0; Part < NumBody; ++Part) { if (Look[Part] != Other.Look[Part] || Color[Part] != Other.Color[Part]) { return false; } }
			return true;
		}
		/** Part -1: the whole suit. */
		constexpr void Set(int Part, int InLook, int InColor)
		{
			for (int One = 0; One < NumBody; ++One) { if (Part < 0 || Part == One) { if (InLook >= 0) { Look[One] = InLook; } if (InColor >= 0) { Color[One] = InColor; } } }
		}
	};

	/** Ready-made suits to start from. Looks: 0 Plated, 1 Runner, 2 Long coat. Colours: red, cyan, green, violet, yellow, white. */
	struct FSkin
	{
		const TCHAR* Name;
		FOutfit Suit; // head, chest, left arm, right arm, legs
	};
	constexpr int NumSkins = 8;
	constexpr FSkin Skins[NumSkins] =
	{
		{ TEXT("Breacher"),    { { 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0 } } },
		{ TEXT("Volt"),        { { 1, 1, 1, 1, 1 }, { 1, 1, 1, 1, 1 } } },
		{ TEXT("Undertaker"),  { { 2, 2, 2, 2, 2 }, { 2, 2, 2, 2, 2 } } },
		{ TEXT("Courier"),     { { 1, 2, 1, 2, 1 }, { 4, 4, 3, 4, 3 } } },
		{ TEXT("Scrapper"),    { { 0, 1, 0, 2, 0 }, { 4, 0, 4, 0, 4 } } },
		{ TEXT("Night shift"), { { 2, 1, 2, 2, 1 }, { 3, 3, 1, 1, 3 } } },
		{ TEXT("White noise"), { { 1, 0, 1, 1, 0 }, { 5, 5, 0, 0, 5 } } },
		{ TEXT("Acid rain"),   { { 2, 0, 0, 1, 1 }, { 2, 3, 2, 3, 2 } } },
	};

	struct FWeaponSetup
	{
		int Gun = AR;
		int Parts[NumSlots] = {};
	};
	/** The one frame, as the player built it: any guns, any trait, any equipment, any look. */
	struct FFrameSetup
	{
		FWeaponSetup Weapons[2];
		int Gear[NumGear] = { 1, 2 };
		int Trait = SecondWind;
		FOutfit Suit;
	};

	/** Equipment. Damage at the centre and at the edge; Radius in metres. */
	enum EGear { NoGear, Knife, Grenade, Claymore, NumGearKinds, Street }; // Street: a barrel or a live floor, nothing anyone carries
	struct FGear
	{
		const TCHAR* Name;
		const TCHAR* About;
		int Count;
		float Damage;
		float Edge;
		float Radius;
		float Speed;     // of the throw, metres per second
		float Fuse;      // seconds
		float Recharge;  // seconds for one more
	};
	constexpr FGear Gears[NumGearKinds] =
	{
		{ TEXT("Empty"),          TEXT("Nothing"),                                  0, 0.f,   0.f,  0.f, 0.f,  0.f,  0.f },
		{ TEXT("Throwing knife"), TEXT("Kills in one hit. Walk over it to pick it up"), 2, 200.f, 0.f,  0.f, 42.f, 0.f,  22.f },
		{ TEXT("Grenade"),        TEXT("Hold to cook it, let go to throw"),         1, 150.f, 30.f, 6.5f, 19.f, 3.2f, 28.f },
		{ TEXT("Claymore"),       TEXT("Goes off when an enemy walks in front"),    1, 170.f, 40.f, 5.f, 0.f,  0.f,  30.f },
	};

	constexpr FFrameSetup Default{ { { AR, { 0, 1, 0, 0, 0 } }, { Shotgun, { 0, 0, 0, 0, 0 } } }, { Knife, Grenade }, SecondWind, {} };

	/** How many attachments a gun carries. There is no budget: every one pays for itself with its drawback. */
	constexpr int Fitted(const FWeaponSetup& Weapon)
	{
		int Sum = 0;
		for (const int Part : Weapon.Parts) { Sum += Part > 0; }
		return Sum;
	}

	/** Makes any setup legal: two different guns, parts they take, two different pieces of equipment, a trait that exists. */
	constexpr FFrameSetup Repair(FFrameSetup Setup)
	{
		const FFrameSetup& Own = Default;
		for (int W = 0; W < 2; ++W)
		{
			FWeaponSetup& Weapon = Setup.Weapons[W];
			if (Weapon.Gun < 0 || Weapon.Gun >= NumGuns) { Weapon = Own.Weapons[W]; }
			for (int Slot = 0; Slot < NumSlots; ++Slot)
			{
				if (!Fits(Weapon.Gun, Slot, Weapon.Parts[Slot])) { Weapon.Parts[Slot] = 0; }
			}
		}
		if (Setup.Weapons[1].Gun == Setup.Weapons[0].Gun) { Setup.Weapons[1] = Own.Weapons[Own.Weapons[1].Gun == Setup.Weapons[0].Gun ? 0 : 1]; }
		for (int Place = 0; Place < NumGear; ++Place)
		{
			int& Kind = Setup.Gear[Place];
			if (Kind <= NoGear || Kind >= NumGearKinds) { Kind = Own.Gear[Place]; }
		}
		if (Setup.Gear[0] == Setup.Gear[1]) { Setup.Gear[1] = Setup.Gear[0] == Knife ? Grenade : Knife; }
		if (Setup.Trait < 0 || Setup.Trait >= NumTraits) { Setup.Trait = Own.Trait; }
		for (int Part = 0; Part < NumBody; ++Part)
		{
			if (Setup.Suit.Look[Part] < 0 || Setup.Suit.Look[Part] >= NumLooks) { Setup.Suit.Look[Part] = 0; }
			if (Setup.Suit.Color[Part] < 0 || Setup.Suit.Color[Part] >= NumColors) { Setup.Suit.Color[Part] = 0; }
		}
		return Setup;
	}

	/** A gun with its attachments worked in. This is what the game shoots with and what the class screen shows. */
	struct FStats
	{
		FGun Gun = Guns[AR];
		float AimFov = 75.f;
		float Noise = 1.f;
		float Swift = 1.f; // muzzle speed, from the barrel, the muzzle and the rounds

		/** Damage eases from one level to the next over the first fifth past each range. */
		static constexpr float Ease(float Metres, float From, float High, float Low)
		{
			const float T = (Metres - From) / (From * 0.2f);
			return T <= 0.f ? High : T >= 1.f ? Low : High + (Low - High) * T;
		}
		/** Per pellet. */
		constexpr float DamageAt(float Metres) const
		{
			return Metres <= Gun.Range[1] ? Ease(Metres, Gun.Range[0], Gun.Damage[0], Gun.Damage[1]) : Ease(Metres, Gun.Range[1], Ease(Gun.Range[1], Gun.Range[0], Gun.Damage[0], Gun.Damage[1]), Gun.Damage[2]);
		}
		constexpr int ShotsToKill(float Metres, bool bHead = false) const
		{
			const float Damage = DamageAt(Metres) * Gun.Pellets * (bHead ? Gun.HeadScale : 1.f);
			int Shots = 1;
			while (Shots * Damage < FullHealth) { ++Shots; }
			return Shots;
		}
		/** Time to kill in seconds, from the first hit to the last, when every shot lands. */
		constexpr float TimeToKill(float Metres, bool bHead = false) const
		{
			return (ShotsToKill(Metres, bHead) - 1) / Gun.ShotsPerSecond;
		}
	};

	constexpr FStats Build(const FWeaponSetup& Setup)
	{
		FStats Out;
		Out.Gun = Guns[Setup.Gun];
		float Rounds = 1.f;
		for (int Slot = 0; Slot < NumSlots; ++Slot)
		{
			const FAttachment& Part = Attachments[Slot][Setup.Parts[Slot]];
			Out.Gun.Range[0] *= Part.Range;
			Out.Gun.Range[1] *= Part.Range;
			Out.Swift *= Part.Range;
			Out.Gun.RecoilUp *= Part.RecoilUp;
			Out.Gun.RecoilSide *= Part.RecoilSide;
			Out.Gun.HipSpread *= Part.HipSpread;
			Out.Gun.AimTime *= Part.AimTime;
			Out.Gun.Mobility *= Part.Mobility;
			Out.Gun.Reload *= Part.Reload;
			Out.Noise *= Part.Noise;
			Out.Gun.HeadScale *= Part.Head;
			Rounds *= Part.Magazine;
			if (Part.AimFov > 0.f) { Out.AimFov = Part.AimFov; }
		}
		Out.Gun.Magazine = static_cast<int>(Out.Gun.Magazine * Rounds + 0.5f);
		return Out;
	}
}
