// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionDzsokiVerseny.h"

#include "BandPlayer.h"
#include "CarModel.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MusicBarModel.h"
#include "MusicBars.h"
#include "PersonModel.h"
#include "PestiCar.h"
#include "PestiHud.h"
#include "ProceduralMeshComponent.h"
#include "RaceRival.h"
#include "StartRingComponent.h"
#include "StoryPerson.h"
#include "TrafficManager.h"

namespace DzsokiVerseny
{
	enum : int32 { TalkStep, GetInStep, DriveStep, GoInStep, ContestStep, LeaveStep };

	constexpr float TalkRadius = 250.f;
	// The van stands out in the street from the tavern door, along from Dzsoki (cm), and is spawned this high over the road.
	constexpr double VanOut = 380.0;
	constexpr double VanAlong = -520.0;
	constexpr double VanLift = 120.0;
	// Counts as there: the van this close to the Rózsa's door and nearly still (cm, cm/s).
	constexpr double ArriveRadius = 900.0;
	constexpr float ArriveSpeed = 200.f;
	// What a knock costs the cimbalom: driving into something, being rammed.
	constexpr int32 BumpHurt = 10;
	constexpr int32 RamHurt = 12;
	// Out of the van: a reminder this often, and lost when this far from it (s, cm).
	constexpr double RemindEvery = 8.0;
	constexpr double LeftBehind = 6000.0;
	// The black car: comes this far along the way, starting this far behind
	// the van, kept pushing on, rams when this close (at most every RamEvery
	// seconds, MaxRams times), and goes once this far off after that (cm, s).
	constexpr double RivalFrom = 0.25;
	constexpr double RivalBehind = 3500.0;
	constexpr double RivalPush = 3000.0;
	constexpr float RivalTopSpeed = 2200.f;
	constexpr double RamReach = 430.0;
	constexpr double RamEvery = 3.5;
	constexpr int32 MaxRams = 4;
	constexpr double RivalGoesAt = 3500.0;
	constexpr float RamPush = 650.f;
	constexpr float RamSpin = 35.f;
	constexpr float RamDent = 700.f;
	// Dzsoki groans at most this often; trying again puts the player this far beyond the ring (s, cm).
	constexpr double MoanEvery = 4.0;
	constexpr double RetryOut = 250.0;

	constexpr int32 HintKey = 39;

	const TCHAR* const DzsokiName = TEXT("Dzsoki");

	/** The borrowed van: brown, the carrier's yellow panel. */
	inline CarModel::FStyle VanLook()
	{
		CarModel::FStyle Look;
		Look.Body = CarModel::EBody::Van;
		Look.PaintColor = FLinearColor(0.18f, 0.10f, 0.04f);
		return Look;
	}

	/** The black car: a long black limousine. */
	inline CarModel::FStyle RivalLook()
	{
		CarModel::FStyle Look;
		Look.Body = CarModel::EBody::Limousine;
		Look.PaintColor = FLinearColor(0.012f, 0.012f, 0.014f);
		Look.GuardColor = FLinearColor(0.01f, 0.01f, 0.01f);
		return Look;
	}

	/** A shape from a model as a mesh on Parent (Owner's), in the mission's paint. */
	inline void AttachShape(AActor* Owner, USceneComponent* Parent, UMaterialInterface* Material, const PersonKit::FPiece& Shape, const FVector& At, const FRotator& Turn)
	{
		if (!Owner || !Parent)
		{
			return;
		}
		UProceduralMeshComponent* Mesh = NewObject<UProceduralMeshComponent>(Owner);
		Mesh->SetupAttachment(Parent);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		// It moves: kept out of the ray-traced lighting and the distance fields.
		Mesh->bVisibleInRayTracing = false;
		Mesh->bAffectDistanceFieldLighting = false;
		for (int32 s = 0; s < Shape.Sections.Num(); ++s)
		{
			const PersonKit::FSection& Section = Shape.Sections[s];
			Mesh->CreateMeshSection_LinearColor(s, Section.Vertices, Section.Triangles, Section.Normals,
				TArray<FVector2D>(), TArray<FLinearColor>(), TArray<FProcMeshTangent>(), false);
			if (Material)
			{
				UMaterialInstanceDynamic* Paint = UMaterialInstanceDynamic::Create(Material, Owner);
				Paint->SetVectorParameterValue(TEXT("Color"), Section.Color);
				Mesh->SetMaterial(s, Paint);
			}
		}
		Mesh->SetRelativeLocationAndRotation(At, Turn);
		Mesh->RegisterComponent();
		Owner->AddInstanceComponent(Mesh);
	}
}

AMissionDzsokiVerseny::AMissionDzsokiVerseny()
{
	MissionId = FName(Id);
	Reward = 1500;
	TitleHu = TEXT("A zenekarverseny");
	TitleEn = TEXT("The band contest");
	Number = 0;
	bSideStory = true;
}

void AMissionDzsokiVerseny::SetUpMission()
{
	using namespace DzsokiVerseny;
	AMusicBars* Bars = AMusicBars::Find(GetWorld());
	FVector VanAt = FVector::ZeroVector;
	if (Bars)
	{
		Bars->SetDzsokiOut(true);
		Bars->SetRozsiOut(true);
		GiverAt = Bars->GetGiverSpot();
		GiverYaw = Bars->GetStreetYaw(AMusicBars::BarTavern);
		CafeDoor = Bars->GetStreetDoor(AMusicBars::BarCafe);
		const FRotator Facing(0.0, GiverYaw, 0.0);
		VanAt = Bars->GetStreetDoor(AMusicBars::BarTavern) + Facing.RotateVector(FVector(VanOut, VanAlong, 0.0));
	}

	Dzsoki = SpawnForMission<AStoryPerson>(GiverAt + FVector(0.0, 0.0, PersonModel::MiddleHeight), GiverYaw);
	if (Dzsoki)
	{
		Dzsoki->SetOutfit(MusicBarModel::DzsokiStreetLook());
	}

	// The way to the Rózsa by the streets, for the black car and for knowing how far along the van is.
	const ATrafficManager* Roads = nullptr;
	for (TActorIterator<ATrafficManager> It(GetWorld()); It; ++It)
	{
		Roads = *It;
		break;
	}
	if (Roads && !VanAt.IsZero() && Roads->FindPath(VanAt, CafeDoor, Way) && Way.Num() > 1)
	{
		WayAlong.SetNum(Way.Num());
		WayAlong[0] = 0.0;
		for (int32 i = 1; i < Way.Num(); ++i)
		{
			WayAlong[i] = WayAlong[i - 1] + FVector::Dist2D(Way[i - 1], Way[i]);
		}
	}
	else
	{
		Way.Reset();
	}

	// The van faces the way it will go.
	double VanYaw = GiverYaw + 90.0;
	for (const FVector& Point : Way)
	{
		if (FVector::Dist2D(Point, VanAt) > 500.0)
		{
			VanYaw = FMath::RadiansToDegrees(FMath::Atan2(Point.Y - VanAt.Y, Point.X - VanAt.X));
			break;
		}
	}
	if (!VanAt.IsZero())
	{
		SpawnVan(VanAt, VanYaw);
	}

	FMissionStep Talk;
	Talk.GoalHu = TEXT("Besz\u00E9lj Dzsokival a Feh\u00E9r Galamb el\u0151tt");
	Talk.GoalEn = TEXT("Talk to Dzsoki outside the Feh\u00E9r Galamb");
	Talk.Target = GiverAt;
	Talk.Radius = TalkRadius;
	Talk.bPressE = true;
	Talk.SceneSeconds = 10.f;
	Talk.SceneWith = Dzsoki.Get();
	Talk.Place = TEXT("V\u00E1s\u00E1r utca");
	Steps.Add(Talk);
	bStartsAtRing = true;
	StartLetter = TEXT("D");

	FMissionStep GetIn;
	GetIn.GoalHu = TEXT("Sz\u00E1llj be a furgonba, a tetej\u00E9n a cimbalom");
	GetIn.GoalEn = TEXT("Get in the van with the cimbalom on its roof");
	GetIn.Target = VanAt;
	GetIn.bOnFoot = false;
	GetIn.bManual = true;
	GetIn.bGuide = false;
	GetIn.Place = TEXT("V\u00E1s\u00E1r utca");
	Steps.Add(GetIn);

	FMissionStep Drive;
	Drive.GoalHu = TEXT("Vidd el a cimbalmot a R\u00F3zsa k\u00E1v\u00E9h\u00E1zba, \u00F3vatosan!");
	Drive.GoalEn = TEXT("Take the cimbalom to the R\u00F3zsa k\u00E1v\u00E9h\u00E1z, gently!");
	Drive.Target = CafeDoor;
	Drive.Radius = static_cast<float>(ArriveRadius);
	Drive.bOnFoot = false;
	Drive.bManual = true;
	Drive.Place = TEXT("J\u00F3zsef k\u00F6r\u00FAt");
	Steps.Add(Drive);

	FMissionStep GoIn;
	GoIn.GoalHu = TEXT("Menj be Dzsokival a R\u00F3zs\u00E1ba (E az ajt\u00F3n\u00E1l)");
	GoIn.GoalEn = TEXT("Go into the R\u00F3zsa with Dzsoki (E at the door)");
	GoIn.Target = CafeDoor;
	GoIn.bManual = true;
	GoIn.Place = TEXT("J\u00F3zsef k\u00F6r\u00FAt");
	Steps.Add(GoIn);

	FMissionStep Contest;
	Contest.GoalHu = TEXT("Hallgasd a versenyt, \u00E9s besz\u00E9lj Dzsokival a sz\u00EDnpad mellett");
	Contest.GoalEn = TEXT("Listen to the contest and talk to Dzsoki by the stage");
	Contest.Radius = TalkRadius;
	Contest.bPressE = true;
	Contest.bGuide = false;
	Contest.SceneSeconds = 11.f;
	Steps.Add(Contest);

	FMissionStep Leave;
	Leave.GoalHu = TEXT("Maradj, ameddig kedved tartja, azt\u00E1n menj ki");
	Leave.GoalEn = TEXT("Stay as long as you like, then go out");
	Leave.bManual = true;
	Leave.bGuide = false;
	Steps.Add(Leave);
}

void AMissionDzsokiVerseny::SpawnVan(const FVector& At, double Yaw)
{
	using namespace DzsokiVerseny;
	const FTransform Place(FRotator(0.0, Yaw, 0.0), FVector(At.X, At.Y, GroundZ(FVector2D(At), At.Z) + VanLift));
	Van = GetWorld()->SpawnActorDeferred<APestiCar>(APestiCar::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (!Van)
	{
		return;
	}
	const CarModel::FStyle Look = VanLook();
	Van->BodyColor = Look.PaintColor;
	Van->SetStyle(Look);
	Van->FinishSpawning(Place);
	AddMissionActor(Van.Get());
	// The cimbalom in its case, strapped to a rack on the roof.
	PersonKit::FPiece Load;
	MusicBarModel::CimbalomOnRoof(Load);
	AttachShape(Van.Get(), Van->GetRootComponent(), BaseMaterial, Load, MusicBarModel::RoofRackAt(), FRotator::ZeroRotator);
}

double AMissionDzsokiVerseny::AlongWay(const FVector& At) const
{
	double Best = 0.0;
	double BestApart = TNumericLimits<double>::Max();
	for (int32 i = 0; i + 1 < Way.Num(); ++i)
	{
		const FVector2D A(Way[i]);
		const FVector2D Leg = FVector2D(Way[i + 1]) - A;
		const double Length = Leg.Size();
		if (Length < 1.0)
		{
			continue;
		}
		const double T = FMath::Clamp(FVector2D::DotProduct(FVector2D(At) - A, Leg) / (Length * Length), 0.0, 1.0);
		const double Apart = FVector2D::Distance(FVector2D(At), A + Leg * T);
		if (Apart < BestApart)
		{
			BestApart = Apart;
			Best = WayAlong[i] + Length * T;
		}
	}
	return Best;
}

void AMissionDzsokiVerseny::OnStepStarted(int32 Step)
{
	using namespace DzsokiVerseny;
	if (Step == GetInStep && Van)
	{
		SetStepTarget(Van->GetActorLocation());
	}
	else if (Step == DriveStep && Van)
	{
		BumpsSeen = Van->GetBumpCount();
	}
	else if (Step == GoInStep)
	{
		// Dzsoki climbs out and waits at the door.
		if (Van)
		{
			Van->HideBackSeatPassenger();
		}
		if (Dzsoki)
		{
			const AMusicBars* Bars = AMusicBars::Find(GetWorld());
			const double Yaw = Bars ? Bars->GetStreetYaw(AMusicBars::BarCafe) : 0.0;
			const FVector Spot = CafeDoor + FRotator(0.0, Yaw, 0.0).RotateVector(FVector(60.0, 150.0, PersonModel::MiddleHeight));
			Dzsoki->SetActorLocation(Spot);
			Dzsoki->SetInWorld(true);
			if (const APawn* Player = GetPlayer())
			{
				Dzsoki->FaceTowards(Player->GetActorLocation());
			}
		}
		if (Rival)
		{
			Rival->Destroy();
			Rival = nullptr;
		}
		SpawnCafeBand();
		if (CafeDzsoki)
		{
			Steps[ContestStep].Target = CafeDzsoki->GetActorLocation() - FVector(0.0, 0.0, PersonModel::MiddleHeight);
			Steps[ContestStep].SceneWith = CafeDzsoki.Get();
		}
	}
	else if (Step == ContestStep)
	{
		// Inside now: the cimbalom was carried in, the van taken back.
		if (Dzsoki)
		{
			Dzsoki->SetInWorld(false);
		}
		if (Van && GetPlayer() != Van.Get())
		{
			Van->Destroy();
			Van = nullptr;
		}
	}
	else if (Step == LeaveStep)
	{
		if (const AMusicBars* Bars = AMusicBars::Find(GetWorld()))
		{
			SetStepTarget(Bars->GetRoomAt(AMusicBars::BarCafe));
		}
	}
}

void AMissionDzsokiVerseny::OnStepDone(int32 Step)
{
	using namespace DzsokiVerseny;
	const APawn* Player = GetPlayer();
	if (Step == TalkStep)
	{
		if (Dzsoki && Player)
		{
			Dzsoki->FaceTowards(Player->GetActorLocation());
		}
		Say(DzsokiName,
			TEXT("Ma este verseny a R\u00F3zs\u00E1ban: az \u00E9n band\u00E1m Gyuszi band\u00E1ja ellen! A cimbalom f\u00F6nt van a furgon tetej\u00E9n. Vezess \u00F3vatosan, fiam, huszon\u00F6t \u00E9ves hangszer!"),
			TEXT("Tonight it's the contest at the R\u00F3zsa: my band against Gyuszi's! The cimbalom's up on the van's roof. Drive gently, son, it's a twenty-five year old instrument!"), 10.f);
	}
	else if (Step == GetInStep)
	{
		// Dzsoki gets in the back.
		if (Dzsoki)
		{
			Dzsoki->SetInWorld(false);
		}
		if (Van)
		{
			Van->ShowBackSeatPassenger(MusicBarModel::DzsokiStreetLook());
		}
	}
	else if (Step == DriveStep)
	{
		Say(DzsokiName, TEXT("Meg\u00E9rkezt\u00FCnk, \u00E9s a cimbalom is egyben van. Gyere be, fiam!"),
			TEXT("We're here, and the cimbalom's in one piece. Come in, son!"), 5.f);
	}
	else if (Step == ContestStep)
	{
		Say(DzsokiName,
			TEXT("Hallottad? D\u00F6ntetlen! H\u00E1t... az a fi\u00FA tud j\u00E1tszani, azt meg kell hagyni. De az a fekete aut\u00F3... ezt valaki kitervelte, fiam."),
			TEXT("Did you hear? A draw! Well... the boy can play, I'll give him that. But that black car... someone planned this, son."), 11.f);
	}
}

void AMissionDzsokiVerseny::TickStep(int32 Step, float DeltaSeconds)
{
	using namespace DzsokiVerseny;
	const APawn* Player = GetPlayer();
	if (Step == GetInStep)
	{
		if (!Van)
		{
			return;
		}
		if (Van->IsWrecked())
		{
			Fail(TEXT("\u00D6sszet\u00F6rt a cimbalom"), TEXT("The cimbalom is wrecked"));
			return;
		}
		if (Player == Van.Get())
		{
			FinishStep();
		}
	}
	else if (Step == DriveStep)
	{
		TickDrive();
	}
	else if (Step == GoInStep)
	{
		const AMusicBars* Bars = AMusicBars::Find(GetWorld());
		if (Bars && Bars->GetInside() == AMusicBars::BarCafe)
		{
			FinishStep();
		}
	}
	else if (Step == LeaveStep)
	{
		const AMusicBars* Bars = AMusicBars::Find(GetWorld());
		if (!Bars || Bars->GetInside() != AMusicBars::BarCafe)
		{
			FinishStep();
		}
	}
}

void AMissionDzsokiVerseny::TickDrive()
{
	using namespace DzsokiVerseny;
	if (!Van)
	{
		return;
	}
	const APawn* Player = GetPlayer();
	const double Now = GetWorld()->GetTimeSeconds();

	// Knocks: every bump the van takes shakes the cimbalom.
	const int32 Bumps = Van->GetBumpCount();
	if (Bumps > BumpsSeen)
	{
		Hurt(BumpHurt * (Bumps - BumpsSeen));
		BumpsSeen = Bumps;
		if (HasFailed())
		{
			return;
		}
		if (Now - LastMoanAt > MoanEvery)
		{
			LastMoanAt = Now;
			const int32 Line = Moans++ % 3;
			if (Line == 0)
			{
				Say(DzsokiName, TEXT("Jaj, a h\u00FArjaim!"), TEXT("Oh, my strings!"), 3.f);
			}
			else if (Line == 1)
			{
				Say(DzsokiName, TEXT("Lassabban, fiam, lassabban!"), TEXT("Slower, son, slower!"), 3.f);
			}
			else
			{
				Say(DzsokiName, TEXT("Ezt a cimbalmot m\u00E9g az ap\u00E1m vette!"), TEXT("My father bought this cimbalom!"), 3.f);
			}
		}
	}
	if (Van->IsWrecked())
	{
		Fail(TEXT("\u00D6sszet\u00F6rt a cimbalom"), TEXT("The cimbalom is wrecked"));
		return;
	}

	// Out of the van: back in, and not too far from it.
	if (Player != Van.Get())
	{
		if (Player && FVector::Dist2D(Player->GetActorLocation(), Van->GetActorLocation()) > LeftBehind)
		{
			Fail(TEXT("Otthagytad a cimbalmot"), TEXT("You left the cimbalom behind"));
			return;
		}
		if (Now - LeftVanAt > RemindEvery)
		{
			LeftVanAt = Now;
			APestiHUD::Show(this, HintKey, 4.f, FColor(255, 200, 60), TEXT("\u00DClj vissza a furgonba!  (Get back in the van!)"));
		}
	}

	if (Way.Num() > 1)
	{
		TickRival(AlongWay(Van->GetActorLocation()));
	}

	// There: the van at the Rózsa's door, nearly still.
	if (FVector::Dist2D(Van->GetActorLocation(), CafeDoor) <= ArriveRadius && FMath::Abs(Van->ForwardSpeed) < ArriveSpeed)
	{
		FinishStep();
	}
}

void AMissionDzsokiVerseny::TickRival(double PlayerAlong)
{
	using namespace DzsokiVerseny;
	const double Total = WayAlong.Last();
	if (!Rival && !bRivalGone)
	{
		// A quarter of the way: the black car turns up behind them.
		if (PlayerAlong < Total * RivalFrom || GetPlayer() != Van.Get())
		{
			return;
		}
		const double From = FMath::Max(PlayerAlong - RivalBehind, 0.0);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		const FVector SpawnAt = ARaceRival::PointAt(Way, WayAlong, From) + FVector(0.0, 0.0, 200.0);
		Rival = GetWorld()->SpawnActor<ARaceRival>(ARaceRival::StaticClass(), SpawnAt, FRotator::ZeroRotator, Params);
		if (!Rival)
		{
			bRivalGone = true;
			return;
		}
		AddMissionActor(Rival.Get());
		Rival->Setup(Way, WayAlong, RivalTopSpeed, 0.0, RivalLook(), From);
		Rival->Go();
		Say(DzsokiName, TEXT("Az a fekete aut\u00F3... ut\u00E1nunk j\u00F6n! Ne hagyd, hogy elkapjon!"),
			TEXT("That black car... it's coming after us! Don't let it catch us!"), 5.f);
		return;
	}
	if (!Rival)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const double Apart = FVector::Dist2D(Rival->GetActorLocation(), Van->GetActorLocation());
	if (Rams >= MaxRams || Rival->HasFinished())
	{
		// Done with them: it drops back and is gone once out of the way.
		Rival->SetPlayerAlong(Rival->GetAlong() - RivalPush);
		if (Apart > RivalGoesAt)
		{
			Rival->Destroy();
			Rival = nullptr;
			bRivalGone = true;
			Say(DzsokiName, TEXT("Lemaradt. Valaki nem akarja, hogy oda\u00E9rj\u00FCnk..."),
				TEXT("It's dropped back. Someone doesn't want us to get there..."), 5.f);
		}
		return;
	}
	// Kept pushing on after the van.
	Rival->SetPlayerAlong(PlayerAlong + RivalPush);
	if (Apart < RamReach && Now - LastRamAt > RamEvery)
	{
		LastRamAt = Now;
		++Rams;
		const FVector Into = (Van->GetActorLocation() - Rival->GetActorLocation()).GetSafeNormal2D();
		const float Spin = (Rams % 2 == 0 ? 1.f : -1.f) * RamSpin;
		Van->Shove(Into * RamPush, Spin, Van->GetActorLocation() - Into * 200.0, RamDent);
		Hurt(RamHurt);
		if (!HasFailed() && Rams == 1)
		{
			Say(DzsokiName, TEXT("Nek\u00FCnk j\u00F6tt! Ki \u00FCl abban?!"), TEXT("It rammed us! Who's in that thing?!"), 4.f);
		}
	}
}

void AMissionDzsokiVerseny::Hurt(int32 Amount)
{
	using namespace DzsokiVerseny;
	Whole = FMath::Max(Whole - Amount, 0);
	Steps[DriveStep].GoalHu = FString::Printf(TEXT("Vidd el a cimbalmot a R\u00F3zsa k\u00E1v\u00E9h\u00E1zba, \u00F3vatosan! (\u00E9ps\u00E9g: %d%%)"), Whole);
	Steps[DriveStep].GoalEn = FString::Printf(TEXT("Take the cimbalom to the R\u00F3zsa k\u00E1v\u00E9h\u00E1z, gently! (condition: %d%%)"), Whole);
	if (Whole <= 0)
	{
		Say(DzsokiName, TEXT("V\u00E9ge... ennek a cimbalomnak v\u00E9ge."), TEXT("It's over... this cimbalom is finished."), 5.f);
		Fail(TEXT("\u00D6sszet\u00F6rt a cimbalom"), TEXT("The cimbalom is wrecked"));
	}
}

void AMissionDzsokiVerseny::SpawnCafeBand()
{
	using namespace MusicBarModel;
	const AMusicBars* Bars = AMusicBars::Find(GetWorld());
	if (!Bars)
	{
		return;
	}
	const FVector Room = Bars->GetRoomAt(AMusicBars::BarCafe);
	// Dzsoki at his cimbalom, Rózsi singing, his first fiddle: on the floor beside the stage.
	const FSpot Places[3] = {
		{ EPlayer::Cimbalom, FVector(1000.0, -450.0, 0.0), 180.0 },
		{ EPlayer::Singer, FVector(930.0, -290.0, 0.0), 200.0 },
		{ EPlayer::Fiddle, FVector(930.0, -620.0, 0.0), 160.0 },
	};
	for (const FSpot& Spot : Places)
	{
		const FTransform Place(FRotator(0.0, Spot.Yaw, 0.0), Room + Spot.At + FVector(0.0, 0.0, PersonModel::MiddleHeight));
		ABandPlayer* Bandsman = GetWorld()->SpawnActorDeferred<ABandPlayer>(ABandPlayer::StaticClass(), Place, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Bandsman)
		{
			continue;
		}
		Bandsman->SetPart(Spot.Player);
		Bandsman->SetOutfit(Spot.Player == EPlayer::Cimbalom ? DzsokiLook() : Spot.Player == EPlayer::Singer ? RozsiLook() : BandsmanLook(1, false));
		Bandsman->FinishSpawning(Place);
		Bandsman->SetPlaying(true);
		AddMissionActor(Bandsman);
		if (Spot.Player == EPlayer::Cimbalom)
		{
			CafeDzsoki = Bandsman;
		}
	}
}

void AMissionDzsokiVerseny::OnFailed()
{
	// Out of the van, so that trying again finds him on his feet; if he
	// cannot get out, the van stays rather than vanish under him.
	if (IsValid(Van.Get()) && GetPlayer() == Van.Get() && !Van->ForceDriverOut())
	{
		KeepAfterMission(Van.Get());
	}
}

bool AMissionDzsokiVerseny::GetRetrySpot(FVector& OutAt, double& OutYaw) const
{
	// Along the wall beyond Dzsoki's ring, looking at him; walking in starts it again.
	const FVector Sideways = FRotator(0.0, GiverYaw, 0.0).RotateVector(FVector(0.0, 1.0, 0.0));
	const FVector2D Spot = FVector2D(GiverAt + Sideways * (UStartRingComponent::Radius() + DzsokiVerseny::RetryOut));
	OutAt = FVector(Spot, GroundZ(Spot, GiverAt.Z) + PersonModel::MiddleHeight + 10.0);
	OutYaw = GiverYaw - 90.0;
	return true;
}

void AMissionDzsokiVerseny::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AMusicBars* Bars = AMusicBars::Find(GetWorld()))
	{
		Bars->SetDzsokiOut(false);
		Bars->SetRozsiOut(false);
	}
	Super::EndPlay(EndPlayReason);
}
