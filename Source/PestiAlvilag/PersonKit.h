// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FaceArt.h"

/**
 * A dress-up kit for the people of 1932 Pest: one smooth, rounded body
 * (a man or a woman, any height and build) and a wardrobe of pieces to put
 * on it: hats, coats and jackets, a dress or trousers, shoes, a tie, a
 * scarf, a sash, a moustache, and something to carry. An outfit lists the pieces
 * and their colours; Build turns it into meshes, so every walker can be
 * dressed differently without anyone modelling him by hand.
 *
 * The person comes in eleven pieces that move: the body (with the head and
 * everything worn on it), each arm in two: the upper arm, which hangs from
 * the shoulder, and the forearm and hand, which hang from the elbow
 * (ForearmOf) so the elbow can bend; each leg
 * in two: the thigh, which hangs from the hip, and the shin and foot, which
 * hang from the knee (ShinOf, KneeBend) so the knee can bend; and the two
 * halves of a coat's or dress's skirts, which hang from the hips and follow
 * the thighs part of the way (SkirtFollow). Pieces with nothing on them
 * (the skirts of a man in a waistcoat) are empty. Each piece is in centimetres
 * with its pivot at the origin, X forward, Y to the right, Z up; the feet
 * stand at Z = 0 in the body's frame.
 */
namespace PersonKit
{
	/**
	 * Kerchief: a headscarf tied under the chin (old women, market women).
	 * WideBrim: a lady's hat with a wide brim dipping at the front.
	 * PeakedCap: a stiff cap with a peak (a soldier on leave, a schoolboy).
	 * Veil: a nun's white wimple and black veil.
	 * ClericHat: a priest's round black hat with a wide flat brim.
	 */
	enum class EHat : uint8 { None, Bowler, Fedora, FlatCap, Boater, Cloche, Hood, Kerchief, WideBrim, PeakedCap, Veil, ClericHat, Helmet };
	enum class ETop : uint8 { Shirt, Waistcoat, Jacket, Overcoat, Dress };
	/** Cane: a walking stick down to the ground. NetBag: a string bag with bread and a cabbage. Book: a couple of school books. */
	enum class EHeld : uint8 { None, Briefcase, Umbrella, Newspaper, Basket, Baton, Cane, NetBag, Book };

	enum class EMoustache : uint8 { Auto, Brush, Handlebar, Walrus, Pencil };
	enum class EBeard : uint8 { None, Stubble, Goatee, Full };
	/** The pale yellow of a bamboo cane (HeldColor for EHeld::Baton). */
	inline FLinearColor Bamboo() { return FLinearColor(0.60f, 0.47f, 0.24f); }

	struct FOutfit
	{
		bool bWoman = false;
		/** From the soles to the top of the head (cm). */
		float Height = 178.f;
		/** 1 is an average build; up to 1.25 for a stout one. */
		float Build = 1.f;
		/** A paunch pushed out over the belt (cm forward, 0 for none, about 10 for a fat man; men only, the apron and sash don't follow it). */
		float Belly = 0.f;

		EHat Hat = EHat::Fedora;
		ETop Top = ETop::Overcoat;
		bool bTie = true;
		bool bScarf = false;
		bool bMoustache = false;
		/** The cut of the moustache; Auto picks one from the person's face. */
		EMoustache MoustacheKind = EMoustache::Auto;
		/** A beard on a man: a day's stubble, a goatee on the chin, or a full beard. */
		EBeard Beard = EBeard::None;
		/**
		 * The shape of the face (0 round, 1 long, 2 square jawed, 3 thin and
		 * bony) and of the nose; -1 picks them from the outfit itself, so the
		 * same person always gets the same face.
		 */
		int32 FaceShape = -1;
		/** An older face: lines on the brow and by the mouth, bags under the eyes. Grey hair turns it on too. */
		bool bAged = false;
		bool bApron = false;
		/** A cloth sash wound round the waist. */
		bool bSash = false;
		bool bBoots = false;
		/** Beaten up and patched: a gauze band round the head, a plaster on the nose, a bruise by the eye. */
		bool bBandaged = false;
		/** A constable in a fight: the rest of the uniform (shako, brass, sabre) and the truncheon in his right hand, put on by PersonModel::Dress (PoliceModel). */
		bool bUniform = false;
		/** The overcoat or dress comes down to the ankles (a priest's cassock, a nun's habit, an old woman's skirts). */
		bool bLong = false;
		/** A fur collar on the coat (Fur colour). */
		bool bFurCollar = false;
		/** A knitted shawl over the shoulders, its point down the back (Shawl colour). */
		bool bShawl = false;
		/** A priest's white collar band round the neck. */
		bool bClerical = false;
		/** A leather belt with a buckle round the waist over the coat (Belt colour). */
		bool bBelt = false;
		/** A stand-up collar on the jacket, closed at the throat (a soldier's tunic). */
		bool bStandCollar = false;
		EHeld Held = EHeld::None;
		/**
		 * Sitting on a chair: thighs forward, shins down, a lap instead of
		 * hanging skirts. The feet then rest SeatDrop above the body's
		 * ground, so set a seated person down by that much.
		 */
		bool bSeated = false;
		/**
		 * The eyes, brows, lips and lines are painted on the face (FaceArt)
		 * instead of being small shapes; the head's skin then comes as a
		 * section of its own with UVs (FSection::bFace). Set by
		 * PersonModel::Dress where the painted face can be shown.
		 */
		bool bPaintedFace = false;

		FLinearColor Skin = FLinearColor(0.72f, 0.50f, 0.38f);
		FLinearColor Hair = FLinearColor(0.10f, 0.07f, 0.05f);
		FLinearColor HatColor = FLinearColor(0.06f, 0.06f, 0.06f);
		FLinearColor HatBand = FLinearColor(0.02f, 0.02f, 0.02f);
		FLinearColor Coat = FLinearColor(0.12f, 0.10f, 0.08f);
		FLinearColor Shirt = FLinearColor(0.85f, 0.84f, 0.80f);
		FLinearColor Tie = FLinearColor(0.30f, 0.06f, 0.05f);
		FLinearColor Waistcoat = FLinearColor(0.08f, 0.08f, 0.09f);
		FLinearColor Trousers = FLinearColor(0.06f, 0.06f, 0.07f);
		FLinearColor Shoes = FLinearColor(0.03f, 0.02f, 0.02f);
		FLinearColor Scarf = FLinearColor(0.35f, 0.30f, 0.20f);
		FLinearColor Apron = FLinearColor(0.90f, 0.90f, 0.88f);
		FLinearColor Sash = FLinearColor(0.45f, 0.06f, 0.05f);
		FLinearColor HeldColor = FLinearColor(0.25f, 0.13f, 0.06f);
		FLinearColor Fur = FLinearColor(0.12f, 0.08f, 0.05f);
		FLinearColor Shawl = FLinearColor(0.06f, 0.06f, 0.06f);
		FLinearColor Belt = FLinearColor(0.16f, 0.09f, 0.04f);
		/** The coat buttons (brass on a soldier). */
		FLinearColor Buttons = FLinearColor(0.02f, 0.02f, 0.02f);
	};

	/** How far a seated person's feet are above the standing person's ground (cm). */
	constexpr double SeatDrop = 44.0;

	enum EPiece : int32 { LegLeft, LegRight, ArmLeft, ArmRight, Body, ShinLeft, ShinRight, SkirtLeft, SkirtRight, ForearmLeft, ForearmRight, Head, NumPieces };

	/**
	 * Below the hips, a long coat's or dress's skirts hang in two flaps,
	 * hinged inside the rigid top of the skirts so they never come away from
	 * the body, and each flap follows its thigh by this share of the thigh's
	 * swing: the hem parts as he strides, as cloth would.
	 */
	constexpr float SkirtFollow = 0.5f;

	/**
	 * The piece a piece hangs from: a shin from its thigh, a forearm from its
	 * upper arm, the head from the body (it turns, nods and tilts on the top
	 * of the neck, its pivot); anything else from the person's middle (NumPieces).
	 */
	inline EPiece ParentOf(int32 Piece)
	{
		return Piece == ShinLeft ? LegLeft : Piece == ShinRight ? LegRight
			: Piece == ForearmLeft ? ArmLeft : Piece == ForearmRight ? ArmRight
			: Piece == Head ? Body : NumPieces;
	}

	/** Where the head turns on the top of the neck, in the body's frame: the Head piece's pivot. */
	inline FVector HeadPivot(float Height)
	{
		return FVector(1.2, 0.0, 155.0 * Height / 178.0);
	}

	/** The forearm under an upper arm (ArmLeft or ArmRight). */
	inline EPiece ForearmOf(int32 Arm)
	{
		return Arm == ArmLeft ? ForearmLeft : ForearmRight;
	}

	/** How far below the shoulder the elbow is, for a man of 178 cm (cm). */
	constexpr double ElbowDrop = 29.0;

	/** The shin under a thigh (LegLeft or LegRight). */
	inline EPiece ShinOf(int32 Leg)
	{
		return Leg == LegLeft ? ShinLeft : ShinRight;
	}

	/** The half of the skirts over a thigh (LegLeft or LegRight). */
	inline EPiece SkirtOf(int32 Leg)
	{
		return Leg == LegLeft ? SkirtLeft : SkirtRight;
	}

	/**
	 * How far the knee bends (degrees, negative: the foot goes back) at this
	 * point of a stride whose thigh swings by Sin(Phase): most while the leg
	 * swings forward, a little while it bears the weight. Amount is 0 when
	 * standing and 1 at a brisk walk; above that, at a run, it bends more.
	 */
	inline float KneeBend(float Phase, float Amount)
	{
		const float Swinging = FMath::Max(0.f, static_cast<float>(FMath::Cos(Phase)));
		return -(6.f + 42.f * Swinging * Swinging) * Amount;
	}

	/** One colour of one piece: a smooth-shaded triangle list. */
	struct FSection
	{
		FLinearColor Color;
		TArray<FVector> Vertices;
		TArray<FVector> Normals;
		TArray<int32> Triangles;
		/** The skin of a painted face (FOutfit::bPaintedFace): has UVs on FaceArt's picture, and is never shared with other skin. */
		bool bFace = false;
		TArray<FVector2D> UVs;
	};

	struct FPiece
	{
		/** Where the piece hangs from, in the body's frame (shoulder, hip, or the feet for the body). */
		FVector Pivot = FVector::ZeroVector;
		TArray<FSection> Sections;

		FSection& Section(const FLinearColor& Color)
		{
			for (int32 i = 0; i < Sections.Num(); ++i)
			{
				if (Sections[i].Color == Color && !Sections[i].bFace)
				{
					return Sections[i];
				}
			}
			FSection Fresh;
			Fresh.Color = Color;
			return Sections[Sections.Add(Fresh)];
		}
	};

	struct FPerson
	{
		FPiece Pieces[NumPieces];
		/** How a painted face looks (FOutfit::bPaintedFace). */
		FaceArt::FFaceLook Face;
	};

	/** One cross-section of a lofted shape: its centre and two half-axes. */
	struct FRing
	{
		FVector Center;
		FVector U;
		FVector V;
	};

	inline FRing Flat(double X, double Z, double RadiusX, double RadiusY, double Y = 0.0)
	{
		return { FVector(X, Y, Z), FVector(RadiusX, 0.0, 0.0), FVector(0.0, RadiusY, 0.0) };
	}

	/**
	 * Skins a row of rings into a smooth tube, with optional caps at either
	 * end. The rings may go round either way: the faces are turned to face
	 * outward from the way the row runs.
	 */
	inline void Loft(FPiece& Piece, const FLinearColor& Color, const TArray<FRing>& Rings, int32 Sides, bool bCapStart, bool bCapEnd, double Phase = 0.0)
	{
		if (Rings.Num() < 2)
		{
			return;
		}
		FSection& S = Piece.Section(Color);
		const int32 First = S.Vertices.Num();
		const FVector Offset = -Piece.Pivot;
		const FVector Travel = Rings[Rings.Num() - 1].Center - Rings[0].Center;
		const bool bFlip = FVector::DotProduct(FVector::CrossProduct(Rings[0].U, Rings[0].V), Travel) < 0.0;
		for (int32 r = 0; r < Rings.Num(); ++r)
		{
			for (int32 i = 0; i < Sides; ++i)
			{
				const double A = Phase + 2.0 * PI * i / Sides;
				S.Vertices.Add(Rings[r].Center + Rings[r].U * FMath::Cos(A) + Rings[r].V * FMath::Sin(A) + Offset);
				S.Normals.Add(FVector::ZeroVector);
			}
		}
		auto Tri = [&S, bFlip](int32 A, int32 B, int32 C)
		{
			if (bFlip)
			{
				Swap(B, C);
			}
			// Unreal draws a triangle facing (C - A) x (B - A).
			S.Triangles.Add(A);
			S.Triangles.Add(B);
			S.Triangles.Add(C);
			const FVector N = FVector::CrossProduct(S.Vertices[C] - S.Vertices[A], S.Vertices[B] - S.Vertices[A]);
			S.Normals[A] += N;
			S.Normals[B] += N;
			S.Normals[C] += N;
		};
		for (int32 r = 0; r + 1 < Rings.Num(); ++r)
		{
			for (int32 i = 0; i < Sides; ++i)
			{
				const int32 A = First + r * Sides + i;
				const int32 B = First + r * Sides + (i + 1) % Sides;
				const int32 C = A + Sides;
				const int32 D = B + Sides;
				Tri(A, C, B);
				Tri(B, C, D);
			}
		}
		for (int32 i = First; i < S.Vertices.Num(); ++i)
		{
			S.Normals[i] = S.Normals[i].GetSafeNormal();
		}

		// Flat caps, with their own vertices so the edge stays crisp.
		auto Cap = [&S, &Rings, Sides, Phase, Offset](int32 Ring, bool bAlongUV)
		{
			const FRing& R = Rings[Ring];
			const FVector Axis = FVector::CrossProduct(R.U, R.V).GetSafeNormal() * (bAlongUV ? 1.0 : -1.0);
			const int32 Middle = S.Vertices.Add(R.Center + Offset);
			S.Normals.Add(Axis);
			for (int32 i = 0; i < Sides; ++i)
			{
				const double A = Phase + 2.0 * PI * i / Sides;
				S.Vertices.Add(R.Center + R.U * FMath::Cos(A) + R.V * FMath::Sin(A) + Offset);
				S.Normals.Add(Axis);
			}
			for (int32 i = 0; i < Sides; ++i)
			{
				const int32 A = Middle + 1 + i;
				const int32 B = Middle + 1 + (i + 1) % Sides;
				S.Triangles.Add(Middle);
				S.Triangles.Add(bAlongUV ? B : A);
				S.Triangles.Add(bAlongUV ? A : B);
			}
		};
		if (bCapStart)
		{
			Cap(0, bFlip);
		}
		if (bCapEnd)
		{
			Cap(Rings.Num() - 1, !bFlip);
		}
	}

	/** A smooth egg shape: centre and half-sizes along X, Y and Z. */
	inline void Blob(FPiece& Piece, const FLinearColor& Color, const FVector& Center, const FVector& Radius, int32 Sides = 10, int32 Bands = 7, double FromZ = -1.0)
	{
		TArray<FRing> Rings;
		const double Start = FMath::Clamp(FromZ, -1.0, 1.0);
		for (int32 b = 0; b <= Bands; ++b)
		{
			// From Start (bottom) to the top pole, spaced by angle.
			const double T0 = FMath::Asin(Start);
			const double T = T0 + (PI * 0.5 - T0) * b / Bands;
			const double Ring = FMath::Max(FMath::Cos(T), 0.02);
			Rings.Add({ Center + FVector(0.0, 0.0, Radius.Z * FMath::Sin(T)), FVector(Radius.X * Ring, 0.0, 0.0), FVector(0.0, Radius.Y * Ring, 0.0) });
		}
		Loft(Piece, Color, Rings, Sides, Start > -0.99, false);
	}

	/** A box from a loft of four sides: centre, half-sizes. */
	inline void Block(FPiece& Piece, const FLinearColor& Color, const FVector& Center, const FVector& Half)
	{
		const double R = FMath::Sqrt(2.0);
		TArray<FRing> Rings = {
			{ Center - FVector(0.0, 0.0, Half.Z), FVector(Half.X * R, 0.0, 0.0), FVector(0.0, Half.Y * R, 0.0) },
			{ Center + FVector(0.0, 0.0, Half.Z), FVector(Half.X * R, 0.0, 0.0), FVector(0.0, Half.Y * R, 0.0) },
		};
		Loft(Piece, Color, Rings, 4, true, true, PI * 0.25);
	}

	/** A rod from A to B (a cane, a handle, a strap). */
	inline void Rod(FPiece& Piece, const FLinearColor& Color, const FVector& A, const FVector& B, double Radius, int32 Sides = 6)
	{
		const FVector Along = (B - A).GetSafeNormal();
		const FVector Side = FMath::Abs(Along.Z) < 0.9 ? FVector::CrossProduct(Along, FVector::UpVector).GetSafeNormal() : FVector::RightVector;
		const FVector Other = FVector::CrossProduct(Side, Along);
		TArray<FRing> Rings = { { A, Side * Radius, Other * Radius }, { B, Side * Radius, Other * Radius } };
		Loft(Piece, Color, Rings, Sides, true, true);
	}

	/** A colour part way from A to B. */
	inline FLinearColor MixColor(const FLinearColor& A, const FLinearColor& B, float Amount)
	{
		return FLinearColor(A.R + (B.R - A.R) * Amount, A.G + (B.G - A.G) * Amount, A.B + (B.B - A.B) * Amount);
	}

	/**
	 * The lower face and the features on the head: jaw, cheeks and chin in
	 * one of four shapes, a nose of three kinds, eyes with whites, brows,
	 * lips, ears, a moustache or beard, and the lines of an older face.
	 * HeadAt is the middle of the skull blob (10 x 8.6 x 11.5 cm, times Hr);
	 * every feature is set on the face's surface, worked out from the lumps
	 * the face is made of.
	 */
	inline void DressFace(const FOutfit& O, FPiece& B, const FVector& HeadAt, double Hr, FaceArt::FFaceLook& Look)
	{
		const bool W = O.bWoman;
		// Pick the face from the outfit itself, so one person always looks the same.
		uint32 FaceSeed = uint32(O.Height * 37.f) * 2654435761u;
		FaceSeed ^= uint32(O.Skin.R * 997.f) * 40503u ^ uint32(O.Hair.G * 991.f) * 9973u;
		FaceSeed ^= uint32(O.Coat.B * 983.f) * 7919u ^ uint32(O.Build * 1000.f) * 31u ^ uint32(O.Trousers.R * 977.f) * 613u;
		FaceSeed ^= FaceSeed >> 15;
		FaceSeed *= 0x2c1b3c6du;
		FaceSeed ^= FaceSeed >> 12;
		const int32 FaceKind = O.FaceShape >= 0 ? O.FaceShape % 4 : (W ? int32(FaceSeed % 2u) : int32(FaceSeed % 4u));
		const int32 NoseKind = W ? int32((FaceSeed >> 4) % 2u) : int32((FaceSeed >> 4) % 3u);
		const bool bGrey = O.Hair.R > 0.3f && FMath::Abs(O.Hair.R - O.Hair.B) < 0.06f;
		const bool bOlder = O.bAged || bGrey;
		const bool bPainted = O.bPaintedFace;

		const FLinearColor EyeWhite(0.80f, 0.78f, 0.72f);
		const FLinearColor Pupil(0.03f, 0.03f, 0.03f);
		const FLinearColor Shade(O.Skin.R * 0.78f, O.Skin.G * 0.74f, O.Skin.B * 0.74f);
		const FLinearColor Lip = W ? FLinearColor(0.55f, 0.13f, 0.12f) : FLinearColor(O.Skin.R * 0.80f, O.Skin.G * 0.56f, O.Skin.B * 0.56f);
		const FLinearColor BrowColor = bOlder && !bGrey ? MixColor(O.Hair, FLinearColor(0.42f, 0.42f, 0.40f), 0.5f) : O.Hair;

		// The lumps of the face, in head units (cm before Hr) from HeadAt: the skull first.
		struct FLump
		{
			FVector Center, Radius;
		};
		TArray<FLump> Lumps = { { FVector::ZeroVector, FVector(10.0, 8.6, 11.5) } };
		// How far forward the face's surface is at a point (side Y, height Z).
		auto FaceFrontAt = [&Lumps](double Y, double Z)
		{
			double Best = 0.0;
			for (const FLump& L : Lumps)
			{
				const double Dy = (Y - L.Center.Y) / L.Radius.Y;
				const double Dz = (Z - L.Center.Z) / L.Radius.Z;
				const double Rest = 1.0 - Dy * Dy - Dz * Dz;
				if (Rest > 0.0)
				{
					Best = FMath::Max(Best, L.Center.X + L.Radius.X * FMath::Sqrt(Rest));
				}
			}
			return Best;
		};
		// The jaw and chin grow stubble or a beard; their colour.
		const bool bBearded = !W && (O.Beard == EBeard::Stubble || O.Beard == EBeard::Full);
		const FLinearColor JawColor = !bBearded ? O.Skin : O.Beard == EBeard::Full ? O.Hair : MixColor(O.Skin, O.Hair, 0.45f);
		// The lumps only shape the head (see the skin below); a stubbled or
		// bearded jaw is drawn over it in its own colour.
		auto AddLump = [&Lumps, &B, &HeadAt, Hr, bBearded, bPainted](const FLinearColor& Color, const FVector& Center, const FVector& Radius)
		{
			Lumps.Add({ Center, Radius });
			if (bBearded && !bPainted)
			{
				Blob(B, Color, HeadAt + Center * Hr, (Radius + FVector(0.15, 0.15, 0.15)) * Hr, 12, 6);
			}
		};
		// A small rounded lump set on the face, Proud cm out from it (the chin).
		auto AddBump = [&AddLump, &FaceFrontAt](const FLinearColor& Color, double Y, double Z, const FVector& Radius, double Proud)
		{
			AddLump(Color, FVector(FaceFrontAt(Y, Z) + Proud - Radius.X, Y, Z), Radius);
		};
		// The jaw and chin for each shape: round, long, square jawed, thin and bony.
		switch (FaceKind)
		{
		case 1:
			AddLump(JawColor, FVector(2.0, 0.0, -6.3), FVector(7.8, 6.6, 6.6));
			AddBump(JawColor, 0.0, -11.0, FVector(2.2, 2.6, 2.0), 0.6);
			break;
		case 2:
			AddLump(JawColor, FVector(2.0, 0.0, -5.6), FVector(8.0, 7.4, 6.0));
			AddLump(JawColor, FVector(1.5, 5.0, -8.2), FVector(3.4, 2.3, 2.3));
			AddLump(JawColor, FVector(1.5, -5.0, -8.2), FVector(3.4, 2.3, 2.3));
			AddBump(JawColor, 0.0, -9.8, FVector(2.6, 3.4, 2.0), 0.5);
			break;
		case 3:
			AddLump(JawColor, FVector(2.0, 0.0, -5.8), FVector(7.8, 6.3, 6.2));
			AddBump(JawColor, 0.0, -10.4, FVector(2.2, 2.0, 2.0), 0.5);
			break;
		default:
			AddLump(JawColor, FVector(2.0, 0.0, -5.5), FVector(8.0, 7.4, 6.0));
			AddBump(JawColor, 0.0, -9.8, FVector(2.2, 2.6, 1.8), 0.3);
			break;
		}
		// The skin of the whole head in one smooth piece, wrapped round the
		// skull, jaw and chin together, so no seams or dark creases show
		// where the lumps meet: each ring runs from the face's front to the
		// back of the head and out to the widest lump at that height.
		{
			double ChinBottom = 0.0;
			for (const FLump& L : Lumps)
			{
				ChinBottom = FMath::Min(ChinBottom, L.Center.Z - L.Radius.Z);
			}
			auto Reach = [&Lumps](double Zc, double& ReachFront, double& ReachBack, double& ReachHalf)
			{
				ReachFront = -1e9;
				ReachBack = 1e9;
				ReachHalf = 0.0;
				for (const FLump& L : Lumps)
				{
					const double Dz = (Zc - L.Center.Z) / L.Radius.Z;
					const double Rest = 1.0 - Dz * Dz;
					if (Rest > 0.0)
					{
						const double Root = FMath::Sqrt(Rest);
						ReachFront = FMath::Max(ReachFront, L.Center.X + L.Radius.X * Root);
						ReachBack = FMath::Min(ReachBack, L.Center.X - L.Radius.X * Root);
						ReachHalf = FMath::Max(ReachHalf, FMath::Abs(L.Center.Y) + L.Radius.Y * Root);
					}
				}
			};
			TArray<FRing> SkinRings;
			const int32 NumRings = 14;
			const double CrownTop = 11.5;
			for (int32 r = 0; r <= NumRings; ++r)
			{
				// Spaced by angle so the crown and the chin stay round.
				const double Turn = PI * (0.03 + 0.94 * r / NumRings);
				const double Zc = ChinBottom + (CrownTop - ChinBottom) * 0.5 * (1.0 + FMath::Cos(Turn));
				double ReachFront, ReachBack, ReachHalf;
				Reach(Zc, ReachFront, ReachBack, ReachHalf);
				if (ReachFront < ReachBack)
				{
					continue;
				}
				SkinRings.Add({ HeadAt + FVector((ReachFront + ReachBack) * 0.5, 0.0, Zc) * Hr, FVector((ReachFront - ReachBack) * 0.5 * Hr, 0.0, 0.0), FVector(0.0, ReachHalf * Hr, 0.0) });
			}
			if (!bPainted)
			{
				Loft(B, O.Skin, SkinRings, 16, true, true);
			}
			else
			{
				// Its own section, with each point's place on the painted picture.
				FPiece HeadSkin;
				HeadSkin.Pivot = B.Pivot;
				Loft(HeadSkin, O.Skin, SkinRings, 16, true, true);
				// Triangles wholly on the front take the picture; the rest (sides,
				// back, crown and under the chin) go with the plain skin, so the
				// paint is never smeared round the head.
				if (HeadSkin.Sections.Num() > 0)
				{
					const FSection& From = HeadSkin.Sections[0];
					FSection FaceSkin;
					FaceSkin.Color = O.Skin;
					FaceSkin.bFace = true;
					FSection& PlainSkin = B.Section(O.Skin);
					TArray<int32> FaceIndex, PlainIdx;
					FaceIndex.Init(-1, From.Vertices.Num());
					PlainIdx.Init(-1, From.Vertices.Num());
					auto IsFront = [&From, &B, &HeadAt, Hr](int32 i)
					{
						return (From.Vertices[i].X + B.Pivot.X - HeadAt.X) / Hr >= FaceArt::FrontFrom;
					};
					for (int32 t = 0; t + 2 < From.Triangles.Num(); t += 3)
					{
						const int32 Corners[] = { From.Triangles[t], From.Triangles[t + 1], From.Triangles[t + 2] };
						const bool bFront = IsFront(Corners[0]) && IsFront(Corners[1]) && IsFront(Corners[2]);
						FSection& Into = bFront ? FaceSkin : PlainSkin;
						TArray<int32>& Idx = bFront ? FaceIndex : PlainIdx;
						for (const int32 c : Corners)
						{
							if (Idx[c] < 0)
							{
								Idx[c] = Into.Vertices.Add(From.Vertices[c]);
								Into.Normals.Add(From.Normals[c]);
								if (bFront)
								{
									Into.UVs.Add(FaceArt::UVAt((From.Vertices[c] + B.Pivot - HeadAt) / Hr));
								}
							}
							Into.Triangles.Add(Idx[c]);
						}
					}
					B.Sections.Add(MoveTemp(FaceSkin));
				}
			}
		}
		Look = FaceArt::FFaceLook();
		Look.bWoman = W;
		Look.bOlder = bOlder;
		Look.Kind = FaceKind;
		Look.Skin = O.Skin;
		Look.Brow = BrowColor;
		Look.Eye = int32((FaceSeed >> 20) % 4u);
		Look.Stubble = O.Hair;
		Look.StubbleAmount = W ? 0.f : O.Beard == EBeard::Full ? 0.85f : O.Beard == EBeard::Stubble ? 0.3f : 0.f;
		auto OnFace = [&FaceFrontAt, &HeadAt, Hr](double Y, double Z, double Out)
		{
			return HeadAt + FVector(FaceFrontAt(Y, Z) + Out, Y, Z) * Hr;
		};
		// A thin line along the face through a few points (brows, wrinkles, lashes).
		auto FaceLine = [&B, &OnFace, Hr](const FLinearColor& Color, const TArray<FVector2D>& Points, double Out, double Radius)
		{
			for (int32 i = 0; i + 1 < Points.Num(); ++i)
			{
				Rod(B, Color, OnFace(Points[i].X, Points[i].Y, Out), OnFace(Points[i + 1].X, Points[i + 1].Y, Out), Radius * Hr, 5);
			}
		};

		for (const double Side : { -1.0, 1.0 })
		{
			// Ears: the shell, a darker bowl on its outer side, and the lobe.
			Blob(B, O.Skin, HeadAt + FVector(0.0, 8.4 * Side, 0.0) * Hr, FVector(2.0, 1.2, 3.2) * Hr, 6, 4);
			Blob(B, Shade, HeadAt + FVector(0.2, 9.15 * Side, 0.4) * Hr, FVector(1.2, 0.5, 2.0) * Hr, 6, 3);
			Blob(B, O.Skin, HeadAt + FVector(0.6, 8.6 * Side, -2.8) * Hr, FVector(1.1, 0.9, 1.0) * Hr, 6, 3);

			if (bPainted)
			{
				// Eyes, brows and lines are on the painted picture.
				continue;
			}
			// Eyes: the white, the dark of the eye, and a lid over it.
			const double Ey = 3.3 * Side;
			Blob(B, EyeWhite, OnFace(Ey, 2.0, -0.45), FVector(0.85, 1.6, 1.0) * Hr, 8, 3);
			Blob(B, Pupil, OnFace(3.1 * Side, 1.95, -0.05), FVector(0.55, 0.8, 0.8) * Hr, 6, 3);
			Blob(B, O.Skin, OnFace(Ey, 2.85, -0.25), FVector(0.75, 1.7, 0.45) * Hr, 8, 3);
			if (W)
			{
				// Lashes along the upper lid, flicked up at the outer end.
				FaceLine(Pupil, { FVector2D(1.9 * Side, 2.55), FVector2D(3.3 * Side, 2.9), FVector2D(4.7 * Side, 2.75) }, 0.15, 0.2);
			}
			if (bOlder)
			{
				// Bags under the eyes and the lines from the nose to the mouth.
				FaceLine(Shade, { FVector2D(2.4 * Side, 0.75), FVector2D(3.4 * Side, 0.55), FVector2D(4.3 * Side, 0.8) }, 0.0, 0.22);
				FaceLine(Shade, { FVector2D(2.0 * Side, -2.6), FVector2D(2.8 * Side, -4.4), FVector2D(3.2 * Side, -6.3) }, 0.0, 0.22);
			}

			// Brows: an arch from the nose outwards, heavier on a man.
			const double Thick = (W ? 0.32 : 0.55) * (FaceKind == 2 ? 1.2 : 1.0);
			FaceLine(BrowColor, { FVector2D(1.5 * Side, 4.2), FVector2D(3.2 * Side, 4.75), FVector2D(4.9 * Side, 4.3) }, 0.15, Thick);
		}
		// The nose: a bridge down from between the eyes to a round tip, with
		// a wing either side and the nostrils under it. Straight, snub or big.
		{
			const double NoseOut = NoseKind == 1 ? 1.5 : NoseKind == 2 ? 2.4 : 1.9;
			const double TipZ = NoseKind == 1 ? -1.3 : NoseKind == 2 ? -2.2 : -1.8;
			const double TipR = (NoseKind == 2 ? 1.2 : 1.05) * (W ? 0.85 : 1.0);
			const FVector NoseBall = OnFace(0.0, TipZ, NoseOut - 0.6);
			const FVector NoseTop = OnFace(0.0, 2.6, -0.3);
			const FVector NoseMid = OnFace(0.0, 0.6 * (2.6 + TipZ), NoseOut * (NoseKind == 2 ? 0.75 : 0.45));
			Rod(B, O.Skin, NoseTop, NoseMid, 0.8 * Hr, 8);
			Rod(B, O.Skin, NoseMid, NoseBall, 0.85 * Hr, 8);
			Blob(B, O.Skin, NoseMid, FVector(0.85, 0.8, 0.9) * Hr, 8, 4);
			Blob(B, O.Skin, NoseBall, FVector(TipR, TipR * 1.05, TipR * 0.95) * Hr, 10, 5);
			for (const double Side : { -1.0, 1.0 })
			{
				Blob(B, O.Skin, OnFace(1.0 * Side, TipZ - 0.45, 0.1), FVector(0.65, 0.6, 0.55) * TipR * Hr, 8, 3);
				Blob(B, Shade, NoseBall + FVector(-0.4, 0.62 * Side, -0.85 * TipR) * Hr, FVector(0.45, 0.32, 0.25) * Hr, 6, 2);
			}
			if (O.bBandaged)
			{
				// A strip of plaster across the bridge.
				Block(B, FLinearColor(0.93f, 0.92f, 0.87f), NoseMid + FVector(0.7, 0.0, 0.2) * Hr, FVector(0.4, 1.6, 0.6));
			}
		}
		if (O.bBandaged)
		{
			// A dark bruise under the left eye.
			Blob(B, FLinearColor(0.38f, 0.20f, 0.24f), OnFace(-3.3, 0.4, -0.3), FVector(1.1, 1.9, 1.1) * Hr, 6, 3);
		}

		// The mouth: the upper and lower lip with a dark line between (painted on a painted face).
		if (!bPainted)
		{
			Blob(B, Lip, OnFace(0.0, -5.7, -0.2), FVector(0.6, 2.2, 0.45) * Hr, 8, 3);
			Blob(B, Lip, OnFace(0.0, -6.5, -0.25), FVector(0.7, 1.9, 0.6) * Hr, 8, 3);
			Blob(B, Shade, OnFace(0.0, -6.08, -0.05), FVector(0.3, 2.3, 0.18) * Hr, 8, 2);
		}

		if (W)
		{
			return;
		}
		// A full beard: fuller round the jaw and chin, up the cheeks to the
		// ears (stubble is just the jaw's colour); or a goatee on the chin.
		if (O.Beard == EBeard::Full)
		{
			const FLump& Jaw = Lumps[1];
			Blob(B, O.Hair, HeadAt + FVector(Jaw.Center.X - 1.6, 0.0, Jaw.Center.Z - 1.4) * Hr, (Jaw.Radius + FVector(1.0, 1.0, 1.0)) * Hr, 12, 6);
			Blob(B, O.Hair, OnFace(0.0, -10.8, -1.8), FVector(2.8, 3.8, 3.0) * Hr, 10, 5);
			for (const double Side : { -1.0, 1.0 })
			{
				Blob(B, O.Hair, HeadAt + FVector(3.4, 7.5 * Side, -2.2) * Hr, FVector(1.6, 1.0, 3.4) * Hr, 8, 4);
			}
		}
		else if (O.Beard == EBeard::Goatee)
		{
			Blob(B, O.Hair, OnFace(0.0, -9.6, -1.0), FVector(1.5, 1.8, 2.4) * Hr, 8, 4);
			Blob(B, O.Hair, OnFace(0.0, -7.5, -0.15), FVector(0.5, 0.7, 0.5) * Hr, 6, 3);
		}

		// The moustache, in one of four cuts.
		const bool bTache = O.bMoustache || O.Beard == EBeard::Full || O.Beard == EBeard::Goatee;
		if (bTache)
		{
			EMoustache TacheCut = O.MoustacheKind;
			if (TacheCut == EMoustache::Auto)
			{
				const EMoustache TacheCuts[] = { EMoustache::Brush, EMoustache::Handlebar, EMoustache::Walrus, EMoustache::Brush, EMoustache::Pencil };
				TacheCut = TacheCuts[(FaceSeed >> 8) % 5u];
			}
			switch (TacheCut)
			{
			case EMoustache::Handlebar:
				Blob(B, O.Hair, OnFace(0.0, -4.4, 0.1), FVector(0.8, 1.9, 0.75) * Hr, 8, 3);
				for (const double Side : { -1.0, 1.0 })
				{
					FaceLine(O.Hair, { FVector2D(1.2 * Side, -4.4), FVector2D(3.4 * Side, -4.9), FVector2D(5.0 * Side, -4.3), FVector2D(5.5 * Side, -3.1) }, 0.35, 0.45);
				}
				break;
			case EMoustache::Walrus:
				Blob(B, O.Hair, OnFace(0.0, -4.7, 0.2), FVector(1.3, 3.6, 1.3) * Hr, 10, 4);
				for (const double Side : { -1.0, 1.0 })
				{
					FaceLine(O.Hair, { FVector2D(2.6 * Side, -4.8), FVector2D(3.1 * Side, -6.6) }, 0.3, 0.75);
				}
				break;
			case EMoustache::Pencil:
				FaceLine(O.Hair, { FVector2D(-2.4, -4.95), FVector2D(-0.6, -4.7), FVector2D(0.6, -4.7), FVector2D(2.4, -4.95) }, 0.1, 0.3);
				break;
			default:
				Blob(B, O.Hair, OnFace(0.0, -4.5, 0.05), FVector(1.0, 2.9, 0.85) * Hr, 8, 3);
				break;
			}
		}
	}

	/**
	 * Dresses a person. Sizes are for a man of 178 cm; everything is scaled
	 * to the outfit's height, and the girth to its build.
	 */
	inline void Build(const FOutfit& O, FPerson& Out)
	{
		const double H = O.Height / 178.0;
		const double G = O.Build;
		const bool W = O.bWoman;
		auto Z = [H](double Cm) { return Cm * H; };

		const FVector ShoulderAt(0.0, 19.5 * G * (W ? 0.86 : 1.0), Z(138.0));
		const FVector HipAt(0.0, 9.5 * G, Z(92.0));
		Out.Pieces[Body].Pivot = FVector::ZeroVector;
		Out.Pieces[LegLeft].Pivot = FVector(HipAt.X, -HipAt.Y, HipAt.Z);
		Out.Pieces[LegRight].Pivot = HipAt;
		Out.Pieces[ArmLeft].Pivot = FVector(ShoulderAt.X, -ShoulderAt.Y, ShoulderAt.Z);
		Out.Pieces[ArmRight].Pivot = ShoulderAt;

		FPiece& B = Out.Pieces[Body];
		const bool bCoat = O.Top == ETop::Jacket || O.Top == ETop::Overcoat;
		const FLinearColor& TorsoColor = O.Top == ETop::Shirt ? O.Shirt : O.Top == ETop::Waistcoat ? O.Waistcoat : O.Coat;
		const double Thick = O.Top == ETop::Overcoat ? 1.08 : 1.0;

		// The torso: hips, waist, chest and shoulders, up to the neck.
		{
			const double Wx = W ? 0.92 : 1.0;
			TArray<FRing> Rings = {
				Flat(0.0, Z(86.0), 12.0 * G * Thick, (W ? 16.5 : 15.5) * G * Thick),
				Flat(0.0, Z(95.0), 13.0 * G * Thick, (W ? 18.0 : 16.5) * G * Thick),
				Flat(0.5, Z(105.0), (W ? 10.5 : 11.5) * G * G * Thick, (W ? 13.5 : 15.5) * G * G * Thick),
				Flat(1.5, Z(121.0), 12.5 * G * Wx * Thick, (W ? 15.5 : 18.0) * G * Thick),
				Flat(1.0, Z(134.0), 11.5 * Wx * Thick, (W ? 16.0 : 19.0) * G * Thick),
				Flat(0.0, Z(141.0), 10.0 * Wx * Thick, (W ? 15.0 : 18.5) * G * Thick),
				Flat(0.0, Z(144.5), 8.5 * Wx * Thick, (W ? 12.0 : 15.0) * G * Thick),
				Flat(0.0, Z(147.5), 6.5 * Thick, (W ? 8.0 : 9.5) * Thick),
			};
			Loft(B, TorsoColor, Rings, 14, true, true);
		}
		// Neck and head.
		// A neck thick enough to carry the head, so it doesn't sit on a stalk.
		const double Nk = W ? 0.88 : 1.0;
		Loft(B, O.Skin, { Flat(0.5, Z(145.0), 6.2 * Nk, 6.4 * Nk), Flat(1.0, Z(152.0), 5.6 * Nk, 5.6 * Nk), Flat(1.5, Z(157.0), 5.0 * Nk, 4.8 * Nk) }, 12, false, false);
		const FVector HeadAt(1.5, 0.0, Z(165.5));
		const double Hr = W ? 0.93 : 1.0;
		// The head, its face, hair and hat are a piece of their own on the top of the neck.
		FPiece& Hd = Out.Pieces[Head];
		Hd.Pivot = HeadPivot(O.Height);
		DressFace(O, Hd, HeadAt, Hr, Out.Face);
		// Hair: a cap over the crown, clear of the skull all round so the
		// hairline is one clean edge above the brow, and the back and sides
		// down to the nape (longer for a woman), set back so the face and
		// temples stay bare. A bun on a woman.
		Blob(Hd, O.Hair, HeadAt + FVector(-0.3, 0.0, 0.0) * Hr, FVector(10.6, 9.2, 12.0) * Hr, 16, 6, 0.42);
		Blob(Hd, O.Hair, HeadAt + FVector(-2.6, 0.0, 0.6) * Hr, FVector(9.6, 9.3, 11.9) * Hr, 16, 8, W ? -0.7 : -0.45);
		if (W && O.Hat != EHat::Kerchief && O.Hat != EHat::Veil)
		{
			Blob(Hd, O.Hair, HeadAt + FVector(-9.0, 0.0, -2.0), FVector(4.0, 5.0, 4.0), 8, 4);
		}
		if (O.bBandaged)
		{
			// Gauze wound round the brow over the hair (the plaster on the
			// nose and the bruise by the eye are put on with the face).
			const FLinearColor Gauze(0.93f, 0.92f, 0.87f);
			// The band hugs the head and hair, a little out from both, from the brow up.
			auto Up = [&HeadAt, Hr](double Cm) { return HeadAt.Z + Cm * Hr; };
			Loft(Hd, Gauze, {
				Flat(0.65 * Hr, Up(5.0), 10.35 * Hr, 9.1 * Hr),
				Flat(0.57 * Hr, Up(7.25), 9.2 * Hr, 8.1 * Hr),
				Flat(0.5 * Hr, Up(9.5), 7.3 * Hr, 6.5 * Hr),
			}, 14, false, false);
		}

		// Shirt front, collar and tie in the open neck of a jacket or waistcoat.
		if (O.Top != ETop::Shirt && O.Top != ETop::Dress)
		{
			const double Front = 12.5 * G * Thick + 0.6;
			Loft(B, O.Shirt, {
				{ FVector(Front - 3.5, 0.0, Z(146.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 6.0, 0.0) },
				{ FVector(Front - 0.4, 0.0, Z(134.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 4.5, 0.0) },
				{ FVector(Front, 0.0, Z(123.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 0.5, 0.0) },
			}, 4, true, true, PI * 0.25);
		}
		if (O.bTie && !W && O.Top != ETop::Dress)
		{
			const double Front = 12.5 * G * Thick + 1.4;
			Loft(B, O.Tie, {
				{ FVector(Front - 3.4, 0.0, Z(146.0)), FVector(0.5, 0.0, 0.0), FVector(0.0, 1.2, 0.0) },
				{ FVector(Front - 0.2, 0.0, Z(132.0)), FVector(0.5, 0.0, 0.0), FVector(0.0, 2.6, 0.0) },
				{ FVector(Front, 0.0, Z(124.0)), FVector(0.5, 0.0, 0.0), FVector(0.0, 0.3, 0.0) },
			}, 4, true, true, PI * 0.25);
		}
		// Coat buttons down the front.
		if (bCoat || O.Top == ETop::Waistcoat)
		{
			const int32 NumButtons = O.Top == ETop::Overcoat ? 4 : 3;
			for (int32 i = 0; i < NumButtons; ++i)
			{
				const double Bz = Z(120.0 - 9.0 * i);
				Blob(B, O.Buttons, FVector(12.0 * G * Thick + 0.4, 0.0, Bz), FVector(0.6, 1.0, 1.0), 6, 3);
			}
		}

		// A paunch: a round bulge on the front of the waist in the top's colour, with its buttons.
		if (O.Belly > 0.f && !W && O.Top != ETop::Dress)
		{
			const double Rx = 6.0 + O.Belly;
			const double Cx = 0.5 + 11.5 * G * G * Thick - 8.0;
			const double Cz = Z(103.0);
			const double Rz = Z(21.0);
			Blob(B, TorsoColor, FVector(Cx, 0.0, Cz), FVector(Rx, 13.5 * G * G * Thick, Rz), 16, 8);
			if (bCoat || O.Top == ETop::Waistcoat)
			{
				for (int32 i = 0; i < 3; ++i)
				{
					const double Bz = Cz + Rz * (0.45 - 0.42 * i);
					const double Lift = (Bz - Cz) / Rz;
					const double Bx = Cx + Rx * FMath::Sqrt(FMath::Max(0.0, 1.0 - Lift * Lift)) + 0.2;
					Blob(B, O.Buttons, FVector(Bx, 0.0, Bz), FVector(0.6, 1.0, 1.0), 6, 3);
				}
			}
		}

		// Below the waist: the skirts of a jacket or overcoat, or a dress.
		const bool bLongSkirts = O.Top == ETop::Overcoat || O.Top == ETop::Dress || W;
		if (O.bSeated && O.Top != ETop::Shirt && O.Top != ETop::Waistcoat)
		{
			// Sitting: the skirts come down to the seat, and the long ones lie over the lap.
			const FLinearColor& SkirtColor = bCoat ? O.Coat : O.Top == ETop::Dress ? O.Coat : O.Trousers;
			Loft(B, SkirtColor, {
				Flat(0.5, Z(104.0), 12.5 * G * G, 16.5 * G * G),
				Flat(0.0, Z(93.0), 15.0 * G, 19.0 * G),
			}, 14, true, true);
			if (bLongSkirts)
			{
				const double LapEnd = 47.0 * H;
				Block(B, SkirtColor, FVector(LapEnd * 0.5 - 4.0, 0.0, Z(92.0) - 1.0), FVector(LapEnd * 0.5 + 4.0, 19.0 * G, 10.0));
			}
		}
		else if (bCoat || O.Top == ETop::Dress || W)
		{
			// The hips and the top of the skirts, rigid with the body and
			// roomy enough for the thighs to swing inside; a jacket ends here,
			// longer skirts go on below in two flaps (see the legs).
			const FLinearColor& HipColor = bCoat || O.Top == ETop::Dress ? O.Coat : O.Trousers;
			const bool bJacket = O.Top == ETop::Jacket;
			const bool bOvercoat = O.Top == ETop::Overcoat;
			Loft(B, HipColor, {
				Flat(0.5, Z(104.0), (bCoat ? 12.5 : 11.0) * G * G, (bCoat ? 16.4 : 14.0) * G * G),
				Flat(0.0, Z(92.0), (bJacket ? 14.0 : 14.6) * G, (bJacket ? 18.0 : 18.6) * G),
				bJacket ? Flat(-0.5, Z(76.0), 14.8 * G, 18.6 * G)
					: Flat(-0.5, Z(bOvercoat ? 74.0 : 72.0), (bOvercoat ? 16.6 : 16.0) * G, (bOvercoat ? 20.4 : 20.0) * G),
			}, 14, true, true);
		}
		if (O.Top == ETop::Overcoat)
		{
			// A wide collar turned down over the shoulders.
			Loft(B, O.Coat, {
				Flat(0.0, Z(140.0), 11.5 * G, 20.5 * G),
				Flat(0.0, Z(146.0), 8.0, 11.5),
			}, 14, false, true);
		}
		if (O.bApron && !O.bSeated)
		{
			Loft(B, O.Apron, {
				{ FVector(13.5 * G, 0.0, Z(104.0)), FVector(0.4, 0.0, 0.0), FVector(0.0, 13.0 * G, 0.0) },
				{ FVector(16.5 * G, 0.0, Z(50.0)), FVector(0.4, 0.0, 0.0), FVector(0.0, 15.0 * G, 0.0) },
			}, 4, true, true, PI * 0.25);
		}
		if (O.bSash && !O.bSeated)
		{
			// Wound round the waist over the coat, its end hanging at the left front.
			Loft(B, O.Sash, {
				Flat(0.5, Z(97.0), 13.8 * G * Thick + 0.8, 17.4 * G * Thick + 0.8),
				Flat(0.5, Z(109.0), 12.6 * G * G * Thick + 0.8, 16.6 * G * G * Thick + 0.8),
			}, 14, true, true);
			Loft(B, O.Sash, {
				{ FVector(13.8 * G * Thick + 1.2, -6.0, Z(99.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 3.5, 0.0) },
				{ FVector(14.8 * G * Thick + 1.6, -7.5, Z(72.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 4.0, 0.0) },
			}, 4, true, true, PI * 0.25);
		}
		if (O.bScarf)
		{
			Loft(B, O.Scarf, { Flat(0.5, Z(146.0), 8.0, 8.5), Flat(1.0, Z(152.0), 7.0, 7.0) }, 10, true, true);
			Loft(B, O.Scarf, {
				{ FVector(9.5, 4.0, Z(147.0)), FVector(0.8, 0.0, 0.0), FVector(0.0, 3.5, 0.0) },
				{ FVector(13.5 * G * Thick + 1.5, 5.5, Z(118.0)), FVector(0.8, 0.0, 0.0), FVector(0.0, 3.5, 0.0) },
			}, 4, true, true, PI * 0.25);
		}

		if (O.bFurCollar && !O.bSeated)
		{
			// A thick roll of fur round the shoulders and up the neck.
			Loft(B, O.Fur, {
				Flat(0.0, Z(137.0), 12.6 * G * Thick, 20.0 * G * Thick),
				Flat(0.5, Z(142.0), 13.0 * G * Thick, 18.5 * G * Thick),
				Flat(0.8, Z(148.0), 9.8, 10.8),
				Flat(0.8, Z(151.0), 7.2, 7.6),
			}, 14, false, true);
		}
		if (O.bShawl)
		{
			// Over the shoulders and round to the front, and a point down the back.
			Loft(B, O.Shawl, {
				Flat(-0.5, Z(126.0), 13.4 * G * Thick + 0.6, 20.0 * G * Thick + 0.8),
				Flat(-0.5, Z(136.0), 12.6 * G * Thick + 0.6, 20.4 * G * Thick + 0.8),
				Flat(-0.5, Z(144.0), 9.8 * Thick, 14.8 * Thick),
				Flat(0.0, Z(149.0), 7.0, 8.0),
			}, 14, false, true);
			const double Back = -12.0 * G * Thick - 1.4;
			Loft(B, O.Shawl, {
				{ FVector(Back + 0.2, 0.0, Z(128.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 16.0 * G, 0.0) },
				{ FVector(Back - 0.8, 0.0, Z(110.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 7.0 * G, 0.0) },
				{ FVector(Back - 1.2, 0.0, Z(98.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 0.6, 0.0) },
			}, 4, true, true, PI * 0.25);
			// The two ends crossed over the chest.
			const double Front = 12.6 * G * Thick + 1.0;
			for (const double Side : { -1.0, 1.0 })
			{
				Loft(B, O.Shawl, {
					{ FVector(Front - 3.0, 9.0 * Side, Z(140.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 4.5, 0.0) },
					{ FVector(Front, -4.0 * Side, Z(118.0)), FVector(0.6, 0.0, 0.0), FVector(0.0, 4.0, 0.0) },
				}, 4, true, true, PI * 0.25);
			}
		}
		if (O.bClerical)
		{
			Loft(B, FLinearColor(0.92f, 0.92f, 0.90f), { Flat(0.6, Z(145.5), 6.3, 6.4), Flat(0.9, Z(149.0), 5.9, 6.0) }, 10, false, false);
		}
		if (O.bStandCollar)
		{
			Loft(B, O.Coat, { Flat(0.5, Z(144.0), 7.6 * Thick, 8.4 * Thick), Flat(0.8, Z(150.0), 6.4, 6.6) }, 10, false, true);
		}
		if (O.bBelt && !O.bSeated)
		{
			Loft(B, O.Belt, {
				Flat(0.5, Z(100.0), 12.4 * G * G * Thick + 0.9, 16.0 * G * G * Thick + 0.9),
				Flat(0.5, Z(105.0), 11.9 * G * G * Thick + 0.9, 15.8 * G * G * Thick + 0.9),
			}, 14, true, true);
			Block(B, O.Buttons, FVector(12.4 * G * G * Thick + 1.3, 0.0, Z(102.5)), FVector(0.5, 2.6, 2.4));
		}

		// Hats.
		const FVector Crown = HeadAt + FVector(-0.5, 0.0, 7.5 * Hr);
		switch (O.Hat)
		{
		case EHat::Bowler:
			Blob(Hd, O.HatColor, Crown, FVector(10.8, 9.8, 9.5), 14, 6, 0.0);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z, 10.9, 9.9), Flat(Crown.X, Crown.Z + 2.0, 10.7, 9.7) }, 14, true, true);
			Loft(Hd, O.HatColor, { Flat(Crown.X + 0.5, Crown.Z - 1.0, 14.5, 13.0), Flat(Crown.X + 0.5, Crown.Z, 14.5, 13.0) }, 16, true, true);
			break;
		case EHat::Fedora:
			Loft(Hd, O.HatColor, {
				Flat(Crown.X, Crown.Z, 10.6, 9.6),
				Flat(Crown.X, Crown.Z + 6.0, 10.0, 9.0),
				Flat(Crown.X - 0.5, Crown.Z + 10.0, 8.5, 7.2),
				Flat(Crown.X - 0.5, Crown.Z + 11.0, 6.5, 4.0),
			}, 14, false, true);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z + 0.6, 10.8, 9.8), Flat(Crown.X, Crown.Z + 3.2, 10.6, 9.6) }, 14, true, true);
			Loft(Hd, O.HatColor, { Flat(Crown.X + 1.0, Crown.Z - 0.6, 16.5, 15.0), Flat(Crown.X + 1.0, Crown.Z + 0.4, 16.5, 15.0) }, 16, true, true);
			break;
		case EHat::FlatCap:
			Blob(Hd, O.HatColor, Crown + FVector(1.5, 0.0, -1.5), FVector(12.0, 10.5, 5.5), 14, 4, 0.0);
			Loft(Hd, O.HatColor, {
				{ Crown + FVector(10.0, 0.0, -1.6), FVector(0.0, 0.0, 0.4), FVector(0.0, 7.5, 0.0) },
				{ Crown + FVector(15.5, 0.0, -2.6), FVector(0.0, 0.0, 0.4), FVector(0.0, 6.0, 0.0) },
			}, 8, true, true);
			break;
		case EHat::Boater:
			Loft(Hd, O.HatColor, { Flat(Crown.X, Crown.Z, 10.5, 9.5), Flat(Crown.X, Crown.Z + 6.0, 10.5, 9.5) }, 14, false, true);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z + 0.5, 10.7, 9.7), Flat(Crown.X, Crown.Z + 3.0, 10.7, 9.7) }, 14, true, true);
			Loft(Hd, O.HatColor, { Flat(Crown.X, Crown.Z - 0.5, 17.5, 16.0), Flat(Crown.X, Crown.Z + 0.3, 17.5, 16.0) }, 16, true, true);
			break;
		case EHat::Cloche:
			Loft(Hd, O.HatColor, {
				Flat(Crown.X + 0.5, Crown.Z - 3.8, 12.5, 11.0),
				Flat(Crown.X, Crown.Z - 1.6, 11.5, 10.2),
				Flat(Crown.X, Crown.Z + 3.0, 10.8, 9.6),
				Flat(Crown.X - 0.5, Crown.Z + 7.5, 7.5, 6.5),
				Flat(Crown.X - 0.5, Crown.Z + 9.0, 3.0, 2.5),
			}, 14, true, true);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z - 1.2, 11.7, 10.4), Flat(Crown.X, Crown.Z + 0.8, 11.4, 10.2) }, 14, true, true);
			break;
		case EHat::Hood:
		{
			// A loose hood: a cowl round the head, open at the face, its edge
			// drawn to a peak over the brow, and a short cape over the shoulders.
			auto Cowl = [&HeadAt, Hr](double X, double Up, double RadiusY, double RadiusZ)
			{
				return FRing{ HeadAt + FVector(X, 0.0, Up) * Hr, FVector(0.0, RadiusY * Hr, 0.0), FVector(0.0, 0.0, RadiusZ * Hr) };
			};
			Loft(Hd, O.HatColor, {
				Cowl(8.5, 1.0, 9.2, 11.5),
				Cowl(2.0, 2.0, 11.0, 13.0),
				Cowl(-6.0, 1.0, 10.8, 12.5),
				Cowl(-12.0, -1.0, 7.5, 9.5),
				Cowl(-14.5, -2.0, 3.0, 4.0),
			}, 14, false, true);
			Loft(Hd, O.HatColor, {
				{ HeadAt + FVector(2.0, 0.0, 11.5) * Hr, FVector(0.0, 7.0, 0.0), FVector(0.0, 0.0, 3.0) },
				{ HeadAt + FVector(8.0, 0.0, 11.0) * Hr, FVector(0.0, 4.0, 0.0), FVector(0.0, 0.0, 2.0) },
				{ HeadAt + FVector(12.0, 0.0, 8.0) * Hr, FVector(0.0, 0.6, 0.0), FVector(0.0, 0.0, 0.6) },
			}, 10, false, true);
			Loft(B, O.HatColor, {
				Flat(-0.5, Z(134.0), 12.8 * G * Thick, 21.0 * G * Thick),
				Flat(-1.0, Z(144.0), 10.5 * Thick, 14.5 * Thick),
				Flat(-2.5, Z(155.0), 8.6, 9.8),
			}, 14, false, false);
			break;
		}
		case EHat::Kerchief:
		{
			// A headscarf framing the face, tied in a knot under the chin, a point down the nape.
			auto Wrap = [&HeadAt, Hr](double X, double Up, double RadiusY, double RadiusZ)
			{
				return FRing{ HeadAt + FVector(X, 0.0, Up) * Hr, FVector(0.0, RadiusY * Hr, 0.0), FVector(0.0, 0.0, RadiusZ * Hr) };
			};
			Loft(Hd, O.HatColor, {
				Wrap(6.0, 0.5, 9.6, 12.4),
				Wrap(1.0, 1.2, 10.4, 13.0),
				Wrap(-5.5, 1.0, 10.2, 12.4),
				Wrap(-10.0, -0.5, 7.6, 9.4),
				Wrap(-11.6, -1.5, 3.2, 4.2),
			}, 14, false, true);
			Blob(Hd, O.HatColor, HeadAt + FVector(5.0, 0.0, -12.4) * Hr, FVector(2.6, 3.2, 2.2), 8, 4);
			Loft(Hd, O.HatColor, {
				{ HeadAt + FVector(-9.5, 0.0, -6.0) * Hr, FVector(0.5, 0.0, 0.0), FVector(0.0, 7.0, 0.0) },
				{ HeadAt + FVector(-10.0, 0.0, -17.0) * Hr, FVector(0.5, 0.0, 0.0), FVector(0.0, 0.6, 0.0) },
			}, 4, true, true, PI * 0.25);
			break;
		}
		case EHat::WideBrim:
		{
			// A low soft crown, a band with a bow, and a wide brim that dips at the front.
			Blob(Hd, O.HatColor, Crown + FVector(0.0, 0.0, -1.5), FVector(10.6, 9.6, 7.0), 14, 5, 0.0);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z - 1.2, 10.8, 9.8), Flat(Crown.X, Crown.Z + 1.4, 10.4, 9.4) }, 14, true, true);
			Blob(Hd, O.HatBand, Crown + FVector(-1.0, 9.6, 0.4), FVector(3.0, 1.6, 2.4), 8, 4);
			const double Dip = FMath::DegreesToRadians(9.0);
			const FVector BrimU(23.0 * FMath::Cos(Dip), 0.0, -23.0 * FMath::Sin(Dip));
			const FVector BrimAt = Crown + FVector(1.0, 0.0, -1.6);
			Loft(Hd, O.HatColor, {
				{ BrimAt - FVector(0.0, 0.0, 0.5), BrimU, FVector(0.0, 21.5, 0.0) },
				{ BrimAt + FVector(0.0, 0.0, 0.4), BrimU, FVector(0.0, 21.5, 0.0) },
			}, 18, true, true);
			break;
		}
		case EHat::PeakedCap:
			// A stiff round cap, a band, and a short shiny peak.
			Loft(Hd, O.HatColor, {
				Flat(Crown.X, Crown.Z - 1.5, 10.5, 9.5),
				Flat(Crown.X - 0.3, Crown.Z + 3.0, 11.0, 10.0),
				Flat(Crown.X - 0.5, Crown.Z + 5.0, 11.8, 10.6),
			}, 14, false, true);
			Loft(Hd, O.HatBand, { Flat(Crown.X, Crown.Z - 1.6, 10.7, 9.7), Flat(Crown.X, Crown.Z + 1.0, 10.8, 9.8) }, 14, true, true);
			Loft(Hd, FLinearColor(0.02f, 0.02f, 0.02f), {
				{ Crown + FVector(8.5, 0.0, -1.2), FVector(0.0, 0.0, 0.35), FVector(0.0, 8.0, 0.0) },
				{ Crown + FVector(14.0, 0.0, -2.8), FVector(0.0, 0.0, 0.35), FVector(0.0, 6.0, 0.0) },
			}, 8, true, true);
			Blob(Hd, O.Buttons, Crown + FVector(10.2, 0.0, 1.8), FVector(0.6, 1.3, 1.3), 6, 3);
			break;
		case EHat::Veil:
		{
			// A nun: a white wimple round the face and under the chin, a white
			// band over the brow, a white bib on the chest, the black veil over
			// it all and down the back.
			const FLinearColor White(0.90f, 0.90f, 0.88f);
			auto Wrap = [&HeadAt, Hr](double X, double Up, double RadiusY, double RadiusZ)
			{
				return FRing{ HeadAt + FVector(X, 0.0, Up) * Hr, FVector(0.0, RadiusY * Hr, 0.0), FVector(0.0, 0.0, RadiusZ * Hr) };
			};
			Loft(Hd, White, {
				Wrap(6.2, 0.0, 9.4, 12.6),
				Wrap(1.0, 0.5, 10.3, 13.4),
				Wrap(-5.5, 0.5, 10.1, 12.8),
				Wrap(-10.5, -1.0, 6.5, 8.0),
			}, 14, false, true);
			Loft(B, White, {
				{ FVector(4.0, 0.0, Z(150.0)), FVector(4.0, 0.0, 0.0), FVector(0.0, 9.5, 0.0) },
				{ FVector(11.5 * G, 0.0, Z(133.0)), FVector(1.5, 0.0, 0.0), FVector(0.0, 11.5 * G, 0.0) },
			}, 12, false, true);
			Loft(Hd, O.HatColor, {
				Wrap(3.5, 2.0, 11.4, 14.6),
				Wrap(-2.0, 2.0, 12.0, 15.0),
				Wrap(-8.0, 1.0, 11.4, 14.0),
				Wrap(-12.0, -1.5, 7.0, 9.0),
			}, 14, false, true);
			Loft(B, O.HatColor, {
				{ HeadAt + FVector(-7.0, 0.0, -4.0) * Hr, FVector(5.0, 0.0, 0.0), FVector(0.0, 11.5, 0.0) },
				{ FVector(-6.5, 0.0, Z(132.0)), FVector(6.5, 0.0, 0.0), FVector(0.0, 19.0 * G, 0.0) },
				{ FVector(-8.5, 0.0, Z(122.0)), FVector(4.5, 0.0, 0.0), FVector(0.0, 17.0 * G, 0.0) },
			}, 12, false, true);
			break;
		}
		case EHat::ClericHat:
			// A low round crown and a wide flat brim, all black.
			Blob(Hd, O.HatColor, Crown + FVector(0.0, 0.0, -1.0), FVector(10.4, 9.4, 6.0), 14, 5, 0.0);
			Loft(Hd, O.HatColor, { Flat(Crown.X + 0.5, Crown.Z - 1.4, 18.5, 17.0), Flat(Crown.X + 0.5, Crown.Z - 0.4, 18.5, 17.0) }, 18, true, true);
			break;
		case EHat::Helmet:
		{
			// A motorcyclist's leather crash helmet: the padded dome with a
			// ridge over the top, ear flaps, and the goggles pushed up on it.
			const FVector Dome = Crown + FVector(-0.3, 0.0, -3.5);
			Blob(Hd, O.HatColor, Dome, FVector(11.6, 10.6, 10.5), 14, 6, 0.0);
			Loft(Hd, O.HatBand, { Flat(Dome.X, Dome.Z - 0.4, 11.8, 10.8), Flat(Dome.X, Dome.Z + 1.6, 11.7, 10.7) }, 16, true, true);
			Blob(Hd, O.HatBand, Dome + FVector(0.0, 0.0, 0.2), FVector(11.9, 1.8, 10.7), 12, 6, 0.0);
			for (const double Side : { -1.0, 1.0 })
			{
				Blob(Hd, O.HatColor, Dome + FVector(0.5, 10.2 * Side, -5.5), FVector(4.6, 1.6, 6.0), 10, 5);
				// The goggles' two round lenses in nickel rims, on the brow above the band.
				const FVector Lens = Dome + FVector(10.0, 3.8 * Side, 3.2);
				Loft(Hd, FLinearColor(0.50f, 0.50f, 0.52f), {
					{ Lens, FVector(0.0, 2.6, 0.0), FVector(0.0, 0.0, 2.3) },
					{ Lens + FVector(1.6, 0.0, 0.3), FVector(0.0, 2.6, 0.0), FVector(0.0, 0.0, 2.3) },
				}, 12, false, true);
				Loft(Hd, FLinearColor(0.20f, 0.24f, 0.22f), {
					{ Lens + FVector(1.7, 0.0, 0.3), FVector(0.0, 2.0, 0.0), FVector(0.0, 0.0, 1.8) },
					{ Lens + FVector(1.9, 0.0, 0.3), FVector(0.0, 2.0, 0.0), FVector(0.0, 0.0, 1.8) },
				}, 12, false, true);
			}
			break;
		}
		default:
			break;
		}

		// Legs: trousers (or stockings under a skirt), from the hip to the
		// knee, then the shin and shoe from the knee. The skirts of a coat or
		// dress below the hips hang in halves beside them (SkirtFollow), so
		// they part as he strides instead of the legs poking through them.
		// The flaps of long skirts: rows of stops down from inside the rigid
		// top (height, half depth, half width of both flaps together, how far
		// forward), and the height of the hinge.
		struct FStop
		{
			double Z, Depth, Width, X;
		};
		TArray<FStop> Skirt;
		double Hinge = 0.0;
		FLinearColor SkirtColor = O.Coat;
		if (!O.bSeated)
		{
			if (O.Top == ETop::Overcoat)
			{
				Skirt = { FStop{ Z(81.0), 15.4 * G, 18.4 * G, -0.3 }, FStop{ Z(74.0), 16.9 * G, 19.4 * G, -0.5 }, FStop{ Z(50.0), 18.4 * G, 21.2 * G, -1.5 } };
				if (O.bLong)
				{
					// Down to the ankles, a little wider at the hem.
					Skirt.Add(FStop{ Z(14.0), 20.0 * G, 23.0 * G, -2.0 });
				}
				Hinge = Z(77.0);
			}
			else if (O.Top == ETop::Dress || W)
			{
				Skirt = { FStop{ Z(79.0), 15.0 * G, 17.8 * G, -0.3 }, FStop{ Z(72.0), 16.3 * G, 18.9 * G, -0.5 }, FStop{ Z(38.0), 19.0 * G, 21.6 * G, -1.0 } };
				if (O.bLong)
				{
					Skirt.Add(FStop{ Z(12.0), 20.5 * G, 23.0 * G, -1.5 });
				}
				Hinge = Z(75.0);
				SkirtColor = O.Top == ETop::Dress ? O.Coat : O.Trousers;
			}
		}
		for (const EPiece Leg : { LegLeft, LegRight })
		{
			FPiece& L = Out.Pieces[Leg];
			FPiece& Shin = Out.Pieces[ShinOf(Leg)];
			FPiece& Coat = Out.Pieces[SkirtOf(Leg)];
			const double Side = Leg == LegLeft ? -1.0 : 1.0;
			// Hinged inside the top of the skirts, over this leg.
			Coat.Pivot = FVector(0.0, 9.0 * Side * G, Hinge);
			const FVector Hip = L.Pivot;
			const double Lg = W ? 0.85 : 1.0;
			const FLinearColor LegColor = W ? O.Skin * 0.8f : O.Trousers;
			const double Sz = W ? 0.85 : 1.0;
			if (O.bSeated)
			{
				// Thigh forward to the knee, shin down to the floor.
				const double Knee = Hip.X + 44.0 * H;
				const double KneeZ = Hip.Z - 3.0;
				const double Floor = SeatDrop;
				Shin.Pivot = FVector(Knee, Hip.Y, KneeZ);
				auto Across = [&Hip](double X, double Zc, double Rz, double Ry)
				{
					return FRing{ FVector(X, Hip.Y, Zc), FVector(0.0, 0.0, Rz), FVector(0.0, Ry, 0.0) };
				};
				Loft(L, LegColor, {
					Across(Hip.X - 2.0, Hip.Z, 9.0 * G * Lg, 8.5 * G * Lg),
					Across(Hip.X + 20.0 * H, Hip.Z - 1.5, 7.5 * G * Lg, 7.5 * G * Lg),
					Across(Knee, KneeZ, 6.2 * Lg, 6.2 * Lg),
				}, 10, true, false);
				Blob(L, LegColor, FVector(Knee, Hip.Y, KneeZ), FVector(6.4, 6.4, 6.4) * Lg, 10, 5);
				Loft(Shin, LegColor, {
					Flat(Knee, KneeZ, 6.2 * Lg, 6.0 * Lg, Hip.Y),
					Flat(Knee - 0.5, Floor + 10.0, 5.6 * Lg, 5.2 * Lg, Hip.Y),
				}, 10, false, true);
				const FVector Foot(Knee - 2.0, Hip.Y + 0.5 * Side, Floor);
				Loft(Shin, O.Shoes, {
					{ Foot + FVector(-6.0 * Sz, 0.0, 4.5), FVector(0.0, 4.0 * Sz, 0.0), FVector(0.0, 0.0, 3.5) },
					{ Foot + FVector(0.0, 0.0, 5.0), FVector(0.0, 4.8 * Sz, 0.0), FVector(0.0, 0.0, 4.5) },
					{ Foot + FVector(8.0 * Sz, 0.0, 3.8), FVector(0.0, 4.8 * Sz, 0.0), FVector(0.0, 0.0, 3.6) },
					{ Foot + FVector(16.0 * Sz, 0.0, 2.8), FVector(0.0, 4.0 * Sz, 0.0), FVector(0.0, 0.0, 2.6) },
					{ Foot + FVector(19.5 * Sz, 0.0, 2.4), FVector(0.0, 2.2 * Sz, 0.0), FVector(0.0, 0.0, 1.8) },
				}, 10, true, true, PI * 0.5);
				continue;
			}
			const double KneeZ = Z(50.0);
			const FVector Knee(Hip.X + 0.8, Hip.Y, KneeZ);
			Shin.Pivot = Knee;
			// The thigh, round at the knee so the bend shows no gap.
			Loft(L, LegColor, {
				Flat(Hip.X, Hip.Z + 4.0, 9.0 * G * Lg, 8.5 * G * Lg, Hip.Y),
				Flat(Hip.X + 0.5, Z(70.0), 7.5 * G * Lg, 7.0 * G * Lg, Hip.Y),
				Flat(Knee.X, KneeZ, 6.3 * Lg, 6.1 * Lg, Hip.Y),
			}, 10, true, false);
			Blob(L, LegColor, Knee, FVector(6.4, 6.2, 6.4) * Lg, 10, 5);
			// The shin, from the knee down.
			Loft(Shin, LegColor, {
				Flat(Knee.X, KneeZ, 6.2 * Lg, 6.0 * Lg, Hip.Y),
				Flat(Hip.X - 0.6, Z(38.0), 6.8 * Lg, 6.3 * Lg, Hip.Y),
				Flat(Hip.X, Z(26.0), 6.0 * Lg, 5.7 * Lg, Hip.Y),
				Flat(Hip.X - 0.5, Z(10.0), 5.6 * Lg, 5.2 * Lg, Hip.Y),
			}, 10, true, true);
			// The shoe (or a boot), lofted from heel to toe.
			const FVector Foot(Hip.X, Hip.Y + 0.5 * Side, 0.0);
			Loft(Shin, O.Shoes, {
				{ Foot + FVector(-6.0 * Sz, 0.0, 4.5), FVector(0.0, 4.0 * Sz, 0.0), FVector(0.0, 0.0, 3.5) },
				{ Foot + FVector(0.0, 0.0, 5.0), FVector(0.0, 4.8 * Sz, 0.0), FVector(0.0, 0.0, 4.5) },
				{ Foot + FVector(8.0 * Sz, 0.0, 3.8), FVector(0.0, 4.8 * Sz, 0.0), FVector(0.0, 0.0, 3.6) },
				{ Foot + FVector(16.0 * Sz, 0.0, 2.8), FVector(0.0, 4.0 * Sz, 0.0), FVector(0.0, 0.0, 2.6) },
				{ Foot + FVector(19.5 * Sz, 0.0, 2.4), FVector(0.0, 2.2 * Sz, 0.0), FVector(0.0, 0.0, 1.8) },
			}, 10, true, true, PI * 0.5);
			if (O.bBoots)
			{
				Loft(Shin, O.Shoes, { Flat(Foot.X - 0.5, 5.0, 6.0, 5.8, Hip.Y), Flat(Foot.X - 0.5, Z(28.0), 6.6, 6.4, Hip.Y) }, 10, false, true);
			}
			// This leg's half of the skirts: an oval from the middle seam out
			// to the side, widening to the hem, overlapping the other half a little.
			if (Skirt.Num() > 1)
			{
				TArray<FRing> Rings;
				for (const FStop& Stop : Skirt)
				{
					Rings.Add({ FVector(Stop.X, Side * Stop.Width * 0.45, Stop.Z), FVector(Stop.Depth, 0.0, 0.0), FVector(0.0, Stop.Width * 0.62, 0.0) });
				}
				Loft(Coat, SkirtColor, Rings, 14, false, true);
			}
		}

		// Arms: sleeves of the coat (or shirt) and hands, from the shoulder,
		// in two at the elbow; a round elbow in both halves keeps the joint
		// closed when it bends.
		for (const EPiece Arm : { ArmLeft, ArmRight })
		{
			FPiece& A = Out.Pieces[Arm];
			FPiece& F = Out.Pieces[ForearmOf(Arm)];
			const FVector S = A.Pivot;
			const double Side = Arm == ArmLeft ? -1.0 : 1.0;
			const double Ag = (W ? 0.85 : 1.0) * (O.Top == ETop::Overcoat ? 1.12 : 1.0);
			const FLinearColor& Sleeve = bCoat || O.Top == ETop::Dress ? O.Coat : O.Shirt;
			const FVector Elbow(S.X + 1.1, S.Y + 2.7 * Side, S.Z - ElbowDrop * H);
			F.Pivot = Elbow;
			// A rounded shoulder, and a sleeve hanging a little out from the body, past the hips.
			Blob(A, Sleeve, FVector(S.X, S.Y - 1.2 * Side, S.Z - 1.0), FVector(6.4 * Ag * G, 6.6 * Ag * G, 6.0), 12, 5, -0.2);
			Loft(A, Sleeve, {
				Flat(S.X, S.Z, 6.2 * Ag * G, 5.8 * Ag * G, S.Y),
				Flat(S.X + 0.5, S.Z - 6.0, 5.6 * Ag * G, 5.2 * Ag * G, S.Y + 0.5 * Side),
				Flat(S.X + 1.0, S.Z - 26.0 * H, 4.6 * Ag, 4.4 * Ag, S.Y + 2.5 * Side),
				Flat(Elbow.X, Elbow.Z, 4.5 * Ag, 4.3 * Ag, Elbow.Y),
			}, 10, false, true);
			Blob(A, Sleeve, Elbow, FVector(4.5, 4.3, 4.5) * Ag, 10, 5);
			Blob(F, Sleeve, Elbow, FVector(4.4, 4.2, 4.4) * Ag, 10, 5);
			Loft(F, Sleeve, {
				Flat(Elbow.X, Elbow.Z, 4.5 * Ag, 4.3 * Ag, Elbow.Y),
				Flat(S.X + 2.0, S.Z - 52.0 * H, 4.2 * Ag, 4.0 * Ag, S.Y + 4.5 * Side),
			}, 10, true, true);
			const double Hs = W ? 0.85 : 1.0;
			const FVector Hand = FVector(S.X + 2.5, S.Y + 5.0 * Side, S.Z - 56.5 * H);
			// A loosely closed hand, which reads as a fist when he raises it.
			Blob(F, O.Skin, Hand, FVector(3.8, 3.0, 4.8) * Hs, 8, 5);
			Blob(F, O.Skin, Hand + FVector(2.6, -1.6 * Side, 1.0) * Hs, FVector(1.3, 1.3, 2.4) * Hs, 6, 3);

			// Something in the right hand.
			if (Arm == ArmRight)
			{
				switch (O.Held)
				{
				case EHeld::Briefcase:
					Block(F, O.HeldColor, Hand + FVector(0.0, 0.0, -18.0), FVector(18.0, 4.5, 13.0));
					Rod(F, FLinearColor(0.15f, 0.08f, 0.03f), Hand + FVector(-4.0, 0.0, -4.0), Hand + FVector(4.0, 0.0, -4.0), 1.0);
					break;
				case EHeld::Umbrella:
					Rod(F, FLinearColor(0.02f, 0.02f, 0.02f), Hand + FVector(6.0, 0.0, -3.0), Hand + FVector(22.0, 0.0, -72.0), 1.8, 8);
					Rod(F, O.HeldColor, Hand + FVector(0.0, 0.0, 2.0), Hand + FVector(6.0, 0.0, -3.0), 1.0);
					break;
				case EHeld::Newspaper:
					Block(F, FLinearColor(0.75f, 0.73f, 0.66f), Hand + FVector(2.0, 3.0, -8.0), FVector(8.0, 0.8, 14.0));
					break;
				case EHeld::Baton:
				{
					// A bamboo cane (nádpálca) of about 75 cm, gripped near its butt end
					// and hanging forward along the arm; darker rings at the knots.
					const FVector Butt = Hand + FVector(1.0, 0.0, 7.0);
					const FVector Tip = Hand + FVector(18.0, 0.0, -68.0);
					Rod(F, O.HeldColor, Butt, Tip, 1.4, 8);
					const FLinearColor KnotColor(O.HeldColor.R * 0.62f, O.HeldColor.G * 0.62f, O.HeldColor.B * 0.62f);
					for (const double Knot : { 0.08, 0.34, 0.6, 0.86 })
					{
						Rod(F, KnotColor, Butt + (Tip - Butt) * (Knot - 0.012), Butt + (Tip - Butt) * (Knot + 0.012), 1.65, 8);
					}
					break;
				}
				case EHeld::Cane:
				{
					// A walking stick with a crook, its tip on the ground a little ahead.
					const FLinearColor StickWood = O.HeldColor * 0.6f;
					Rod(F, StickWood, Hand + FVector(0.5, 0.0, 3.0), FVector(Hand.X + 7.0, Hand.Y, 1.0), 1.1, 6);
					Rod(F, StickWood, Hand + FVector(0.5, 0.0, 3.0), Hand + FVector(-5.0, 0.0, 4.0), 1.1, 6);
					Rod(F, StickWood, Hand + FVector(-5.0, 0.0, 4.0), Hand + FVector(-6.0, 0.0, 0.5), 1.1, 6);
					break;
				}
				case EHeld::NetBag:
				{
					// A string bag: a loaf and a cabbage showing over its rim.
					const FLinearColor Twine(0.55f, 0.50f, 0.40f);
					Rod(F, Twine, Hand + FVector(-1.0, -1.0, 0.0), Hand + FVector(-5.0, 0.0, -10.0), 0.4, 4);
					Rod(F, Twine, Hand + FVector(1.0, 1.0, 0.0), Hand + FVector(5.0, 0.0, -10.0), 0.4, 4);
					Blob(F, Twine, Hand + FVector(0.0, 0.0, -21.0), FVector(9.0, 6.5, 10.5), 10, 5);
					Blob(F, FLinearColor(0.55f, 0.36f, 0.14f), Hand + FVector(-2.5, 0.0, -11.0), FVector(8.5, 4.0, 3.6), 8, 4);
					Blob(F, FLinearColor(0.25f, 0.42f, 0.16f), Hand + FVector(3.0, 0.5, -13.0), FVector(5.0, 5.0, 4.5), 8, 4);
					break;
				}
				case EHeld::Book:
					Block(F, O.HeldColor, Hand + FVector(2.0, 3.2, -7.0), FVector(8.0, 2.2, 10.5));
					Block(F, FLinearColor(0.82f, 0.79f, 0.70f), Hand + FVector(2.6, 3.2, -7.0), FVector(7.6, 1.6, 10.2));
					break;
				case EHeld::Basket:
					Blob(F, O.HeldColor, Hand + FVector(0.0, 0.0, -24.0), FVector(16.0, 11.0, 10.0), 12, 4, -0.3);
					Rod(F, O.HeldColor, Hand + FVector(-10.0, 0.0, -18.0), Hand + FVector(0.0, 0.0, -1.0), 1.0);
					Rod(F, O.HeldColor, Hand + FVector(10.0, 0.0, -18.0), Hand + FVector(0.0, 0.0, -1.0), 1.0);
					break;
				default:
					break;
				}
			}
		}
	}
}
