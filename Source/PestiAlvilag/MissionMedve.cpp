// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionMedve.h"

#include "BoxingYard.h"
#include "BoxingYardModel.h"
#include "Brawl.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "LaciYard.h"
#include "LaciYardModel.h"
#include "PersonModel.h"
#include "PestiAlvilagGameModeBase.h"
#include "PestiHud.h"
#include "PestiPerson.h"
#include "Ruffian.h"
#include "StoryPerson.h"

namespace MedvePlan
{
	constexpr int32 TalkStep = 0;
	constexpr int32 BandiStep = 1;
	constexpr int32 EnterStep = 2;
	constexpr int32 FightStep = 3;
	constexpr int32 AfterStep = 4;

	constexpr float TalkRadius = 250.f;
	// Into the ring this near its middle (cm), and the bout begins.
	constexpr float EnterRadius = 160.f;
	// Out of the ring this far from its middle (cm), and the bout is given up.
	constexpr double WalkOutReach = BoxingYardModel::RingHalf + 350.0;
	// Bandi calls it off when the player's health is down to this, and gives him a little back.
	constexpr float CallOffBelow = 25.f;
	constexpr float TowelHeal = 20.f;
	// How keen the Medve is (ARuffian::Attack): as keen as the champion.
	constexpr float Eager = 1.f;

	const TCHAR* const LaciName = TEXT("Laci");
	const TCHAR* const BandiName = TEXT("Bandi");
	const TCHAR* const MedveName = TEXT("K\u0151b\u00e1nyai Medve");
}

AMissionMedve::AMissionMedve()
{
	// Must match PestiStart::Medve in the game mode.
	MissionId = TEXT("Medve");
	Reward = 300;
	TitleHu = TEXT("A medve");
	TitleEn = TEXT("The bear");
	Number = 0;
}

ABoxingYard* AMissionMedve::FindYard() const
{
	TActorIterator<ABoxingYard> It(GetWorld());
	return It ? *It : nullptr;
}

void AMissionMedve::SetUpMission()
{
	for (TActorIterator<ALaciYard> It(GetWorld()); It; ++It)
	{
		Laci = It->GetLaci();
		break;
	}
	const double YardGround = GroundZ(FVector2D(ALaciYard::ToCity(LaciYardModel::Spots::Laci, 0.0)), 0.0);
	const FVector LaciAt = Laci ? Laci->GetActorLocation() : ALaciYard::ToCity(LaciYardModel::Spots::Laci, YardGround);

	const ABoxingYard* BoxYard = FindYard();
	Bandi = BoxYard ? BoxYard->GetBandi() : nullptr;
	const double LotGround = BoxYard ? BoxYard->GetActorLocation().Z : GroundZ(FVector2D(ABoxingYard::ToCity(BoxingYardModel::RingAt, 0.0)), 0.0);
	const FVector BandiAt = Bandi ? Bandi->GetActorLocation() : ABoxingYard::ToCity(BoxingYardModel::Spots::Bandi, LotGround);
	const FVector RingMiddle = ABoxingYard::ToCity(BoxingYardModel::RingAt, LotGround);

	FMissionStep Talk;
	Talk.GoalHu = TEXT("Menj Lacihoz, Szerdahelyi utca");
	Talk.GoalEn = TEXT("Go to Laci on Szerdahelyi utca");
	Talk.Target = LaciAt;
	Talk.Radius = MedvePlan::TalkRadius;
	Talk.bPressE = true;
	Talk.Place = TEXT("Szerdahelyi utca");
	Talk.SceneSeconds = 16.f;
	Talk.SceneWith = Laci.Get();
	Steps.Add(Talk);
	bStartsAtRing = true;
	StartLetter = TEXT("L");

	FMissionStep AskBandi;
	AskBandi.GoalHu = TEXT("Besz\u00e9lj Bandival a grundon, Kis Fuvaros utca");
	AskBandi.GoalEn = TEXT("Talk to Bandi at his boxing yard on Kis Fuvaros utca");
	AskBandi.Target = BandiAt;
	AskBandi.Radius = MedvePlan::TalkRadius;
	AskBandi.bPressE = true;
	AskBandi.Place = TEXT("Kis Fuvaros utca");
	AskBandi.SceneSeconds = 14.f;
	AskBandi.SceneWith = Bandi.Get();
	Steps.Add(AskBandi);

	FMissionStep Enter;
	Enter.GoalHu = TEXT("L\u00e9pj a k\u00f6telek k\u00f6z\u00e9");
	Enter.GoalEn = TEXT("Step into the ring");
	Enter.Target = RingMiddle;
	Enter.Radius = MedvePlan::EnterRadius;
	Enter.bGuide = false;
	Enter.Place = TEXT("Kis Fuvaros utca");
	Steps.Add(Enter);

	FMissionStep Fight;
	Fight.GoalHu = TEXT("Gy\u0151zd le a K\u0151b\u00e1nyai Medv\u00e9t");
	Fight.GoalEn = TEXT("Beat the K\u0151b\u00e1nyai Medve");
	Fight.Target = RingMiddle;
	Fight.Radius = MedvePlan::EnterRadius;
	Fight.bManual = true;
	Fight.bGuide = false;
	Fight.Place = TEXT("Kis Fuvaros utca");
	Steps.Add(Fight);

	FMissionStep After;
	After.GoalHu = TEXT("Besz\u00e9lj Bandival");
	After.GoalEn = TEXT("Talk to Bandi");
	After.Target = BandiAt;
	After.Radius = MedvePlan::TalkRadius;
	After.bPressE = true;
	After.bGuide = false;
	After.Place = TEXT("Kis Fuvaros utca");
	After.SceneSeconds = 13.f;
	After.SceneWith = Bandi.Get();
	Steps.Add(After);
}

void AMissionMedve::SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn)
{
	// Seconds after the line before it (or after now, if none is waiting).
	const double Now = GetWorld()->GetTimeSeconds();
	const double Last = Lines.Num() > 0 ? Lines.Last().At : Now;
	Lines.Add({ FMath::Max(Last, Now) + Seconds, Who, LineHu, LineEn });
}

void AMissionMedve::PutMedveInRing()
{
	const ABoxingYard* BoxYard = FindYard();
	if (Medve || !BoxYard)
	{
		return;
	}
	const FTransform Frame = BoxYard->GetActorTransform();
	const double Ground = BoxYard->GetActorLocation().Z;
	const FVector PlayerAt = Frame.TransformPosition(BoxingYardModel::Spots::PlayerMark);
	const FVector RivalAt = Frame.TransformPosition(BoxingYardModel::Spots::RivalMark);
	const double FaceYaw = (PlayerAt - RivalAt).Rotation().Yaw;
	const FTransform Spot(FRotator(0.0, FaceYaw, 0.0), FVector(RivalAt.X, RivalAt.Y, Ground + PersonModel::MiddleHeight + 10.0));
	Medve = GetWorld()->SpawnActorDeferred<ARuffian>(ARuffian::StaticClass(), Spot, this, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Medve)
	{
		return;
	}
	Medve->Kind = ERuffian::BoxMedve;
	Medve->FinishSpawning(Spot);
	AddMissionActor(Medve.Get());
}

void AMissionMedve::StartBout()
{
	ABoxingYard* BoxYard = FindYard();
	APestiPerson* Player = Cast<APestiPerson>(GetPlayer());
	if (!BoxYard || !Player)
	{
		return;
	}
	PutMedveInRing();
	if (!Medve)
	{
		return;
	}

	// Both to their marks, facing each other.
	const FTransform Frame = BoxYard->GetActorTransform();
	const double Ground = BoxYard->GetActorLocation().Z;
	const FVector PlayerAt = Frame.TransformPosition(BoxingYardModel::Spots::PlayerMark);
	const FVector RivalAt = Frame.TransformPosition(BoxingYardModel::Spots::RivalMark);
	const double PlayerYaw = (RivalAt - PlayerAt).Rotation().Yaw;
	Player->SetActorLocationAndRotation(FVector(PlayerAt.X, PlayerAt.Y, Ground + 100.0), FRotator(0.0, PlayerYaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Player->GetCharacterMovement()->StopMovementImmediately();
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetControlRotation(FRotator(-10.0, PlayerYaw, 0.0));
	}
	Medve->SetActorLocationAndRotation(FVector(RivalAt.X, RivalAt.Y, Ground + PersonModel::MiddleHeight + 10.0), FRotator(0.0, PlayerYaw + 180.0, 0.0));
	Medve->Attack(Player, MedvePlan::Eager);
	Player->StartFight(Medve.Get());
	bFighting = true;

	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		Hud->Announce(TEXT("A K\u0150B\u00c1NYAI MEDVE"), TEXT("The K\u0151b\u00e1nya Bear"), 3.f);
	}
	Say(MedvePlan::BandiName, TEXT("Nagy, de lass\u00fa. Ne \u00e1llj el\u00e9, ker\u00fclj oldalra, \u00e9s \u00fcss, amikor lend\u00fcl!"),
		TEXT("He's big, but slow. Don't stand in front of him: come round the side and hit him as he swings!"), 5.f);
}

void AMissionMedve::StopBout()
{
	bFighting = false;
	APestiPerson* Player = Cast<APestiPerson>(GetPlayer());
	if (Player && Player->GetAct() != Brawl::EAct::None)
	{
		Player->EndFight();
	}
	if (Medve && !Medve->IsBeaten())
	{
		Medve->StandAgain(Medve->GetActorLocation(), Medve->GetActorRotation().Yaw);
	}
}

void AMissionMedve::TickBout()
{
	APestiPerson* Player = Cast<APestiPerson>(GetPlayer());
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	const ABoxingYard* BoxYard = FindYard();
	if (!bFighting || !Game || !BoxYard)
	{
		return;
	}
	if (!Medve)
	{
		StopBout();
		Fail(TEXT("A Medve elment"), TEXT("The Medve is gone"));
		return;
	}
	if (Medve->IsBeaten())
	{
		StopBout();
		FinishStep();
		return;
	}
	const FVector RingMiddle = BoxYard->GetActorTransform().TransformPosition(BoxingYardModel::RingAt);
	if (!Player || Player->IsRiding() || FVector::Dist2D(Player->GetActorLocation(), RingMiddle) > MedvePlan::WalkOutReach)
	{
		StopBout();
		Say(MedvePlan::BandiName, TEXT("Hov\u00e1 m\u00e9sz? Aki kil\u00e9p a k\u00f6telek k\u00f6z\u00fcl, az feladta."),
			TEXT("Where are you off to? Whoever steps out of the ropes has given up."), 5.f);
		Fail(TEXT("Kil\u00e9pt\u00e9l a ringb\u0151l"), TEXT("You walked out of the ring"));
		return;
	}
	if (Game->GetHealth() <= MedvePlan::CallOffBelow || Game->IsFainted())
	{
		StopBout();
		if (!Game->IsFainted())
		{
			Game->HealPlayer(MedvePlan::TowelHeal);
		}
		Say(MedvePlan::MedveName, TEXT("Ez volt a Ferencv\u00e1ros legjobbja? Na, Bandi, majd j\u00f6v\u00f6k m\u00e9g!"),
			TEXT("Was that the best Ferencv\u00e1ros has? Well, Bandi, I'll be back!"), 5.f);
		Fail(TEXT("A Medve legy\u0151z\u00f6tt"), TEXT("The Medve beat you"));
		return;
	}
	// Knocked out of the fight (he walked off it, or a scene ended it): back in, facing him.
	if (!Player->IsFighting() && Player->GetAct() != Brawl::EAct::Beaten)
	{
		Player->StartFight(Medve.Get());
	}
}

void AMissionMedve::OnStepStarted(int32 Step)
{
	if (Step == MedvePlan::BandiStep)
	{
		// The yard's own ring and lessons wait till the mission is over.
		if (ABoxingYard* BoxYard = FindYard())
		{
			BoxYard->SetLentOut(true);
		}
		return;
	}
	if (Step == MedvePlan::EnterStep)
	{
		PutMedveInRing();
	}
}

void AMissionMedve::OnStepDone(int32 Step)
{
	const APawn* Player = GetPlayer();
	if (Step == MedvePlan::TalkStep)
	{
		if (Laci && Player)
		{
			Laci->FaceTowards(Player->GetActorLocation());
		}
		Say(MedvePlan::LaciName,
			TEXT("Az \u00e9jjeli\u0151rnek ki kell mennie az ajt\u00f3n, am\u00edg te bent vagy. Ahhoz egy j\u00f3 kis vereked\u00e9s kell a sik\u00e1torban."),
			TEXT("The watchman has to step out of the door while you're inside. For that we need a good scrap in the lane."), 6.f);
		SayLater(6.f, MedvePlan::LaciName,
			TEXT("Bandi fiai a Kis Fuvaros utcai grundon. Ha Bandi sz\u00f3l nekik, ott lesznek."),
			TEXT("Bandi's lads, at the grund on Kis Fuvaros utca. If Bandi gives them the word, they'll be there."));
		return;
	}
	if (Step == MedvePlan::BandiStep)
	{
		if (Bandi && Player)
		{
			Bandi->FaceTowards(Player->GetActorLocation());
		}
		Say(MedvePlan::BandiName,
			TEXT("A fi\u00fakat? Sz\u00edvesen adom, de el\u0151bb seg\u00edts nekem. \u00c1tj\u00f6tt K\u0151b\u00e1ny\u00e1r\u00f3l a Medve, \u00e9s a grundomon hencegi, hogy itt mindenki gy\u00e1va."),
			TEXT("The lads? Gladly, but help me first. The Medve has come over from K\u0151b\u00e1nya, and he's bragging on my grund that we're all cowards here."), 7.f);
		SayLater(7.f, MedvePlan::BandiName,
			TEXT("Engem m\u00faltkor elvert. Ha te leter\u00edted, a fi\u00fak a tieid, amelyik \u00e9jjel kell."),
			TEXT("He beat me last time. Put him down, and the lads are yours, any night you like."));
		return;
	}
	if (Step == MedvePlan::EnterStep)
	{
		StartBout();
		return;
	}
	if (Step == MedvePlan::FightStep)
	{
		if (APestiHUD* Hud = APestiHUD::Get(this))
		{
			Hud->Announce(TEXT("GY\u0150ZT\u00c9L!"), TEXT("You won!"), 3.f);
		}
		Say(MedvePlan::BandiName, TEXT("Leter\u00edtette! A Medv\u00e9t! Ezt eg\u00e9sz J\u00f3zsefv\u00e1ros hallani fogja!"),
			TEXT("He's put him down! The Medve! The whole of J\u00f3zsefv\u00e1ros will hear of this!"), 5.f);
		if (APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this))
		{
			Game->AddFightPoints(2);
		}
		return;
	}
	if (Step == MedvePlan::AfterStep)
	{
		Lines.Reset();
		if (Bandi && Player)
		{
			Bandi->FaceTowards(Player->GetActorLocation());
		}
		Say(MedvePlan::BandiName,
			TEXT("\u00c1llom a szavam. Sz\u00f3lj Lacinak: amelyik \u00e9jjel kell, a fi\u00fak ott lesznek a Tattersall melletti sik\u00e1torban, \u00e9s olyan cirkuszt csapnak, hogy a halottak is felkelnek."),
			TEXT("I keep my word. Tell Laci: whichever night he wants, the lads will be in the lane by the Tattersall, and they'll kick up such a row it'll wake the dead."), 7.f);
	}
}

void AMissionMedve::TickStep(int32 Step, float DeltaSeconds)
{
	// Lines said a little later, in turn.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Lines.Num() > 0 && Now >= Lines[0].At)
	{
		Say(Lines[0].Who, Lines[0].Hu, Lines[0].En, 7.f);
		Lines.RemoveAt(0);
	}
	if (Step == MedvePlan::FightStep)
	{
		TickBout();
	}
}

bool AMissionMedve::GetRetrySpot(FVector& OutAt, double& OutYaw) const
{
	const FVector Gate = LaciYardModel::Spots::Gate + FVector(300.0, 0.0, 0.0);
	const FVector2D Flat(ALaciYard::ToCity(Gate, 0.0));
	OutAt = FVector(Flat, GroundZ(Flat, 0.0) + PersonModel::MiddleHeight + 10.0);
	OutYaw = LaciYardModel::CityYaw;
	return true;
}

void AMissionMedve::OnFailed()
{
	Lines.Reset();
	if (bFighting)
	{
		StopBout();
	}
}

void AMissionMedve::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// Bandi's ring is his own again.
	if (ABoxingYard* BoxYard = FindYard())
	{
		BoxYard->SetLentOut(false);
	}
	Super::EndPlay(EndPlayReason);
}
