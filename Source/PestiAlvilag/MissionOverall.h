// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Mission.h"
#include "MissionOverall.generated.h"

class AStoryPerson;
class ATargetPoint;
class UCrashSound;

/**
 * The car show chain, mission 3, "Az overall" (The overalls): the night
 * watchman lets Gáspár the show mechanic in at any hour, so Laci wants his
 * overalls, with the hall pass clipped to them. By day they hang on a hook
 * by Gáspár's bench at the back of the Tattersall (CarShowModel::BuildWorkshop),
 * and Gáspár works right beside them. Pityu, a newsboy outside, sets off a
 * firecracker at the glass doors for fifty fillér once the player is in
 * place at the back; Gáspár and Mr. Weisz go to look, and E at the hook
 * takes the overalls. Caught at it by Gáspár, the mission fails; if they
 * come back before he has them, Pityu can be paid again. Then to Laci.
 */
UCLASS()
class PESTIALVILAG_API AMissionOverall : public AMission
{
	GENERATED_BODY()

public:
	AMissionOverall();

protected:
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

	/** Where the distraction is: waiting for the player at the back, Pityu running to the doors, the staff gone to look, or back again. */
	enum class EPhase : uint8 { Waiting, Running, Away, Back };

	/** Someone walking along a few points of the hall's frame, one gold-less marker ahead of him. */
	struct FRoute
	{
		TArray<FVector> Points;
		int32 Next = 0;
		double ArrivedAt = -1.0;
	};

	void SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn);
	/** A short note under the goal. */
	void Hint(const FString& Text) const;
	/** "The show is shut" every so often, while it is. */
	void HintShut();
	/** Pityu, the newsboy, at his spot on the pavement. */
	void PutKidOnPavement();
	/** E by Pityu: fifty fillér, if the player has it; true when paid. */
	bool PayKid();
	/** Slot 0 Pityu, 1 Gáspár, 2 Mr. Weisz: walk him along Points (the hall's frame). */
	void SendAlong(int32 Slot, AStoryPerson* Who, const TArray<FVector>& Points);
	void TickRoutes();
	bool HasArrived(int32 Slot) const;
	/** The firecracker by the doors: a bang, sparks and smoke. */
	void Bang();
	void TickDistraction();
	FVector Hall(const FVector& Local) const;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Laci;

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Kid;

	/** Who walks each route (0 Pityu, 1 Gáspár, 2 Weisz) and the marker each one follows. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPerson>> Walkers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ATargetPoint>> Marks;

	UPROPERTY(Transient)
	TObjectPtr<UCrashSound> Firecracker;

	TArray<FLater> Lines;
	TArray<FRoute> Routes;
	EPhase Phase = EPhase::Waiting;
	/** The staff are back and Pityu wants paying again. */
	bool bNeedPay = false;
	double LastShutHint = -100.0;
	double LastNote = -100.0;
};
