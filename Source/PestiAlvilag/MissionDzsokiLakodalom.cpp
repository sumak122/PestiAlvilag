// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionDzsokiLakodalom.h"

#include "BandPlayer.h"
#include "BandSound.h"
#include "Brawl.h"
#include "Cafe.h"
#include "DailyLifeModel.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "MusicBarModel.h"
#include "MusicBars.h"
#include "PersonModel.h"
#include "PestiAlvilagGameModeBase.h"
#include "PestiPerson.h"
#include "ProceduralMeshComponent.h"
#include "Ruffian.h"
#include "ShapeSet.h"
#include "StartRingComponent.h"
#include "StoryPerson.h"

namespace DzsokiLakodalom
{
	enum : int32 { TalkStep, FindStep, FightStep, BackStep, WeddingStep, LeaveStep };

	constexpr float TalkRadius = 250.f;
	// Sárközi's courtyard off Rákóczi tér: where he stands with his men, and which way they face (cm, degrees).
	const FVector2D SarkoziAt(13300.0, 48500.0);
	constexpr double SarkoziYaw = -90.0;
	const FVector2D ToughsBeside[2] = { FVector2D(60.0, -190.0), FVector2D(60.0, 190.0) };
	constexpr float FindRadius = 700.f;
	// The wedding: the courtyard on Népszínház utca, the party's middle and the way its band faces from (cm, degrees).
	const FVector2D WeddingAt(22678.0, 14300.0);
	constexpr double WeddingYaw = 155.0;
	// The fight: walking this far off ends it as lost (cm); two at once, the rest round him.
	constexpr double FightLeft = 6000.0;
	constexpr int32 AtOnce = 2;
	constexpr float FirstEager = 0.8f;
	constexpr float SecondEager = 0.45f;
	constexpr double RingRadius = 380.0;
	const double RingAngles[] = { 75.0, -75.0, 125.0, -125.0 };
	constexpr double TurnShare = 0.6;
	// Sárközi owns up this long after the last one goes down (s).
	constexpr double ConfessFor = 9.0;
	// The music: heard this far off, clear within this (cm).
	constexpr double HeardFar = 4500.0;
	constexpr double HeardClear = 1200.0;
	// Leaving the party: this far from its middle (cm).
	constexpr double PartyLeft = 3000.0;
	constexpr double RetryOut = 250.0;
	// Dzsoki leaves for the wedding once the player is this far from him (cm).
	constexpr double DzsokiGoes = 3000.0;
	constexpr float LampRadius = 1400.f;
	constexpr int32 Guests = 1932;

	const TCHAR* const DzsokiName = TEXT("Dzsoki");
	const TCHAR* const SarkoziName = TEXT("S\u00E1rk\u00F6zi Lajos");
	const TCHAR* const RozsiName = TEXT("R\u00F3zsi");

	/** Sárközi's two toughs. */
	inline PersonKit::FOutfit ToughLook(int32 Index)
	{
		PersonKit::FOutfit O;
		O.Height = 178.f + Index * 5.f;
		O.Build = 1.15f;
		O.Hat = PersonKit::EHat::FlatCap;
		O.Top = Index == 0 ? PersonKit::ETop::Jacket : PersonKit::ETop::Waistcoat;
		O.bTie = false;
		O.bScarf = Index == 0;
		O.bBoots = true;
		O.Beard = PersonKit::EBeard::Stubble;
		O.Coat = Index == 0 ? FLinearColor(0.12f, 0.10f, 0.07f) : FLinearColor(0.09f, 0.08f, 0.07f);
		O.Waistcoat = O.Coat;
		O.Shirt = FLinearColor(0.62f, 0.56f, 0.46f);
		O.Trousers = FLinearColor(0.07f, 0.07f, 0.06f);
		O.Scarf = FLinearColor(0.12f, 0.25f, 0.40f);
		O.HatColor = FLinearColor(0.10f, 0.09f, 0.08f);
		return O;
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
		// It moves with its owner: kept out of the ray-traced lighting and the distance fields.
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

AMissionDzsokiLakodalom::AMissionDzsokiLakodalom()
{
	MissionId = FName(Id);
	Reward = 2500;
	TitleHu = TEXT("A lakodalom");
	TitleEn = TEXT("The wedding");
	Number = 0;
	bSideStory = true;
}

APestiPerson* AMissionDzsokiLakodalom::PlayerOnFoot() const
{
	return Cast<APestiPerson>(GetPlayer());
}

FVector AMissionDzsokiLakodalom::PartyPoint(const FVector& Local) const
{
	const FVector Flat = PartyAt + FRotator(0.0, DzsokiLakodalom::WeddingYaw, 0.0).RotateVector(FVector(Local.X, Local.Y, 0.0));
	return FVector(Flat.X, Flat.Y, PartyAt.Z + Local.Z);
}

void AMissionDzsokiLakodalom::SetUpMission()
{
	using namespace DzsokiLakodalom;
	if (AMusicBars* Bars = AMusicBars::Find(GetWorld()))
	{
		Bars->SetDzsokiOut(true);
		GiverAt = Bars->GetGiverSpot();
		GiverYaw = Bars->GetStreetYaw(AMusicBars::BarTavern);
	}
	Dzsoki = SpawnForMission<AStoryPerson>(GiverAt + FVector(0.0, 0.0, PersonModel::MiddleHeight), GiverYaw);
	if (Dzsoki)
	{
		Dzsoki->SetOutfit(MusicBarModel::DzsokiStreetLook());
	}
	PartyAt = FVector(WeddingAt, GroundZ(WeddingAt));
	const FVector SarkoziSpot(SarkoziAt, GroundZ(SarkoziAt));

	FMissionStep Talk;
	Talk.GoalHu = TEXT("Besz\u00E9lj Dzsokival a Feh\u00E9r Galamb el\u0151tt");
	Talk.GoalEn = TEXT("Talk to Dzsoki outside the Feh\u00E9r Galamb");
	Talk.Target = GiverAt;
	Talk.Radius = TalkRadius;
	Talk.bPressE = true;
	Talk.SceneSeconds = 11.f;
	Talk.SceneWith = Dzsoki.Get();
	Talk.Place = TEXT("V\u00E1s\u00E1r utca");
	Steps.Add(Talk);
	bStartsAtRing = true;
	StartLetter = TEXT("D");

	FMissionStep FindHim;
	FindHim.GoalHu = TEXT("Keresd meg S\u00E1rk\u00F6zi Lajost a R\u00E1k\u00F3czi t\u00E9ri udvarban");
	FindHim.GoalEn = TEXT("Find S\u00E1rk\u00F6zi Lajos in the courtyard off R\u00E1k\u00F3czi t\u00E9r");
	FindHim.Target = SarkoziSpot;
	FindHim.Radius = FindRadius;
	FindHim.SceneSeconds = 8.f;
	FindHim.Place = TEXT("R\u00E1k\u00F3czi t\u00E9r");
	Steps.Add(FindHim);

	FMissionStep Fight;
	Fight.GoalHu = TEXT("Verd el S\u00E1rk\u00F6zit \u00E9s az embereit");
	Fight.GoalEn = TEXT("Beat S\u00E1rk\u00F6zi and his men");
	Fight.Target = SarkoziSpot;
	Fight.bManual = true;
	Fight.bGuide = false;
	Steps.Add(Fight);

	FMissionStep Back;
	Back.GoalHu = TEXT("Vidd meg a h\u00EDrt Dzsokinak a Feh\u00E9r Galambhoz");
	Back.GoalEn = TEXT("Take the news to Dzsoki at the Feh\u00E9r Galamb");
	Back.Target = GiverAt;
	Back.Radius = TalkRadius;
	Back.bPressE = true;
	Back.SceneSeconds = 11.f;
	Back.SceneWith = Dzsoki.Get();
	Back.Place = TEXT("V\u00E1s\u00E1r utca");
	Steps.Add(Back);

	FMissionStep Wedding;
	Wedding.GoalHu = TEXT("Menj a lakodalomba a N\u00E9psz\u00EDnh\u00E1z utcai udvarba, \u00E9s k\u00F6sz\u00F6ntsd a menyasszonyt");
	Wedding.GoalEn = TEXT("Go to the wedding in the courtyard on N\u00E9psz\u00EDnh\u00E1z utca and greet the bride");
	Wedding.Target = PartyPoint(MusicBarModel::BrideSpot());
	Wedding.Radius = TalkRadius;
	Wedding.bPressE = true;
	Wedding.SceneSeconds = 11.f;
	Wedding.Place = TEXT("N\u00E9psz\u00EDnh\u00E1z utca");
	Steps.Add(Wedding);

	FMissionStep Leave;
	Leave.GoalHu = TEXT("Mulass, ameddig kedved tartja");
	Leave.GoalEn = TEXT("Enjoy the party as long as you like");
	Leave.Target = PartyAt;
	Leave.bManual = true;
	Leave.bGuide = false;
	Steps.Add(Leave);
}

void AMissionDzsokiLakodalom::OnStepStarted(int32 Step)
{
	using namespace DzsokiLakodalom;
	if (Step == FindStep)
	{
		SpawnSarkozi();
		if (Sarkozi)
		{
			Steps[FindStep].SceneWith = Sarkozi.Get();
		}
	}
	else if (Step == FightStep)
	{
		Steps[FightStep].GoalHu = TEXT("Verd el S\u00E1rk\u00F6zit \u00E9s az embereit");
		Steps[FightStep].GoalEn = TEXT("Beat S\u00E1rk\u00F6zi and his men");
	}
	else if (Step == WeddingStep)
	{
		SpawnWedding();
		if (Bride)
		{
			Steps[WeddingStep].SceneWith = Bride.Get();
		}
	}
}

void AMissionDzsokiLakodalom::OnStepDone(int32 Step)
{
	using namespace DzsokiLakodalom;
	const APawn* Player = GetPlayer();
	if (Step == TalkStep)
	{
		if (Dzsoki && Player)
		{
			Dzsoki->FaceTowards(Player->GetActorLocation());
		}
		Say(DzsokiName,
			TEXT("Megvan az aranyfog\u00FA: S\u00E1rk\u00F6zi Lajos, a harmadik pr\u00EDm\u00E1s! \u0150 usz\u00EDtott egym\u00E1sra minket, hogy \u0151 j\u00E1tsszon a R\u00F3zs\u00E1ban. A R\u00E1k\u00F3czi t\u00E9r m\u00F6g\u00F6tti udvarban tany\u00E1zik. Szedd ki bel\u0151le az igazat, fiam!"),
			TEXT("I've got the gold tooth: S\u00E1rk\u00F6zi Lajos, the third bandleader! He set us at each other's throats so he could play at the R\u00F3zsa. He hangs about in the courtyard behind R\u00E1k\u00F3czi t\u00E9r. Get the truth out of him, son!"), 11.f);
	}
	else if (Step == FindStep)
	{
		if (Sarkozi && Player)
		{
			Sarkozi->SetActorRotation(FRotator(0.0, (Player->GetActorLocation() - Sarkozi->GetActorLocation()).Rotation().Yaw, 0.0));
		}
		Say(SarkoziName,
			TEXT("Nocsak, Dzsoki kis fut\u00E1rja! Hallom, eg\u00E9sz este a cimbalm\u00E1t cipelted. Fi\u00FAk, mutass\u00E1tok meg neki, merre van a kij\u00E1rat!"),
			TEXT("Well now, Dzsoki's little errand boy! I hear you spent the evening carting his cimbalom about. Lads, show him the way out!"), 7.f);
	}
	else if (Step == BackStep)
	{
		if (Dzsoki && Player)
		{
			Dzsoki->FaceTowards(Player->GetActorLocation());
		}
		Say(DzsokiName,
			TEXT("S\u00E1rk\u00F6zi! Tudtam! H\u00E1t akkor nincs mi\u00E9rt haragudnom arra a fi\u00FAra. Gyuszi megk\u00E9rte R\u00F3zsi kez\u00E9t, \u00E9s \u00E9n odaadtam. Ma este lakodalom a N\u00E9psz\u00EDnh\u00E1z utcai udvarban, \u00E9s te vagy a d\u00EDszvend\u00E9g!"),
			TEXT("S\u00E1rk\u00F6zi! I knew it! Then I've no quarrel with the boy. Gyuszi asked for R\u00F3zsi's hand, and I gave it. Tonight there's a wedding in the courtyard on N\u00E9psz\u00EDnh\u00E1z utca, and you're the guest of honour!"), 11.f);
	}
	else if (Step == WeddingStep)
	{
		Say(RozsiName,
			TEXT("H\u00E1t elj\u00F6tt\u00E9l! Ap\u00E1m azt mondja, n\u00E9lk\u00FCled ma is egym\u00E1st marn\u00E1k Gyuszival. Igy\u00E1l, t\u00E1ncolj, ma mindenki a vend\u00E9g\u00FCnk!"),
			TEXT("So you came! Father says without you he and Gyuszi would still be at each other's throats. Drink, dance, tonight everyone is our guest!"), 11.f);
	}
}

void AMissionDzsokiLakodalom::TickStep(int32 Step, float DeltaSeconds)
{
	using namespace DzsokiLakodalom;
	if (Step == FightStep)
	{
		TickFight();
	}
	else if (Step == WeddingStep)
	{
		// Dzsoki has gone on ahead to his cimbalom, once the player is off.
		const APawn* Player = GetPlayer();
		if (!bDzsokiLeft && Dzsoki && Player && FVector::Dist2D(Player->GetActorLocation(), GiverAt) > DzsokiGoes)
		{
			bDzsokiLeft = true;
			Dzsoki->SetInWorld(false);
		}
	}
	else if (Step == LeaveStep)
	{
		const APawn* Player = GetPlayer();
		if (Player && FVector::Dist2D(Player->GetActorLocation(), PartyAt) > PartyLeft)
		{
			FinishStep();
		}
	}
}

void AMissionDzsokiLakodalom::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	// The wedding band, louder as he comes near.
	if (Music)
	{
		const APawn* Player = GetPlayer();
		const double Apart = Player ? FVector::Dist2D(Player->GetActorLocation(), PartyAt) : DzsokiLakodalom::HeardFar;
		const float Near = static_cast<float>(FMath::Clamp(1.0 - Apart / DzsokiLakodalom::HeardFar, 0.0, 1.0));
		const float Muffled = static_cast<float>(FMath::Clamp((Apart - DzsokiLakodalom::HeardClear) / (DzsokiLakodalom::HeardFar - DzsokiLakodalom::HeardClear), 0.0, 1.0));
		Music->SetHeard(Near * Near, Muffled * 0.6f);
	}
}

void AMissionDzsokiLakodalom::SpawnSarkozi()
{
	using namespace DzsokiLakodalom;
	const FRotator Facing(0.0, SarkoziYaw, 0.0);
	for (int32 k = 0; k < 3; ++k)
	{
		const FVector2D Spot = k == 0 ? SarkoziAt : SarkoziAt + FVector2D(Facing.RotateVector(FVector(ToughsBeside[k - 1], 0.0)));
		const FTransform Place(Facing, FVector(Spot, GroundZ(Spot) + PersonModel::MiddleHeight + 10.0));
		ARuffian* Man = GetWorld()->SpawnActorDeferred<ARuffian>(ARuffian::StaticClass(), Place, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Man)
		{
			continue;
		}
		Man->Kind = k == 0 ? ERuffian::Sarkozi : ERuffian::Hired;
		Man->StreetDress = k == 0 ? MusicBarModel::SarkoziLook() : ToughLook(k - 1);
		Man->FinishSpawning(Place);
		AddMissionActor(Man);
		if (k == 0)
		{
			Sarkozi = Man;
			// His gold tooth.
			const TArray<TObjectPtr<UProceduralMeshComponent>>& Pieces = Man->GetPieces();
			if (Pieces.IsValidIndex(PersonKit::Head) && Pieces[PersonKit::Head])
			{
				PersonKit::FPiece Tooth;
				MusicBarModel::GoldTooth(Tooth);
				AttachShape(Man, Pieces[PersonKit::Head].Get(), BaseMaterial, Tooth, MusicBarModel::GoldToothAt(Man->StreetDress), FRotator::ZeroRotator);
			}
		}
		else
		{
			Toughs.Add(Man);
		}
	}
}

void AMissionDzsokiLakodalom::TickFight()
{
	using namespace DzsokiLakodalom;
	APestiPerson* Person = PlayerOnFoot();
	const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	const APawn* Player = GetPlayer();
	if (!Sarkozi)
	{
		return;
	}
	if (Game && (Game->IsFainted() || Game->GetHealth() <= 0.f))
	{
		Fail(TEXT("Ki\u00FCt\u00F6ttek"), TEXT("You were knocked out"));
		return;
	}
	if (!Player || FVector::Dist2D(Player->GetActorLocation(), Sarkozi->GetActorLocation()) > FightLeft)
	{
		Fail(TEXT("Elmenek\u00FClt\u00E9l"), TEXT("You ran off"));
		return;
	}

	TArray<ARuffian*> Standing;
	for (ARuffian* Man : Toughs)
	{
		if (Man && !Man->IsBeaten())
		{
			Standing.Add(Man);
		}
	}
	// Sárközi lets his men go first.
	if (!Sarkozi->IsBeaten())
	{
		Standing.Add(Sarkozi.Get());
	}

	// All down: Sárközi owns up, and it's over.
	if (Standing.Num() == 0)
	{
		if (WonAt < 0.0)
		{
			WonAt = Now;
			if (Person && Person->GetAct() != Brawl::EAct::None)
			{
				Person->EndFight();
			}
			Say(SarkoziName,
				TEXT("El\u00E9g, el\u00E9g! Igen, \u00E9n fizettem a k\u00F6lyk\u00F6t az \u00FCt\u0151k\u00E9rt, \u00E9n k\u00FCldtem a leg\u00E9nyeket, \u00E9s az eny\u00E9m volt a fekete aut\u00F3 is. A R\u00F3zs\u00E1t akartam magamnak..."),
				TEXT("Enough, enough! Yes, I paid the lad for the hammers, I sent the toughs, and the black car was mine too. I wanted the R\u00F3zsa for myself..."), static_cast<float>(ConfessFor));
			Steps[FightStep].GoalHu = TEXT("S\u00E1rk\u00F6zi bevallotta");
			Steps[FightStep].GoalEn = TEXT("S\u00E1rk\u00F6zi owned up");
		}
		else if (Now - WonAt >= ConfessFor)
		{
			FinishStep();
		}
		return;
	}
	if (!Person || Person->IsRiding())
	{
		return;
	}
	if (!bFightOn)
	{
		bFightOn = true;
		for (ARuffian* Man : Standing)
		{
			Man->Circle(Person, Man->GetActorLocation());
		}
	}

	// Two go for him; the rest stand round him with their fists up.
	const double PersonYaw = Person->GetActorRotation().Yaw;
	const FVector Middle = Person->GetActorLocation();
	for (int32 k = AtOnce; k < Standing.Num(); ++k)
	{
		const int32 Round = k - AtOnce;
		const double Angle = PersonYaw + RingAngles[Round % static_cast<int32>(UE_ARRAY_COUNT(RingAngles))];
		Standing[k]->Circle(Person, Middle + FRotator(0.0, Angle, 0.0).RotateVector(FVector::ForwardVector) * RingRadius);
	}
	ARuffian* Nearest = nullptr;
	double NearestApart = TNumericLimits<double>::Max();
	for (int32 k = 0; k < FMath::Min(AtOnce, Standing.Num()); ++k)
	{
		Standing[k]->Attack(Person, k == 0 ? FirstEager : SecondEager);
		const double Apart = FVector::Dist2D(Standing[k]->GetActorLocation(), Middle);
		if (Apart < NearestApart)
		{
			NearestApart = Apart;
			Nearest = Standing[k];
		}
	}

	// He faces the nearest man coming at him, and turns to another who gets much closer.
	ARuffian* Facing = Cast<ARuffian>(Person->GetFoe());
	const bool bFacingAttacker = Facing && Facing->IsAttacking() && !Facing->IsBeaten();
	if (!Person->IsFighting())
	{
		Person->StartFight(Nearest);
	}
	else if (Nearest && (!bFacingAttacker
		|| (Nearest != Facing && NearestApart < FVector::Dist2D(Facing->GetActorLocation(), Middle) * TurnShare)))
	{
		const Brawl::EAct Doing = Person->GetAct();
		if (Doing != Brawl::EAct::Holding && Doing != Brawl::EAct::Knee && Doing != Brawl::EAct::Held)
		{
			Person->SetFoe(Nearest);
		}
	}
	Steps[FightStep].GoalHu = FString::Printf(TEXT("Verd el S\u00E1rk\u00F6zit \u00E9s az embereit (%d maradt)"), Standing.Num());
	Steps[FightStep].GoalEn = FString::Printf(TEXT("Beat S\u00E1rk\u00F6zi and his men (%d left)"), Standing.Num());
}

void AMissionDzsokiLakodalom::SpawnWedding()
{
	using namespace MusicBarModel;
	const double PartyYaw = DzsokiLakodalom::WeddingYaw;

	// The feast itself, and its lanterns lit after dark.
	if (AShapeSet* Set = SpawnForMission<AShapeSet>(PartyAt, 0.0))
	{
		TArray<FShape> Shapes;
		TArray<FVector> Lamps;
		BuildWedding(Shapes, FVector::ZeroVector, PartyYaw, &Lamps);
		Set->AddShapes(Shapes);
		for (const FVector& Lamp : Lamps)
		{
			Set->AddLamp(Lamp, DzsokiLakodalom::LampRadius);
		}
	}

	// Both bands together on the planks: Gyuszi leading, Dzsoki at his cimbalom.
	int32 Seed = 20;
	for (const FSpot& Spot : WeddingSpots())
	{
		const FTransform Place(FRotator(0.0, PartyYaw + Spot.Yaw, 0.0), PartyPoint(Spot.At) + FVector(0.0, 0.0, PersonModel::MiddleHeight));
		ABandPlayer* Bandsman = GetWorld()->SpawnActorDeferred<ABandPlayer>(ABandPlayer::StaticClass(), Place, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Bandsman)
		{
			continue;
		}
		PersonKit::FOutfit Clothes;
		switch (Spot.Player)
		{
		case EPlayer::Cimbalom: Clothes = DzsokiLook(); break;
		case EPlayer::Fiddle: Clothes = GyusziLook(); break;
		case EPlayer::Second: Clothes = BandsmanLook(Seed + 3, false); break;
		case EPlayer::Bass: Clothes = BandsmanLook(Seed + 4, true); break;
		default: Clothes = BandsmanLook(Seed + 2, true); break;
		}
		Bandsman->SetPart(Spot.Player);
		Bandsman->SetOutfit(Clothes);
		Bandsman->FinishSpawning(Place);
		Bandsman->SetPlaying(true);
		AddMissionActor(Bandsman);
	}

	// The bride before the band, in white with a veil, the flowers held before her.
	PersonKit::FOutfit Look = RozsiLook();
	Look.Coat = FLinearColor(0.92f, 0.91f, 0.88f);
	Look.Shoes = FLinearColor(0.85f, 0.84f, 0.80f);
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Bride = GetWorld()->SpawnActor<AStoryPerson>(AStoryPerson::StaticClass(), PartyPoint(BrideSpot()) + FVector(0.0, 0.0, PersonModel::MiddleHeight), FRotator(0.0, PartyYaw + 180.0, 0.0), Params);
	AddMissionActor(Bride.Get());
	if (Bride)
	{
		Bride->SetOutfit(Look);
		const TArray<TObjectPtr<UProceduralMeshComponent>>& Pieces = Bride->GetPieces();
		if (Pieces.IsValidIndex(PersonKit::Head) && Pieces[PersonKit::Head])
		{
			PersonKit::FPiece VeilShape;
			DailyLifeModel::Veil(VeilShape, Look.Height);
			DzsokiLakodalom::AttachShape(Bride.Get(), Pieces[PersonKit::Head].Get(), BaseMaterial, VeilShape,
				DailyLifeModel::HeadMiddle(Look) - PersonKit::HeadPivot(Look.Height), FRotator::ZeroRotator);
		}
		if (Pieces.IsValidIndex(PersonKit::ForearmRight) && Pieces[PersonKit::ForearmRight])
		{
			// The right forearm bent up before her (the walk only swings the upper arm).
			Pieces[PersonKit::ForearmRight]->SetRelativeRotation(FRotator(90.0, 0.0, 0.0));
			PersonKit::FPiece BouquetShape;
			DailyLifeModel::Bouquet(BouquetShape);
			DzsokiLakodalom::AttachShape(Bride.Get(), Pieces[PersonKit::ForearmRight].Get(), BaseMaterial, BouquetShape,
				DailyLifeModel::HandOnForearm(1.0, Look.Height), DailyLifeModel::HoldUpright(90.f));
		}
	}

	// The guests on the benches, facing the tables.
	FRandomStream Random(DzsokiLakodalom::Guests);
	int32 Index = 0;
	for (const FVector& Seat : WeddingSeats())
	{
		const double Turn = PartyYaw + Seat.Z;
		const FVector At = PartyPoint(FVector(Seat.X, Seat.Y, 0.0)) + FVector(0.0, 0.0, PersonModel::SeatedMiddle);
		// Set down on the bench as they are, not pushed off it.
		if (ACafeGuest* Guest = GetWorld()->SpawnActor<ACafeGuest>(ACafeGuest::StaticClass(), At, FRotator(0.0, Turn, 0.0), Params))
		{
			AddMissionActor(Guest);
			PersonKit::FOutfit Clothes = DailyLifeModel::GuestLook(Random, Index % 2 == 0);
			Clothes.bSeated = true;
			Guest->SetOutfit(Clothes);
		}
		++Index;
	}

	// The music, made in code like the bars' (heard by distance in Tick).
	Music = NewObject<UBandSound>(this);
	Music->SetupAttachment(GetRootComponent());
	Music->SetSmart(false);
	Music->RegisterComponent();
	AddInstanceComponent(Music);
	Music->SetWorldLocation(PartyAt);
	Music->SetHeard(0.f, 1.f);
	Music->Start();
	Music->SetPlaying(true);
}

void AMissionDzsokiLakodalom::OnFailed()
{
	if (APestiPerson* Person = PlayerOnFoot())
	{
		if (Person->GetAct() != Brawl::EAct::None)
		{
			Person->EndFight();
		}
	}
	for (ARuffian* Man : Toughs)
	{
		if (Man && Man->IsFighting())
		{
			Man->EndFight();
		}
	}
	if (Sarkozi && Sarkozi->IsFighting())
	{
		Sarkozi->EndFight();
	}
}

bool AMissionDzsokiLakodalom::GetRetrySpot(FVector& OutAt, double& OutYaw) const
{
	// Along the wall beyond Dzsoki's ring, looking at him; walking in starts it again.
	const FVector Sideways = FRotator(0.0, GiverYaw, 0.0).RotateVector(FVector(0.0, 1.0, 0.0));
	const FVector2D Spot = FVector2D(GiverAt + Sideways * (UStartRingComponent::Radius() + DzsokiLakodalom::RetryOut));
	OutAt = FVector(Spot, GroundZ(Spot, GiverAt.Z) + PersonModel::MiddleHeight + 10.0);
	OutYaw = GiverYaw - 90.0;
	return true;
}

void AMissionDzsokiLakodalom::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APestiPerson* Person = PlayerOnFoot())
	{
		if (Person->GetAct() != Brawl::EAct::None)
		{
			Person->EndFight();
		}
	}
	if (AMusicBars* Bars = AMusicBars::Find(GetWorld()))
	{
		Bars->SetDzsokiOut(false);
	}
	Super::EndPlay(EndPlayReason);
}
