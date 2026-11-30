// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "FaceArt.h"

class UMaterialInstanceDynamic;

/**
 * Turns FaceArt's painted faces into textures and a material for the head
 * skin (PersonKit's FSection::bFace): the skin colour with the picture over
 * it. People with the same look share one picture while any of them is
 * about. Like GroundSurfaces, the material is put together in code, which
 * only works in the editor; elsewhere Available is false and people keep
 * their face made of small shapes.
 */
namespace FaceTexture
{
	/** Whether painted faces can be shown here. */
	bool Available();

	/** A material for a painted face of this look on skin of this colour (nullptr if not Available). */
	UMaterialInstanceDynamic* Make(const FaceArt::FFaceLook& Look, const FLinearColor& Skin, UObject* Outer);
}
