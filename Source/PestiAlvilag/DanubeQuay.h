// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DanubeQuay.generated.h"

class AShapeSet;

/**
 * The Pest Danube quay's things over AOsmGraybox's ground and walls: the
 * parapet along the upper quay, the ramps down to the lower quay and the
 * bollards for the barges (QuayModel.h), laid along the map data's
 * "quay_lines". Spawned by the game mode; nothing is built when the map
 * has no river.
 */
UCLASS()
class PESTIALVILAG_API ADanubeQuay : public AActor
{
	GENERATED_BODY()

public:
	ADanubeQuay();

protected:
	virtual void BeginPlay() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<AShapeSet> Things;
};
