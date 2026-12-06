// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Mission.h"
#include "MissionMedve.generated.h"

class ABoxingYard;
class ARuffian;
class AStoryPerson;

/**
 * The car show chain, mission 4, "A medve" (The bear): the night theft needs
 * a row in the lane by the Tattersall to draw the watchman out, and Bandi's
 * lads are the ones for it. Bandi will lend them if the player beats the
 * Kőbányai Medve, a Kőbánya club's big man who has come to his grund
 * (ABoxingYard, Kis Fuvaros utca) to show him up. One bout in Bandi's ring
 * (ARuffian Kind BoxMedve): won, Bandi promises his lads; called off (the
 * player is beaten down) or walked out of, the mission fails. While it runs
 * the yard's own ring and lessons wait (ABoxingYard::SetLentOut).
 */
UCLASS()
class PESTIALVILAG_API AMissionMedve : public AMission
{
	GENERATED_BODY()

public:
	AMissionMedve();

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetUpMission() override;
	virtual void OnStepStarted(int32 Step) override;
	virtual void OnStepDone(int32 Step) override;
	virtual void TickStep(int32 Step, float DeltaSeconds) override;
	virtual bool GetRetrySpot(FVector& OutAt, double& OutYaw) const override;
	virtual void OnFailed() override;

private:
	/** A line someone says a few seconds from now. */
	struct FLater
	{
		double At;
		FString Who;
		FString Hu;
		FString En;
	};

	void SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn);
	ABoxingYard* FindYard() const;
	/** The Medve waits by the far corner of the ring till the player steps in. */
	void PutMedveInRing();
	/** Both to their marks, and the bout begins. */
	void StartBout();
	/** Won: true once he is down. Lost or walked out: the mission fails. */
	void TickBout();
	/** The fight is over one way or the other: fists down. */
	void StopBout();

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Laci;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Bandi;

	UPROPERTY(Transient)
	TObjectPtr<ARuffian> Medve;

	TArray<FLater> Lines;
	bool bFighting = false;
};
