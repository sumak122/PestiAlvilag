// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PersonKit.h"
#include "Trotter.generated.h"

class UHorseSound;
class UMaterialInterface;
class UProceduralMeshComponent;
class USceneComponent;
class UTextRenderComponent;

/**
 * One runner at the trotting track: a horse (TrotterModel::BuildHorse) in
 * a light sulky with its driver in his stable's silks and its race number
 * on both flanks (TrotterModel). Only looks: ATrotRaces moves it round the
 * oval every frame with Place, and the horse trots, or gallops while it
 * breaks. No collision. The actor's origin is on the ground under the
 * sulky's axle, +X the way it goes.
 */
UCLASS()
class PESTIALVILAG_API ATrotter : public AActor
{
	GENERATED_BODY()

public:
	ATrotter();

	/** Dresses it as Horse (TrotRaceModel) wearing Number. */
	void Dress(int32 Horse, int32 Number);
	/** Puts it at At facing Yaw, going Speed (cm/s), galloping if bBreaking; walks the legs on. */
	void Place(const FVector& At, float Yaw, float Speed, bool bBreaking, float DeltaSeconds);
	void SetShown(bool bShown);
	bool IsShown() const { return bShown; }

private:
	UProceduralMeshComponent* MakeMesh(USceneComponent* Parent, const FVector& At);
	void Fill(UProceduralMeshComponent* Mesh, const TArray<PersonKit::FSection>& Sections);
	void Animate(float Speed, bool bBreaking, float DeltaSeconds);

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(VisibleAnywhere, Category = "Trotter")
	TObjectPtr<USceneComponent> Rig;

	UPROPERTY(VisibleAnywhere, Category = "Trotter")
	TObjectPtr<USceneComponent> HorseRoot;

	UPROPERTY(VisibleAnywhere, Category = "Trotter")
	TObjectPtr<UHorseSound> Sound;

	/** HorseCartModel::EHorsePart order; the lower legs hang from the upper ones. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> HorseParts;

	/** TrotterModel::ESulkyPart order. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UProceduralMeshComponent>> SulkyParts;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Harness;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Driver;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextRenderComponent>> Numbers;

	float Stride = 0.f;
	float WheelTurn = 0.f;
	float Idle = 0.f;
	bool WasPlanted[4] = { true, true, true, true };
	bool bShown = true;
};
