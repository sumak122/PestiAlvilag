#pragma once

#include "CoreMinimal.h"
#include "PersonKit.h"
#include "HorseCartModel.h"
#include "CarModel.h"

/**
 * A trotter at the Kerepesi út track: the horse (HorseCartModel's), a light
 * bicycle-wheeled sulky behind it and the driver in his stable's silks.
 * Sulky frame: origin on the ground under the middle of the axle, X forward,
 * Y right, Z up; the horse's origin is HorseAt in front of it. Header-only so
 * it can be built and looked at outside the engine.
 */
namespace TrotterModel
{
	enum ESulkyPart : int32 { Frame, WheelLeft, WheelRight, NumSulkyParts };

	struct FSulky
	{
		PersonKit::FPiece Parts[NumSulkyParts];
	};

	/** The horse's origin, this far in front of the sulky's axle. */
	constexpr double HorseAt = 175.0;
	constexpr double WheelRadius = 36.0;
	constexpr double WheelY = 64.0;
	constexpr double SeatX = -14.0;
	constexpr double SeatTop = 80.0;
	/** The whole rig's half length and the middle of it (for spacing on the track). */
	constexpr double RigFrontX = HorseAt + 140.0;
	constexpr double RigBackX = -50.0;
	constexpr double DriverArmPitch = 62.0;
	constexpr double DriverLegPitch = -12.0;

	inline FVector DriverHip() { return FVector(SeatX - 2.0, 0.0, SeatTop + 9.0); }

	/** A stable's racing colours: jacket and cap. */
	struct FSilks
	{
		FLinearColor Jacket;
		FLinearColor Cap;
	};
	constexpr int32 NumSilks = 8;
	inline FSilks Silks(int32 Index)
	{
		static const FSilks All[NumSilks] = {
			{ FLinearColor(0.55f, 0.04f, 0.03f), FLinearColor(0.80f, 0.78f, 0.72f) },
			{ FLinearColor(0.04f, 0.10f, 0.40f), FLinearColor(0.70f, 0.52f, 0.08f) },
			{ FLinearColor(0.06f, 0.30f, 0.10f), FLinearColor(0.80f, 0.78f, 0.72f) },
			{ FLinearColor(0.72f, 0.55f, 0.06f), FLinearColor(0.02f, 0.02f, 0.02f) },
			{ FLinearColor(0.80f, 0.78f, 0.72f), FLinearColor(0.55f, 0.04f, 0.03f) },
			{ FLinearColor(0.30f, 0.05f, 0.28f), FLinearColor(0.72f, 0.55f, 0.06f) },
			{ FLinearColor(0.02f, 0.02f, 0.02f), FLinearColor(0.55f, 0.20f, 0.03f) },
			{ FLinearColor(0.55f, 0.20f, 0.03f), FLinearColor(0.04f, 0.10f, 0.40f) },
		};
		return All[((Index % NumSilks) + NumSilks) % NumSilks];
	}

	inline FLinearColor Steel() { return FLinearColor(0.05f, 0.05f, 0.055f); }
	inline FLinearColor Varnish() { return FLinearColor(0.30f, 0.17f, 0.07f); }
	inline FLinearColor Tyre() { return FLinearColor(0.02f, 0.02f, 0.02f); }
	inline FLinearColor Spoke() { return FLinearColor(0.55f, 0.55f, 0.56f); }
	inline FLinearColor NumberCloth() { return FLinearColor(0.85f, 0.84f, 0.80f); }

	/** A bicycle wheel round its hub, its axis along Y. */
	inline void BuildWheel(PersonKit::FPiece& W)
	{
		using namespace PersonKit;
		using HorseCartModel::Hoop;
		Loft(W, Steel(), {
			{ FVector(0.0, -5.0, 0.0), FVector(3.0, 0.0, 0.0), FVector(0.0, 0.0, 3.0) },
			{ FVector(0.0, 5.0, 0.0), FVector(3.0, 0.0, 0.0), FVector(0.0, 0.0, 3.0) },
		}, 8, true, true);
		const double Rim = WheelRadius - 2.6;
		for (int32 s = 0; s < 16; ++s)
		{
			const double A = 2.0 * PI * s / 16;
			const FVector Out(FMath::Cos(A), 0.0, FMath::Sin(A));
			Rod(W, Spoke(), Out * 2.0 + FVector(0.0, (s % 2 == 0 ? -4.0 : 4.0), 0.0), Out * Rim, 0.35, 3);
		}
		Hoop(W, Steel(), FVector::ZeroVector, FVector(Rim, 0.0, 0.0), FVector(0.0, 0.0, Rim), 1.0, 28);
		Hoop(W, Tyre(), FVector::ZeroVector, FVector(WheelRadius - 1.4, 0.0, 0.0), FVector(0.0, 0.0, WheelRadius - 1.4), 1.6, 32);
	}

	/** The sulky: axle, arched frame up to the seat, long shafts along the horse, foot rests; and its two wheels. */
	inline void BuildSulky(FSulky& Out)
	{
		using namespace PersonKit;
		FPiece& F = Out.Parts[Frame];
		const double AxleZ = WheelRadius;
		Rod(F, Steel(), FVector(0.0, -WheelY + 4.0, AxleZ), FVector(0.0, WheelY - 4.0, AxleZ), 1.4, 6);
		for (int32 s = 0; s < 2; ++s)
		{
			const double Side = s == 0 ? -1.0 : 1.0;
			const FVector Hub(0.0, (WheelY - 6.0) * Side, AxleZ);
			const FVector Seat(SeatX, 18.0 * Side, SeatTop - 4.0);
			// The arch from the hub up under the seat, and a stay back to it.
			Rod(F, Steel(), Hub, FVector(-4.0, 40.0 * Side, 62.0), 1.3, 5);
			Rod(F, Steel(), FVector(-4.0, 40.0 * Side, 62.0), Seat, 1.3, 5);
			// The shafts: from under the seat forward along the horse's sides, curved up a little at the front.
			const FVector A(4.0, 30.0 * Side, 66.0);
			const FVector B(70.0, 36.0 * Side, 84.0);
			const FVector C(160.0, 34.0 * Side, 104.0);
			const FVector D(HorseAt + 58.0, 30.0 * Side, 112.0);
			Rod(F, Varnish(), A, B, 1.8, 6);
			Rod(F, Varnish(), B, C, 1.7, 6);
			Rod(F, Varnish(), C, D, 1.5, 6);
			Blob(F, Steel(), D, FVector(2.2, 2.2, 2.2), 6, 3);
			// Foot rest on the shaft, where the driver's boots go.
			Rod(F, Steel(), FVector(48.0, 36.0 * Side, 79.0), FVector(48.0, 26.0 * Side, 72.0), 0.9, 4);
			Rod(F, Steel(), FVector(40.0, 26.0 * Side, 72.0), FVector(56.0, 26.0 * Side, 72.0), 0.9, 4);
		}
		// Cross bar between the shafts and the seat.
		Rod(F, Varnish(), FVector(4.0, -30.0, 66.0), FVector(4.0, 30.0, 66.0), 1.6, 6);
		Rod(F, Steel(), FVector(SeatX, -18.0, SeatTop - 4.0), FVector(SeatX, 18.0, SeatTop - 4.0), 1.2, 5);
		Blob(F, HorseCartModel::Leather(), FVector(SeatX - 2.0, 0.0, SeatTop - 1.0), FVector(17.0, 20.0, 3.5), 10, 4);
		BuildWheel(Out.Parts[WheelLeft]);
		Out.Parts[WheelLeft].Pivot = FVector(0.0, -WheelY, AxleZ);
		BuildWheel(Out.Parts[WheelRight]);
		Out.Parts[WheelRight].Pivot = FVector(0.0, WheelY, AxleZ);
	}

	/**
	 * The light trotting harness, in the horse's frame: the saddle pad with its
	 * girth, the breast collar, the number cloths on both flanks (the number is
	 * lettered on them by the game at NumberAt) and a hood over the ears in the
	 * stable's cap colour.
	 */
	inline FVector NumberAt(double Side) { return FVector(8.0, 35.5 * Side, 136.0); }
	inline void BuildHarness(PersonKit::FPiece& H, const FSilks& Silk)
	{
		using namespace PersonKit;
		const FLinearColor L = HorseCartModel::Leather();
		Block(H, L, FVector(8.0, 0.0, 165.0), FVector(13.0, 17.0, 2.5));
		HorseCartModel::Hoop(H, L, FVector(8.0, 0.0, 128.0), FVector(0.0, 34.0, 0.0), FVector(0.0, 0.0, 39.0), 1.6, 18);
		HorseCartModel::Hoop(H, L, FVector(66.0, 0.0, 132.0), FVector(0.0, 31.0, 0.0), FVector(16.0, 0.0, 4.0), 1.8, 14, -0.1 * PI, 1.1 * PI);
		for (int32 s = 0; s < 2; ++s)
		{
			const double Side = s == 0 ? -1.0 : 1.0;
			const FVector N = NumberAt(Side);
			Block(H, NumberCloth(), N - FVector(0.0, 1.0 * Side, 0.0), FVector(13.0, 0.8, 11.0));
			Block(H, Silk.Jacket, N - FVector(0.0, 0.5 * Side, 12.0), FVector(13.0, 0.8, 1.5));
		}
		// The hood over the poll and round the ears, in the cap's colour.
		Blob(H, Silk.Cap, FVector(104.0, 0.0, 214.0), FVector(9.0, 12.5, 6.0), 8, 4);
	}

	/**
	 * A trotter: HorseCartModel's horse without the cart harness, slimmed to a
	 * racing build (each part narrowed about its own pivot, legs thinner too).
	 */
	inline void BuildHorse(HorseCartModel::FHorse& Out, HorseCartModel::ECoat Coat, bool bBlaze)
	{
		using namespace HorseCartModel;
		HorseCartModel::BuildHorse(Out, Coat, bBlaze, true);
		for (int32 p = 0; p < NumHorseParts; ++p)
		{
			const bool bLeg = p >= UpperFrontLeft;
			const double SX = bLeg ? 0.82 : 1.0;
			const double SY = bLeg ? 0.8 : 0.82;
			for (PersonKit::FSection& Sec : Out.Parts[p].Sections)
			{
				for (int32 i = 0; i < Sec.Vertices.Num(); ++i)
				{
					Sec.Vertices[i].X *= SX;
					Sec.Vertices[i].Y *= SY;
					Sec.Normals[i] = FVector(Sec.Normals[i].X / SX, Sec.Normals[i].Y / SY, Sec.Normals[i].Z).GetSafeNormal();
				}
			}
		}
	}

	/** The driver on the seat in his silks: white breeches, black boots, cap. */
	inline PersonKit::FOutfit DriverLook(const FSilks& Silk, uint32 Seed)
	{
		PersonKit::FOutfit O;
		O.Top = PersonKit::ETop::Jacket;
		O.Coat = Silk.Jacket;
		O.Hat = PersonKit::EHat::FlatCap;
		O.HatColor = Silk.Cap;
		O.HatBand = Silk.Cap;
		O.Trousers = FLinearColor(0.80f, 0.78f, 0.72f);
		O.Shoes = FLinearColor(0.02f, 0.02f, 0.02f);
		O.bBoots = true;
		O.bTie = false;
		O.Height = 166.f + static_cast<float>(Seed % 9);
		O.Build = 0.9f;
		const float Tan = 0.02f * static_cast<float>((Seed / 9) % 5);
		O.Skin = FLinearColor(0.70f - Tan, 0.48f - Tan, 0.36f - Tan);
		return O;
	}

	inline void BuildDriver(const FSilks& Silk, uint32 Seed, TArray<PersonKit::FSection>& Out)
	{
		CarModel::BuildSeatedPerson(DriverLook(Silk, Seed), DriverHip(), DriverArmPitch, DriverLegPitch, Out);
	}

	/** The long whip held up from the right hand, and the reins, in the sulky's frame (both added to the driver). */
	inline void BuildWhipAndReins(PersonKit::FPiece& P)
	{
		using namespace PersonKit;
		const FLinearColor L = HorseCartModel::Leather();
		const FVector HandR(SeatX + 52.0, 14.0, SeatTop + 36.0);
		Rod(P, FLinearColor(0.10f, 0.07f, 0.04f), HandR, HandR + FVector(60.0, 30.0, 120.0), 0.6, 4);
		for (int32 s = 0; s < 2; ++s)
		{
			const double Side = s == 0 ? -1.0 : 1.0;
			Rod(P, L, FVector(SeatX + 52.0, 12.0 * Side, SeatTop + 34.0), FVector(HorseAt + 10.0, 22.0 * Side, 150.0), 0.5, 3);
			Rod(P, L, FVector(HorseAt + 10.0, 22.0 * Side, 150.0), FVector(HorseAt + 120.0, 9.0 * Side, 162.0), 0.5, 3);
		}
	}
}
