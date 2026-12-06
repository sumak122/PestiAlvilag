// Fill out your copyright notice in the Description page of Project Settings.


#include "PestiAlvilagGameModeBase.h"

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "StartRingComponent.h"
#include "Cafe.h"
#include "CityDetails.h"
#include "DanubeQuay.h"
#include "SoundSpots.h"
#include "GarayModel.h"
#include "GarayYard.h"
#include "StableYard.h"
#include "TrotTrack.h"
#include "TrotRaces.h"
#include "TrotTrackModel.h"
#include "StableYardModel.h"
#include "BoxingYard.h"
#include "BoxingYardModel.h"
#include "LaciOrders.h"
#include "NightRaces.h"
#include "PistaRuns.h"
#include "VargaRuns.h"
#include "LaciYard.h"
#include "LaciYardModel.h"
#include "DailyLife.h"
#include "FiakerStand.h"
#include "MotorbikeParking.h"
#include "LorryParking.h"
#include "HandCarts.h"
#include "FireStation.h"
#include "DayNight.h"
#include "HomeDoor.h"
#include "Bicycle.h"
#include "HorseCart.h"
#include "KeletiEagle.h"
#include "KeletiStation.h"
#include "Knockables.h"
#include "Lighters.h"
#include "MarketHall.h"
#include "Camera/PlayerCameraManager.h"
#include "Kismet/GameplayStatics.h"
#include "MissionPrologue.h"
#include "MissionUzenet.h"
#include "MissionZsebtolvaj.h"
#include "MissionZsibvasar.h"
#include "MissionFelmondas.h"
#include "MissionKifutofiu.h"
#include "MissionElsoAuto.h"
#include "MissionBunda.h"
#include "BozsiHouseModel.h"
#include "FleaMarket.h"
#include "FurrierModel.h"
#include "ShapeSet.h"
#include "StoryPerson.h"
#include "Nepszinhaz.h"
#include "Pedestrians.h"
#include "Pigeons.h"
#include "Animals.h"
#include "ChimneySmoke.h"
#include "Weather.h"
#include "PolicePatrols.h"
#include "PoliceChase.h"
#include "Mission.h"
#include "PestiCar.h"
#include "PestiHud.h"
#include "PestiMenu.h"
#include "PestiPerson.h"
#include "StreetFights.h"
#include "MusicBars.h"
#include "Eateries.h"
#include "CarjackedDriver.h"
#include "LighterModel.h"
#include "StreetName.h"
#include "PestiSaveGame.h"
#include "PestiTaxi.h"
#include "StreetFurniture.h"
#include "TaxiCompany.h"
#include "TaxiRides.h"
#include "TramRides.h"
#include "FoodMenus.h"
#include "TrafficManager.h"
#include "Garage.h"
#include "GarageModel.h"
#include "MissionHirdetes.h"
#include "MissionKulcs.h"
#include "MissionOverall.h"
#include "MissionMedve.h"
#include "MissionEjszaka.h"
#include "Tailor.h"
#include "TailorModel.h"
#include "Tattersall.h"

namespace PestiStart
{
	// The Népszínház stood on the Corvin side of Blaha Lujza tér, its front
	// towards the west (cm, X east, Y south).
	const FVector2D TheatreAt(-3600.f, 200.f);
	constexpr float TheatreYaw = 180.f;

	// The player's car is parked on the square in front of it.
	const FVector2D CarAt(-8600.f, 2600.f);
	constexpr float Yaw = -23.f;

	// Bözsi néni's street door on the north side of Népszínház utca, between
	// Kun utca and Teleki tér, facing the street.
	const FVector2D HomeDoorAt(58392.f, 21268.f);
	constexpr float HomeDoorYaw = 108.6f;
	// A bicycle stands this far out from the door and along the wall to its right (cm).
	constexpr double BikeOut = 90.0;
	constexpr double BikeAlong = 260.0;
	// The coffee house, on the south side of Tisza Kálmán tér looking over
	// the park: the left end of its front on the house wall, facing the square.
	const FVector2D CafeAt(62184.0, 14956.0);
	constexpr double CafeYaw = -110.3;
	// Things put against a house wall find the ground this far out on the
	// pavement, so the drop from the sky misses the cornice above them.
	constexpr double WallProbe = 200.0;
	inline FVector2D OutFrom(const FVector2D& ProbeSpot, double ProbeYaw)
	{
		return ProbeSpot + FVector2D(FRotator(0.0, ProbeYaw, 0.0).Vector()) * WallProbe;
	}
	const FName Prologue(TEXT("Prologue"));
	const FName Uzenet(TEXT("Uzenet"));
	const FName Zsebtolvaj(TEXT("Zsebtolvaj"));
	// "Zsibvasar2": the first test build paid mission 4 at the crates, before the
	// ruffians fight was in it; a new name has those saves play it again whole.
	const FName Zsibvasar(TEXT("Zsibvasar2"));
	const FName Felmondas(TEXT("Felmondas"));
	const FName Kifutofiu(TEXT("Kifutofiu"));
	const FName ElsoAuto(TEXT("ElsoAuto"));
	const FName Bunda(TEXT("Bunda"));

	// Act 1 in order, for the menu's mission list (JumpToMission).
	const FName* const ActOne[] = { &Prologue, &Uzenet, &Zsebtolvaj, &Zsibvasar, &Felmondas, &Kifutofiu, &ElsoAuto, &Bunda };
	constexpr int32 ActOneCount = static_cast<int32>(UE_ARRAY_COUNT(ActOne));
	// The car show missions (the black Mercedes SSK), Laci's after act 1 once
	// all his night races are won; in the menu's list after act 1.
	const FName Hirdetes(TEXT("Hirdetes"));
	const FName Kulcs(TEXT("Kulcs"));
	const FName Overall(TEXT("Overall"));
	const FName Medve(TEXT("Medve"));
	const FName Ejszaka(TEXT("Ejszaka"));
	const FName* const ShowChain[] = { &Hirdetes, &Kulcs, &Overall, &Medve, &Ejszaka };
	constexpr int32 ShowChainCount = static_cast<int32>(UE_ARRAY_COUNT(ShowChain));
	// The mission the next level start jumps to (1 to 8 act 1, then the car show's), or 0 for none.
	int32 PendingJump = 0;
	// After a jump: how long to wait for the mission's ring (s), and how far
	// out from the ring the player stands (cm), so it counts when he walks in.
	constexpr double RingWait = 10.0;
	constexpr double RingStandOff = 260.0;
	// The fight points note (AddFightPoints): its key on the screen, how long
	// it stays, and the gap (s) after which points start a new count.
	constexpr int32 PointsNoteKey = 61;
	constexpr float PointsNoteSeconds = 4.f;
	constexpr double PointsNoteGap = 6.0;
	// The street name note (AddRenown): its key and how long it stays.
	constexpr int32 RenownNoteKey = 63;
	constexpr float RenownNoteSeconds = 4.f;
	// Passers-by greet him now and then (s between, at the least and most),
	// from this near (cm); Bözsi néni speaks up when he comes this near her
	// stall, at most this often (s).
	constexpr double GreetGapMin = 25.0;
	constexpr double GreetGapMax = 50.0;
	constexpr double GreetReach = 400.0;
	constexpr double BozsiReach = 300.0;
	constexpr double BozsiGap = 120.0;
	// A new rank is announced this long after it is reached (s).
	constexpr double RankAnnounceDelay = 6.5;
	// News and gossip: the deeds remembered, and the hour the morning paper comes out.
	constexpr int32 DeedsKept = 12;
	constexpr float PaperOutHour = 6.f;

	// The built houses and shops made of basic shapes, found again by these names.
	const FName BozsiHouseKey(TEXT("BozsiHouse"));
	const FName FurrierKey(TEXT("Furrier"));
	// The street door the raid's escape comes out of, on Tisza Kálmán tér.
	const FName ExitDoorKey(TEXT("ExitDoor"));
	// A plain door where the home door is not: the attic before the end of act 1, Bözsi's street door after.
	const FName SpareDoorKey(TEXT("SpareDoor"));
	// Bözsi néni at her flea market stall (gone after the raid).
	const TCHAR* const BozsiName = TEXT("B\u00f6zsi n\u00e9ni");

	/** Puts up a set of shapes, its lamps and its lettering at At, turned by SetYaw. */
	inline void PutUpShapeSet(UWorld* World, FName Key, const FVector& At, double SetYaw, const TArray<MarketModel::FShape>& Shapes,
		const TArray<BozsiHouseModel::FLamp>& Lamps, const TArray<BozsiHouseModel::FSign>& Signs)
	{
		AShapeSet* Set = World->SpawnActor<AShapeSet>(AShapeSet::StaticClass(), At, FRotator(0.0, SetYaw, 0.0));
		if (!Set)
		{
			return;
		}
		Set->SetKey(Key);
		Set->AddShapes(Shapes);
		for (const BozsiHouseModel::FLamp& Lamp : Lamps)
		{
			Set->AddLamp(Lamp.At, Lamp.Radius);
		}
		for (const BozsiHouseModel::FSign& Sign : Signs)
		{
			Set->AddSign(Sign.Text, Sign.At, Sign.Yaw, Sign.Height, Sign.Color);
		}
	}

	// The next story mission starts a little after the last one is passed.
	constexpr float NextMissionDelay = 8.f;

	// Fainting: the picture goes dark, and he comes round at home (or back
	// at the station before he has a home), a pengő poorer for the doctor.
	constexpr float FaintFade = 1.5f;
	constexpr float FaintDark = 2.5f;
	constexpr int32 DoctorFee = 100;

	// The taxi company's kiosk west of the square, two of its taxis waiting
	// on the open ground beside it.
	const FVector2D TaxiCompanyAt(-12000.f, 3100.f);
	const FVector2D TaxiAt[] = { FVector2D(-10400.f, 2500.f), FVector2D(-11100.f, 2500.f) };
	// The special taxi for regulars waits closest to the kiosk.
	const FVector2D DeluxeTaxiAt(-11800.f, 2500.f);

	// Below this speed next to a police car counts as being caught (cm/s).
	constexpr float CaughtSpeed = 300.f;
	constexpr int32 MaxWantedLevel = 3;

	// Out of police sight this long, they search round where they last saw
	// him, in a circle this wide at one, two and three stars (cm); out of the
	// circle and unseen this long, they have lost him (s).
	constexpr float SearchAfter = 1.5f;
	const float SearchRadius[] = { 15000.f, 22000.f, 30000.f };
	constexpr float LostOutsideAfter = 4.f;
	// How long out of sight loses them, against EscapeTime, at one, two and three stars.
	const float EscapeShare[] = { 0.75f, 1.f, 1.5f };
	// Hiding in a courtyard gateway the time out of sight runs this much faster.
	constexpr float HideRate = 2.f;
	// Caught: the fine per star (fillér), hírnév lost per star, the fade and
	// the dark, and the hours he spends in the cells.
	constexpr int32 FinePerStar = 200;
	constexpr int32 RenownLostPerStar = 2;
	// Beaten down by a constable he is taken in with this share of his health back.
	constexpr float BeatenByPoliceHealth = 0.4f;
	constexpr float BustedFade = 1.2f;
	constexpr float BustedDark = 2.5f;
	constexpr float CellHours = 6.f;
}

APestiAlvilagGameModeBase::APestiAlvilagGameModeBase()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = APestiPerson::StaticClass();
	HUDClass = APestiHUD::StaticClass();
}

void APestiAlvilagGameModeBase::SpawnDeluxeTaxi()
{
	if (TActorIterator<APestiDeluxeTaxi>(GetWorld()))
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Location(PestiStart::DeluxeTaxiAt, GroundZ(PestiStart::DeluxeTaxiAt) + 150.0);
	GetWorld()->SpawnActor<APestiDeluxeTaxi>(APestiDeluxeTaxi::StaticClass(), Location, FRotator::ZeroRotator, Params);
}

APestiAlvilagGameModeBase* APestiAlvilagGameModeBase::Get(const UObject* WorldContextObject)
{
	return Cast<APestiAlvilagGameModeBase>(UGameplayStatics::GetGameMode(WorldContextObject));
}

void APestiAlvilagGameModeBase::StartPlay()
{
	Super::StartPlay();

	// The clock, the sun and the moon, before anything that lights up at night.
	ADayNight::Get(GetWorld());

	SpawnLandmarks();

	// Put up the taxi company and its taxis unless the level already has one.
	if (!TActorIterator<ATaxiCompany>(GetWorld()))
	{
		const FVector Location(PestiStart::TaxiCompanyAt, GroundZ(PestiStart::TaxiCompanyAt));
		GetWorld()->SpawnActor<ATaxiCompany>(ATaxiCompany::StaticClass(), Location, FRotator::ZeroRotator);

		FActorSpawnParameters TaxiParams;
		TaxiParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		for (const FVector2D& At : PestiStart::TaxiAt)
		{
			const FVector TaxiLocation(At, GroundZ(At) + 150.0);
			GetWorld()->SpawnActor<APestiTaxi>(APestiTaxi::StaticClass(), TaxiLocation, FRotator::ZeroRotator, TaxiParams);
		}
	}

	// The player's home door: Bözsi néni's, and after act 1 the attic room's.
	if (!TActorIterator<AHomeDoor>(GetWorld()))
	{
		const FVector2D DoorAt = HomeDoorSpot();
		const FVector Location(DoorAt, GroundZ(PestiStart::OutFrom(DoorAt, HomeDoorFacing())));
		GetWorld()->SpawnActor<AHomeDoor>(AHomeDoor::StaticClass(), Location, FRotator(0.0, HomeDoorFacing(), 0.0));
	}

	// The coffee house on Tisza Kálmán tér, with its terrace on the pavement.
	if (!TActorIterator<ACafe>(GetWorld()))
	{
		const FVector Location(PestiStart::CafeAt, GroundZ(PestiStart::OutFrom(PestiStart::CafeAt, PestiStart::CafeYaw)));
		GetWorld()->SpawnActor<ACafe>(ACafe::StaticClass(), Location, FRotator(0.0, PestiStart::CafeYaw, 0.0));
	}

	// Lamps, benches, advertising columns and the park on Tisza Kálmán tér.
	if (!TActorIterator<AStreetFurniture>(GetWorld()))
	{
		GetWorld()->SpawnActor<AStreetFurniture>();
	}

	// People walking the pavements.
	if (!TActorIterator<APedestrians>(GetWorld()))
	{
		GetWorld()->SpawnActor<APedestrians>();
	}

	// Crates, barrels, churns and dustbins to knock over.
	if (!TActorIterator<AKnockables>(GetWorld()))
	{
		GetWorld()->SpawnActor<AKnockables>();
	}

	// Pigeons on the squares.
	if (!TActorIterator<APigeons>(GetWorld()))
	{
		GetWorld()->SpawnActor<APigeons>();
	}

	// Sounds placed about the city: the church bell, Keleti, markets, pigeons, the park, the café, courtyards.
	if (!TActorIterator<ASoundSpots>(GetWorld()))
	{
		GetWorld()->SpawnActor<ASoundSpots>();
	}

	// Taxis to ride in as a paying passenger.
	if (!TActorIterator<ATaxiRides>(GetWorld()))
	{
		GetWorld()->SpawnActor<ATaxiRides>();
	}

	// Food to buy at the café, the station restaurant and the street sellers.
	if (!TActorIterator<AFoodMenus>(GetWorld()))
	{
		GetWorld()->SpawnActor<AFoodMenus>();
	}

	// The thirty lighters hidden about the district (after the furniture they lie on).
	if (!TActorIterator<ALighters>(GetWorld()))
	{
		GetWorld()->SpawnActor<ALighters>();
	}

	// Trams to ride as a passenger.
	if (!TActorIterator<ATramRides>(GetWorld()))
	{
		GetWorld()->SpawnActor<ATramRides>();
	}

	// Start traffic unless the level already has its own manager.
	if (!TActorIterator<ATrafficManager>(GetWorld()))
	{
		GetWorld()->SpawnActor<ATrafficManager>();
	}

	// Constables on the beat round their telephone boxes (after the traffic: they find their way along its streets).
	if (!TActorIterator<APolicePatrols>(GetWorld()))
	{
		GetWorld()->SpawnActor<APolicePatrols>();
	}

	// The district police station, and the road blocks of a chase at three stars.
	if (!TActorIterator<APoliceChase>(GetWorld()))
	{
		GetWorld()->SpawnActor<APoliceChase>();
	}

	// The daily life of the streets: lamplighters, courtyards, street sellers, rare processions, tram riders, shop shutters.
	if (!TActorIterator<ADailyLife>(GetWorld()))
	{
		GetWorld()->SpawnActor<ADailyLife>();
	}

	// The VIII. district fire station on Dologház utca, its engine waiting out front.
	if (!TActorIterator<AFireStation>(GetWorld()))
	{
		GetWorld()->SpawnActor<AFireStation>();
	}

	// The fiakers waiting for fares in front of Keleti.
	if (!TActorIterator<AFiakerStand>(GetWorld()))
	{
		GetWorld()->SpawnActor<AFiakerStand>();
	}

	// A few motorcycles with sidecars parked by the kerb round the player.
	if (!TActorIterator<AMotorbikeParking>(GetWorld()))
	{
		GetWorld()->SpawnActor<AMotorbikeParking>();
	}

	// A couple of carriers' lorries parked by the kerb round the player.
	if (!TActorIterator<ALorryParking>(GetWorld()))
	{
		GetWorld()->SpawnActor<ALorryParking>();
	}

	// Now and then, rarely, a porter pushing his hand cart along the side of a street.
	if (!TActorIterator<AHandCarts>(GetWorld()))
	{
		GetWorld()->SpawnActor<AHandCarts>();
	}

	// A new game begins with the prologue, a saved one with the first
	// mission not yet passed (traffic first: the prologue finds its route on the lanes).
	LoadSaveOnce();
	PlaceHomeDoor();
	SpawnNextMission();
}

void APestiAlvilagGameModeBase::StartNextMission(float Delay)
{
	NextMissionAt = GetWorld()->GetTimeSeconds() + (Delay >= 0.f ? Delay : PestiStart::NextMissionDelay);
}

void APestiAlvilagGameModeBase::SpawnNextMission()
{
	if (!IsMissionDone(PestiStart::Prologue))
	{
		GetWorld()->SpawnActor<AMissionPrologue>();
	}
	else if (!IsMissionDone(PestiStart::Uzenet))
	{
		GetWorld()->SpawnActor<AMissionUzenet>();
	}
	else if (!IsMissionDone(PestiStart::Zsebtolvaj))
	{
		GetWorld()->SpawnActor<AMissionZsebtolvaj>();
	}
	else if (!IsMissionDone(PestiStart::Zsibvasar))
	{
		GetWorld()->SpawnActor<AMissionZsibvasar>();
	}
	else if (!IsMissionDone(PestiStart::Felmondas))
	{
		GetWorld()->SpawnActor<AMissionFelmondas>();
	}
	else if (!IsMissionDone(PestiStart::Kifutofiu))
	{
		GetWorld()->SpawnActor<AMissionKifutofiu>();
	}
	else if (!IsMissionDone(PestiStart::ElsoAuto))
	{
		GetWorld()->SpawnActor<AMissionElsoAuto>();
	}
	else if (!IsMissionDone(PestiStart::Bunda))
	{
		GetWorld()->SpawnActor<AMissionBunda>();
	}
	else
	{
		if (AStoryPerson* BozsiAtStall = AFleaMarket::FindKeeper(GetWorld(), PestiStart::BozsiName))
		{
			// Act 1 is over: Bözsi néni was taken away in the raid.
			BozsiAtStall->SetInWorld(false);
		}
		SpawnShowMission();
	}
}

void APestiAlvilagGameModeBase::SpawnShowMission()
{
	// Laci's car show missions, once all his night races are won, one at a time.
	if (!ANightRaces::AllWon(this))
	{
		return;
	}
	for (TActorIterator<AMission> It(GetWorld()); It; ++It)
	{
		// One of them already waiting or under way (a passed one stays a little while).
		if ((It->IsA<AMissionHirdetes>() || It->IsA<AMissionKulcs>() || It->IsA<AMissionOverall>() || It->IsA<AMissionMedve>()
			|| It->IsA<AMissionEjszaka>()) && !IsMissionDone(It->MissionId))
		{
			return;
		}
	}
	if (!IsMissionDone(PestiStart::Hirdetes))
	{
		GetWorld()->SpawnActor<AMissionHirdetes>();
	}
	else if (!IsMissionDone(PestiStart::Kulcs))
	{
		GetWorld()->SpawnActor<AMissionKulcs>();
	}
	else if (!IsMissionDone(PestiStart::Overall))
	{
		GetWorld()->SpawnActor<AMissionOverall>();
	}
	else if (!IsMissionDone(PestiStart::Medve))
	{
		GetWorld()->SpawnActor<AMissionMedve>();
	}
	else if (!IsMissionDone(PestiStart::Ejszaka))
	{
		GetWorld()->SpawnActor<AMissionEjszaka>();
	}
}

APawn* APestiAlvilagGameModeBase::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
	// A new game starts on the platform at Keleti station for the
	// prologue, a saved one at the home door, whatever PlayerStart the
	// level has. The station must stand first: the player starts inside it.
	SpawnLandmarks();
	LoadSaveOnce();
	PlaceHomeDoor();
	FVector2D StartAt = AMissionPrologue::StartAt();
	double StartYaw = AMissionPrologue::StartYaw();
	if (IsMissionDone(PestiStart::Prologue))
	{
		StartAt = HomeStartAt();
		StartYaw = HomeDoorFacing();
	}
	const FVector PersonLocation(StartAt, GroundZ(StartAt) + 100.0);
	APawn* Pawn = SpawnDefaultPawnAtTransform(NewPlayer, FTransform(FRotator(0.0, StartYaw, 0.0), PersonLocation));

	// The player's car, parked in front of the Népszínház (it settles onto the ground itself).
	const FRotator Facing(0.f, PestiStart::Yaw, 0.f);
	FActorSpawnParameters CarParams;
	CarParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector CarLocation(PestiStart::CarAt, GroundZ(PestiStart::CarAt) + 150.0);
	GetWorld()->SpawnActor<APestiCar>(APestiCar::StaticClass(), CarLocation, Facing, CarParams);

	bool bHasPistasCart = false;
	for (TActorIterator<AHorseCart> It(GetWorld()); It; ++It)
	{
		// (Not the carriers' carts in the traffic.)
		bHasPistasCart = bHasPistasCart || !It->IsCityCart();
	}
	if (!bHasPistasCart)
	{
		// Pista bácsi's horse and cart wait in the carters' yard on Auróra utca.
		const FVector2D CartAt(AStableYard::ToCity(StableYardModel::Spots::Cart, 0.0));
		const FVector CartLocation(CartAt, GroundZ(CartAt) + 150.0);
		const double CartYaw = StableYardModel::CityYaw + StableYardModel::Spots::CartYaw;
		GetWorld()->SpawnActor<AHorseCart>(AHorseCart::StaticClass(), CartLocation, FRotator(0.0, CartYaw, 0.0), CarParams);
	}

	// (Only a roadster counts: the shop bicycles belong to the errand-boy mission, and the
	// city's bicycles, parked and ridden, to the streets.)
	bool bHasRoadster = false;
	for (TActorIterator<ABicycle> It(GetWorld()); It; ++It)
	{
		bHasRoadster = bHasRoadster || (!It->bShopBike && !It->bCityBike);
	}
	if (!bHasRoadster)
	{
		// A bicycle against the house wall a few steps along from Bözsi néni's door.
		const FRotator DoorFacing(0.0, PestiStart::HomeDoorYaw, 0.0);
		const FVector2D Out(DoorFacing.Vector());
		const FVector2D Along(FRotator(0.0, PestiStart::HomeDoorYaw + 90.0, 0.0).Vector());
		const FVector2D BikeAt = PestiStart::HomeDoorAt + Out * PestiStart::BikeOut + Along * PestiStart::BikeAlong;
		const FVector BikeLocation(BikeAt, GroundZ(BikeAt) + 80.0);
		GetWorld()->SpawnActor<ABicycle>(ABicycle::StaticClass(), BikeLocation, FRotator(0.0, PestiStart::HomeDoorYaw + 90.0, 0.0), CarParams);
	}

	return Pawn;
}

void APestiAlvilagGameModeBase::SpawnLandmarks()
{
	// Put up the Népszínház unless the level already has one.
	if (!TActorIterator<ANepszinhaz>(GetWorld()))
	{
		const FVector Location(PestiStart::TheatreAt, GroundZ(PestiStart::TheatreAt));
		GetWorld()->SpawnActor<ANepszinhaz>(ANepszinhaz::StaticClass(), Location, FRotator(0.f, PestiStart::TheatreYaw, 0.f));
	}

	// And Keleti station, its front on Baross tér.
	if (!TActorIterator<AKeletiStation>(GetWorld()))
	{
		// Its ground height is taken on the square just in front of it.
		const FVector2D At = AKeletiStation::FrontAt();
		const double Z = GroundZ(At - FVector2D(800.0, 0.0));
		GetWorld()->SpawnActor<AKeletiStation>(AKeletiStation::StaticClass(), FVector(At, Z), FRotator::ZeroRotator);
	}

	// And the market hall on Rákóczi tér, its gateway facing the square.
	if (!TActorIterator<AMarketHall>(GetWorld()))
	{
		const double Z = GroundZ(AMarketHall::ToCity(FVector2D(-800.0, 0.0)));
		GetWorld()->SpawnActor<AMarketHall>(AMarketHall::StaticClass(), FVector(AMarketHall::FrontAt(), Z), FRotator(0.0, AMarketHall::Yaw(), 0.0));
	}

	// And the city's smaller details: the Corvin department store, the open
	// courtyards, the wall adverts, the kiosks and the street clocks.
	if (!TActorIterator<ACityDetails>(GetWorld()))
	{
		GetWorld()->SpawnActor<ACityDetails>(ACityDetails::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}

	// And the Danube quay at the map's west end: parapet, ramps, bollards.
	if (!TActorIterator<ADanubeQuay>(GetWorld()))
	{
		GetWorld()->SpawnActor<ADanubeQuay>(ADanubeQuay::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}

	// And Garay utca 13: Hermann's shop and Schwimmer's timber yard (mission 5).
	if (!TActorIterator<AGarayYard>(GetWorld()))
	{
		const double Z = GroundZ(GarayModel::CityAt);
		GetWorld()->SpawnActor<AGarayYard>(AGarayYard::StaticClass(), FVector(GarayModel::CityAt, Z), FRotator(0.0, GarayModel::CityYaw, 0.0));
	}

	// And the carters' yard on Auróra utca, where Pista bácsi keeps his horse
	// (its ground height taken in the middle of the yard).
	if (!TActorIterator<AStableYard>(GetWorld()))
	{
		const double Z = GroundZ(FVector2D(AStableYard::ToCity(FVector(1500.0, 0.0, 0.0), 0.0)));
		GetWorld()->SpawnActor<AStableYard>(AStableYard::StaticClass(), FVector(StableYardModel::CityAt, Z), FRotator(0.0, StableYardModel::CityYaw, 0.0));
	}

	// And the Kerepesi út trotting track at the east end of the map, with
	// its stand, stables and the rail yard's engine shed nearby.
	if (!TActorIterator<ATrotTrack>(GetWorld()))
	{
		const double Z = GroundZ(TrotTrackModel::Middle + FVector2D(0.0, -(TrotTrackModel::Outer + 300.0)));
		GetWorld()->SpawnActor<ATrotTrack>(ATrotTrack::StaticClass(), FVector(TrotTrackModel::Middle, Z), FRotator::ZeroRotator);
	}
	// And its race days: the trotters, the betting windows, the stable lad's tips.
	if (!TActorIterator<ATrotRaces>(GetWorld()))
	{
		const double Z = GroundZ(TrotTrackModel::Middle + FVector2D(0.0, -(TrotTrackModel::Outer + 300.0)));
		GetWorld()->SpawnActor<ATrotRaces>(ATrotRaces::StaticClass(), FVector(TrotTrackModel::Middle, Z), FRotator::ZeroRotator);
	}

	// And Laci's motor workshop on Szerdahelyi utca (mission 7), its ground
	// height taken in the middle of the yard.
	if (!TActorIterator<ALaciYard>(GetWorld()))
	{
		const double Z = GroundZ(FVector2D(ALaciYard::ToCity(LaciYardModel::Spots::Park, 0.0)));
		GetWorld()->SpawnActor<ALaciYard>(ALaciYard::StaticClass(), FVector(LaciYardModel::CityAt, Z), FRotator(0.0, LaciYardModel::CityYaw, 0.0));
	}
	// Laci's car orders, the side job there after mission 7.
	if (!TActorIterator<ALaciOrders>(GetWorld()))
	{
		GetWorld()->SpawnActor<ALaciOrders>(ALaciOrders::StaticClass(), FVector(LaciYardModel::CityAt, 0.0), FRotator::ZeroRotator);
	}
	// The other side jobs: Pista bácsi's cart runs (after mission 4), Varga's
	// delivery rounds (after mission 6), Laci's night races (after mission 7).
	if (!TActorIterator<APistaRuns>(GetWorld()))
	{
		GetWorld()->SpawnActor<APistaRuns>(APistaRuns::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}
	if (!TActorIterator<AVargaRuns>(GetWorld()))
	{
		GetWorld()->SpawnActor<AVargaRuns>(AVargaRuns::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}
	if (!TActorIterator<ANightRaces>(GetWorld()))
	{
		GetWorld()->SpawnActor<ANightRaces>(ANightRaces::StaticClass(), FVector(LaciYardModel::CityAt, 0.0), FRotator::ZeroRotator);
	}
	// Dzsoki's tavern and Gyuszi's coffee house, rooms to walk into with a
	// band in the evening, and Dzsoki's missions (after mission 7).
	if (!TActorIterator<AMusicBars>(GetWorld()))
	{
		GetWorld()->SpawnActor<AMusicBars>(AMusicBars::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}
	// The nine places to eat, rooms to walk into with their own menus.
	if (!TActorIterator<AEateries>(GetWorld()))
	{
		GetWorld()->SpawnActor<AEateries>(AEateries::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	}

	// And Bandi's boxing yard, the grund on Kis Fuvaros utca (open after mission 3).
	if (!TActorIterator<ABoxingYard>(GetWorld()))
	{
		const double Z = GroundZ(FVector2D(ABoxingYard::ToCity(BoxingYardModel::RingAt, 0.0)));
		GetWorld()->SpawnActor<ABoxingYard>(ABoxingYard::StaticClass(), FVector(BoxingYardModel::CityAt, Z), FRotator(0.0, BoxingYardModel::CityYaw, 0.0));
	}

	// The Tattersall on Kerepesi út with its motor show (the car show missions).
	if (!TActorIterator<ATattersall>(GetWorld()))
	{
		const FTransform Frame = ATattersall::Frame(GetWorld());
		GetWorld()->SpawnActor<ATattersall>(ATattersall::StaticClass(), Frame.GetLocation(), Frame.Rotator());
	}

	// The player's lock-up garage on Bérkocsis utca, by his attic.
	if (!TActorIterator<AGarage>(GetWorld()))
	{
		// The ground out on the pavement: straight down at the door the drop
		// from the sky lands on the house over the garage.
		const double Z = GroundZ(PestiStart::OutFrom(GarageModel::CityAt, GarageModel::CityYaw));
		GetWorld()->SpawnActor<AGarage>(AGarage::StaticClass(), FVector(GarageModel::CityAt, Z), FRotator(0.0, GarageModel::CityYaw, 0.0));
	}

	// Kertész the tailor across the street from it, where the suit for the car show is bought.
	if (!TActorIterator<ATailor>(GetWorld()))
	{
		const double Z = GroundZ(PestiStart::OutFrom(TailorModel::CityAt, TailorModel::CityYaw));
		GetWorld()->SpawnActor<ATailor>(ATailor::StaticClass(), FVector(TailorModel::CityAt, Z), FRotator(0.0, TailorModel::CityYaw, 0.0));
	}

	// And Bözsi néni's house, Népszínház utca 29, built in place of the plain
	// map block so the player can go into its courtyard (mission 8); its
	// ground height taken on the pavement in front of the gateway.
	if (!AShapeSet::Find(GetWorld(), PestiStart::BozsiHouseKey))
	{
		const FRotator Turn(0.0, BozsiHouseModel::CityYaw, 0.0);
		const FVector2D Pavement = BozsiHouseModel::CityAt + FVector2D(Turn.RotateVector(FVector(-150.0, 0.0, 0.0)));
		TArray<MarketModel::FShape> Shapes;
		TArray<BozsiHouseModel::FLamp> Lamps;
		TArray<BozsiHouseModel::FSign> Signs;
		BozsiHouseModel::Build(Shapes, Lamps);
		BozsiHouseModel::Signs(Signs);
		PestiStart::PutUpShapeSet(GetWorld(), PestiStart::BozsiHouseKey, FVector(BozsiHouseModel::CityAt, GroundZ(Pavement)), BozsiHouseModel::CityYaw, Shapes, Lamps, Signs);
	}

	// And Friedmann's furrier's shop on Rákóczi út (mission 8), its ground height taken out on the pavement.
	if (!AShapeSet::Find(GetWorld(), PestiStart::FurrierKey))
	{
		const FRotator Turn(0.0, FurrierModel::CityYaw, 0.0);
		const FVector2D Pavement = FurrierModel::CityAt + FVector2D(Turn.RotateVector(FVector(400.0, 0.0, 0.0)));
		TArray<MarketModel::FShape> Shapes;
		TArray<BozsiHouseModel::FLamp> Lamps;
		TArray<BozsiHouseModel::FSign> Signs;
		FurrierModel::Build(Shapes, Lamps);
		FurrierModel::Signs(Signs);
		PestiStart::PutUpShapeSet(GetWorld(), PestiStart::FurrierKey, FVector(FurrierModel::CityAt, GroundZ(Pavement)), FurrierModel::CityYaw, Shapes, Lamps, Signs);
	}

	// And the street door on Tisza Kálmán tér that the raid's escape comes out of, its ground height taken in front of it.
	if (!AShapeSet::Find(GetWorld(), PestiStart::ExitDoorKey))
	{
		TArray<MarketModel::FShape> Shapes;
		TArray<BozsiHouseModel::FLamp> Lamps;
		BozsiHouseModel::StreetDoor(Shapes, Lamps, true);
		PestiStart::PutUpShapeSet(GetWorld(), PestiStart::ExitDoorKey, FVector(BozsiHouseModel::ExitDoorAt, GroundZ(BozsiHouseModel::ExitAt)),
			BozsiHouseModel::ExitDoorYaw, Shapes, Lamps, TArray<BozsiHouseModel::FSign>());
	}

	// And the eagle that circles over Keleti.
	if (!TActorIterator<AKeletiEagle>(GetWorld()))
	{
		const FVector2D At = AKeletiStation::FrontAt();
		const double Z = GroundZ(At - FVector2D(800.0, 0.0));
		GetWorld()->SpawnActor<AKeletiEagle>(AKeletiEagle::StaticClass(), FVector(At, Z), FRotator::ZeroRotator);
	}

	// The cats and dogs of the yards and squares (they settle in once the yards above are up).
	if (!TActorIterator<AAnimals>(GetWorld()))
	{
		GetWorld()->SpawnActor<AAnimals>();
	}

	// Smoke from the chimneys, steam from the engines at Keleti.
	if (!TActorIterator<AChimneySmoke>(GetWorld()))
	{
		GetWorld()->SpawnActor<AChimneySmoke>();
	}

	// The weather: clear, cloud, rain and fog by turns.
	AWeather::Get(GetWorld());
}

FVector2D APestiAlvilagGameModeBase::HomeDoorSpot() const
{
	return IsMissionDone(PestiStart::Bunda) ? BozsiHouseModel::AtticDoorAt : PestiStart::HomeDoorAt;
}

double APestiAlvilagGameModeBase::HomeDoorFacing() const
{
	return IsMissionDone(PestiStart::Bunda) ? BozsiHouseModel::AtticDoorYaw : static_cast<double>(PestiStart::HomeDoorYaw);
}

FVector2D APestiAlvilagGameModeBase::HomeStartAt() const
{
	const FVector2D Out = FVector2D(FRotator(0.0, HomeDoorFacing(), 0.0).Vector()) * 150.0;
	return HomeDoorSpot() + Out;
}

void APestiAlvilagGameModeBase::PlaceHomeDoor()
{
	const FVector2D DoorAt = HomeDoorSpot();
	for (TActorIterator<AHomeDoor> It(GetWorld()); It; ++It)
	{
		It->SetActorLocationAndRotation(FVector(DoorAt, GroundZ(PestiStart::OutFrom(DoorAt, HomeDoorFacing()))), FRotator(0.0, HomeDoorFacing(), 0.0));
	}

	// A plain door stands at the other one, so the attic has its door before
	// the end of act 1 and Bözsi's street door is not left a bare wall after.
	if (AShapeSet* OldSpare = AShapeSet::Find(GetWorld(), PestiStart::SpareDoorKey))
	{
		OldSpare->Destroy();
	}
	const bool bInAttic = IsMissionDone(PestiStart::Bunda);
	const FVector2D SpareAt = bInAttic ? PestiStart::HomeDoorAt : BozsiHouseModel::AtticDoorAt;
	const double SpareYaw = bInAttic ? static_cast<double>(PestiStart::HomeDoorYaw) : BozsiHouseModel::AtticDoorYaw;
	TArray<MarketModel::FShape> SpareShapes;
	TArray<BozsiHouseModel::FLamp> SpareLamps;
	BozsiHouseModel::StreetDoor(SpareShapes, SpareLamps, false);
	PestiStart::PutUpShapeSet(GetWorld(), PestiStart::SpareDoorKey, FVector(SpareAt, GroundZ(PestiStart::OutFrom(SpareAt, SpareYaw))), SpareYaw,
		SpareShapes, SpareLamps, TArray<BozsiHouseModel::FSign>());
}

double APestiAlvilagGameModeBase::GroundZ(const FVector2D& At) const
{
	FHitResult Hit;
	const FVector Top(At, 10000.0);
	const FVector Bottom(At, -10000.0);
	return GetWorld()->LineTraceSingleByChannel(Hit, Top, Bottom, ECC_Visibility) ? Hit.ImpactPoint.Z : 0.0;
}

void APestiAlvilagGameModeBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC && PC->WasInputKeyJustPressed(EKeys::P))
	{
		if (WantedLevel > 0)
		{
			ClearWanted(TEXT("Police called off (P)"));
		}
		else
		{
			ReportCrime(1);
		}
	}

	// K moves the clock on an hour, to see the evening without waiting for it.
	if (PC && PC->WasInputKeyJustPressed(EKeys::K))
	{
		if (ADayNight* Clock = ADayNight::Get(GetWorld()))
		{
			Clock->SkipHour();
		}
	}

	if (PC && PC->WasInputKeyJustPressed(EKeys::F9))
	{
		StartNewGame();
		return;
	}

	UpdateWanted(DeltaSeconds);
	UpdateFaint();
	UpdateBusted();
	TickPlaceAtRing();
	TickGreetings();
	TickNews();

	if (NextMissionAt > 0.0 && GetWorld()->GetTimeSeconds() >= NextMissionAt)
	{
		NextMissionAt = -1.0;
		SpawnNextMission();
	}
}

void APestiAlvilagGameModeBase::HurtPlayer(float Amount)
{
	if (FaintUntil < 0.0)
	{
		Health = FMath::Max(0.f, Health - Amount);
	}
}

void APestiAlvilagGameModeBase::HealPlayer(float Amount)
{
	Health = FMath::Min(MaxHealth, Health + Amount);
}

void APestiAlvilagGameModeBase::UpdateFaint()
{
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const double Now = GetWorld()->GetTimeSeconds();
	if (FaintUntil < 0.0)
	{
		if (Health > 0.f || !PC)
		{
			return;
		}
		// Down under a constable's truncheon: not home to wake up, but taken in.
		if (AStreetFights::IsPoliceFighting(this))
		{
			Health = MaxHealth * PestiStart::BeatenByPoliceHealth;
			if (WantedLevel == 0)
			{
				WantedLevel = 2;
			}
			Busted();
			return;
		}
		// Down he goes: the picture darkens and the police lose interest.
		FaintUntil = Now + PestiStart::FaintDark;
		PC->SetIgnoreMoveInput(true);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, PestiStart::FaintFade, FLinearColor::Black, false, true);
		}
		WantedLevel = 0;
		PoliceCalledUntil = -1.0;
		TimeUnseen = 0.f;
		ArrestProgress = 0.f;
		return;
	}
	if (Now < FaintUntil)
	{
		return;
	}

	// He comes round at home, or on the platform before he has a home.
	FaintUntil = -1.0;
	Health = MaxHealth;
	const bool bHome = IsMissionDone(PestiStart::Prologue);
	const FVector2D WakeAt = bHome ? HomeStartAt() : AMissionPrologue::StartAt();
	const double WakeYaw = bHome ? HomeDoorFacing() : AMissionPrologue::StartYaw();
	if (PC)
	{
		if (APestiPerson* Person = Cast<APestiPerson>(PC->GetPawn()))
		{
			Person->SetActorLocationAndRotation(FVector(WakeAt, GroundZ(WakeAt) + 100.0), FRotator(0.0, WakeYaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
			PC->SetControlRotation(FRotator(-10.0, WakeYaw, 0.0));
		}
		PC->SetIgnoreMoveInput(false);
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, PestiStart::FaintFade, FLinearColor::Black);
		}
	}
	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		if (bHome)
		{
			AddMoney(-PestiStart::DoctorFee);
			Hud->Announce(TEXT("EL\u00c1JULT\u00c1L"), IsMissionDone(PestiStart::Bunda)
				? TEXT("You fainted. You came round in your room, the doctor's bill on the table: \u22121 peng\u0151")
				: TEXT("You fainted. B\u00f6zsi n\u00e9ni fetched the doctor: \u22121 peng\u0151"), 6.f);
		}
		else
		{
			Hud->Announce(TEXT("EL\u00c1JULT\u00c1L"), TEXT("You fainted. A porter helped you back to your feet."), 6.f);
		}
	}
}

void APestiAlvilagGameModeBase::ReportCrime(int32 CrimeLevel)
{
	if (WantedLevel == 0)
	{
		APestiHUD::Show(this, 3, 4.f, FColor::Red, TEXT("The police are after you!"));
	}
	WantedLevel = FMath::Clamp(FMath::Max(WantedLevel, CrimeLevel), 0, PestiStart::MaxWantedLevel);
	NotifySeenByPolice();
}

void APestiAlvilagGameModeBase::SetWantedForTest(int32 Stars)
{
	if (Stars <= 0)
	{
		ClearWanted(TEXT("Nem keres a rend\u0151rs\u00e9g.  (Not wanted.)"));
		return;
	}
	if (WantedLevel == 0)
	{
		APestiHUD::Show(this, 3, 4.f, FColor::Red, TEXT("The police are after you!"));
	}
	WantedLevel = FMath::Clamp(Stars, 1, PestiStart::MaxWantedLevel);
	NotifySeenByPolice();
}

void APestiAlvilagGameModeBase::NotifySeenByPolice()
{
	TimeUnseen = 0.f;
	if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		LastSeenAt = Player->GetActorLocation();
	}
}

float APestiAlvilagGameModeBase::EscapeTimeNow() const
{
	const int32 Stars = FMath::Clamp(WantedLevel, 1, PestiStart::MaxWantedLevel);
	return EscapeTime * PestiStart::EscapeShare[Stars - 1];
}

bool APestiAlvilagGameModeBase::IsPoliceSearching() const
{
	return WantedLevel > 0 && TimeUnseen > PestiStart::SearchAfter;
}

float APestiAlvilagGameModeBase::GetSearchRadius() const
{
	const int32 Stars = FMath::Clamp(WantedLevel, 1, PestiStart::MaxWantedLevel);
	return PestiStart::SearchRadius[Stars - 1];
}

void APestiAlvilagGameModeBase::NotifyPoliceNear()
{
	LastPoliceNearTime = GetWorld()->GetTimeSeconds();
}

void APestiAlvilagGameModeBase::CallInPolice()
{
	if (WantedLevel == 0)
	{
		return;
	}
	const bool bAlready = IsPoliceCalledIn();
	PoliceCalledUntil = GetWorld()->GetTimeSeconds() + CalledInTime;
	NotifySeenByPolice();
	if (!bAlready)
	{
		WantedLevel = FMath::Min(WantedLevel + 1, PestiStart::MaxWantedLevel);
		APestiHUD::Show(this, 3, 5.f, FColor::Red, TEXT("A constable telephoned the station: police cars are coming!"));
	}
}

bool APestiAlvilagGameModeBase::IsPoliceCalledIn() const
{
	return WantedLevel > 0 && PoliceCalledUntil >= 0.0 && GetWorld()->GetTimeSeconds() < PoliceCalledUntil;
}

void APestiAlvilagGameModeBase::UpdateWanted(float DeltaSeconds)
{
	if (WantedLevel == 0)
	{
		bHiding = false;
		return;
	}

	// Out of sight he gets away: sooner hidden in a courtyard gateway, and
	// soon once out of the circle they search.
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	bHiding = Player && ACityDetails::IsHidingPlace(FVector2D(Player->GetActorLocation()));
	TimeUnseen += DeltaSeconds * (bHiding ? PestiStart::HideRate : 1.f);
	if (TimeUnseen > EscapeTimeNow())
	{
		ClearWanted(bHiding ? TEXT("You hid until the police gave up!") : TEXT("You lost the police!"));
		return;
	}
	if (Player && TimeUnseen > PestiStart::LostOutsideAfter
		&& FVector::Dist2D(Player->GetActorLocation(), LastSeenAt) > GetSearchRadius())
	{
		ClearWanted(TEXT("You got out of the search: the police lost you!"));
		return;
	}

	const bool bPoliceNear = GetWorld()->GetTimeSeconds() - LastPoliceNearTime < 0.2;
	// In a fist fight they can't lay hands on him: a constable who gets there wades in instead (AStreetFights).
	const APestiPerson* OnFoot = Cast<APestiPerson>(Player);
	const bool bInFight = OnFoot && OnFoot->IsFighting();
	if (!bInFight && Player && bPoliceNear && Player->GetVelocity().Size2D() < PestiStart::CaughtSpeed)
	{
		ArrestProgress += DeltaSeconds;
		if (ArrestProgress > ArrestTime)
		{
			Busted();
		}
	}
	else
	{
		ArrestProgress = FMath::Max(0.f, ArrestProgress - DeltaSeconds);
	}
}

void APestiAlvilagGameModeBase::ClearWanted(const TCHAR* Message)
{
	WantedLevel = 0;
	PoliceCalledUntil = -1.0;
	TimeUnseen = 0.f;
	ArrestProgress = 0.f;
	APestiHUD::Show(this, 3, 4.f, FColor::Yellow, Message);
}

void APestiAlvilagGameModeBase::Busted()
{
	++Arrests;
	const int32 Stars = FMath::Max(WantedLevel, 1);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (APestiCar* Car = Cast<APestiCar>(Player))
	{
		Car->ForwardSpeed = 0.f;
		Car->SideSpeed = 0.f;
	}

	// In a mission the mission tells of the arrest (it fails); on a horse
	// cart, a bicycle or a tram he is only stopped. As before: no cells.
	bool bMission = false;
	for (TActorIterator<AMission> It(GetWorld()); It; ++It)
	{
		bMission = bMission || It->IsUnderway();
	}
	const APestiPerson* OnFoot = Cast<APestiPerson>(Player);
	const bool bCanTakeIn = PC && !bMission && FaintUntil < 0.0
		&& (Cast<APestiCar>(Player) || (OnFoot && !OnFoot->IsRiding()))
		&& APoliceChase::Get(GetWorld()) != nullptr;
	if (!bCanTakeIn)
	{
		ClearWanted(TEXT("BUSTED! The police caught you."));
		return;
	}

	// The fine and the name it gives him, then a night in the cells.
	NoteDeed(StreetName::EDeed::Arrested, Player->GetActorLocation());
	BustedStars = Stars;
	BustedFine = FMath::Min(Money, PestiStart::FinePerStar * Stars);
	AddMoney(-BustedFine);
	AddRenown(-PestiStart::RenownLostPerStar * Stars, TEXT("letart\u00f3ztat\u00e1s"), TEXT("arrested"));
	WantedLevel = 0;
	PoliceCalledUntil = -1.0;
	TimeUnseen = 0.f;
	ArrestProgress = 0.f;
	bHiding = false;
	BustedUntil = GetWorld()->GetTimeSeconds() + PestiStart::BustedFade + PestiStart::BustedDark;
	PC->SetIgnoreMoveInput(true);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, PestiStart::BustedFade, FLinearColor::Black, false, true);
	}
	APestiHUD::Show(this, 3, 3.f, FColor::Red, TEXT("ELFOGTAK!  (BUSTED!)"));
}

void APestiAlvilagGameModeBase::UpdateBusted()
{
	if (BustedUntil < 0.0 || GetWorld()->GetTimeSeconds() < BustedUntil)
	{
		return;
	}
	BustedUntil = -1.0;
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC)
	{
		return;
	}

	// Out of the car: the police keep it (not a taxi of the company's, nor the car Laci ordered).
	bool bCarKept = false;
	if (APestiCar* Car = Cast<APestiCar>(PC->GetPawn()))
	{
		if (Car->ForceDriverOut())
		{
			bool bOrdered = false;
			for (TActorIterator<ALaciOrders> It(GetWorld()); It; ++It)
			{
				bOrdered = bOrdered || It->GetOrderCar() == Car;
			}
			if (!bOrdered && !Car->IsA<APestiTaxi>())
			{
				Car->Destroy();
				bCarKept = true;
			}
		}
	}

	// He walks out of the district police station hours later.
	FVector LetOut;
	double LetOutYaw = 0.0;
	APestiPerson* Person = Cast<APestiPerson>(PC->GetPawn());
	if (Person && APoliceChase::Get(GetWorld()) && APoliceChase::Get(GetWorld())->GetLetOut(LetOut, LetOutYaw))
	{
		Person->SetActorLocationAndRotation(LetOut + FVector(0.0, 0.0, 100.0), FRotator(0.0, LetOutYaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		PC->SetControlRotation(FRotator(-10.0, LetOutYaw, 0.0));
		if (ADayNight* Clock = ADayNight::Get(GetWorld()))
		{
			Clock->ReachHourIn(FMath::Fmod(Clock->GetHour() + PestiStart::CellHours, 24.f), 0.f);
		}
	}
	PC->SetIgnoreMoveInput(false);
	if (PC->PlayerCameraManager)
	{
		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, PestiStart::BustedFade, FLinearColor::Black);
	}
	if (APestiHUD* Hud = APestiHUD::Get(this))
	{
		const FString En = FString::Printf(TEXT("A night in the cells. Fine: %s%s Your street name suffers."), *FormatMoney(BustedFine),
			bCarKept ? TEXT("; the police kept the car.") : TEXT("."));
		Hud->Announce(TEXT("ELFOGTAK"), En, 7.f);
	}
	SaveToDisk();
}

void APestiAlvilagGameModeBase::AddMoney(int32 Filler)
{
	Money = FMath::Max(0, Money + Filler);
}

FString APestiAlvilagGameModeBase::FormatMoney(int32 Filler)
{
	const int32 Sign = Filler < 0 ? -1 : 1;
	const int32 Abs = FMath::Abs(Filler);
	return FString::Printf(TEXT("%s%d,%02d peng\u0151"), Sign < 0 ? TEXT("-") : TEXT(""), Abs / 100, Abs % 100);
}

void APestiAlvilagGameModeBase::LoadSaveOnce()
{
	if (bSaveRead)
	{
		return;
	}
	bSaveRead = true;
	if (const UPestiSaveGame* Save = Cast<UPestiSaveGame>(UGameplayStatics::LoadGameFromSlot(UPestiSaveGame::SlotName(), 0)))
	{
		Money = Save->Money;
		CompletedMissions = Save->CompletedMissions;
		TaxiJobs = Save->TaxiJobs;
		LaciCars = Save->LaciCars;
		TriedDishes = Save->TriedDishes;
		FoundLighters = Save->FoundLighters;
		bHasBaton = Save->bHasBaton;
		FightPoints = Save->FightPoints;
		Lessons = Save->Lessons;
		BoxingWins = Save->BoxingWins;
		RenownPoints = FMath::Clamp(Save->Renown, 0, StreetName::MaxPoints);
		LettersRead = Save->LettersRead;
		CartRuns = Save->CartRuns;
		BestRoundTenths = Save->BestRoundTenths;
		BestMedal = Save->BestMedal;
		BetBalance = Save->BetBalance;
		BestBetWin = Save->BestBetWin;
		RacesWon = Save->RacesWon;
		GarageCar.Body = Save->GarageBody;
		GarageCar.Wheel = Save->GarageWheel;
		GarageCar.Paint = Save->GaragePaint;
		GarageCar.Guard = Save->GarageGuard;
		GarageCar.Spoke = Save->GarageSpoke;
		GarageCar.Accent = Save->GarageAccent;
		GarageCar.bTaxi = Save->bGarageTaxi;
		GarageCar.bPolice = Save->bGaragePolice;
		GarageCar.Upper = Save->GarageUpper;
		GarageCar.Extras = Save->GarageExtras;
		GarageCar.BedLoad = Save->GarageBedLoad;
		bHasSuit = Save->bHasSuit;
	}

	// A jump from the menu's mission list: the missions before it count as done.
	const int32 Jump = PestiStart::PendingJump;
	PestiStart::PendingJump = 0;
	if (Jump >= 1 && Jump <= PestiStart::ActOneCount + PestiStart::ShowChainCount)
	{
		CompletedMissions.Reset();
		for (int32 i = 0; i < Jump - 1; ++i)
		{
			CompletedMissions.Add(i < PestiStart::ActOneCount ? *PestiStart::ActOne[i] : *PestiStart::ShowChain[i - PestiStart::ActOneCount]);
		}
		// The car show missions come after all of Laci's night races are won.
		if (Jump > PestiStart::ActOneCount)
		{
			for (int32 i = 0; i < ANightRaces::RaceCount(); ++i)
			{
				MarkRaceWon(i);
			}
		}
		// Schwimmer's baton comes with mission 5, the tailor's suit with the car show's first.
		bHasBaton = Jump > 5;
		bHasSuit = Jump > PestiStart::ActOneCount + 1;
		// Mission 1 starts at Keleti like a new game; the others at their ring.
		bPlaceAtRing = Jump > 1;
		PlaceAtRingUntil = -1.0;
	}
}

void APestiAlvilagGameModeBase::JumpToMission(UWorld* World, int32 Number)
{
	if (!World)
	{
		return;
	}
	PestiStart::PendingJump = Number;
	FPestiMenu::SkipTitleOnce();
	UGameplayStatics::OpenLevel(World, FName(*UGameplayStatics::GetCurrentLevelName(World)));
}

void APestiAlvilagGameModeBase::TickPlaceAtRing()
{
	if (!bPlaceAtRing)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (PlaceAtRingUntil < 0.0)
	{
		PlaceAtRingUntil = Now + PestiStart::RingWait;
	}
	if (Now > PlaceAtRingUntil)
	{
		// No ring came up: leave him at the home door.
		bPlaceAtRing = false;
		return;
	}
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	APestiPerson* Person = PC ? Cast<APestiPerson>(PC->GetPawn()) : nullptr;
	if (!Person)
	{
		return;
	}
	for (TActorIterator<AMission> It(GetWorld()); It; ++It)
	{
		FVector RingAt;
		FVector Away;
		if (!It->GetStartSpot(RingAt, Away))
		{
			continue;
		}
		bPlaceAtRing = false;
		const FVector2D StandAt(RingAt + Away * (UStartRingComponent::Radius() + PestiStart::RingStandOff));
		const double FaceYaw = (-Away).Rotation().Yaw;
		const FVector At(StandAt, GroundZ(StandAt) + 100.0);
		Person->SetActorLocationAndRotation(At, FRotator(0.0, FaceYaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
		Person->GetCharacterMovement()->StopMovementImmediately();
		PC->SetControlRotation(FRotator(0.0, FaceYaw, 0.0));
		return;
	}
}

bool APestiAlvilagGameModeBase::HasBaton()
{
	LoadSaveOnce();
	// Games that passed mission 5 before the baton was in it have it too.
	return bHasBaton || IsMissionDone(PestiStart::Felmondas);
}

void APestiAlvilagGameModeBase::GiveBaton()
{
	bHasBaton = true;
	if (APestiPerson* Person = Cast<APestiPerson>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		Person->RefreshDress();
	}
}

void APestiAlvilagGameModeBase::AddFightPoints(int32 Points)
{
	if (Points <= 0)
	{
		return;
	}
	FightPoints += Points;
	// The note counts up through one fight; a new fight starts it again.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - RecentPointsAt > PestiStart::PointsNoteGap)
	{
		RecentPoints = 0;
	}
	RecentPoints += Points;
	RecentPointsAt = Now;
	APestiHUD::Show(this, PestiStart::PointsNoteKey, PestiStart::PointsNoteSeconds, FColor(255, 210, 60),
		FString::Printf(TEXT("+%d BUNY\u00d3PONT  (+%d fight points, %d in all)"), RecentPoints, RecentPoints, FightPoints));
}

bool APestiAlvilagGameModeBase::LearnLesson(int32 Lesson, int32 Cost)
{
	if (Lesson < 0 || Lesson >= 32 || KnowsLesson(Lesson) || FightPoints < Cost)
	{
		return false;
	}
	FightPoints -= Cost;
	Lessons |= 1 << Lesson;
	return true;
}

void APestiAlvilagGameModeBase::MarkMissionDone(FName MissionId)
{
	if (!CompletedMissions.Contains(MissionId))
	{
		CompletedMissions.Add(MissionId);
		AddRenown(StreetName::ForMission, TEXT("k\u00fcldet\u00e9s"), TEXT("mission passed"));
	}
	// After the raid the player's home is the attic room.
	if (MissionId == PestiStart::Bunda)
	{
		PlaceHomeDoor();
	}
}

bool APestiAlvilagGameModeBase::CanSaveAtHome() const
{
	return IsMissionDone(PestiStart::Prologue);
}

bool APestiAlvilagGameModeBase::SaveToDisk() const
{
	UPestiSaveGame* Save = Cast<UPestiSaveGame>(UGameplayStatics::CreateSaveGameObject(UPestiSaveGame::StaticClass()));
	if (!Save)
	{
		return false;
	}
	Save->Money = Money;
	Save->CompletedMissions = CompletedMissions;
	Save->TaxiJobs = TaxiJobs;
	Save->LaciCars = LaciCars;
	Save->TriedDishes = TriedDishes;
	Save->FoundLighters = FoundLighters;
	Save->bHasBaton = bHasBaton;
	Save->FightPoints = FightPoints;
	Save->Lessons = Lessons;
	Save->BoxingWins = BoxingWins;
	Save->Renown = RenownPoints;
	Save->LettersRead = LettersRead;
	Save->CartRuns = CartRuns;
	Save->BestRoundTenths = BestRoundTenths;
	Save->BestMedal = BestMedal;
	Save->BetBalance = BetBalance;
	Save->BestBetWin = BestBetWin;
	Save->RacesWon = RacesWon;
	Save->GarageBody = GarageCar.Body;
	Save->GarageWheel = GarageCar.Wheel;
	Save->GaragePaint = GarageCar.Paint;
	Save->GarageGuard = GarageCar.Guard;
	Save->GarageSpoke = GarageCar.Spoke;
	Save->GarageAccent = GarageCar.Accent;
	Save->bGarageTaxi = GarageCar.bTaxi;
	Save->bGaragePolice = GarageCar.bPolice;
	Save->GarageUpper = GarageCar.Upper;
	Save->GarageExtras = GarageCar.Extras;
	Save->GarageBedLoad = GarageCar.BedLoad;
	Save->bHasSuit = bHasSuit;
	return UGameplayStatics::SaveGameToSlot(Save, UPestiSaveGame::SlotName(), 0);
}

void APestiAlvilagGameModeBase::StartNewGame()
{
	// Straight into the new game, not the title screen again.
	FPestiMenu::SkipTitleOnce();
	UGameplayStatics::DeleteGameInSlot(UPestiSaveGame::SlotName(), 0);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void APestiAlvilagGameModeBase::AddTaxiJob()
{
	++TaxiJobs;
	AddRenown(StreetName::ForTaxiFare, TEXT("taxi fuvar"), TEXT("taxi fare"));
}

void APestiAlvilagGameModeBase::AddFoundLighter(int32 Index)
{
	if (FoundLighters.Contains(Index))
	{
		return;
	}
	FoundLighters.Add(Index);
	AddRenown(StreetName::ForLighter, TEXT("\u00f6ngy\u00fajt\u00f3"), TEXT("lighter found"));
}

void APestiAlvilagGameModeBase::AddBoxingWin()
{
	BoxingWins = FMath::Min(BoxingWins + 1, 5);
	AddRenown(StreetName::ForBoxingWin, TEXT("gy\u0151zelem Bandi ringj\u00e9ben"), TEXT("won in Bandi's ring"));
	if (const APawn* Boxer = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		NoteDeed(StreetName::EDeed::BoxingWin, Boxer->GetActorLocation());
	}
}

int32 APestiAlvilagGameModeBase::GetRenownRank() const
{
	return StreetName::RankOf(RenownPoints);
}

void APestiAlvilagGameModeBase::AddRenown(int32 Points, const FString& WhyHu, const FString& WhyEn)
{
	const int32 OldRank = GetRenownRank();
	const int32 OldPoints = RenownPoints;
	RenownPoints = FMath::Clamp(RenownPoints + Points, 0, StreetName::MaxPoints);
	const int32 Change = RenownPoints - OldPoints;
	if (Change == 0)
	{
		return;
	}
	const TCHAR* Sign = Change > 0 ? TEXT("+") : TEXT("");
	APestiHUD::Show(this, PestiStart::RenownNoteKey, PestiStart::RenownNoteSeconds, Change > 0 ? FColor(255, 210, 60) : FColor(224, 87, 63),
		FString::Printf(TEXT("%s%d H\u00cdRN\u00c9V \u00b7 %s  (%s%d street name \u00b7 %s)"), Sign, Change, *WhyHu, Sign, Change, *WhyEn));

	const int32 NewRank = GetRenownRank();
	if (NewRank == OldRank)
	{
		return;
	}
	const StreetName::FRank& Rank = StreetName::Ranks[NewRank];
	if (NewRank > OldRank)
	{
		// A little later, so a mission's own big line has had its time.
		RankAnnounceAt = GetWorld()->GetTimeSeconds() + PestiStart::RankAnnounceDelay;
	}
	else
	{
		APestiHUD::Show(this, PestiStart::RenownNoteKey, 6.f, FColor(224, 87, 63),
			FString::Printf(TEXT("A h\u00edrneve csorbult: %s  (Your street name fell: %s)"), Rank.Hu, Rank.En));
	}
}

int32 APestiAlvilagGameModeBase::PriceFor(const UObject* WorldContextObject, int32 Filler)
{
	const APestiAlvilagGameModeBase* Game = Get(WorldContextObject);
	const int32 Cut = Game ? StreetName::Ranks[Game->GetRenownRank()].PriceCut : 0;
	if (Cut <= 0 || Filler <= 0)
	{
		return Filler;
	}
	return FMath::Max(10, FMath::RoundToInt(Filler * (100 - Cut) / 1000.f) * 10);
}

bool APestiAlvilagGameModeBase::IsActOneDone(int32 Index) const
{
	return Index >= 0 && Index < static_cast<int32>(UE_ARRAY_COUNT(PestiStart::ActOne)) && IsMissionDone(*PestiStart::ActOne[Index]);
}

int32 APestiAlvilagGameModeBase::GetWaitingLetter() const
{
	for (int32 i = 0; i < StreetName::NumLetters; ++i)
	{
		if (HasReadLetter(i))
		{
			continue;
		}
		const bool bEarned = i == StreetName::LighterLetter
			? GetLightersFound() >= LighterModel::All().Num()
			: IsActOneDone(i);
		if (bEarned)
		{
			return i;
		}
	}
	return INDEX_NONE;
}

int32 APestiAlvilagGameModeBase::GetLettersRead() const
{
	int32 Count = 0;
	for (int32 i = 0; i < StreetName::NumLetters; ++i)
	{
		Count += HasReadLetter(i) ? 1 : 0;
	}
	return Count;
}

void APestiAlvilagGameModeBase::ReadLetter(int32 Index)
{
	if (Index < 0 || Index >= StreetName::NumLetters || HasReadLetter(Index))
	{
		return;
	}
	LettersRead |= 1 << Index;
	const int32 Enclosed = StreetName::Letters[Index].Filler;
	AddMoney(Enclosed);
	APestiHUD::Show(this, PestiStart::RenownNoteKey, 5.f, FColor(255, 210, 60),
		FString::Printf(TEXT("+%s a bor\u00edt\u00e9kban  (+%s in the envelope)"), *FormatMoney(Enclosed), *FormatMoney(Enclosed)));
}

void APestiAlvilagGameModeBase::Deed(const UObject* WorldContextObject, StreetName::EDeed Kind, const FVector& At)
{
	if (APestiAlvilagGameModeBase* Game = Get(WorldContextObject))
	{
		Game->NoteDeed(Kind, At);
	}
}

void APestiAlvilagGameModeBase::NoteDeed(StreetName::EDeed Kind, const FVector& At)
{
	FDeedNote Note;
	Note.Kind = Kind;
	Note.OnDay = DayCount;
	TActorIterator<ATrafficManager> Roads(GetWorld());
	if (Roads)
	{
		Note.Street = Roads->StreetNear(At);
	}
	Deeds.Add(Note);
	if (Deeds.Num() > PestiStart::DeedsKept)
	{
		Deeds.RemoveAt(0);
	}
}

void APestiAlvilagGameModeBase::TickNews()
{
	const ADayNight* Clock = ADayNight::Get(GetWorld());
	if (!Clock)
	{
		return;
	}
	const float Hour = Clock->GetHour();
	const bool bFirst = LastHour < 0.f;
	// Midnight: a new day.
	if (!bFirst && Hour < LastHour)
	{
		++DayCount;
	}
	const bool bPaperOut = !bFirst && LastHour < PestiStart::PaperOutHour && Hour >= PestiStart::PaperOutHour;
	LastHour = Hour;
	if (!bFirst && !bPaperOut)
	{
		return;
	}
	// The morning paper: the biggest deed since the last one (yesterday's), or the ordinary news.
	++Edition;
	const FDeedNote* Biggest = nullptr;
	for (const FDeedNote& Note : Deeds)
	{
		if (!bFirst && Note.OnDay >= DayCount - 1
			&& (!Biggest || StreetName::DeedNews[static_cast<int32>(Note.Kind)].Weight >= StreetName::DeedNews[static_cast<int32>(Biggest->Kind)].Weight))
		{
			Biggest = &Note;
		}
	}
	if (Biggest)
	{
		const StreetName::FDeedNews& News = StreetName::DeedNews[static_cast<int32>(Biggest->Kind)];
		HeadlineHu = FString(News.HeadHu).Replace(TEXT("{HOL}"), *StreetName::InStreetHu(Biggest->Street).ToUpper());
		HeadlineEn = FString(News.HeadEn).Replace(TEXT("{WHERE}"), *StreetName::OnStreetEn(Biggest->Street).ToUpper());
	}
	else
	{
		const StreetName::FLine& Quiet = StreetName::QuietHeadlines[(DayCount + Edition) % StreetName::NumQuietHeadlines];
		HeadlineHu = Quiet.Hu;
		HeadlineEn = Quiet.En;
	}
}

bool APestiAlvilagGameModeBase::PickGossip(FRandomStream& Dice, FString& OutHu, FString& OutEn) const
{
	TArray<const FDeedNote*> Recent;
	for (const FDeedNote& Note : Deeds)
	{
		if (Note.OnDay >= DayCount - 1)
		{
			Recent.Add(&Note);
		}
	}
	if (Recent.Num() == 0)
	{
		return false;
	}
	const FDeedNote& Picked = *Recent[Dice.RandRange(0, Recent.Num() - 1)];
	const StreetName::FDeedNews& News = StreetName::DeedNews[static_cast<int32>(Picked.Kind)];
	const bool bToday = Picked.OnDay == DayCount;
	OutHu = FString(News.GossipHu)
		.Replace(TEXT("{MIKOR}"), bToday ? TEXT("Ma") : TEXT("Tegnap"))
		.Replace(TEXT("{HOL}"), *StreetName::InStreetHu(Picked.Street));
	OutEn = FString(News.GossipEn)
		.Replace(TEXT("{WHEN}"), bToday ? TEXT("Today") : TEXT("Yesterday"))
		.Replace(TEXT("{WHERE}"), *StreetName::OnStreetEn(Picked.Street));
	return true;
}

void APestiAlvilagGameModeBase::TickGreetings()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (RankAnnounceAt > 0.0 && Now >= RankAnnounceAt)
	{
		RankAnnounceAt = -1.0;
		const StreetName::FRank& Reached = StreetName::Ranks[GetRenownRank()];
		APestiHUD* Herald = APestiHUD::Get(this);
		if (Herald && GetRenownRank() > 0)
		{
			Herald->Announce(FString::Printf(TEXT("\u00daj rang: %s"), Reached.Hu),
				FString::Printf(TEXT("%s  \u00b7  New street name: %s. %s"), Reached.GiftHu, Reached.En, Reached.GiftEn), 7.f);
		}
	}
	if (Now < NextGreetAt && Now < NextBozsiAt)
	{
		return;
	}
	const APlayerController* PC = GetWorld()->GetFirstPlayerController();
	const APestiPerson* Person = PC ? Cast<APestiPerson>(PC->GetPawn()) : nullptr;
	APestiHUD* Hud = APestiHUD::Get(this);
	if (!Person || !Hud || Person->IsHidden() || Person->IsFighting() || IsFainted() || WantedLevel > 0
		|| Hud->IsSaying() || Hud->IsSceneShowing() || Hud->IsMenuOpen())
	{
		return;
	}
	const FVector Here = Person->GetActorLocation();

	// Bözsi néni at her stall, when no mission is under way: warmer the more he has done.
	if (Now >= NextBozsiAt)
	{
		const AStoryPerson* Bozsi = AFleaMarket::FindKeeper(GetWorld(), TEXT("B\u00f6zsi n\u00e9ni"));
		bool bMissionOn = false;
		for (TActorIterator<AMission> It(GetWorld()); It; ++It)
		{
			bMissionOn = bMissionOn || It->IsUnderway();
		}
		if (Bozsi && !Bozsi->IsHidden() && !bMissionOn && FVector::Dist2D(Bozsi->GetActorLocation(), Here) < PestiStart::BozsiReach)
		{
			int32 Done = 0;
			for (int32 i = 0; i < static_cast<int32>(UE_ARRAY_COUNT(PestiStart::ActOne)); ++i)
			{
				Done += IsActOneDone(i) ? 1 : 0;
			}
			const StreetName::FBozsiLine* Said = &StreetName::BozsiLines[0];
			for (const StreetName::FBozsiLine& Line : StreetName::BozsiLines)
			{
				if (Done >= Line.FromMissions)
				{
					Said = &Line;
				}
			}
			Hud->Say(TEXT("B\u00f6zsi n\u00e9ni"), Said->Hu, Said->En, 6.f);
			NextBozsiAt = Now + PestiStart::BozsiGap;
			NextGreetAt = FMath::Max(NextGreetAt, Now + PestiStart::GreetGapMin);
			return;
		}
	}

	// A passer-by close by greets him, once he has a name in the street.
	const int32 Rank = GetRenownRank();
	if (Now < NextGreetAt || Rank <= 0)
	{
		return;
	}
	const APedestrian* Nearest = nullptr;
	double NearestDistance = PestiStart::GreetReach;
	for (TActorIterator<APedestrian> It(GetWorld()); It; ++It)
	{
		const APedestrian* Walker = *It;
		if (Walker->IsHidden() || Walker->IsA<APoliceman>() || Walker->IsA<ACarjackedDriver>())
		{
			continue;
		}
		const double Distance = FVector::Dist2D(Walker->GetActorLocation(), Here);
		if (Distance < NearestDistance)
		{
			Nearest = Walker;
			NearestDistance = Distance;
		}
	}
	if (!Nearest)
	{
		return;
	}
	NextGreetAt = Now + FMath::FRandRange(PestiStart::GreetGapMin, PestiStart::GreetGapMax);

	// From a local up, now and then one has heard of his latest deed.
	int32 LastDeed = INDEX_NONE;
	for (int32 i = 0; i < StreetName::NumClippings; ++i)
	{
		if (IsActOneDone(i))
		{
			LastDeed = i;
		}
	}
	const TCHAR* Who = TEXT("J\u00e1r\u00f3kel\u0151");
	if (Rank >= 2 && LastDeed > 0 && FMath::RandRange(0, 2) == 0)
	{
		const StreetName::FLine& Place = StreetName::DeedPlaces[LastDeed];
		Hud->Say(Who, FString::Printf(TEXT("Hallottam \u00e1m, mit tett %s!"), Place.Hu),
			FString::Printf(TEXT("I heard what you did %s!"), Place.En), 4.f);
		return;
	}
	const StreetName::FLine& Line = StreetName::Greetings[FMath::Clamp(Rank, 1, 4) - 1][FMath::RandRange(0, 2)];
	Hud->Say(Who, Line.Hu, Line.En, 4.f);
}
