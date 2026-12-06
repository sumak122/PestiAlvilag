// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Mission.h"
#include "MissionDzsokiLakodalom.generated.h"

class ABandPlayer;
class APestiPerson;
class ARuffian;
class AShapeSet;
class AStoryPerson;
class UBandSound;

/**
 * Dzsoki's last side mission, "A lakodalom" (The wedding), in the evening.
 * Dzsoki knows now who the man with the gold tooth is: Sárközi Lajos, the
 * third bandleader, who set him and Gyuszi against each other to get the
 * Rózsa for himself. The player finds him with two toughs in a courtyard
 * off Rákóczi tér (ARuffian Kind Sarkozi), beats them, and Sárközi owns up.
 * Dzsoki makes peace: Rózsi and Gyuszi marry that night in a courtyard on
 * Népszínház utca (MusicBarModel::BuildWedding), both bands playing together
 * (WeddingSpots), the bride in white with a veil and flowers, guests at the
 * tables. Talking to the bride ends it; the mission is passed once the
 * player leaves the party.
 *
 * A side story (bSideStory): AMusicBars starts it after "A zenekarverseny".
 */
UCLASS()
class PESTIALVILAG_API AMissionDzsokiLakodalom : public AMission
{
	GENERATED_BODY()

public:
	AMissionDzsokiLakodalom();

	virtual void Tick(float DeltaSeconds) override;

	/** The name the save game remembers it by. */
	static constexpr const TCHAR* Id = TEXT("DzsokiLakodalom");

protected:
	virtual void SetUpMission() override;
	virtual void OnStepStarted(int32 Step) override;
	virtual void OnStepDone(int32 Step) override;
	virtual void TickStep(int32 Step, float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool GetRetrySpot(FVector& OutAt, double& OutYaw) const override;
	virtual void OnFailed() override;

private:
	APestiPerson* PlayerOnFoot() const;
	void SpawnSarkozi();
	void TickFight();
	/** The feast, both bands, the bride and the guests. */
	void SpawnWedding();
	/** A point in the party's frame, in the city, on its ground. */
	FVector PartyPoint(const FVector& Local) const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Dzsoki;
	UPROPERTY(Transient)
	TObjectPtr<ARuffian> Sarkozi;
	UPROPERTY(Transient)
	TArray<TObjectPtr<ARuffian>> Toughs;
	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Bride;
	UPROPERTY(Transient)
	TObjectPtr<UBandSound> Music;

	FVector GiverAt = FVector::ZeroVector;
	double GiverYaw = 0.0;
	FVector PartyAt = FVector::ZeroVector;

	bool bFightOn = false;
	bool bDzsokiLeft = false;
	double WonAt = -1.0;
};
