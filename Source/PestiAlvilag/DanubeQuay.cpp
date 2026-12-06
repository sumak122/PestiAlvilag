// Fill out your copyright notice in the Description page of Project Settings.

#include "DanubeQuay.h"

#include "QuayModel.h"
#include "ShapeSet.h"
#include "Components/SceneComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace DanubeQuayData
{
	const TCHAR* const MapFile = TEXT("Data/OsmGraybox/blaha_test_area.json");
	// The quay is long and seen from far across the water.
	constexpr float ThingsDrawDistance = 60000.f;

	TArray<FVector2D> ReadLine(const FJsonObject& Lines, const TCHAR* Name)
	{
		TArray<FVector2D> Points;
		const TArray<TSharedPtr<FJsonValue>>* Flat = nullptr;
		if (Lines.TryGetArrayField(Name, Flat))
		{
			for (int32 i = 0; i + 1 < Flat->Num(); i += 2)
			{
				Points.Add(FVector2D((*Flat)[i]->AsNumber(), (*Flat)[i + 1]->AsNumber()));
			}
		}
		return Points;
	}
}

ADanubeQuay::ADanubeQuay()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ADanubeQuay::BeginPlay()
{
	Super::BeginPlay();

	FString Text;
	if (!FFileHelper::LoadFileToString(Text, *FPaths::Combine(FPaths::ProjectDir(), DanubeQuayData::MapFile)))
	{
		return;
	}
	TSharedPtr<FJsonObject> Root;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		return;
	}
	const TSharedPtr<FJsonObject>* Lines = nullptr;
	if (!Root->TryGetObjectField(TEXT("quay_lines"), Lines) || !Lines || !Lines->IsValid())
	{
		return;
	}
	const TArray<FVector2D> WallLine = DanubeQuayData::ReadLine(**Lines, TEXT("wall"));
	const TArray<FVector2D> WaterLine = DanubeQuayData::ReadLine(**Lines, TEXT("water"));
	TArray<double> Ramps;
	const TArray<TSharedPtr<FJsonValue>>* RampValues = nullptr;
	if ((*Lines)->TryGetArrayField(TEXT("ramps"), RampValues))
	{
		for (const TSharedPtr<FJsonValue>& Value : *RampValues)
		{
			Ramps.Add(Value->AsNumber());
		}
	}
	if (WallLine.Num() < 2)
	{
		return;
	}

	Things = GetWorld()->SpawnActor<AShapeSet>(AShapeSet::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (Things)
	{
		Things->SetDrawDistance(DanubeQuayData::ThingsDrawDistance);
		Things->AddShapes(QuayModel::Build(WallLine, WaterLine, Ramps));
	}
}
