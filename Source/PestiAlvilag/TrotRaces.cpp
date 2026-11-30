// Fill out your copyright notice in the Description page of Project Settings.

#include "TrotRaces.h"

#include "Brushes/SlateColorBrush.h"
#include "DayNight.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "PersonModel.h"
#include "PestiAlvilagGameModeBase.h"
#include "PestiHud.h"
#include "PestiPerson.h"
#include "StoryPerson.h"
#include "Styling/CoreStyle.h"
#include "Trotter.h"
#include "TrotTrackModel.h"
#include "Weather.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

namespace TrotPlace
{
	namespace TRM = TrotRaceModel;

	// The runners and the board show while the player is this close to the track's middle (cm).
	constexpr double NearTrack = 70000.0;
	// Further than this when the race goes off, it is run at once out of sight.
	constexpr double WatchRange = 90000.0;
	// The crowd stands on the stand while the player is this close.
	constexpr double CrowdRange = 40000.0;
	constexpr int32 CrowdSize = 16;
	// Reach of a hatch and of Jancsi (cm).
	constexpr double HatchReach = 200.0;
	constexpr double LadReach = 250.0;
	// The hatches' row (track frame): the middle of the first, the step between them, and where one stands (Y).
	constexpr double HutX = TrotTrackModel::StandLength * 0.5 + 1300.0;
	constexpr double HatchY = TrotTrackModel::StandFront - 500.0 + 600.0;
	constexpr int32 NumHatches = 5;
	// Jancsi in the stable yard, and which way he faces.
	const FVector2D LadAt(33400.0, -2200.0);
	constexpr double LadYaw = -90.0;
	constexpr int32 TipPrice = 50;
	/** Jancsi is right this often. */
	constexpr float TipHonest = 0.7f;
	// The stakes on the card (fillér).
	const int32 Stakes[] = { 20, 50, 100, 200, 500, 1000 };
	constexpr int32 NumStakes = UE_ARRAY_COUNT(Stakes);
	// After the last runner is past the post: the results stay on the board, the runners ease up, then go.
	constexpr double ResultSeconds = 45.0;
	constexpr double HideAfter = 30.0;
	// Simulation steps are at most this long (s).
	constexpr float MaxStep = 0.1f;
	// HUD note keys.
	constexpr int32 NoteKey = 63;
	constexpr float SaySeconds = 6.f;

	// Colours as the other menus.
	const FLinearColor Dim(0.f, 0.f, 0.f, 0.55f);
	const FLinearColor Panel(0.055f, 0.045f, 0.035f, 0.95f);
	const FLinearColor BoardPanel(0.02f, 0.015f, 0.01f, 0.85f);
	const FLinearColor RowShade(0.11f, 0.09f, 0.07f, 1.f);
	const FLinearColor Gold(0.86f, 0.64f, 0.24f, 1.f);
	const FLinearColor Cream(0.96f, 0.91f, 0.80f, 1.f);
	const FLinearColor Grey(0.62f, 0.58f, 0.50f, 1.f);
	const FLinearColor Ink(0.08f, 0.06f, 0.04f, 1.f);
	const FLinearColor Warn(0.85f, 0.35f, 0.22f, 1.f);

	const FSlateBrush* White()
	{
		static const FSlateColorBrush Brush(FLinearColor::White);
		return &Brush;
	}

	FString StakeText(int32 Filler)
	{
		if (Filler < 100)
		{
			return FString::Printf(TEXT("%d f"), Filler);
		}
		return FString::Printf(TEXT("%d P"), Filler / 100);
	}

	FString HourText(float Hour)
	{
		const int32 Minutes = FMath::RoundToInt(Hour * 60.f);
		return FString::Printf(TEXT("%d:%02d"), Minutes / 60, Minutes % 60);
	}

	const TCHAR* GoingHu(int32 Going)
	{
		return Going == 2 ? TEXT("s\u00e1ros") : Going == 1 ? TEXT("nyirkos") : TEXT("sz\u00e1raz");
	}
	const TCHAR* GoingEn(int32 Going)
	{
		return Going == 2 ? TEXT("muddy") : Going == 1 ? TEXT("damp") : TEXT("dry");
	}

	/** The stable lad: cap, waistcoat over shirt sleeves, boots. */
	PersonKit::FOutfit LadLook()
	{
		PersonKit::FOutfit O;
		O.Hat = PersonKit::EHat::FlatCap;
		O.HatColor = FLinearColor(0.18f, 0.15f, 0.12f);
		O.Top = PersonKit::ETop::Waistcoat;
		O.Coat = FLinearColor(0.20f, 0.16f, 0.11f);
		O.Shirt = FLinearColor(0.70f, 0.66f, 0.58f);
		O.Trousers = FLinearColor(0.24f, 0.20f, 0.15f);
		O.bBoots = true;
		O.bTie = false;
		O.Height = 168.f;
		return O;
	}
}

ATrotRaces::ATrotRaces()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

FVector ATrotRaces::ToCity(const FVector2D& Local, double Up) const
{
	return GetActorLocation() + FVector(Local.X, Local.Y, Up);
}

void ATrotRaces::BeginPlay()
{
	Super::BeginPlay();
	using namespace TrotPlace;
	Random.Initialize(FMath::Rand());

	// Each horse's last three places: a few races run before the player came.
	Form.SetNum(TRM::NumHorses);
	for (int32 Past = 0; Past < 8; ++Past)
	{
		TArray<int32> Field;
		TRM::PickRunners(-1 - Past, Past % TRM::RacesPerDay, Field);
		TArray<bool> NoBack;
		NoBack.Init(false, Field.Num());
		TRM::FRace Old;
		TRM::LineUp(Old, Field, NoBack, 0.f, Random);
		TRM::RunToEnd(Old, Random, 0.25f);
		for (const TRM::FRunner& R : Old.Field)
		{
			TArray<int32>& Places = Form[R.Horse];
			Places.Insert(R.Place, 0);
			if (Places.Num() > 3)
			{
				Places.SetNum(3);
			}
		}
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	for (int32 i = 0; i < TRM::Runners; ++i)
	{
		ATrotter* Runner = GetWorld()->SpawnActor<ATrotter>(ATrotter::StaticClass(), GetActorLocation(), FRotator::ZeroRotator, Params);
		if (Runner)
		{
			Runner->SetShown(false);
			Trotters.Add(Runner);
		}
	}

	Lad = GetWorld()->SpawnActor<AStoryPerson>(AStoryPerson::StaticClass(), ToCity(LadAt, PersonModel::MiddleHeight),
		FRotator(0.0, LadYaw, 0.0), Params);
	if (Lad)
	{
		Lad->SetOutfit(LadLook());
		Lad->SetInWorld(false);
	}
}

void ATrotRaces::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (GEngine && GEngine->GameViewport)
	{
		if (CardWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(CardWidget.ToSharedRef());
		}
		if (BoardWidget.IsValid())
		{
			GEngine->GameViewport->RemoveViewportWidgetContent(BoardWidget.ToSharedRef());
		}
	}
	CardWidget.Reset();
	BoardWidget.Reset();
	Super::EndPlay(EndPlayReason);
}

void ATrotRaces::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	using namespace TrotPlace;
	TickClock();

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APestiPerson* Player = PC ? Cast<APestiPerson>(PC->GetPawn()) : nullptr;
	const FVector Middle = GetActorLocation();
	const double FromTrack = PC && PC->GetPawn() ? FVector::Dist2D(PC->GetPawn()->GetActorLocation(), Middle) : 1e9;
	const bool bNear = FromTrack < NearTrack;

	// The race in running: stepped in short steps so the rules hold at any frame rate.
	if (Phase == EPhase::Running)
	{
		float Left = DeltaSeconds;
		while (Left > 0.f && !Race.IsOver())
		{
			const float Dt = FMath::Min(Left, MaxStep);
			TRM::Step(Race, Dt, Random);
			Left -= Dt;
		}
		if (Race.IsOver())
		{
			Finish();
		}
	}
	// The last race's runners ease up past the post and trot on along the rail a while.
	for (TRM::FRunner& R : Result.Field)
	{
		R.Speed = FMath::Max(0.f, R.Speed - 90.f * DeltaSeconds);
		R.Run += R.Speed * DeltaSeconds;
	}

	TickTrotters(DeltaSeconds, bNear);
	TickCrowd(FromTrack < CrowdRange);
	const bool bBoard = bNear && (Phase == EPhase::Running || GetWorld()->GetTimeSeconds() - FinishedAt < ResultSeconds);
	ShowBoard(bBoard);

	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		Hud->MarkPlace(ToCity(FVector2D(HutX, HatchY)), TEXT("\u00dc"));
	}
	if (!Player || !PC)
	{
		if (CardWidget.IsValid())
		{
			CloseCard();
		}
		return;
	}

	// The card is open: choose, bet or leave.
	if (CardWidget.IsValid())
	{
		if (!IsBettable())
		{
			CloseCard();
			APestiHUD::Show(this, NoteKey, 4.f, FColor::White, TEXT("Elindultak! A fogad\u00e1s lez\u00e1rult.  (They're off! Betting is closed.)"));
			return;
		}
		const int32 Count = Horses.Num();
		if (PC->WasInputKeyJustPressed(EKeys::W) || PC->WasInputKeyJustPressed(EKeys::Up) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))
		{
			Selected = (Selected + Count - 1) % Count;
		}
		if (PC->WasInputKeyJustPressed(EKeys::S) || PC->WasInputKeyJustPressed(EKeys::Down) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))
		{
			Selected = (Selected + 1) % Count;
		}
		if (PC->WasInputKeyJustPressed(EKeys::A) || PC->WasInputKeyJustPressed(EKeys::Left) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))
		{
			StakeIndex = FMath::Max(0, StakeIndex - 1);
		}
		if (PC->WasInputKeyJustPressed(EKeys::D) || PC->WasInputKeyJustPressed(EKeys::Right) || PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right))
		{
			StakeIndex = FMath::Min(NumStakes - 1, StakeIndex + 1);
		}
		if (PC->WasInputKeyJustPressed(EKeys::SpaceBar) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Top))
		{
			bPlaceBet = !bPlaceBet;
		}
		if (PC->WasInputKeyJustPressed(EKeys::E) || PC->WasInputKeyJustPressed(EKeys::Enter) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom))
		{
			PlaceBet();
		}
		if (PC->WasInputKeyJustPressed(EKeys::Q) || PC->WasInputKeyJustPressed(EKeys::Escape) || PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right))
		{
			CloseCard();
		}
		return;
	}

	TickWindow(Player, PC);
	TickLad(Player, PC);
}

void ATrotRaces::TickClock()
{
	using namespace TrotPlace;
	const ADayNight* Sky = ADayNight::Get(GetWorld());
	if (!Sky)
	{
		return;
	}
	const float Hour = Sky->GetHour();
	if (!bClockSet)
	{
		// Races already over by the time play begins are not run.
		bClockSet = true;
		RaceIndex = 0;
		while (RaceIndex < TRM::RacesPerDay && Hour > TRM::RaceHour(RaceIndex) + 0.25f)
		{
			++RaceIndex;
		}
	}
	else if (Hour + 12.f < LastHour)
	{
		// Past midnight: a new race day.
		++Day;
		RaceIndex = 0;
		if (Phase != EPhase::Running)
		{
			Horses.Reset();
		}
	}
	LastHour = Hour;

	if (Phase != EPhase::Waiting)
	{
		return;
	}
	// The clock was put on past a race nobody lined up for: it is gone.
	while (RaceIndex < TRM::RacesPerDay && Horses.Num() == 0 && Hour >= TRM::RaceHour(RaceIndex) + 1.f)
	{
		++RaceIndex;
	}
	if (RaceIndex >= TRM::RacesPerDay)
	{
		return;
	}
	// The card for the next race is up from when the windows open.
	if (Horses.Num() == 0 && Hour >= TRM::OpenHour && Hour < TRM::RaceHour(RaceIndex) + 1.f)
	{
		Prepare();
	}
	if (Horses.Num() == TRM::Runners && Hour >= TRM::RaceHour(RaceIndex))
	{
		GoOff();
	}
}

void ATrotRaces::Prepare()
{
	using namespace TrotPlace;
	TRM::PickRunners(Day, RaceIndex, Horses);
	Ratings.Reset();
	for (const int32 H : Horses)
	{
		Ratings.Add(TRM::PublicRating(H, Form[H]));
	}
	// The public's best two start further back.
	Back.Init(false, Horses.Num());
	for (int32 k = 0; k < TRM::HandicapCount; ++k)
	{
		int32 Best = -1;
		for (int32 i = 0; i < Horses.Num(); ++i)
		{
			if (!Back[i] && (Best < 0 || Ratings[i] > Ratings[Best]))
			{
				Best = i;
			}
		}
		Back[Best] = true;
	}
	const AWeather* Rain = AWeather::Get(GetWorld());
	TRM::LineUp(Race, Horses, Back, Rain ? Rain->GetWet() : 0.f, Random);
	TRM::PublicChances(Race, Ratings, static_cast<uint32>(Day * 10 + RaceIndex + 7), WinChance, PlaceChance);
	Selected = 0;
}

void ATrotRaces::GoOff()
{
	using namespace TrotPlace;
	// The going as it is now; today's form was drawn with the card.
	if (const AWeather* Rain = AWeather::Get(GetWorld()))
	{
		Race.Wet = Rain->GetWet();
	}
	Phase = EPhase::Running;
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
	const bool bWatching = Pawn && FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) < WatchRange;
	const ADayNight* Sky = ADayNight::Get(GetWorld());
	const bool bLate = Sky && Sky->GetHour() > TRM::RaceHour(RaceIndex) + 0.5f;
	if (!bWatching || bLate)
	{
		// Nobody to see it, or the clock jumped past it: run it at once.
		TRM::RunToEnd(Race, Random);
		Finish();
		FinishedAt = -1000.0;
		return;
	}
	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		Hud->Announce(FString::Printf(TEXT("%d. futam: elindultak!"), RaceIndex + 1), FString::Printf(TEXT("Race %d: they're off!"), RaceIndex + 1), 3.f);
	}
}

void ATrotRaces::Finish()
{
	using namespace TrotPlace;
	Phase = EPhase::Waiting;
	FinishedAt = GetWorld()->GetTimeSeconds();
	Result = Race;
	ResultHorses = Horses;
	ResultDay = Day;
	ResultRace = RaceIndex;

	// The places go into each horse's form.
	int32 Winner = 0;
	for (int32 i = 0; i < Race.Field.Num(); ++i)
	{
		const TRM::FRunner& R = Race.Field[i];
		TArray<int32>& Places = Form[R.Horse];
		Places.Insert(R.Place, 0);
		if (Places.Num() > 3)
		{
			Places.SetNum(3);
		}
		if (R.Place == 1)
		{
			Winner = i;
		}
	}

	// The tickets on this race.
	int32 Won = 0;
	bool bHadTicket = false;
	for (FTicket& T : Tickets)
	{
		if (T.Day != Day || T.Race != RaceIndex || T.State != 0)
		{
			continue;
		}
		bHadTicket = true;
		const int32 Place = Race.Field.IsValidIndex(T.Runner) ? Race.Field[T.Runner].Place : 99;
		const bool bWon = T.bPlace ? Place <= 2 : Place == 1;
		T.State = bWon ? 1 : 2;
		if (bWon)
		{
			Won += FMath::RoundToInt(T.Stake * T.Odds);
		}
	}
	const FString WinnerName = TRM::Horse(Race.Field[Winner].Horse).Name;
	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		const APlayerController* PC = GetWorld()->GetFirstPlayerController();
		const APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (Pawn && FVector::Dist2D(Pawn->GetActorLocation(), GetActorLocation()) < NearTrack)
		{
			Hud->Announce(FString::Printf(TEXT("Gy\u0151ztes: %d %s"), Winner + 1, *WinnerName), FString::Printf(TEXT("Winner: %d %s"), Winner + 1, *WinnerName), 4.f);
		}
		if (bHadTicket)
		{
			APestiHUD::Show(this, NoteKey, 8.f, FColor::White, Won > 0
				? FString::Printf(TEXT("Nyert\u00e9l %s-t! Vedd fel a p\u00e9nzt a totalizat\u0151rn\u00e1l.  (You won %s! Collect it at the betting windows.)"),
					*APestiAlvilagGameModeBase::FormatMoney(Won), *APestiAlvilagGameModeBase::FormatMoney(Won))
				: FString(TEXT("A szelv\u00e9nyed nem nyert.  (Your ticket lost.)")));
		}
	}
	// On to the next race's card.
	++RaceIndex;
	Horses.Reset();
}

void ATrotRaces::TickTrotters(float DeltaSeconds, bool bNear)
{
	using namespace TrotPlace;
	// The last race's runners until they have eased up, else the next race's from when they come out to the start.
	const bool bEasing = GetWorld()->GetTimeSeconds() - FinishedAt < HideAfter && Result.Field.Num() == TRM::Runners;
	const ADayNight* Sky = ADayNight::Get(GetWorld());
	const bool bOut = Horses.Num() == TRM::Runners && RaceIndex < TRM::RacesPerDay
		&& (Phase == EPhase::Running || (Sky && Sky->GetHour() >= TRM::RaceHour(RaceIndex) - TRM::ParadeHours));
	const TRM::FRace& Field = bEasing && Phase != EPhase::Running ? Result : Race;
	const TArray<int32>& Who = bEasing && Phase != EPhase::Running ? ResultHorses : Horses;
	const int32 Shirt = bEasing && Phase != EPhase::Running ? ResultDay * 100 + ResultRace : Day * 100 + RaceIndex;
	for (int32 i = 0; i < Trotters.Num(); ++i)
	{
		ATrotter* Runner = Trotters[i];
		if (!Runner)
		{
			continue;
		}
		const bool bShow = (bEasing || bOut) && bNear && Field.Field.IsValidIndex(i) && Who.IsValidIndex(i);
		if (bShow && (!Runner->IsShown() || DressedFor != Shirt))
		{
			Runner->Dress(Who[i], i + 1);
		}
		Runner->SetShown(bShow);
		if (!bShow)
		{
			continue;
		}
		const TRM::FRunner& R = Field.Field[i];
		double Yaw = 0.0;
		const FVector2D At = TRM::PointAt(R.Along(), TRM::LaneRadius(R.Lane), Yaw);
		Runner->Place(ToCity(At, 6.0), static_cast<float>(Yaw), R.Speed, R.IsBreaking() && R.Place == 0, DeltaSeconds);
	}
	DressedFor = Shirt;
}

void ATrotRaces::TickCrowd(bool bNear)
{
	using namespace TrotPlace;
	const ADayNight* Sky = ADayNight::Get(GetWorld());
	const float Hour = Sky ? Sky->GetHour() : 12.f;
	const bool bOpen = Hour >= TRM::OpenHour && Hour < TRM::CloseHour;
	const bool bWanted = bNear && bOpen;
	if (bWanted && !bCrowdUp && Crowd.Num() == 0)
	{
		// People on the stand's tiers, facing the track, and a few at the rail by the post.
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		FRandomStream Pick(1932);
		for (int32 i = 0; i < CrowdSize; ++i)
		{
			FVector2D Spot;
			double Floor = 0.0;
			if (i < CrowdSize - 4)
			{
				const int32 Tier = Pick.RandRange(1, TrotTrackModel::StandTiers - 1);
				Spot = FVector2D(Pick.FRandRange(-3600.f, 3600.f), TrotTrackModel::StandFront - (Tier + 0.5) * TrotTrackModel::TierDepth);
				Floor = (Tier + 1) * TrotTrackModel::TierRise;
			}
			else
			{
				Spot = FVector2D(Pick.FRandRange(-1500.f, 1500.f), -(TrotTrackModel::Outer + 160.0));
			}
			AStoryPerson* Watcher = GetWorld()->SpawnActor<AStoryPerson>(AStoryPerson::StaticClass(), ToCity(Spot, Floor + PersonModel::MiddleHeight),
				FRotator(0.0, 90.0, 0.0), Params);
			if (Watcher)
			{
				Watcher->SetOutfit(PersonModel::RandomOutfit(Pick, true));
				Crowd.Add(Watcher);
			}
		}
	}
	if (bWanted != bCrowdUp)
	{
		bCrowdUp = bWanted;
		for (AStoryPerson* Watcher : Crowd)
		{
			if (Watcher)
			{
				Watcher->SetInWorld(bWanted);
			}
		}
		if (Lad)
		{
			Lad->SetInWorld(bWanted);
		}
	}
	// They follow the leader round.
	if (bCrowdUp && Phase == EPhase::Running)
	{
		TArray<int32> Ranked;
		Order(Ranked);
		double Yaw = 0.0;
		const FVector Lead = ToCity(TRM::PointAt(Race.Field[Ranked[0]].Along(), TRM::MidRadius, Yaw));
		for (AStoryPerson* Watcher : Crowd)
		{
			if (Watcher)
			{
				Watcher->FaceTowards(Lead);
			}
		}
	}
}

void ATrotRaces::TickWindow(APestiPerson* Player, APlayerController* PC)
{
	using namespace TrotPlace;
	if (Player->IsRiding() || Player->IsHidden() || Player->IsCarrying() || Player->IsFighting())
	{
		return;
	}
	const FVector At = Player->GetActorLocation();
	bool bAtHatch = false;
	for (int32 i = 0; i < NumHatches; ++i)
	{
		if (FVector::Dist2D(At, ToCity(FVector2D(HutX - 600.0 + i * 300.0, HatchY))) < HatchReach)
		{
			bAtHatch = true;
			break;
		}
	}
	if (!bAtHatch)
	{
		return;
	}
	APestiHUD* Hud = APestiHUD::Get(this);
	const int32 Owed = Unpaid();
	if (Hud)
	{
		if (Owed > 0)
		{
			Hud->Prompt(TEXT("E"), TEXT("Kifizet\u00e9s"), TEXT("Collect winnings"), false);
		}
		else if (IsBettable())
		{
			Hud->Prompt(TEXT("E"), TEXT("Totalizat\u0151r: fogad\u00e1s"), TEXT("Betting windows: place a bet"), false);
		}
	}
	if (!PC->WasInputKeyJustPressed(EKeys::E))
	{
		return;
	}
	if (PayOut())
	{
		return;
	}
	if (IsBettable())
	{
		OpenCard();
		return;
	}
	const ADayNight* Sky = ADayNight::Get(GetWorld());
	const float Hour = Sky ? Sky->GetHour() : 12.f;
	const FString Line = Phase == EPhase::Running
		? FString(TEXT("Most nem lehet, fut a futam!  (Not now, the race is on!)"))
		: Hour < TRM::OpenHour
		? FString(TEXT("Z\u00e1rva. Az ablakok f\u00e9l egykor nyitnak, az els\u0151 futam egykor.  (Closed. The windows open at half past twelve, the first race is at one.)"))
		: FString(TEXT("M\u00e1ra v\u00e9ge a futamoknak. Holnap d\u00e9lut\u00e1n egyt\u0151l!  (No more races today. Tomorrow from one o'clock!)"));
	APestiHUD::Show(this, NoteKey, 5.f, FColor::White, Line);
}

int32 ATrotRaces::Unpaid() const
{
	int32 Owed = 0;
	for (const FTicket& T : Tickets)
	{
		if (T.State == 1)
		{
			Owed += FMath::RoundToInt(T.Stake * T.Odds);
		}
	}
	return Owed;
}

bool ATrotRaces::PayOut()
{
	const int32 Owed = Unpaid();
	if (Owed <= 0)
	{
		return false;
	}
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (!Game)
	{
		return false;
	}
	int32 Best = 0;
	for (FTicket& T : Tickets)
	{
		if (T.State == 1)
		{
			T.State = 3;
			Best = FMath::Max(Best, FMath::RoundToInt(T.Stake * T.Odds));
		}
	}
	Game->AddMoney(Owed);
	Game->NoteBet(0, Owed, Best);
	// Settled tickets are thrown away.
	Tickets.RemoveAll([](const FTicket& T) { return T.State >= 2; });
	APestiHUD::Show(this, TrotPlace::NoteKey, 6.f, FColor(255, 210, 60),
		FString::Printf(TEXT("Kifizetve: %s  (Paid out: %s)"), *APestiAlvilagGameModeBase::FormatMoney(Owed), *APestiAlvilagGameModeBase::FormatMoney(Owed)));
	return true;
}

void ATrotRaces::TickLad(APestiPerson* Player, APlayerController* PC)
{
	using namespace TrotPlace;
	if (!Lad || !bCrowdUp || !IsBettable() || Player->IsRiding() || Player->IsFighting())
	{
		return;
	}
	if (FVector::Dist2D(Player->GetActorLocation(), Lad->GetActorLocation()) > LadReach)
	{
		return;
	}
	Lad->FaceTowards(Player->GetActorLocation());
	APestiHUD* Hud = APestiHUD::Get(this);
	const int32 Key = Day * 10 + RaceIndex;
	if (Hud)
	{
		Hud->Prompt(TEXT("E"), Key == TipKey ? FString(TEXT("Jancsi tippje")) : FString::Printf(TEXT("Jancsi tippje (%d f)"), TipPrice),
			TEXT("The stable lad's tip"), false);
	}
	if (!PC->WasInputKeyJustPressed(EKeys::E) || !Hud)
	{
		return;
	}
	if (Key == TipKey)
	{
		Hud->Say(TEXT("Jancsi"), FString::Printf(TEXT("M\u00e1r mondtam: %s."), *TipText), TEXT("I told you already."), SaySeconds);
		return;
	}
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (!Game || Game->GetMoney() < TipPrice)
	{
		Hud->Say(TEXT("Jancsi"), TEXT("Ingyen nem megy, uram. \u00d6tven fill\u00e9r."), TEXT("Nothing's free, sir. Fifty fill\u00e9r."), SaySeconds);
		return;
	}
	Game->AddMoney(-TipPrice);
	TipKey = Key;
	TipText = TipFor();
	Hud->Say(TEXT("Jancsi"), FString::Printf(TEXT("Halkan, uram... %s. De t\u0151lem nem hallotta!"), *TipText),
		TEXT("Quietly, sir... that's my tip for the next race. But you didn't hear it from me!"), SaySeconds);
}

FString ATrotRaces::TipFor()
{
	using namespace TrotPlace;
	// He knows how the horses are today: the race run in his head with the truth.
	TArray<float> Wins;
	Wins.Init(0.f, Race.Field.Num());
	FRandomStream Head(Random.RandHelper(100000));
	for (int32 t = 0; t < 40; ++t)
	{
		TRM::FRace Guess = Race;
		if (const AWeather* Rain = AWeather::Get(GetWorld()))
		{
			Guess.Wet = Rain->GetWet();
		}
		TRM::RunToEnd(Guess, Head, 0.25f);
		for (int32 i = 0; i < Guess.Field.Num(); ++i)
		{
			Wins[i] += Guess.Field[i].Place == 1 ? 1.f : 0.f;
		}
	}
	int32 Pick = 0;
	for (int32 i = 1; i < Wins.Num(); ++i)
	{
		if (Wins[i] > Wins[Pick])
		{
			Pick = i;
		}
	}
	// Not always right: now and then he has it wrong.
	if (Random.FRand() > TipHonest)
	{
		Pick = (Pick + Random.RandRange(1, Race.Field.Num() - 1)) % Race.Field.Num();
	}
	// "az 1-es", "a 3-as", "az 5-\u00f6s": the article and the ending go by how the number sounds.
	static const TCHAR* const Article[] = { TEXT("az"), TEXT("a"), TEXT("a"), TEXT("a"), TEXT("az"), TEXT("a") };
	static const TCHAR* const Ending[] = { TEXT("es"), TEXT("es"), TEXT("as"), TEXT("es"), TEXT("\u00f6s"), TEXT("os") };
	const int32 Cloth = FMath::Clamp(Pick, 0, 5);
	return FString::Printf(TEXT("%s %d-%s, %s, az ma nagyon j\u00f3 form\u00e1ban van"), Article[Cloth], Pick + 1, Ending[Cloth], TRM::Horse(Race.Field[Pick].Horse).Name);
}

float ATrotRaces::Odds(int32 Runner, bool bPlace) const
{
	const TArray<float>& Chances = bPlace ? PlaceChance : WinChance;
	if (!Chances.IsValidIndex(Runner))
	{
		return 1.f;
	}
	return TrotRaceModel::OddsOf(Chances[Runner], bPlace ? 1.05f : 1.1f);
}

int32 ATrotRaces::Stake() const
{
	return TrotPlace::Stakes[FMath::Clamp(StakeIndex, 0, TrotPlace::NumStakes - 1)];
}

FString ATrotRaces::RunnerTags(int32 Runner) const
{
	if (!Horses.IsValidIndex(Runner))
	{
		return FString();
	}
	const TrotRaceModel::FHorseInfo& Info = TrotRaceModel::Horse(Horses[Runner]);
	FString Out;
	if (Info.bMud)
	{
		Out += TEXT("  [szereti a sarat]");
	}
	if (Info.bNervous)
	{
		Out += TEXT("  [ideges, galoppozik]");
	}
	return Out;
}

void ATrotRaces::OpenCard()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !GEngine || !GEngine->GameViewport)
	{
		return;
	}
	CardWidget = BuildCardWidget();
	GEngine->GameViewport->AddViewportWidgetContent(CardWidget.ToSharedRef(), 10);
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
}

void ATrotRaces::CloseCard()
{
	if (CardWidget.IsValid() && GEngine && GEngine->GameViewport)
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(CardWidget.ToSharedRef());
	}
	CardWidget.Reset();
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		PC->SetIgnoreMoveInput(false);
		PC->SetIgnoreLookInput(false);
	}
}

void ATrotRaces::PlaceBet()
{
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (!Game || !IsBettable())
	{
		return;
	}
	const int32 Amount = Stake();
	if (Game->GetMoney() < Amount)
	{
		APestiHUD::Show(this, TrotPlace::NoteKey, 3.f, FColor(255, 120, 90), TEXT("Nincs r\u00e1 p\u00e9nzed.  (You haven't the money.)"));
		return;
	}
	Game->AddMoney(-Amount);
	Game->NoteBet(Amount, 0, 0);
	FTicket T;
	T.Day = Day;
	T.Race = RaceIndex;
	T.Runner = Selected;
	T.bPlace = bPlaceBet;
	T.Stake = Amount;
	T.Odds = Odds(Selected, bPlaceBet);
	Tickets.Add(T);
	const FString Name = TrotRaceModel::Horse(Horses[Selected]).Name;
	APestiHUD::Show(this, TrotPlace::NoteKey, 5.f, FColor(255, 210, 60),
		FString::Printf(TEXT("Szelv\u00e9ny: %d %s, %s, %s  (Ticket: %d %s, %s, %s)"),
			Selected + 1, *Name, bPlaceBet ? TEXT("helyezett") : TEXT("gy\u0151ztes"), *TrotPlace::StakeText(Amount),
			Selected + 1, *Name, bPlaceBet ? TEXT("first two") : TEXT("to win"), *TrotPlace::StakeText(Amount)));
}

void ATrotRaces::Order(TArray<int32>& Out) const
{
	Out.Reset();
	const TArray<TrotRaceModel::FRunner>& Field = Shown().Field;
	for (int32 i = 0; i < Field.Num(); ++i)
	{
		Out.Add(i);
	}
	Out.Sort([&Field](int32 A, int32 B)
	{
		const TrotRaceModel::FRunner& RA = Field[A];
		const TrotRaceModel::FRunner& RB = Field[B];
		if (RA.Place > 0 || RB.Place > 0)
		{
			if (RA.Place > 0 && RB.Place > 0)
			{
				return RA.Place < RB.Place;
			}
			return RA.Place > 0;
		}
		// Still running: who has least left to go.
		return RA.Length - RA.Run < RB.Length - RB.Run;
	});
}

void ATrotRaces::ShowBoard(bool bShow)
{
	if (!GEngine || !GEngine->GameViewport)
	{
		return;
	}
	if (bShow && !BoardWidget.IsValid())
	{
		BoardWidget = BuildBoardWidget();
		GEngine->GameViewport->AddViewportWidgetContent(BoardWidget.ToSharedRef(), 2);
	}
	else if (!bShow && BoardWidget.IsValid())
	{
		GEngine->GameViewport->RemoveViewportWidgetContent(BoardWidget.ToSharedRef());
		BoardWidget.Reset();
	}
}

bool ATrotRaces::IsMine(int32 Runner) const
{
	const int32 OfDay = Phase == EPhase::Running ? Day : ResultDay;
	const int32 OfRace = Phase == EPhase::Running ? RaceIndex : ResultRace;
	return Tickets.ContainsByPredicate([OfDay, OfRace, Runner](const FTicket& T)
	{
		return T.Day == OfDay && T.Race == OfRace && T.Runner == Runner;
	});
}

FText ATrotRaces::BoardTitle() const
{
	if (Phase != EPhase::Running)
	{
		return FText::FromString(FString::Printf(TEXT("%d. FUTAM \u00b7 EREDM\u00c9NY"), ResultRace + 1));
	}
	TArray<int32> Ranked;
	Order(Ranked);
	double Left = 0.0;
	if (Ranked.Num() > 0)
	{
		const TrotRaceModel::FRunner& Lead = Race.Field[Ranked[0]];
		Left = FMath::Max(0.0, Lead.Length - Lead.Run);
	}
	return FText::FromString(FString::Printf(TEXT("%d. FUTAM \u00b7 %d m van h\u00e1tra"), RaceIndex + 1, FMath::RoundToInt(Left / 1000.0) * 10));
}

FText ATrotRaces::BoardName(int32 Line) const
{
	TArray<int32> Ranked;
	Order(Ranked);
	if (!Ranked.IsValidIndex(Line))
	{
		return FText::GetEmpty();
	}
	const int32 Runner = Ranked[Line];
	const TrotRaceModel::FRunner& R = Shown().Field[Runner];
	FString Text = FString::Printf(TEXT("%d. %s"), Line + 1, TrotRaceModel::Horse(R.Horse).Name);
	if (IsMine(Runner))
	{
		Text += TEXT("  \u25c2 a te lovad");
	}
	if (R.Place == 0 && R.IsBreaking())
	{
		Text += TEXT("  galoppozik!");
	}
	return FText::FromString(Text);
}

FText ATrotRaces::BoardRight(int32 Line) const
{
	TArray<int32> Ranked;
	Order(Ranked);
	return Ranked.IsValidIndex(Line) ? FText::AsNumber(Ranked[Line] + 1) : FText::GetEmpty();
}

FLinearColor ATrotRaces::BoardColor(int32 Line) const
{
	TArray<int32> Ranked;
	Order(Ranked);
	if (!Ranked.IsValidIndex(Line))
	{
		return TrotPlace::Cream;
	}
	const int32 Runner = Ranked[Line];
	if (IsMine(Runner))
	{
		return TrotPlace::Gold;
	}
	const TrotRaceModel::FRunner& R = Shown().Field[Runner];
	return R.Place == 0 && R.IsBreaking() ? TrotPlace::Warn : TrotPlace::Cream;
}

TSharedRef<SWidget> ATrotRaces::BuildBoardWidget()
{
	using namespace TrotPlace;
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 15);
	const FSlateFontInfo LineFont = FCoreStyle::GetDefaultFontStyle("Regular", 15);
	TSharedRef<SVerticalBox> Lines = SNew(SVerticalBox);
	Lines->AddSlot()
	.AutoHeight()
	.Padding(0.f, 0.f, 0.f, 6.f)
	[
		SNew(STextBlock)
		.Text_Lambda([this]() { return BoardTitle(); })
		.Font(TitleFont)
		.ColorAndOpacity(Gold)
	];
	for (int32 Line = 0; Line < TRM::Runners; ++Line)
	{
		Lines->AddSlot()
		.AutoHeight()
		.Padding(0.f, 1.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot()
			.FillWidth(1.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Line]() { return BoardName(Line); })
				.Font(LineFont)
				.ColorAndOpacity_Lambda([this, Line]() { return FSlateColor(BoardColor(Line)); })
			]
			+ SHorizontalBox::Slot()
			.AutoWidth()
			.Padding(12.f, 0.f, 0.f, 0.f)
			[
				SNew(STextBlock)
				.Text_Lambda([this, Line]() { return BoardRight(Line); })
				.Font(LineFont)
				.ColorAndOpacity_Lambda([this, Line]() { return FSlateColor(BoardColor(Line)); })
			]
		];
	}
	return SNew(SBox)
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 24.f, 24.f, 0.f))
		.Visibility_Lambda([this]()
		{
			const APestiHUD* Hud = APestiHUD::Get(this);
			return Hud && (Hud->IsMenuOpen() || Hud->IsShowingPaper()) ? EVisibility::Collapsed : EVisibility::HitTestInvisible;
		})
		[
			SNew(SBox)
			.WidthOverride(360.f)
			[
				SNew(SBorder)
				.BorderImage(White())
				.BorderBackgroundColor(BoardPanel)
				.Padding(FMargin(16.f, 12.f))
				[
					Lines
				]
			]
		];
}

TSharedRef<SWidget> ATrotRaces::BuildCardWidget()
{
	using namespace TrotPlace;
	const FSlateFontInfo TitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 30);
	const FSlateFontInfo NameFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);
	const FSlateFontInfo SmallFont = FCoreStyle::GetDefaultFontStyle("Regular", 13);
	const FSlateFontInfo TextFont = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	const FSlateFontInfo BigFont = FCoreStyle::GetDefaultFontStyle("Bold", 22);

	const int32 Going = TRM::GoingOf(Race.Wet);
	const FString Sub = FString::Printf(TEXT("%d. futam, %s \u00b7 %d m\u00e9ter \u00b7 a p\u00e1lya %s  (race %d at %s, %d metres, the going is %s)"),
		RaceIndex + 1, *HourText(TRM::RaceHour(RaceIndex)), FMath::RoundToInt(TRM::RaceLength / 1000.0) * 10, GoingHu(Going),
		RaceIndex + 1, *HourText(TRM::RaceHour(RaceIndex)), FMath::RoundToInt(TRM::RaceLength / 1000.0) * 10, GoingEn(Going));

	auto RowText = [this](int32 Index, const FLinearColor& On, const FLinearColor& Off)
	{
		return [this, Index, On, Off]() { return FSlateColor(Index == Selected ? On : Off); };
	};
	TSharedRef<SVerticalBox> List = SNew(SVerticalBox);
	List->AddSlot()
	.AutoHeight()
	.Padding(16.f, 0.f)
	[
		SNew(STextBlock)
		.Text(FText::FromString(TEXT("sz\u00e1m \u00b7 l\u00f3 \u00e9s hajt\u00f3ja \u00b7 utols\u00f3 3 helyez\u00e9se \u00b7 h\u00e1tr\u00e1ny \u00b7 szorz\u00f3   (number, horse and driver, last 3 places, handicap, odds)")))
		.Font(SmallFont)
		.ColorAndOpacity(Grey)
	];
	for (int32 Index = 0; Index < Horses.Num(); ++Index)
	{
		const TRM::FHorseInfo& Info = TRM::Horse(Horses[Index]);
		FString Places;
		for (const int32 P : Form[Horses[Index]])
		{
			Places += Places.IsEmpty() ? FString::FromInt(P) : FString::Printf(TEXT(" \u00b7 %d"), P);
		}
		const FString Handicap = Back.IsValidIndex(Index) && Back[Index] ? FString::Printf(TEXT("+%d m"), FMath::RoundToInt(TRM::Handicap / 100.0)) : FString(TEXT("\u2013"));
		const FString TagText = RunnerTags(Index);
		List->AddSlot()
		.AutoHeight()
		.Padding(0.f, 3.f)
		[
			SNew(SBorder)
			.BorderImage(White())
			.BorderBackgroundColor_Lambda([this, Index]() { return FSlateColor(Index == Selected ? Gold : RowShade); })
			.Padding(FMargin(16.f, 8.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 18.f, 0.f)
				[
					SNew(STextBlock).Text(FText::AsNumber(Index + 1)).Font(BigFont).ColorAndOpacity_Lambda(RowText(Index, Ink, Cream))
				]
				+ SHorizontalBox::Slot()
				.FillWidth(1.f)
				.VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Info.Name)).Font(NameFont).ColorAndOpacity_Lambda(RowText(Index, Ink, Cream))
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(FString(Info.Driver) + TagText)).Font(SmallFont).ColorAndOpacity_Lambda(RowText(Index, Ink, Grey))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(18.f, 0.f)
				[
					SNew(SBox).WidthOverride(110.f)
					[
						SNew(STextBlock).Text(FText::FromString(Places)).Font(TextFont).ColorAndOpacity_Lambda(RowText(Index, Ink, Cream))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				.Padding(0.f, 0.f, 18.f, 0.f)
				[
					SNew(SBox).WidthOverride(70.f)
					[
						SNew(STextBlock).Text(FText::FromString(Handicap)).Font(TextFont).ColorAndOpacity_Lambda(RowText(Index, Ink, Cream))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(70.f).HAlign(HAlign_Right)
					[
						SNew(STextBlock)
						.Text_Lambda([this, Index]() { return FText::FromString(TrotRaceModel::OddsText(Odds(Index, bPlaceBet))); })
						.Font(BigFont)
						.ColorAndOpacity_Lambda(RowText(Index, Ink, Cream))
					]
				]
			]
		];
	}

	return SNew(SBorder)
		.BorderImage(White())
		.BorderBackgroundColor(Dim)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBox)
			.WidthOverride(1020.f)
			[
				SNew(SBorder)
				.BorderImage(White())
				.BorderBackgroundColor(Panel)
				.Padding(28.f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("TOTALIZAT\u0150R"))).Font(TitleFont).ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 2.f, 0.f, 12.f)
					[
						SNew(STextBlock).Text(FText::FromString(Sub)).Font(SmallFont).ColorAndOpacity(Grey)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						List
					]
					// Winner or first two, the stake and what it would pay, the money in hand.
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 14.f, 0.f, 0.f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								return FText::FromString(bPlaceBet ? FString(TEXT("gy\u0151ztes  \u00b7  [HELYEZETT: els\u0151 kett\u0151]   (first two)"))
									: FString(TEXT("[GY\u0150ZTES]  \u00b7  helyezett   (to win)")));
							})
							.Font(TextFont)
							.ColorAndOpacity(Gold)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Center)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								return FText::FromString(FString::Printf(TEXT("t\u00e9t: \u25c2 %s \u25b8   nyerem\u00e9ny: %s"), *StakeText(Stake()),
									*APestiAlvilagGameModeBase::FormatMoney(FMath::RoundToInt(Stake() * Odds(Selected, bPlaceBet)))));
							})
							.Font(TextFont)
							.ColorAndOpacity(Cream)
						]
						+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).HAlign(HAlign_Right)
						[
							SNew(STextBlock)
							.Text_Lambda([this]()
							{
								const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
								return FText::FromString(FString::Printf(TEXT("p\u00e9nzed: %s"), *APestiAlvilagGameModeBase::FormatMoney(Game ? Game->GetMoney() : 0)));
							})
							.Font(TextFont)
							.ColorAndOpacity(Cream)
						]
					]
					// Tickets on this race.
					+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 10.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text_Lambda([this]()
						{
							FString Line;
							for (const FTicket& T : Tickets)
							{
								if (T.Day == Day && T.Race == RaceIndex && T.State == 0)
								{
									Line += FString::Printf(TEXT("%s%d %s %s, %s"), Line.IsEmpty() ? TEXT("Szelv\u00e9nyeid: ") : TEXT("  \u00b7  "),
										T.Runner + 1, TrotRaceModel::Horse(Horses.IsValidIndex(T.Runner) ? Horses[T.Runner] : 0).Name,
										T.bPlace ? TEXT("helyezett") : TEXT("gy\u0151ztes"), *StakeText(T.Stake));
								}
							}
							return FText::FromString(Line);
						})
						.Font(SmallFont)
						.ColorAndOpacity(Gold)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 10.f, 0.f, 0.f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("W/S: l\u00f3 \u00b7 A/D: t\u00e9t \u00b7 Sz\u00f3k\u00f6z: gy\u0151ztes vagy helyezett \u00b7 E: megteszem \u00b7 Q: vissza   (W/S horse, A/D stake, Space win or first two, E bet, Q back)")))
						.Font(SmallFont)
						.ColorAndOpacity(Grey)
					]
				]
			]
		];
}
