// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Mission.h"
#include "MissionDzsokiVerseny.generated.h"

class ABandPlayer;
class APestiCar;
class ARaceRival;
class AStoryPerson;

/**
 * Dzsoki's third side mission, "A zenekarverseny" (The band contest), in
 * the evening. Tonight Dzsoki's band plays against Gyuszi's at the Rózsa
 * kávéház, and the cimbalom is tied on the roof of a borrowed van
 * (MusicBarModel::CimbalomOnRoof). The player drives it there with Dzsoki
 * in the back: every knock hurts the cimbalom, and when it is ruined the
 * mission is lost. A quarter of the way a black car (ARaceRival on the same
 * streets) comes after them and rams the van a few times. At the Rózsa the
 * van is left at the door; inside, Dzsoki's band stands beside Gyuszi's,
 * and talking to Dzsoki by the stage: a draw, and the boy can play. The
 * mission is passed once the player walks out again.
 *
 * A side story (bSideStory): AMusicBars starts it after "Az udvarló".
 */
UCLASS()
class PESTIALVILAG_API AMissionDzsokiVerseny : public AMission
{
	GENERATED_BODY()

public:
	AMissionDzsokiVerseny();

	/** The name the save game remembers it by. */
	static constexpr const TCHAR* Id = TEXT("DzsokiVerseny");

protected:
	virtual void SetUpMission() override;
	virtual void OnStepStarted(int32 Step) override;
	virtual void OnStepDone(int32 Step) override;
	virtual void TickStep(int32 Step, float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool GetRetrySpot(FVector& OutAt, double& OutYaw) const override;
	virtual void OnFailed() override;

private:
	void SpawnVan(const FVector& At, double Yaw);
	/** How far along the way to the Rózsa a point is (cm), from the nearest piece of the way. */
	double AlongWay(const FVector& At) const;
	/** The drive: knocks, the black car, leaving the van, getting there. */
	void TickDrive();
	void TickRival(double PlayerAlong);
	void Hurt(int32 Amount);
	/** Dzsoki's band beside Gyuszi's in the coffee house. */
	void SpawnCafeBand();

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Dzsoki;
	UPROPERTY(Transient)
	TObjectPtr<APestiCar> Van;
	UPROPERTY(Transient)
	TObjectPtr<ARaceRival> Rival;
	UPROPERTY(Transient)
	TObjectPtr<ABandPlayer> CafeDzsoki;

	FVector GiverAt = FVector::ZeroVector;
	double GiverYaw = 0.0;
	FVector CafeDoor = FVector::ZeroVector;

	/** The way from the tavern to the Rózsa (road points) and its lengths so far. */
	TArray<FVector> Way;
	TArray<double> WayAlong;

	/** How whole the cimbalom still is (100 to 0). */
	int32 Whole = 100;
	int32 BumpsSeen = 0;
	int32 Rams = 0;
	double LastRamAt = -100.0;
	double LastMoanAt = -100.0;
	int32 Moans = 0;
	double LeftVanAt = -100.0;
	bool bRivalGone = false;
};
