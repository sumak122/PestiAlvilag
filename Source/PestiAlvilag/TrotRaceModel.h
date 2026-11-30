#pragma once

#include "CoreMinimal.h"
#include "TrotTrackModel.h"

/**
 * The races at the Kerepesi út trotting track: the horses, the way round
 * the oval, the race day's times and the odds (header only: no engine
 * actors, so it can be tried outside the engine). ATrotRaces runs it.
 *
 * Each horse has a hidden ability and staying power (the same in every
 * game) and may like mud or be nervous (breaks into a gallop and loses
 * ground); the public see only its last three places and its traits, and
 * price the horses on those, so the weather, a tip or knowing a horse
 * gives the player an edge.
 */
namespace TrotRaceModel
{
	// ---- The horses -------------------------------------------------------

	struct FHorseInfo
	{
		const TCHAR* Name;
		const TCHAR* Driver;
		/** HorseCartModel::ECoat. */
		int32 Coat;
		bool bMud;
		bool bNervous;
	};

	constexpr int32 NumHorses = 16;
	inline const FHorseInfo& Horse(int32 Index)
	{
		static const FHorseInfo All[NumHorses] = {
			{ TEXT("D\u00e9lib\u00e1b"), TEXT("Kov\u00e1cs J\u00e1nos"), 0, false, false },
			{ TEXT("Bety\u00e1r"), TEXT("Szab\u00f3 Istv\u00e1n"), 3, false, false },
			{ TEXT("Zivatar"), TEXT("Farkas L\u00e1szl\u00f3"), 1, true, false },
			{ TEXT("Vill\u00e1m"), TEXT("Horv\u00e1th K\u00e1roly"), 2, false, true },
			{ TEXT("T\u00fcnd\u00e9r"), TEXT("Nagy P\u00e1l"), 1, false, false },
			{ TEXT("Hajnalcsillag"), TEXT("T\u00f3th Gyula"), 0, false, false },
			{ TEXT("Cs\u00e1rd\u00e1s"), TEXT("Varga Imre"), 0, false, true },
			{ TEXT("Bog\u00e1ncs"), TEXT("Kiss B\u00e9la"), 2, true, false },
			{ TEXT("S\u00e1rk\u00e1ny"), TEXT("Moln\u00e1r Ferenc"), 3, true, false },
			{ TEXT("Rem\u00e9ny"), TEXT("Balogh S\u00e1ndor"), 1, false, false },
			{ TEXT("Pajkos"), TEXT("Papp Lajos"), 0, false, true },
			{ TEXT("Husz\u00e1r"), TEXT("Lakatos Mih\u00e1ly"), 3, false, false },
			{ TEXT("Gy\u00f6ngyv\u00e9r"), TEXT("Tak\u00e1cs G\u00e9za"), 2, false, false },
			{ TEXT("Szell\u0151"), TEXT("Juh\u00e1sz Antal"), 1, false, true },
			{ TEXT("T\u00e1ltos"), TEXT("M\u00e9sz\u00e1ros Ern\u0151"), 0, true, false },
			{ TEXT("Fecske"), TEXT("Simon Dezs\u0151"), 3, false, false },
		};
		return All[FMath::Clamp(Index, 0, NumHorses - 1)];
	}
	/** Horse i races in stable i % NumStables' colours (TrotterModel::Silks); two of a stable never meet. */
	constexpr int32 NumStables = 8;
	inline int32 StableOf(int32 Horse) { return Horse % NumStables; }

	/** A horse's hidden ability and staying power (0 to 1), the same every game. */
	inline float Ability(int32 Horse)
	{
		static const float All[NumHorses] = { 0.82f, 0.55f, 0.48f, 0.78f, 0.36f, 0.22f, 0.64f, 0.40f, 0.58f, 0.30f, 0.70f, 0.66f, 0.45f, 0.86f, 0.52f, 0.15f };
		return All[FMath::Clamp(Horse, 0, NumHorses - 1)];
	}
	inline float Stamina(int32 Horse)
	{
		static const float All[NumHorses] = { 0.70f, 0.85f, 0.60f, 0.40f, 0.75f, 0.90f, 0.55f, 0.80f, 0.65f, 0.95f, 0.35f, 0.60f, 0.85f, 0.50f, 0.70f, 0.60f };
		return All[FMath::Clamp(Horse, 0, NumHorses - 1)];
	}

	// ---- The race day -----------------------------------------------------

	constexpr int32 RacesPerDay = 4;
	/** When each race starts (game hours): 13, 15, 17 and 19 o'clock. */
	inline float RaceHour(int32 Race) { return 13.f + 2.f * Race; }
	/** The windows open half an hour before the first race and close half an hour after the last. */
	constexpr float OpenHour = 12.5f;
	constexpr float CloseHour = 19.5f;
	/** The runners come out to the start this long before the off (game hours). */
	constexpr float ParadeHours = 0.25f;
	constexpr int32 Runners = 6;
	/** The best two by the public's reckoning start this much further back (cm). */
	constexpr double Handicap = 2000.0;
	constexpr int32 HandicapCount = 2;

	// ---- The way round ----------------------------------------------------

	/** The middle line of the sand, its radius in the turns. */
	constexpr double MidRadius = TrotTrackModel::Outer - TrotTrackModel::Sand * 0.5;
	constexpr double Lap = 4.0 * TrotTrackModel::Straight + 2.0 * PI * MidRadius;
	/** The finish is the post in front of the stand (X 0); they start this far before it on the same straight. */
	constexpr double StartBefore = 3000.0;
	constexpr double RaceLength = Lap + StartBefore;
	/** Lanes across the sand, from the inner rail out (cm from the middle of the oval). */
	constexpr double LaneWidth = 170.0;
	inline double LaneRadius(double Lane) { return TrotTrackModel::Inner + 130.0 + Lane * LaneWidth; }

	/** Is the point Along the way (0 at the finish, going west along the stand's straight) in a turn? */
	inline bool InTurn(double Along)
	{
		const double S = TrotTrackModel::Straight;
		const double Turn = PI * MidRadius;
		Along = FMath::Fmod(Along, Lap);
		if (Along < 0.0)
		{
			Along += Lap;
		}
		return (Along >= S && Along < S + Turn) || (Along >= 3.0 * S + Turn && Along < 3.0 * S + 2.0 * Turn);
	}

	/**
	 * Where a runner Along the way (cm along the middle line from the finish
	 * post, going west past the stand, round the west turn, east along the
	 * far straight and back round the east turn) is at Radius from the
	 * middle of the oval: the point in the track's frame and his heading (degrees).
	 */
	inline FVector2D PointAt(double Along, double Radius, double& OutYaw)
	{
		const double S = TrotTrackModel::Straight;
		const double Turn = PI * MidRadius;
		Along = FMath::Fmod(Along, Lap);
		if (Along < 0.0)
		{
			Along += Lap;
		}
		if (Along < S)
		{
			OutYaw = 180.0;
			return FVector2D(-Along, -Radius);
		}
		Along -= S;
		if (Along < Turn)
		{
			const double A = -HALF_PI - PI * Along / Turn;
			OutYaw = FMath::RadiansToDegrees(FMath::Atan2(-FMath::Cos(A), FMath::Sin(A)));
			return FVector2D(-S + Radius * FMath::Cos(A), Radius * FMath::Sin(A));
		}
		Along -= Turn;
		if (Along < 2.0 * S)
		{
			OutYaw = 0.0;
			return FVector2D(-S + Along, Radius);
		}
		Along -= 2.0 * S;
		if (Along < Turn)
		{
			const double A = HALF_PI - PI * Along / Turn;
			OutYaw = FMath::RadiansToDegrees(FMath::Atan2(-FMath::Cos(A), FMath::Sin(A)));
			return FVector2D(S + Radius * FMath::Cos(A), Radius * FMath::Sin(A));
		}
		Along -= Turn;
		OutYaw = 180.0;
		return FVector2D(S - Along, -Radius);
	}

	// ---- One race ---------------------------------------------------------

	/** The going, from AWeather::GetWet: 0 dry, 1 damp, 2 muddy. */
	inline int32 GoingOf(float Wet) { return Wet < 0.25f ? 0 : Wet < 0.6f ? 1 : 2; }

	/** Picks the six runners of a race: one horse from each of six stables, by the day and race. */
	inline void PickRunners(int32 Day, int32 Race, TArray<int32>& Out)
	{
		FRandomStream Random(Day * 31 + Race * 7 + 1932);
		TArray<int32> Stables;
		for (int32 S = 0; S < NumStables; ++S)
		{
			Stables.Add(S);
		}
		for (int32 i = Stables.Num() - 1; i > 0; --i)
		{
			Stables.Swap(i, Random.RandRange(0, i));
		}
		Out.Reset();
		for (int32 i = 0; i < Runners; ++i)
		{
			Out.Add(Stables[i] + NumStables * Random.RandRange(0, NumHorses / NumStables - 1));
		}
	}

	/** How good the public think a horse is (0 to 1): mostly what it is, partly its last places. */
	inline float PublicRating(int32 Horse, const TArray<int32>& LastPlaces)
	{
		float Form = 0.5f;
		if (LastPlaces.Num() > 0)
		{
			float Sum = 0.f;
			for (const int32 P : LastPlaces)
			{
				Sum += 1.f - (P - 1) / 5.f;
			}
			Form = Sum / LastPlaces.Num();
		}
		return 0.65f * Ability(Horse) + 0.35f * Form;
	}

	/** How far the public may be off about a horse (ability, either way). */
	constexpr float PublicDoubt = 0.22f;
	/** The track keeps this share of the money: odds are (1 - Take) / chance. */
	constexpr float Take = 0.15f;

	/** Odds from a chance, rounded to tenths as the board shows them. */
	inline float OddsOf(float Chance, float Lowest)
	{
		const float Raw = (1.f - Take) / FMath::Max(Chance, 0.02f);
		return FMath::Clamp(FMath::RoundToFloat(Raw * 10.f) / 10.f, Lowest, 30.f);
	}

	/** "4,5": odds with a decimal comma. */
	inline FString OddsText(float Odds)
	{
		return FString::Printf(TEXT("%.1f"), Odds).Replace(TEXT("."), TEXT(","));
	}

	/** The speed the horse trots at today, before breaks and luck in running (cm/s). */
	constexpr float BaseSpeed = 1300.f;
	constexpr float SpeedPerAbility = 170.f;
	/** Mud: a horse that likes it gains this share, the others lose some. */
	constexpr float MudGain = 0.012f;
	constexpr float MudLoss = 0.006f;
	/** Staying power: over the last FadeFrom cm a horse with none loses this share. */
	constexpr double FadeFrom = 30000.0;
	constexpr float FadeLoss = 0.035f;
	/** A break into a gallop: chance per second (nervous, and the rest), how long, how slow. */
	constexpr float BreakChanceNervous = 0.006f;
	constexpr float BreakChance = 0.001f;
	constexpr float BreakSlow = 0.72f;
	constexpr float BreakMin = 3.f;
	constexpr float BreakMax = 5.f;

	// ---- Running it -------------------------------------------------------

	struct FRunner
	{
		int32 Horse = 0;
		/** How good he is and how well he stays (the truth, or the public's guess when they price the race). */
		float Ability = 0.5f;
		float Stamina = 0.65f;
		/** Likes mud (the public's sums leave the going out). */
		bool bMud = false;
		/** Starts Handicap further back. */
		bool bBack = false;
		/** Travelled along the middle line since the off (cm), and how far he has to go. */
		double Run = 0.0;
		double Length = RaceLength;
		float Speed = 0.f;
		/** Lane across the sand (0 at the inner rail), and the one he is making for. */
		float Lane = 0.f;
		float LaneTarget = 0.f;
		/** Today's form and the ups and downs while running (shares of speed). */
		float DayForm = 0.f;
		float Surge = 0.f;
		/** Seconds left of a break into a gallop. */
		float Breaking = 0.f;
		int32 Breaks = 0;
		/** 1 for the winner, 0 while still running. */
		int32 Place = 0;

		/** Where he is on the way round (see PointAt). */
		double Along() const { return Lap - StartBefore - (bBack ? Handicap : 0.0) + Run; }
		bool IsBreaking() const { return Breaking > 0.f; }
	};

	struct FRace
	{
		TArray<FRunner> Field;
		float Wet = 0.f;
		float Clock = 0.f;
		int32 Finished = 0;
		bool IsOver() const { return Finished >= Field.Num(); }
	};

	/** Lines the runners up: lanes in their order, the two best by the public's ratings Handicap back, and today's form. */
	inline void LineUp(FRace& Race, const TArray<int32>& Horses, const TArray<bool>& Back, float Wet, FRandomStream& Random)
	{
		Race = FRace();
		Race.Wet = Wet;
		for (int32 i = 0; i < Horses.Num(); ++i)
		{
			FRunner R;
			R.Horse = Horses[i];
			R.Ability = TrotRaceModel::Ability(R.Horse);
			R.Stamina = TrotRaceModel::Stamina(R.Horse);
			R.bMud = Horse(R.Horse).bMud;
			R.bBack = Back.IsValidIndex(i) && Back[i];
			R.Length = RaceLength + (R.bBack ? Handicap : 0.0);
			R.DayForm = Random.FRandRange(-0.025f, 0.025f);
			Race.Field.Add(R);
		}
		// Lanes: the ones at the front side by side, the two behind in the inner lanes.
		int32 Front = 0;
		int32 Behind = 0;
		for (FRunner& R : Race.Field)
		{
			R.Lane = R.LaneTarget = static_cast<float>(R.bBack ? Behind++ : Front++);
		}
	}

	/** The speed a runner makes for just now (cm/s). */
	inline float WantedSpeed(const FRace& Race, const FRunner& R)
	{
		float Share = 1.f + R.DayForm + R.Surge;
		const int32 Going = GoingOf(Race.Wet);
		if (Going == 2)
		{
			Share += R.bMud ? MudGain : -MudLoss;
		}
		else if (Going == 1)
		{
			Share += R.bMud ? MudGain * 0.4f : -MudLoss * 0.4f;
		}
		const double Left = R.Length - R.Run;
		if (Left < FadeFrom)
		{
			Share -= FadeLoss * (1.f - R.Stamina) * static_cast<float>(1.0 - Left / FadeFrom);
		}
		if (R.IsBreaking())
		{
			Share *= BreakSlow;
		}
		return (BaseSpeed + SpeedPerAbility * R.Ability) * Share;
	}

	/** Is anyone within Gap (cm) of Along, in Lane, other than Self? */
	inline bool LaneTaken(const FRace& Race, int32 Self, float Lane, double Along, double Gap)
	{
		for (int32 j = 0; j < Race.Field.Num(); ++j)
		{
			const FRunner& O = Race.Field[j];
			if (j != Self && O.Place == 0 && FMath::Abs(O.Lane - Lane) < 0.8f && FMath::Abs(O.Along() - Along) < Gap)
			{
				return true;
			}
		}
		return false;
	}

	/** Moves the race on by Dt seconds. Returns true when someone has just finished. */
	inline bool Step(FRace& Race, float Dt, FRandomStream& Random)
	{
		Race.Clock += Dt;
		bool bCrossed = false;
		for (int32 i = 0; i < Race.Field.Num(); ++i)
		{
			FRunner& R = Race.Field[i];
			if (R.Place > 0)
			{
				// Past the post: easing up, still along the rail.
				R.Speed = FMath::Max(0.f, R.Speed - 90.f * Dt);
				R.Run += R.Speed * Dt;
				continue;
			}
			// Ups and downs, and now and then a break (more in the first seconds and in mud).
			R.Surge = FMath::Clamp(R.Surge + Random.FRandRange(-0.02f, 0.02f) * Dt, -0.015f, 0.015f);
			if (R.Breaking > 0.f)
			{
				R.Breaking -= Dt;
			}
			else
			{
				float Chance = Horse(R.Horse).bNervous ? BreakChanceNervous : BreakChance;
				Chance *= (Race.Clock < 8.f ? 2.f : 1.f) * (GoingOf(Race.Wet) == 2 ? 1.5f : 1.f);
				if (Random.FRand() < Chance * Dt)
				{
					R.Breaking = Random.FRandRange(BreakMin, BreakMax);
					++R.Breaks;
				}
			}
			float Wanted = WantedSpeed(Race, R);
			// Boxed in behind a slower one: out a lane if it is free, else stay behind him.
			const double Along = R.Along();
			for (int32 j = 0; j < Race.Field.Num(); ++j)
			{
				const FRunner& O = Race.Field[j];
				const double Ahead = O.Along() - Along;
				if (j != i && O.Place == 0 && FMath::Abs(O.Lane - R.Lane) < 0.8f && Ahead > 0.0 && Ahead < 420.0 && O.Speed < Wanted)
				{
					if (R.LaneTarget < 5.f && !LaneTaken(Race, i, R.LaneTarget + 1.f, Along, 450.0))
					{
						R.LaneTarget += 1.f;
					}
					else
					{
						Wanted = FMath::Min(Wanted, O.Speed);
					}
				}
			}
			// Back in towards the rail when there is room (not off a standing start).
			if (R.Run > 10000.0 && R.LaneTarget >= 1.f && FMath::Abs(R.Lane - R.LaneTarget) < 0.05f
				&& !LaneTaken(Race, i, R.LaneTarget - 1.f, Along, 600.0))
			{
				R.LaneTarget -= 1.f;
			}
			R.Lane = FMath::FInterpConstantTo(R.Lane, R.LaneTarget, Dt, 0.6f);
			R.Speed = FMath::FInterpConstantTo(R.Speed, Wanted, Dt, Wanted > R.Speed ? 260.f : 400.f);
			// Out wide in a turn covers more ground for the same way round.
			const double Wide = InTurn(Along) ? MidRadius / LaneRadius(R.Lane) : 1.0;
			R.Run += R.Speed * Dt * Wide;
			if (R.Run >= R.Length)
			{
				R.Place = ++Race.Finished;
				bCrossed = true;
			}
		}
		return bCrossed;
	}

	/** Runs a whole race at once (when the player was far off or the clock jumped). */
	inline void RunToEnd(FRace& Race, FRandomStream& Random, float Dt = 0.1f)
	{
		for (int32 Guard = 0; Guard < 20000 && !Race.IsOver(); ++Guard)
		{
			Step(Race, Dt, Random);
		}
	}

	/**
	 * The public's chance of each runner winning and finishing in the first
	 * two: the race run many times in their heads, with each horse as good as
	 * they rate it, an average stayer, and the going left out. Seeded, so the
	 * board shows the same odds every look.
	 */
	inline void PublicChances(const FRace& Lined, const TArray<float>& Ratings, uint32 Seed, TArray<float>& OutWin, TArray<float>& OutPlace)
	{
		const int32 N = Lined.Field.Num();
		OutWin.Init(0.f, N);
		OutPlace.Init(0.f, N);
		FRandomStream Random(static_cast<int32>(Seed));
		constexpr int32 Tries = 100;
		for (int32 t = 0; t < Tries; ++t)
		{
			FRace Guess = Lined;
			Guess.Wet = 0.f;
			for (int32 i = 0; i < N; ++i)
			{
				FRunner& R = Guess.Field[i];
				// Not sure of any horse: each guessed a little up or down.
				const float Doubt = (Random.FRand() + Random.FRand() - 1.f) * PublicDoubt;
				R.Ability = (Ratings.IsValidIndex(i) ? Ratings[i] : 0.5f) + Doubt;
				R.Stamina = 0.65f;
				R.bMud = false;
				R.DayForm = Random.FRandRange(-0.025f, 0.025f);
			}
			RunToEnd(Guess, Random, 0.25f);
			for (int32 i = 0; i < N; ++i)
			{
				const int32 Place = Guess.Field[i].Place;
				OutWin[i] += Place == 1 ? 1.f / Tries : 0.f;
				OutPlace[i] += Place >= 1 && Place <= 2 ? 1.f / Tries : 0.f;
			}
		}
	}
}
