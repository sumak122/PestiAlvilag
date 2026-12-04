// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MarketModel.h"

/**
 * The Pest Danube quay of 1932 as basic shapes (MarketModel::FShape): the
 * stone parapet along the top of the upper quay's wall, the ramps down to the
 * lower quay (alsó rakpart) with their railings, and the iron bollards for
 * the barges along the water's edge. The ground, the walls themselves and
 * the water are AOsmGraybox's (map data "land", "quay", "water"); the lines
 * come from the map data's "quay_lines" (Tools/OsmGraybox/osm_to_graybox.py
 * pest_quay). ADanubeQuay puts the shapes in the game.
 *
 * Header-only, in world cm (X east, Y south, Z up), so it can be built and
 * looked at outside the engine. Both lines run north to south; the river is
 * on their west side.
 */
namespace QuayModel
{
	// Heights, the same as OsmGraybox's.
	constexpr double UpperZ = 2.0;
	constexpr double LowerZ = -600.0;
	constexpr double WaterZ = -850.0;

	// The parapet on the upper quay's wall.
	constexpr double ParapetHeight = 95.0;
	constexpr double ParapetThick = 45.0;
	constexpr double PillarEvery = 450.0;
	// A ramp: how long and wide, and the opening in the parapet at its top.
	constexpr double RampLength = 6000.0;
	constexpr double RampWide = 600.0;
	constexpr double RampOpening = 900.0;
	// Bollards along the lower quay's water edge.
	constexpr double BollardEvery = 2500.0;
	constexpr double BollardIn = 70.0;

	namespace Colors
	{
		const FLinearColor Granite(0.44f, 0.42f, 0.38f);
		const FLinearColor Coping(0.52f, 0.50f, 0.46f);
		const FLinearColor RampStone(0.36f, 0.35f, 0.32f);
		const FLinearColor Iron(0.05f, 0.05f, 0.055f);
	}

	inline void Add(TArray<MarketModel::FShape>& Out, int32 Shape, const FLinearColor& Color, const FVector& At, const FVector& Size,
		double Yaw, bool bCollide, double Pitch = 0.0)
	{
		Out.Add({ Shape, Color, At, Size, Pitch, Yaw, 0.0, bCollide });
	}

	/** A polyline with its length so far at each point, for walking along it by distance. */
	struct FLine
	{
		TArray<FVector2D> Points;
		TArray<double> Along;

		explicit FLine(const TArray<FVector2D>& InPoints) : Points(InPoints)
		{
			double Sum = 0.0;
			for (int32 i = 0; i < Points.Num(); ++i)
			{
				if (i > 0)
				{
					Sum += FVector2D::Distance(Points[i - 1], Points[i]);
				}
				Along.Add(Sum);
			}
		}

		double Length() const { return Along.Num() > 0 ? Along.Last() : 0.0; }

		/** The point Distance cm along the line. */
		FVector2D At(double Distance) const
		{
			if (Points.Num() == 0)
			{
				return FVector2D::ZeroVector;
			}
			for (int32 i = 1; i < Points.Num(); ++i)
			{
				if (Distance <= Along[i] || i == Points.Num() - 1)
				{
					const double Span = FMath::Max(Along[i] - Along[i - 1], 1.0);
					const double T = FMath::Clamp((Distance - Along[i - 1]) / Span, 0.0, 1.0);
					return FMath::Lerp(Points[i - 1], Points[i], T);
				}
			}
			return Points[0];
		}
	};

	/** The river's side of a line running north to south: west, more or less. */
	inline FVector2D RiverSide(const FVector2D& From, const FVector2D& To)
	{
		const FVector2D Dir = (To - From).GetSafeNormal();
		return FVector2D(-Dir.Y, Dir.X);
	}

	inline double YawOf(const FVector2D& Dir)
	{
		return FMath::RadiansToDegrees(FMath::Atan2(Dir.Y, Dir.X));
	}

	/** A run of parapet from A to B along the wall's top, on the land side of the line. */
	inline void Parapet(TArray<MarketModel::FShape>& Out, const FVector2D& A, const FVector2D& B)
	{
		const double Length = FVector2D::Distance(A, B);
		if (Length < 20.0)
		{
			return;
		}
		const FVector2D Dir = (B - A) / Length;
		const FVector2D In = -RiverSide(A, B);
		const FVector2D Mid = (A + B) * 0.5 + In * (ParapetThick * 0.5);
		const double Yaw = YawOf(Dir);
		Add(Out, MarketModel::Cube, Colors::Granite, FVector(Mid, UpperZ + ParapetHeight * 0.5), FVector(Length + 2.0, ParapetThick, ParapetHeight), Yaw, true);
		// The coping stone on top, a little wider.
		Add(Out, MarketModel::Cube, Colors::Coping, FVector(Mid, UpperZ + ParapetHeight + 6.0), FVector(Length + 4.0, ParapetThick + 12.0, 12.0), Yaw, false);
		// Square pillars now and then.
		for (double D = PillarEvery * 0.5; D < Length; D += PillarEvery)
		{
			const FVector2D P = A + Dir * D + In * (ParapetThick * 0.5);
			Add(Out, MarketModel::Cube, Colors::Coping, FVector(P, UpperZ + (ParapetHeight + 25.0) * 0.5), FVector(58.0, ParapetThick + 16.0, ParapetHeight + 25.0), Yaw, false);
		}
	}

	/** A ramp from the upper quay at Top down to the lower quay at Bottom, on the river side of the wall. */
	inline void Ramp(TArray<MarketModel::FShape>& Out, const FVector2D& Top, const FVector2D& Bottom)
	{
		const double Run = FVector2D::Distance(Top, Bottom);
		if (Run < 1000.0)
		{
			return;
		}
		const FVector2D Dir = (Bottom - Top) / Run;
		const FVector2D Out2 = RiverSide(Top, Bottom);
		const double Drop = UpperZ - LowerZ;
		const double Slope = FMath::Atan2(Drop, Run);
		const double Pitch = -FMath::RadiansToDegrees(Slope);
		const double Slant = FMath::Sqrt(Run * Run + Drop * Drop);
		const double Yaw = YawOf(Dir);
		const FVector2D Mid = (Top + Bottom) * 0.5 + Out2 * (RampWide * 0.5);

		// The roadway: a thick pitched slab whose top runs from the upper quay
		// down to the lower one; its underside sinks into the lower quay.
		constexpr double Thick = 300.0;
		const double MidZ = (UpperZ + LowerZ) * 0.5 - Thick * 0.5 / FMath::Cos(Slope);
		Add(Out, MarketModel::Cube, Colors::RampStone, FVector(Mid, MidZ), FVector(Slant, RampWide, Thick), Yaw, true, Pitch);
		// Masonry under its upper half, down to the lower quay.
		const double HalfRun = Run * 0.5;
		const double FillTop = UpperZ - Thick;
		const FVector2D FillMid = Top + Dir * (HalfRun * 0.5) + Out2 * (RampWide * 0.5);
		Add(Out, MarketModel::Cube, Colors::Granite, FVector(FillMid, (FillTop + LowerZ) * 0.5), FVector(HalfRun, RampWide, FillTop - LowerZ), Yaw, true);

		// An iron railing along the river side and across the top end.
		const FVector2D RailMid = Mid + Out2 * (RampWide * 0.5 - 8.0);
		Add(Out, MarketModel::Cube, Colors::Iron, FVector(RailMid, (UpperZ + LowerZ) * 0.5 + 95.0), FVector(Slant, 6.0, 6.0), Yaw, false, Pitch);
		Add(Out, MarketModel::Cube, Colors::Iron, FVector(RailMid, (UpperZ + LowerZ) * 0.5 + 45.0), FVector(Slant, 4.0, 4.0), Yaw, false, Pitch);
		// An unseen-thin wall under the rail, so nobody walks off the side.
		Add(Out, MarketModel::Cube, Colors::Iron, FVector(RailMid, (UpperZ + LowerZ) * 0.5 + 50.0), FVector(Slant, 3.0, 100.0), Yaw, true, Pitch);
		for (double D = 0.0; D <= Run; D += 250.0)
		{
			const FVector2D P = Top + Dir * D + Out2 * (RampWide - 8.0);
			const double Z = UpperZ - Drop * (D / Run);
			Add(Out, MarketModel::Cube, Colors::Iron, FVector(P, Z + 50.0), FVector(7.0, 7.0, 100.0), Yaw, false);
		}
		const FVector2D EndMid = Top + Out2 * (RampWide * 0.5);
		Add(Out, MarketModel::Cube, Colors::Iron, FVector(EndMid, UpperZ + 50.0), FVector(6.0, RampWide, 100.0), Yaw, true);
	}

	/** Everything along the quay, from its two lines (Unreal cm) and the ramps (cm along the wall line). */
	inline TArray<MarketModel::FShape> Build(const TArray<FVector2D>& WallLine, const TArray<FVector2D>& WaterLine, const TArray<double>& Ramps)
	{
		TArray<MarketModel::FShape> Shapes;
		const FLine Wall(WallLine);

		// The parapet, broken where a ramp starts.
		TArray<TPair<double, double>> Openings;
		for (const double R : Ramps)
		{
			Openings.Add(TPair<double, double>(R - 50.0, R + RampOpening));
		}
		for (int32 i = 1; i < Wall.Points.Num(); ++i)
		{
			const double S0 = Wall.Along[i - 1];
			const double S1 = Wall.Along[i];
			double From = S0;
			while (From < S1)
			{
				// The next opening that cuts this piece, if any.
				double To = S1;
				double Skip = -1.0;
				for (const TPair<double, double>& Gap : Openings)
				{
					if (Gap.Value > From && Gap.Key < To)
					{
						if (Gap.Key <= From)
						{
							Skip = FMath::Max(Skip, Gap.Value);
						}
						else
						{
							To = Gap.Key;
						}
					}
				}
				if (Skip > From)
				{
					From = FMath::Min(Skip, S1);
					continue;
				}
				Parapet(Shapes, Wall.At(From), Wall.At(To));
				From = To;
			}
		}

		for (const double R : Ramps)
		{
			if (R + RampLength < Wall.Length())
			{
				Ramp(Shapes, Wall.At(R), Wall.At(R + RampLength));
			}
		}

		// Bollards a step in from the water's edge, kept clear of the ramps' feet.
		const FLine Edge(WaterLine);
		for (double D = BollardEvery * 0.5; D < Edge.Length(); D += BollardEvery)
		{
			const FVector2D P = Edge.At(D);
			const FVector2D Next = Edge.At(D + 100.0);
			const FVector2D In = -RiverSide(P, Next);
			const FVector2D Spot = P + In * BollardIn;
			Add(Shapes, MarketModel::Cylinder, Colors::Iron, FVector(Spot, LowerZ + 35.0), FVector(32.0, 32.0, 70.0), 0.0, true);
			Add(Shapes, MarketModel::Cylinder, Colors::Iron, FVector(Spot, LowerZ + 72.0), FVector(44.0, 44.0, 8.0), 0.0, false);
		}
		// The lower quay's edge stones, a low lip along the water.
		for (int32 i = 1; i < Edge.Points.Num(); ++i)
		{
			const FVector2D A = Edge.Points[i - 1];
			const FVector2D B = Edge.Points[i];
			const double Length = FVector2D::Distance(A, B);
			if (Length < 20.0)
			{
				continue;
			}
			const FVector2D In = -RiverSide(A, B);
			Add(Shapes, MarketModel::Cube, Colors::Coping, FVector((A + B) * 0.5 + In * 30.0, LowerZ + 6.0), FVector(Length + 2.0, 60.0, 16.0), YawOf((B - A) / Length), false);
		}
		return Shapes;
	}
}
