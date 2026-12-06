// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

/**
 * Painted faces: the eyes, brows, lips, rouge, shading, wrinkles and
 * stubble of a person, painted in code into a small picture that is laid
 * over the front of the head (PersonKit::DressFace makes the head skin with
 * UVs from UVAt, FaceTexture turns the picture into a texture). The nose,
 * ears, moustache and beard stay 3D shapes, as they stand out from the face.
 *
 * Everything is in head units: cm from the middle of the skull, before the
 * head's scale (Hr); Y across the face (+ is the person's right... it does
 * not matter, both sides are the same), Z up. The picture covers Y from
 * -HalfWidth to HalfWidth and Z from Bottom to Top, seen from the front.
 */
namespace FaceArt
{
	constexpr double HalfWidth = 9.0;
	constexpr double Top = 8.0;
	constexpr double Bottom = -12.5;
	/** Only the head's skin in front of this (head units forward of the skull's middle) is painted; the sides and back are plain skin. */
	constexpr double FrontFrom = 2.0;
	/** Pixels across and down. */
	constexpr int32 Size = 256;

	/** What the painted face looks like. Two people with the same look share one picture. */
	struct FFaceLook
	{
		bool bWoman = false;
		/** Lines on the brow, by the eyes and mouth, bags under the eyes. */
		bool bOlder = false;
		/** 0 round, 1 long, 2 square jawed (heavier brows), 3 thin and bony (hollow cheeks). */
		int32 Kind = 0;
		FLinearColor Skin = FLinearColor(0.72f, 0.50f, 0.38f);
		FLinearColor Brow = FLinearColor(0.10f, 0.07f, 0.05f);
		/** 0 brown, 1 blue, 2 grey, 3 green. */
		int32 Eye = 0;
		/** Stubble or a full beard's colour over the jaw, and how thick (0 none). */
		FLinearColor Stubble = FLinearColor(0.10f, 0.07f, 0.05f);
		float StubbleAmount = 0.f;
		/** The expression of the moment (talking, blinking): the mouth 0 shut, 1 a little open, 2 open; the eyes shut. */
		int32 Mouth = 0;
		bool bEyesShut = false;

		uint32 Key() const
		{
			auto Q = [](float V) { return uint32(FMath::Clamp(V, 0.f, 1.f) * 40.f + 0.5f); };
			uint32 K = (bWoman ? 1u : 0u) | (bOlder ? 2u : 0u) | (uint32(Kind & 3) << 2) | (uint32(Eye & 3) << 4)
				| (uint32(FMath::Clamp(Mouth, 0, 2)) << 6) | (bEyesShut ? 256u : 0u);
			const uint32 Parts[] = { Q(Skin.R), Q(Skin.G), Q(Skin.B), Q(Brow.R), Q(Brow.G), Q(Brow.B), Q(Stubble.R), Q(Stubble.G), Q(Stubble.B), Q(StubbleAmount) };
			for (const uint32 P : Parts)
			{
				K = K * 2654435761u ^ (P + 0x9e3779b9u + (K << 6) + (K >> 2));
			}
			return K;
		}
	};

	/** Where a point on the front of the head (head units) lands on the picture, seen straight on. */
	inline FVector2D UVAt(const FVector& Local)
	{
		return FVector2D(0.5 + Local.Y / (2.0 * HalfWidth), (Top - Local.Z) / (Top - Bottom));
	}

	namespace Detail
	{
		inline double Smooth(double A, double B, double X)
		{
			const double T = FMath::Clamp((X - A) / (B - A), 0.0, 1.0);
			return T * T * (3.0 - 2.0 * T);
		}

		/** Distance from P to the segment A-B. */
		inline double ToSegment(const FVector2D& P, const FVector2D& A, const FVector2D& B)
		{
			const FVector2D Ab = B - A;
			const double Len2 = FVector2D::DotProduct(Ab, Ab);
			const double T = Len2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - A, Ab) / Len2, 0.0, 1.0) : 0.0;
			return (P - (A + Ab * T)).Size();
		}

		/** Distance to a line through points, and how far along it (0..1) the nearest point is. */
		inline double ToLine(const FVector2D& P, const TArray<FVector2D>& Points, double& Along)
		{
			double Best = 1e9;
			double Total = 0.0;
			double BestAt = 0.0;
			for (int32 i = 0; i + 1 < Points.Num(); ++i)
			{
				const FVector2D Ab = Points[i + 1] - Points[i];
				const double Len = Ab.Size();
				const double Len2 = Len * Len;
				const double T = Len2 > 1e-9 ? FMath::Clamp(FVector2D::DotProduct(P - Points[i], Ab) / Len2, 0.0, 1.0) : 0.0;
				const double D = (P - (Points[i] + Ab * T)).Size();
				if (D < Best)
				{
					Best = D;
					BestAt = Total + Len * T;
				}
				Total += Len;
			}
			Along = Total > 0.0 ? BestAt / Total : 0.0;
			return Best;
		}

		inline FLinearColor Scaled(const FLinearColor& C, float R, float G, float B)
		{
			return FLinearColor(C.R * R, C.G * G, C.B * B, 1.f);
		}

		/** Linear colour (0..1) to an sRGB byte. */
		inline uint8 ToByte(float Linear)
		{
			const double C = FMath::Clamp(static_cast<double>(Linear), 0.0, 1.0);
			const double S = C <= 0.0031308 ? C * 12.92 : 1.055 * FMath::Pow(C, 1.0 / 2.4) - 0.055;
			return static_cast<uint8>(FMath::Clamp(S * 255.0 + 0.5, 0.0, 255.0));
		}
	}

	/**
	 * Paints the face into Out: Size x Size pixels of R, G, B, A (sRGB
	 * colour; alpha is how much the paint covers the skin under it).
	 */
	inline void Paint(const FFaceLook& L, TArray<uint8>& Out)
	{
		using namespace Detail;
		Out.SetNumZeroed(Size * Size * 4);
		const bool W = L.bWoman;
		const double Pixel = (2.0 * HalfWidth) / Size;
		const FLinearColor Shade = Scaled(L.Skin, 0.74f, 0.68f, 0.68f);
		const FLinearColor Deep = Scaled(L.Skin, 0.42f, 0.32f, 0.30f);
		const FLinearColor Lash(0.04f, 0.03f, 0.03f);
		const FLinearColor White(0.80f, 0.78f, 0.72f);
		const FLinearColor EyeColors[] = {
			FLinearColor(0.14f, 0.07f, 0.03f),
			FLinearColor(0.12f, 0.24f, 0.42f),
			FLinearColor(0.24f, 0.28f, 0.30f),
			FLinearColor(0.16f, 0.22f, 0.10f),
		};
		const FLinearColor Iris = EyeColors[L.Eye & 3];
		// Lipstick on a younger woman, plain lips on the rest.
		const bool bPaint = W && !L.bOlder;
		const FLinearColor UpperLip = bPaint ? FLinearColor(0.48f, 0.08f, 0.08f) : Scaled(L.Skin, 0.80f, 0.55f, 0.55f);
		const FLinearColor LowerLip = bPaint ? FLinearColor(0.58f, 0.12f, 0.11f) : Scaled(L.Skin, 0.88f, 0.62f, 0.60f);
		const FLinearColor Rouge(0.78f, 0.30f, 0.26f);
		const double BrowThick = (W ? 0.17 : 0.30) * (L.Kind == 2 ? 1.25 : 1.0);

		// The almond of an eye: how far inside it a point is (>0 inside), for an eye at Ey.
		auto Almond = [](double Dy, double Dz)
		{
			const double T = FMath::Abs(Dy) / 1.5;
			if (T >= 1.0)
			{
				return -(T - 1.0) * 1.5 - FMath::Abs(Dz);
			}
			const double Up = 0.80 * FMath::Pow(1.0 - T * T, 0.75);
			const double Down = -0.58 * (1.0 - T * T);
			return FMath::Min(Up - Dz, Dz - Down);
		};

		const double Lift = L.bOlder ? -0.1 : 0.0;
		const TArray<FVector2D> BrowLine = { FVector2D(1.4, 4.15 + Lift), FVector2D(2.4, 4.6 + Lift), FVector2D(3.6, 4.75 + Lift), FVector2D(5.0, 4.25 + Lift) };
		const TArray<FVector2D> BagLine = { FVector2D(2.3, 0.85), FVector2D(3.4, 0.55), FVector2D(4.4, 0.85) };
		const TArray<FVector2D> FoldLine = { FVector2D(2.0, -2.6), FVector2D(2.8, -4.4), FVector2D(3.25, -6.4) };

		for (int32 Py = 0; Py < Size; ++Py)
		{
			for (int32 Px = 0; Px < Size; ++Px)
			{
				// Leave a clear border, so the sides of the head (off the picture's edge) stay plain skin.
				if (Px < 2 || Py < 2 || Px >= Size - 2 || Py >= Size - 2)
				{
					continue;
				}
				const double Y = ((Px + 0.5) / Size - 0.5) * 2.0 * HalfWidth;
				const double Z = Top - (Py + 0.5) / Size * (Top - Bottom);
				const double Ay = FMath::Abs(Y);
				const double Side = Y < 0.0 ? -1.0 : 1.0;

				// Paint layers one over another: colour C at cover A.
				double R = 0.0, G = 0.0, B = 0.0, A = 0.0;
				auto Over = [&R, &G, &B, &A](const FLinearColor& C, double Cover)
				{
					Cover = FMath::Clamp(Cover, 0.0, 1.0);
					if (Cover <= 0.0)
					{
						return;
					}
					const double NewA = Cover + A * (1.0 - Cover);
					R = (C.R * Cover + R * A * (1.0 - Cover)) / NewA;
					G = (C.G * Cover + G * A * (1.0 - Cover)) / NewA;
					B = (C.B * Cover + B * A * (1.0 - Cover)) / NewA;
					A = NewA;
				};
				// A soft line: full within Half of it, fading over Soft.
				auto LineCover = [Pixel](double Distance, double Half, double Soft)
				{
					return 1.0 - Smooth(Half - Pixel * 0.5, Half + Soft + Pixel * 0.5, Distance);
				};

				// Stubble or beard over the jaw, the chin and the upper lip, up the cheeks to the ears.
				if (L.StubbleAmount > 0.f)
				{
					const double Line = -3.0 - 1.4 * FMath::Max(0.0, 1.0 - Ay / 6.5) + 2.6 * Smooth(6.0, 8.0, Ay);
					const double Cover = Smooth(Line + 0.6, Line - 0.8, Z);
					// A little clear round the mouth's corners keeps the lips readable.
					const double ByMouth = (FVector2D((Ay - 2.6) / 1.2, (Z + 6.1) / 0.9)).Size();
					Over(L.Stubble, L.StubbleAmount * Cover * (0.55 + 0.45 * Smooth(0.6, 1.4, ByMouth)));
				}

				// Hollow cheeks on a thin face, a faint shadow under the cheekbone.
				if (L.Kind == 3)
				{
					const double D = (FVector2D((Ay - 5.2) / 1.6, (Z + 3.4) / 2.6)).Size();
					Over(Shade, 0.30 * (1.0 - Smooth(0.3, 1.0, D)));
				}

				// Rouge on a woman's cheeks.
				if (W)
				{
					const double D = (FVector2D((Ay - 4.7) / 1.9, (Z + 2.2) / 1.4)).Size();
					Over(Rouge, (bPaint ? 0.28 : 0.12) * (1.0 - Smooth(0.0, 1.0, D)));
				}

				// The eye socket: a soft shadow round and above each eye.
				{
					const double D = (FVector2D((Ay - 3.3) / 2.4, (Z - 2.4) / 1.55)).Size();
					Over(Shade, (W ? 0.42 : 0.34) * (1.0 - Smooth(0.35, 1.0, D)));
				}

				if (L.bOlder)
				{
					double Along = 0.0;
					// Bags under the eyes.
					const double Bag = ToLine(FVector2D(Ay, Z), BagLine, Along);
					Over(Shade, 0.75 * LineCover(Bag, 0.07, 0.12));
					// From the nose to the mouth's corners.
					const double Fold = ToLine(FVector2D(Ay, Z), FoldLine, Along);
					Over(Shade, 0.8 * LineCover(Fold, 0.08, 0.14) * (0.5 + 0.5 * Along));
					// Crow's feet at the outer corners.
					for (const double Lean : { -0.45, 0.0, 0.45 })
					{
						const double Crow = ToSegment(FVector2D(Ay, Z), FVector2D(5.0, 2.0 + Lean * 0.6), FVector2D(6.1, 2.0 + Lean * 1.4));
						Over(Shade, 0.6 * LineCover(Crow, 0.04, 0.08));
					}
					// Two lines across the brow.
					for (const double At : { 6.0, 6.9 })
					{
						const double Bent = At + 0.012 * Ay * Ay;
						if (Ay < 4.5)
						{
							Over(Shade, 0.55 * LineCover(FMath::Abs(Z - Bent), 0.05, 0.09) * (1.0 - Smooth(3.0, 4.5, Ay)));
						}
					}
				}

				// The eyes.
				{
					const double Dy = Ay - 3.3;
					const double Dz = Z - 2.0;
					const double Inside = Almond(Dy, Dz);
					// The fold of the upper lid above the eye.
					{
						const double T = FMath::Abs(Dy) / 1.7;
						if (T < 1.0)
						{
							const double Fold = 0.80 * FMath::Pow(1.0 - T * T, 0.75) + 0.45;
							Over(Deep, 0.35 * LineCover(FMath::Abs(Dz - Fold), 0.03, 0.10) * (1.0 - T));
						}
					}
					if (L.bEyesShut)
					{
						// Shut: the lid over the eye, its lashes in a line curving down.
						const double T = FMath::Abs(Dy) / 1.5;
						if (Inside > -Pixel)
						{
							Over(Shade, 0.25 * Smooth(-Pixel, Pixel, Inside));
						}
						if (T < 1.05)
						{
							const double Tc = FMath::Min(T, 1.0);
							const double Shut = -0.12 - 0.16 * (1.0 - Tc * Tc);
							Over(Lash, 0.9 * LineCover(FMath::Abs(Dz - Shut), W ? 0.08 : 0.06, 0.04) * (1.0 - Smooth(0.85, 1.05, T)));
						}
					}
					else if (Inside > -Pixel)
					{
						const double In = Smooth(-Pixel, Pixel, Inside);
						Over(White, In);
						// The iris and pupil, a little under the upper lid, with a glint.
						const double ToIris = (FVector2D(Dy, Dz + 0.02)).Size();
						const double Ir = 0.66;
						Over(Iris, In * (1.0 - Smooth(Ir - Pixel, Ir + Pixel, ToIris)));
						Over(Scaled(Iris, 0.45f, 0.45f, 0.45f), In * LineCover(FMath::Abs(ToIris - Ir + 0.06), 0.05, 0.04));
						Over(Lash, In * (1.0 - Smooth(0.28 - Pixel, 0.28 + Pixel, ToIris)));
						const double Glint = (FVector2D(Dy - 0.22 * Side, Dz - 0.2)).Size();
						Over(FLinearColor(0.95f, 0.95f, 0.92f), In * (1.0 - Smooth(0.08, 0.14, Glint)));
						// The upper lid's shadow on the eyeball.
						const double T = FMath::Abs(Dy) / 1.5;
						const double Up = 0.80 * FMath::Pow(FMath::Max(0.0, 1.0 - T * T), 0.75);
						Over(Shade, In * 0.5 * Smooth(Up - 0.35, Up, Dz));
					}
					// The lash line along the upper lid, flicked out at the corner on a woman.
					if (!L.bEyesShut)
					{
						const double T = FMath::Abs(Dy) / 1.5;
						if (T < 1.15)
						{
							const double Tc = FMath::Min(T, 1.0);
							const double Up = 0.80 * FMath::Pow(1.0 - Tc * Tc, 0.75);
							const double Thick = (W ? 0.15 : 0.09) * (1.0 - 0.6 * Smooth(0.7, 1.15, T));
							Over(Lash, 0.95 * LineCover(FMath::Abs(Dz - Up - Thick * 0.5), Thick * 0.5, 0.04));
						}
						if (W && Dy > 1.2 && Dy < 2.1)
						{
							const double Flick = ToSegment(FVector2D(Dy, Dz), FVector2D(1.3, 0.15), FVector2D(2.0, 0.45));
							Over(Lash, 0.9 * LineCover(Flick, 0.05, 0.04));
						}
						// The lower lid, faint.
						if (T < 1.0)
						{
							const double Down = -0.58 * (1.0 - T * T);
							Over(Deep, 0.45 * LineCover(FMath::Abs(Dz - Down + 0.03), 0.03, 0.05) * (1.0 - T * 0.6));
						}
					}
				}

				// Brows: an arch from the nose outwards, thinning at the tail.
				{
					double Along = 0.0;
					const double D = ToLine(FVector2D(Ay, Z), BrowLine, Along);
					const double Thick = BrowThick * (1.0 - 0.55 * Along);
					Over(L.Brow, 0.92 * LineCover(D, Thick, 0.07));
				}

				// The mouth: a shaped upper lip with a bow, a fuller lower lip and the dark line between.
				{
					const double MouthZ = -6.1;
					const double Wide = W ? 1.95 : 2.15;
					const double T = Ay / Wide;
					if (T < 1.1)
					{
						const double Tc = FMath::Min(T, 1.0);
						// The line between the lips, the corners turned a touch down.
						const double LineZ = MouthZ - 0.10 * Tc * Tc;
						const double Bow = 0.12 * FMath::Exp(-FMath::Square(Ay / 0.35));
						const double UpperTop = LineZ + (W ? 0.62 : 0.42) * FMath::Pow(1.0 - Tc * Tc, 0.6) - Bow;
						// Talking opens the mouth: the lower lip drops and the dark inside shows, the top teeth when wide.
						const double Open = (L.Mouth >= 2 ? 0.95 : L.Mouth == 1 ? 0.45 : 0.0) * (W ? 0.9 : 1.0);
						const double Gape = Open * FMath::Sqrt(FMath::Max(0.0, 1.0 - Tc * Tc * 1.15));
						const double LowerTop = LineZ - Gape;
						const double LowerBottom = LowerTop - (W ? 0.72 : 0.55) * FMath::Pow(1.0 - Tc * Tc, 0.7);
						if (T < 1.0)
						{
							Over(UpperLip, 0.92 * Smooth(-Pixel, Pixel, FMath::Min(UpperTop - Z, Z - LineZ)));
							Over(LowerLip, 0.88 * Smooth(-Pixel, Pixel, FMath::Min(LowerTop - Z, Z - LowerBottom)));
							if (Gape > 0.0)
							{
								const double InMouth = Smooth(-Pixel, Pixel, FMath::Min(LineZ - Z, Z - LowerTop));
								Over(FLinearColor(0.10f, 0.02f, 0.02f), InMouth);
								if (Open > 0.5)
								{
									Over(FLinearColor(0.78f, 0.76f, 0.68f), InMouth * Smooth(-Pixel, Pixel, Z - (LineZ - 0.16)) * (1.0 - Smooth(0.55, 0.75, T)));
								}
							}
							// A soft shadow under the lower lip.
							Over(Shade, 0.35 * LineCover(FMath::Abs(Z - (LowerBottom - 0.25)), 0.12, 0.25));
						}
						Over(Deep, 0.85 * LineCover(FMath::Abs(Z - LineZ), 0.045, 0.05) * (1.0 - Smooth(0.95, 1.1, T)));
						if (Gape > 0.0)
						{
							Over(Deep, 0.6 * LineCover(FMath::Abs(Z - LowerTop), 0.035, 0.04) * (1.0 - Smooth(0.9, 1.05, T)));
						}
					}
				}

				const int32 I = (Py * Size + Px) * 4;
				Out[I + 0] = ToByte(static_cast<float>(R));
				Out[I + 1] = ToByte(static_cast<float>(G));
				Out[I + 2] = ToByte(static_cast<float>(B));
				Out[I + 3] = static_cast<uint8>(FMath::Clamp(A * 255.0 + 0.5, 0.0, 255.0));
			}
		}
	}
}
