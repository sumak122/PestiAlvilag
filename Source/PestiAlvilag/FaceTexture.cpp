// Fill out your copyright notice in the Description page of Project Settings.

#include "FaceTexture.h"

#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TextureResource.h"
#include "UObject/Package.h"

#if WITH_EDITOR
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionLinearInterpolate.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"

namespace FaceTexture::Private
{
	TWeakObjectPtr<UMaterial> SharedMaterial;
	/** Pictures by look, while someone wears them. */
	TMap<uint32, TWeakObjectPtr<UTexture2D>> Pictures;
	/** Each painted face's look, to change its expression. */
	TMap<TWeakObjectPtr<UMaterialInstanceDynamic>, FaceArt::FFaceLook> Faces;

	/** A texture from FaceArt's R, G, B, A pixels, with its smaller copies for far away. */
	UTexture2D* MakePicture(const FaceArt::FFaceLook& Look)
	{
		const int32 Size = FaceArt::Size;
		TArray<uint8> Pixels;
		FaceArt::Paint(Look, Pixels);
		UTexture2D* Texture = UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8);
		if (!Texture)
		{
			return nullptr;
		}
		Texture->SRGB = true;
		Texture->LODGroup = TEXTUREGROUP_Character;
		Texture->AddressX = TA_Clamp;
		Texture->AddressY = TA_Clamp;
		Texture->NeverStream = true;

		// The texture wants blue, green, red, alpha.
		TArray<uint8> Level;
		Level.SetNumUninitialized(Size * Size * 4);
		for (int32 i = 0; i < Size * Size; ++i)
		{
			Level[i * 4 + 0] = Pixels[i * 4 + 2];
			Level[i * 4 + 1] = Pixels[i * 4 + 1];
			Level[i * 4 + 2] = Pixels[i * 4 + 0];
			Level[i * 4 + 3] = Pixels[i * 4 + 3];
		}

		FTexturePlatformData* Data = Texture->GetPlatformData();
		int32 LevelSize = Size;
		for (int32 MipIndex = 0;; ++MipIndex)
		{
			FTexture2DMipMap* Mip = nullptr;
			if (MipIndex == 0)
			{
				Mip = &Data->Mips[0];
			}
			else
			{
				Mip = new FTexture2DMipMap(LevelSize, LevelSize, 1);
				Data->Mips.Add(Mip);
			}
			Mip->BulkData.Lock(LOCK_READ_WRITE);
			void* Dest = Mip->BulkData.Realloc(Level.Num());
			FMemory::Memcpy(Dest, Level.GetData(), Level.Num());
			Mip->BulkData.Unlock();

			if (LevelSize == 1)
			{
				break;
			}
			// Each pixel of the next one is the average of four.
			const int32 Half = LevelSize / 2;
			TArray<uint8> Smaller;
			Smaller.SetNumUninitialized(Half * Half * 4);
			for (int32 Py = 0; Py < Half; ++Py)
			{
				for (int32 Px = 0; Px < Half; ++Px)
				{
					for (int32 c = 0; c < 4; ++c)
					{
						const int32 Sum = Level[((2 * Py) * LevelSize + 2 * Px) * 4 + c] + Level[((2 * Py) * LevelSize + 2 * Px + 1) * 4 + c]
							+ Level[((2 * Py + 1) * LevelSize + 2 * Px) * 4 + c] + Level[((2 * Py + 1) * LevelSize + 2 * Px + 1) * 4 + c];
						Smaller[(Py * Half + Px) * 4 + c] = static_cast<uint8>((Sum + 2) / 4);
					}
				}
			}
			Level = MoveTemp(Smaller);
			LevelSize = Half;
		}

		Texture->UpdateResource();
		return Texture;
	}

	/** The picture of a look: one already painted while someone wears it, or a new one. */
	UTexture2D* PictureOf(const FaceArt::FFaceLook& Look)
	{
		const uint32 Key = Look.Key();
		if (const TWeakObjectPtr<UTexture2D>* Known = Pictures.Find(Key))
		{
			if (UTexture2D* Found = Known->Get())
			{
				return Found;
			}
		}
		UTexture2D* Picture = MakePicture(Look);
		if (!Picture)
		{
			return nullptr;
		}
		Pictures.Add(Key, Picture);
		// Forget pictures nobody wears any more now and then.
		if (Pictures.Num() > 256)
		{
			for (auto It = Pictures.CreateIterator(); It; ++It)
			{
				if (!It.Value().IsValid())
				{
					It.RemoveCurrent();
				}
			}
		}
		return Picture;
	}

	template <typename TExpression>
	TExpression* AddExpression(UMaterial* Material)
	{
		TExpression* Expression = NewObject<TExpression>(Material);
		Expression->Material = Material;
		Material->GetExpressionCollection().AddExpression(Expression);
		return Expression;
	}

	/** The skin colour (Color) with the picture (Face) over it by the picture's alpha. */
	UMaterial* MakeMaterial(UTexture2D* DefaultPicture)
	{
		UMaterial* Material = NewObject<UMaterial>(GetTransientPackage(), NAME_None, RF_Transient);

		auto* Picture = AddExpression<UMaterialExpressionTextureSampleParameter2D>(Material);
		Picture->ParameterName = TEXT("Face");
		Picture->Texture = DefaultPicture;
		Picture->SamplerType = SAMPLERTYPE_Color;
		Picture->UpdateParameterGuid(true, false);

		auto* SkinColor = AddExpression<UMaterialExpressionVectorParameter>(Material);
		SkinColor->ParameterName = TEXT("Color");
		SkinColor->DefaultValue = FLinearColor(0.72f, 0.50f, 0.38f);
		SkinColor->UpdateParameterGuid(true, false);

		auto* Painted = AddExpression<UMaterialExpressionLinearInterpolate>(Material);
		Painted->A.Connect(0, SkinColor);
		Painted->B.Connect(0, Picture);
		Painted->Alpha.Connect(4, Picture);

		auto* Rough = AddExpression<UMaterialExpressionConstant>(Material);
		Rough->R = 0.6f;

		UMaterialEditorOnlyData* Inputs = Material->GetEditorOnlyData();
		Inputs->BaseColor.Connect(0, Painted);
		Inputs->Roughness.Connect(0, Rough);

		Material->PreEditChange(nullptr);
		Material->PostEditChange();
		Material->AddToRoot();
		return Material;
	}
}
#endif

bool FaceTexture::Available()
{
#if WITH_EDITOR
	return true;
#else
	return false;
#endif
}

bool FaceTexture::SetExpression(UMaterialInstanceDynamic* Face, int32 Mouth, bool bEyesShut)
{
#if WITH_EDITOR
	using namespace FaceTexture::Private;

	const FaceArt::FFaceLook* Known = Face ? Faces.Find(Face) : nullptr;
	if (!Known)
	{
		return false;
	}
	FaceArt::FFaceLook Look = *Known;
	Look.Mouth = Mouth;
	Look.bEyesShut = bEyesShut;
	if (UTexture2D* Picture = PictureOf(Look))
	{
		Face->SetTextureParameterValue(TEXT("Face"), Picture);
		return true;
	}
	return false;
#else
	return false;
#endif
}

UMaterialInstanceDynamic* FaceTexture::Make(const FaceArt::FFaceLook& Look, const FLinearColor& Skin, UObject* Outer)
{
#if WITH_EDITOR
	using namespace FaceTexture::Private;

	UTexture2D* Picture = PictureOf(Look);
	if (!Picture)
	{
		return nullptr;
	}
	if (!SharedMaterial.IsValid())
	{
		SharedMaterial = MakeMaterial(Picture);
	}
	UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(SharedMaterial.Get(), Outer);
	Paint->SetTextureParameterValue(TEXT("Face"), Picture);
	Paint->SetVectorParameterValue(TEXT("Color"), Skin);
	// Forget faces that are gone now and then.
	if (Faces.Num() > 512)
	{
		for (auto It = Faces.CreateIterator(); It; ++It)
		{
			if (!It.Key().IsValid())
			{
				It.RemoveCurrent();
			}
		}
	}
	FaceArt::FFaceLook Resting = Look;
	Resting.Mouth = 0;
	Resting.bEyesShut = false;
	Faces.Add(Paint, Resting);
	return Paint;
#else
	return nullptr;
#endif
}
