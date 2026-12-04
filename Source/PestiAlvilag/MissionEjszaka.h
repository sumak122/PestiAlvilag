// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Mission.h"
#include "MissionEjszaka.generated.h"

class APestiCar;
class ARuffian;
class AStoryPerson;
class ATargetPoint;
class UCrashSound;

/**
 * The car show chain, mission 5, "Az éjszakai kiállítás" (The night show):
 * in Gáspár's overalls with his pass (game mode SetInOveralls) the player
 * knocks at the Tattersall's side door at night; the old watchman takes him
 * for Gáspár and lets him in. He goes to the SSK as if to work on it, Bandi's
 * lads start a row in the lane, and the watchman goes out to them. Then the
 * SSK (a real APestiCar now, ATattersall::SetShowSsk hides the show one)
 * starts with the spare key from mission 2 and goes out through the glass
 * doors (ATattersall::SmashDoors, two stars). Lose the police, and leave it
 * in the player's garage on Bérkocsis utca, where AGarage keeps it.
 */
UCLASS()
class PESTIALVILAG_API AMissionEjszaka : public AMission
{
	GENERATED_BODY()

public:
	AMissionEjszaka();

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

	/** Where the watchman is: at his table, walking to the side door, or out in the lane. */
	enum class EWatch : uint8 { Sitting, ToDoor, Outside };

	void SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn);
	void Hint(const FString& Text) const;
	FVector Hall(const FVector& Local) const;
	/** The hall's frame turned into a yaw in the city. */
	double HallYaw(double LocalYaw) const;
	/** Between 9 at night and 4 in the morning. */
	bool IsNight() const;
	/** Gáspár's overalls on or off the player, wherever he is. */
	void WearOveralls(bool bOn);
	/** E at the side door: the watchman lets "Gáspár" in. */
	void LetIn();
	/** Bandi's lads in the lane, and the noise they make. */
	void StartRow();
	void TickRow();
	void TickWatchman();
	/** The real SSK on the turntable, the show one hidden. */
	void SpawnSsk();
	/** The SSK through the glass doors, if it comes at them fast enough. */
	void TickBreakOut();
	/** True and fails the mission when the player is caught or the SSK is wrecked. */
	bool TickCarTrouble();
	/** The garage's frame in the city. */
	FTransform GarageFrame() const;
	/** The crash sound, made the first time it is needed, put at At. */
	UCrashSound* SoundAt(const FVector& At);

	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Laci;

	UPROPERTY(Transient)
	TObjectPtr<APestiCar> Ssk;

	/** Bandi's lads, fighting each other in the lane (ARuffian Kind Hired). */
	UPROPERTY(Transient)
	TArray<TObjectPtr<ARuffian>> Lads;

	/** The spot the watchman walks to. */
	UPROPERTY(Transient)
	TObjectPtr<ATargetPoint> WatchMark;

	/** The row in the lane, and the glass going. */
	UPROPERTY(Transient)
	TObjectPtr<UCrashSound> Noise;

	TArray<FLater> Lines;
	EWatch Watch = EWatch::Sitting;
	/** When the lads start, once the player is at the SSK (s; negative while not set). */
	double RowAt = -1.0;
	bool bRow = false;
	double NextThump = 0.0;
	double NextShout = 0.0;
	int32 Shouts = 0;
	bool bSmashed = false;
	bool bChased = false;
	bool bWarnedWear = false;
	/** The SSK stays in the world after the mission (in the garage, or with the player who could not get out). */
	bool bKeepSsk = false;
	int32 ArrestsAtStart = 0;
	double LastNote = -100.0;
};
