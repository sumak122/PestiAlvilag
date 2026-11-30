// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrotRaceModel.h"
#include "TrotRaces.generated.h"

class APestiPerson;
class APlayerController;
class AStoryPerson;
class ATrotter;
class SWidget;

/**
 * Race days at the Kerepesi út trotting track (TrotRaceModel): five races
 * every afternoon, 13:00 to 19:00, each with six trotters (ATrotter) that
 * really go round the oval in front of the stand.
 *
 * At the totalizatőr hut's hatches E pays out winning tickets and opens the
 * race card for the next race: W/S picks a horse, A/D the stake, Space
 * switches between winner and first two, E bets, Q leaves. The odds are
 * the public's, worked out from what they know (last places, traits); the
 * weather (mud), the stable lad Jancsi's tip (E by him, 50 fillér, mostly
 * right) and knowing the horses give the player his edge. A board in the
 * corner of the screen shows the field while a race is on near the track;
 * a few people watch from the stand.
 *
 * Spawned by the game mode at the track's middle (TrotTrackModel::Middle),
 * like ATrotTrack; its frame is the track's.
 */
UCLASS()
class PESTIALVILAG_API ATrotRaces : public AActor
{
	GENERATED_BODY()

public:
	ATrotRaces();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	enum class EPhase : uint8 { Waiting, Running };

	/** One bet. */
	struct FTicket
	{
		int32 Day = 0;
		int32 Race = 0;
		/** Index in the field (the number on the cloth less one). */
		int32 Runner = 0;
		bool bPlace = false;
		int32 Stake = 0;
		float Odds = 1.f;
		/** 0 waiting, 1 won (not paid yet), 2 lost, 3 paid. */
		int32 State = 0;
	};

	FVector ToCity(const FVector2D& Local, double Up = 0.0) const;
	/** The next race of the day: its runners, the public's ratings and odds; the horses' form for today is drawn now. */
	void Prepare();
	void GoOff();
	void Finish();
	void TickClock();
	void TickTrotters(float DeltaSeconds, bool bNear);
	void TickWindow(APestiPerson* Player, APlayerController* PC);
	void TickLad(APestiPerson* Player, APlayerController* PC);
	void TickCrowd(bool bNear);
	/** Pays winning tickets out at the hatch; true if there was anything. */
	bool PayOut();
	int32 Unpaid() const;
	FString TipFor();

	// The race card.
	void OpenCard();
	void CloseCard();
	void PlaceBet();
	TSharedRef<SWidget> BuildCardWidget();
	// The board in the corner while a race is on.
	TSharedRef<SWidget> BuildBoardWidget();
	void ShowBoard(bool bShow);
	FText BoardTitle() const;
	FText BoardName(int32 Line) const;
	FText BoardRight(int32 Line) const;
	FLinearColor BoardColor(int32 Line) const;
	/** Runners in running order (or as they finished). */
	void Order(TArray<int32>& Out) const;
	/** The race the board shows: the one running, or the last one's result. */
	const TrotRaceModel::FRace& Shown() const { return Phase == EPhase::Running ? Race : Result; }
	bool IsMine(int32 Runner) const;

	bool IsBettable() const { return Phase == EPhase::Waiting && Horses.Num() == TrotRaceModel::Runners; }
	float Odds(int32 Runner, bool bPlace) const;
	int32 Stake() const;
	FString RunnerTags(int32 Runner) const;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ATrotter>> Trotters;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AStoryPerson>> Crowd;

	/** Jancsi, the stable lad. */
	UPROPERTY(Transient)
	TObjectPtr<AStoryPerson> Lad;

	FRandomStream Random;
	/** Days counted since play began (the clock going past midnight), and the race of the day next or now on. */
	int32 Day = 0;
	int32 RaceIndex = 0;
	float LastHour = -1.f;
	bool bClockSet = false;
	EPhase Phase = EPhase::Waiting;

	TArray<int32> Horses;
	TArray<bool> Back;
	TArray<float> Ratings;
	TArray<float> WinChance;
	TArray<float> PlaceChance;
	TrotRaceModel::FRace Race;
	/** Each horse's last three places, the latest first. */
	TArray<TArray<int32>> Form;
	TArray<FTicket> Tickets;
	/** The race (Day * 10 + race) Jancsi gave a tip for. */
	int32 TipKey = -1;
	FString TipText;

	/** The last race run, for the results on the board and its runners easing up past the post. */
	TrotRaceModel::FRace Result;
	TArray<int32> ResultHorses;
	int32 ResultDay = -1;
	int32 ResultRace = -1;
	/** World time it finished. */
	double FinishedAt = -1000.0;

	TSharedPtr<SWidget> CardWidget;
	TSharedPtr<SWidget> BoardWidget;
	int32 Selected = 0;
	int32 StakeIndex = 2;
	bool bPlaceBet = false;
	bool bCrowdUp = false;
	/** Which race (Day * 100 + race) the runners are dressed for. */
	int32 DressedFor = -1;
};
