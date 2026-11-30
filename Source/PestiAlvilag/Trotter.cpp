// Fill out your copyright notice in the Description page of Project Settings.

#include "Trotter.h"

#include "CarBody.h"
#include "Components/SceneComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "HorseCartModel.h"
#include "HorseSound.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "TrotRaceModel.h"
#include "TrotterModel.h"

namespace TrotterLook
{
	// Not drawn from further off than this (cm): the oval is 600 m long, seen from the stand.
	constexpr float DrawDistance = 70000.f;
	// A racing trotter's stride and a gallop's (cm), so the legs keep up with the ground.
	constexpr float TrotStride = 520.f;
	constexpr float GallopStride = 600.f;
	constexpr float WalkStride = 170.f;
	constexpr float WalkBelow = 300.f;
	// Hoofbeats are heard this far (cm).
	constexpr float SoundFalloff = 3000.f;
	constexpr float NumberSize = 17.f;
}

ATrotter::ATrotter()
{
	PrimaryActorTick.bCanEverTick = false;
	BaseMaterial = CarBody::LoadPaintMaterial();
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Rig = CreateDefaultSubobject<USceneComponent>(TEXT("Rig"));
	Rig->SetupAttachment(RootComponent);
	HorseRoot = CreateDefaultSubobject<USceneComponent>(TEXT("HorseRoot"));
	HorseRoot->SetupAttachment(Rig);
	HorseRoot->SetRelativeLocation(FVector(TrotterModel::HorseAt, 0.0, 0.0));

	Sound = CreateDefaultSubobject<UHorseSound>(TEXT("Sound"));
	Sound->SetupAttachment(HorseRoot);
	Sound->bAllowSpatialization = true;
	Sound->bOverrideAttenuation = true;
	Sound->AttenuationOverrides.bAttenuate = true;
	Sound->AttenuationOverrides.bSpatialize = true;
	Sound->AttenuationOverrides.FalloffDistance = TrotterLook::SoundFalloff;
}

UProceduralMeshComponent* ATrotter::MakeMesh(USceneComponent* Parent, const FVector& At)
{
	UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(this);
	Mesh->SetupAttachment(Parent);
	Mesh->SetRelativeLocation(At);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetCanEverAffectNavigation(false);
	// It moves: kept out of the ray-traced lighting and the distance fields.
	Mesh->bVisibleInRayTracing = false;
	Mesh->bAffectDistanceFieldLighting = false;
	Mesh->SetCachedMaxDrawDistance(TrotterLook::DrawDistance);
	Mesh->RegisterComponent();
	AddInstanceComponent(Mesh);
	return Mesh;
}

void ATrotter::Fill(UProceduralMeshComponent* Mesh, const TArray<PersonKit::FSection>& Sections)
{
	Mesh->ClearAllMeshSections();
	for (int32 i = 0; i < Sections.Num(); ++i)
	{
		const PersonKit::FSection& Section = Sections[i];
		Mesh->CreateMeshSection_LinearColor(i, Section.Vertices, Section.Triangles, Section.Normals,
			TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
		if (BaseMaterial)
		{
			UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			Paint->SetVectorParameterValue(TEXT("Color"), Section.Color);
			Mesh->SetMaterial(i, Paint);
		}
	}
}

void ATrotter::Dress(int32 Horse, int32 Number)
{
	using namespace HorseCartModel;
	const TrotRaceModel::FHorseInfo& Info = TrotRaceModel::Horse(Horse);
	const TrotterModel::FSilks Silk = TrotterModel::Silks(TrotRaceModel::StableOf(Horse));

	// The meshes are made once and filled again for each new runner.
	if (HorseParts.Num() == 0)
	{
		FHorse Shape;
		TrotterModel::BuildHorse(Shape, ECoat::Bay, true);
		HorseParts.SetNum(NumHorseParts);
		for (int32 p = 0; p < NumHorseParts; ++p)
		{
			if (!IsLower(p))
			{
				HorseParts[p] = MakeMesh(HorseRoot.Get(), Shape.Parts[p].Pivot);
			}
		}
		for (int32 p = 0; p < NumHorseParts; ++p)
		{
			if (IsLower(p))
			{
				const int32 Upper = UpperOf(p);
				HorseParts[p] = MakeMesh(HorseParts[Upper].Get(), Shape.Parts[p].Pivot - Shape.Parts[Upper].Pivot);
			}
		}
		TrotterModel::FSulky Sulky;
		TrotterModel::BuildSulky(Sulky);
		for (int32 p = 0; p < TrotterModel::NumSulkyParts; ++p)
		{
			SulkyParts.Add(MakeMesh(Rig.Get(), Sulky.Parts[p].Pivot));
			Fill(SulkyParts.Last(), Sulky.Parts[p].Sections);
		}
		Harness = MakeMesh(HorseRoot.Get(), FVector::ZeroVector);
		Driver = MakeMesh(Rig.Get(), FVector::ZeroVector);
		for (const double Side : { -1.0, 1.0 })
		{
			UTextRenderComponent* Text = NewObject<UTextRenderComponent>(this);
			Text->SetupAttachment(HorseRoot.Get());
			Text->SetRelativeLocationAndRotation(TrotterModel::NumberAt(Side) + FVector(0.0, 1.2 * Side, 0.0), FRotator(0.0, Side > 0.0 ? 90.0 : -90.0, 0.0));
			Text->SetHorizontalAlignment(EHTA_Center);
			Text->SetVerticalAlignment(EVRTA_TextCenter);
			Text->SetWorldSize(TrotterLook::NumberSize);
			Text->SetTextRenderColor(FColor(20, 18, 16));
			Text->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Text->bVisibleInRayTracing = false;
			Text->SetCachedMaxDrawDistance(TrotterLook::DrawDistance * 0.4f);
			Text->RegisterComponent();
			AddInstanceComponent(Text);
			Numbers.Add(Text);
		}
	}

	FHorse Shape;
	TrotterModel::BuildHorse(Shape, static_cast<ECoat>(Info.Coat), Horse % 3 != 1);
	for (int32 p = 0; p < NumHorseParts; ++p)
	{
		Fill(HorseParts[p], Shape.Parts[p].Sections);
	}
	PersonKit::FPiece Gear;
	TrotterModel::BuildHarness(Gear, Silk);
	Fill(Harness, Gear.Sections);
	TArray<PersonKit::FSection> Seated;
	TrotterModel::BuildDriver(Silk, static_cast<uint32>(Horse * 7 + 3), Seated);
	PersonKit::FPiece Whip;
	TrotterModel::BuildWhipAndReins(Whip);
	Seated.Append(Whip.Sections);
	Fill(Driver, Seated);
	for (UTextRenderComponent* Text : Numbers)
	{
		Text->SetText(FText::AsNumber(Number));
	}
}

void ATrotter::SetShown(bool bInShown)
{
	if (bShown == bInShown)
	{
		return;
	}
	bShown = bInShown;
	SetActorHiddenInGame(!bShown);
	if (bShown)
	{
		Sound->Start();
	}
	else
	{
		Sound->Stop();
	}
}

void ATrotter::Place(const FVector& At, float Yaw, float Speed, bool bBreaking, float DeltaSeconds)
{
	SetActorLocationAndRotation(At, FRotator(0.f, Yaw, 0.f));
	if (bShown)
	{
		Animate(Speed, bBreaking, DeltaSeconds);
	}
}

void ATrotter::Animate(float Speed, bool bBreaking, float DeltaSeconds)
{
	using namespace HorseCartModel;
	if (HorseParts.Num() == 0)
	{
		return;
	}
	const EGait Gait = Speed < 5.f ? EGait::Stand : Speed < TrotterLook::WalkBelow ? EGait::Walk : bBreaking ? EGait::Canter : EGait::Trot;
	const float StrideLength = Gait == EGait::Walk ? TrotterLook::WalkStride : Gait == EGait::Canter ? TrotterLook::GallopStride : TrotterLook::TrotStride;
	Stride += Speed / StrideLength * DeltaSeconds;
	Stride -= FMath::FloorToFloat(Stride);
	Idle += DeltaSeconds;

	const FHorsePose P = Pose(Gait, Stride);
	HorseRoot->SetRelativeLocationAndRotation(FVector(TrotterModel::HorseAt, 0.0, P.Lift), FRotator(P.Pitch, 0.f, 0.f));
	const bool bStanding = Gait == EGait::Stand;
	const float Graze = bStanding ? 3.f + 3.f * FMath::Sin(Idle * 0.5f) : 0.f;
	HorseParts[Neck]->SetRelativeRotation(FRotator(P.NeckPitch - Graze, 0.f, 0.f));
	const float Swish = (bStanding ? 9.f : 4.f) * FMath::Sin(Idle * (bStanding ? 1.3f : 2.2f)) * FMath::Sin(Idle * 0.31f);
	HorseParts[Tail]->SetRelativeRotation(FRotator(P.TailPitch, 0.f, Swish));
	for (int32 l = 0; l < 4; ++l)
	{
		HorseParts[UpperFrontLeft + l]->SetRelativeRotation(FRotator(P.Upper[l], 0.f, 0.f));
		HorseParts[LowerFrontLeft + l]->SetRelativeRotation(FRotator(P.Lower[l], 0.f, 0.f));
		if (!bStanding && P.Planted[l] && !WasPlanted[l])
		{
			Sound->Clop(Gait == EGait::Walk ? 0.4f : 0.65f);
		}
		WasPlanted[l] = P.Planted[l];
	}
	Sound->SetRoll(FMath::Clamp(Speed / 1500.f, 0.f, 1.f) * 0.15f);

	// The sulky's wheels roll.
	const float Lap = static_cast<float>(2.0 * PI * TrotterModel::WheelRadius);
	WheelTurn = FMath::Fmod(WheelTurn + Speed * DeltaSeconds, Lap);
	const float Spin = -FMath::RadiansToDegrees(WheelTurn / static_cast<float>(TrotterModel::WheelRadius));
	SulkyParts[TrotterModel::WheelLeft]->SetRelativeRotation(FRotator(Spin, 0.f, 0.f));
	SulkyParts[TrotterModel::WheelRight]->SetRelativeRotation(FRotator(Spin, 0.f, 0.f));
}
