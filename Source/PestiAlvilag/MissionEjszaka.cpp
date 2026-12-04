// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionEjszaka.h"

#include "BoxingYardModel.h"
#include "Camera/PlayerCameraManager.h"
#include "CarModel.h"
#include "CarShowModel.h"
#include "CrashBits.h"
#include "CrashSound.h"
#include "DayNight.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Garage.h"
#include "GarageModel.h"
#include "LaciYard.h"
#include "LaciYardModel.h"
#include "PersonModel.h"
#include "PestiAlvilagGameModeBase.h"
#include "PestiCar.h"
#include "PestiHud.h"
#include "PestiPerson.h"
#include "Ruffian.h"
#include "StoryPerson.h"
#include "Tattersall.h"

namespace EjszakaPlan
{
	constexpr int32 TalkStep = 0;
	constexpr int32 DoorStep = 1;
	constexpr int32 WorkStep = 2;
	constexpr int32 WaitStep = 3;
	constexpr int32 TakeStep = 4;
	constexpr int32 OutStep = 5;
	constexpr int32 LoseStep = 6;
	constexpr int32 GarageStep = 7;

	constexpr float TalkRadius = 250.f;
	constexpr float DoorRadius = 200.f;
	constexpr float WorkRadius = 160.f;

	// The watchman opens between these hours.
	constexpr float NightFrom = 21.f;
	constexpr float NightUntil = 4.f;

	// In the hall's frame: outside the side door, where the player stands
	// inside once let in (and his yaw), and by the SSK as if at work.
	const FVector Knock(CarShowModel::SideDoorX, -CarShowModel::HalfWidth - 170.0, 0.0);
	const FVector LetInAt(CarShowModel::SideDoorX - 120.0, -CarShowModel::HalfWidth + 160.0, 0.0);
	constexpr double LetInYaw = 60.0;
	const FVector WorkAt(CarShowModel::Spots::Ssk.X, -480.0, 0.0);
	// The watchman's way out: to the door inside, then out in the lane by it, then over to the lads.
	const FVector DoorInside(CarShowModel::SideDoorX, -CarShowModel::HalfWidth + 90.0, 0.0);
	const FVector DoorOutside(CarShowModel::SideDoorX, -CarShowModel::HalfWidth - 130.0, 0.0);
	const FVector WatchLook(CarShowModel::SideDoorX + 160.0, -CarShowModel::HalfWidth - 330.0, 0.0);
	// The lads in the lane, a little further along it.
	const FVector LaneSpot(CarShowModel::SideDoorX + 420.0, -CarShowModel::HalfWidth - 380.0, 0.0);

	// The lads start this long after the player reaches the SSK (s).
	constexpr double RowAfter = 4.0;
	constexpr float WatchSpeed = 150.f;
	constexpr double ArrivedNear = 50.0;
	constexpr int32 NumLads = 3;
	// How keen the lads are on each other (ARuffian::Attack): slow, a show more than a fight.
	constexpr float LadEager = 0.35f;

	// The SSK on its turntable, a little above it so it settles.
	constexpr double SskLift = 60.0;
	// The glass goes when the car comes at it this fast (cm/s), from this far inside (cm).
	constexpr double SmashSpeed = 350.0;
	constexpr double SmashFrom = -450.0;
	// Out on the pavement past this (cm, the hall's X).
	constexpr double OutPast = 300.0;
	constexpr int32 SmashStars = 2;
	constexpr float WearWarning = 0.6f;

	// Parked in the garage this slow (cm/s), and the player out of it this near (cm).
	constexpr double ParkedSpeed = 60.0;
	constexpr double PlayerNear = 900.0;

	constexpr int32 HintKey = 41;
	constexpr int32 NoteKey = 84;
	constexpr float HintSeconds = 6.f;
	constexpr float NoteSeconds = 4.f;
	constexpr double NoteEvery = 8.0;
	constexpr float Fade = 1.2f;

	const TCHAR* const LaciName = TEXT("Laci");
	const TCHAR* const WatchName = TEXT("Ott\u00f3 b\u00e1csi");
	const TCHAR* const LadName = TEXT("Bandi egyik fia");
}

AMissionEjszaka::AMissionEjszaka()
{
	// Must match PestiStart::Ejszaka in the game mode.
	MissionId = TEXT("Ejszaka");
	Reward = 3000;
	TitleHu = TEXT("Az \u00e9jszakai ki\u00e1ll\u00edt\u00e1s");
	TitleEn = TEXT("The night show");
	Number = 0;
}

FVector AMissionEjszaka::Hall(const FVector& Local) const
{
	return ATattersall::ToCity(GetWorld(), Local);
}

double AMissionEjszaka::HallYaw(double LocalYaw) const
{
	return ATattersall::Frame(GetWorld()).Rotator().Yaw + LocalYaw;
}

FTransform AMissionEjszaka::GarageFrame() const
{
	TActorIterator<AGarage> It(GetWorld());
	if (It)
	{
		return It->GetActorTransform();
	}
	// The ground out on the pavement: straight down at the door is the house over the garage.
	const FVector2D Ahead = FVector2D(FRotator(0.0, GarageModel::CityYaw, 0.0).Vector());
	const FVector2D Probe = FVector2D(GarageModel::CityAt) + Ahead * 200.0;
	return FTransform(FRotator(0.0, GarageModel::CityYaw, 0.0), FVector(FVector2D(GarageModel::CityAt), GroundZ(Probe, 0.0)));
}

bool AMissionEjszaka::IsNight() const
{
	const ADayNight* Clock = ADayNight::Get(GetWorld());
	if (!Clock)
	{
		return true;
	}
	const float Hour = Clock->GetHour();
	return Hour >= EjszakaPlan::NightFrom || Hour < EjszakaPlan::NightUntil;
}

void AMissionEjszaka::SetUpMission()
{
	for (TActorIterator<ALaciYard> It(GetWorld()); It; ++It)
	{
		Laci = It->GetLaci();
		break;
	}
	const double YardGround = GroundZ(FVector2D(ALaciYard::ToCity(LaciYardModel::Spots::Laci, 0.0)), 0.0);
	const FVector LaciAt = Laci ? Laci->GetActorLocation() : ALaciYard::ToCity(LaciYardModel::Spots::Laci, YardGround);

	FMissionStep Talk;
	Talk.GoalHu = TEXT("Menj Lacihoz, Szerdahelyi utca");
	Talk.GoalEn = TEXT("Go to Laci on Szerdahelyi utca");
	Talk.Target = LaciAt;
	Talk.Radius = EjszakaPlan::TalkRadius;
	Talk.bPressE = true;
	Talk.Place = TEXT("Szerdahelyi utca");
	Talk.SceneSeconds = 18.f;
	Talk.SceneWith = Laci.Get();
	Steps.Add(Talk);
	bStartsAtRing = true;
	StartLetter = TEXT("L");

	FMissionStep Door;
	Door.GoalHu = TEXT("Este 9 ut\u00e1n kopogj a Tattersall oldalajtaj\u00e1n, Kerepesi \u00fat (E)");
	Door.GoalEn = TEXT("After 9 at night, knock at the Tattersall's side door, Kerepesi \u00fat (E)");
	Door.Target = Hall(EjszakaPlan::Knock);
	Door.Radius = EjszakaPlan::DoorRadius;
	Door.bPressE = true;
	Door.bManual = true;
	Door.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Door);

	FMissionStep Work;
	Work.GoalHu = TEXT("Menj az SSK-hoz, \u00e9s t\u00e9gy \u00fagy, mintha dolgozn\u00e1l rajta (E)");
	Work.GoalEn = TEXT("Go to the SSK and make as if you're working on it (E)");
	Work.Target = Hall(EjszakaPlan::WorkAt);
	Work.Radius = EjszakaPlan::WorkRadius;
	Work.bPressE = true;
	Work.bGuide = false;
	Work.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Work);

	FMissionStep Wait;
	Wait.GoalHu = TEXT("V\u00e1rj, am\u00edg az \u00e9jjeli\u0151r kimegy");
	Wait.GoalEn = TEXT("Wait for the watchman to go out");
	Wait.Target = Hall(EjszakaPlan::WorkAt);
	Wait.Radius = EjszakaPlan::WorkRadius;
	Wait.bManual = true;
	Wait.bGuide = false;
	Wait.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Wait);

	FMissionStep Take;
	Take.GoalHu = TEXT("\u00dclj be az SSK-ba. A p\u00f3tkulccsal indul");
	Take.GoalEn = TEXT("Get into the SSK. The spare key starts it");
	Take.Target = Hall(CarShowModel::Spots::Ssk);
	Take.Radius = 400.f;
	Take.bOnFoot = false;
	Take.bManual = true;
	Take.bGuide = false;
	Take.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Take);

	FMissionStep Out;
	Out.GoalHu = TEXT("Hajts ki vele az \u00fcvegajt\u00f3n kereszt\u00fcl!");
	Out.GoalEn = TEXT("Drive it out through the glass doors!");
	Out.Target = Hall(CarShowModel::Spots::OutOfDoors);
	Out.Radius = 300.f;
	Out.bOnFoot = false;
	Out.bManual = true;
	Out.bGuide = false;
	Out.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Out);

	const FVector GarageAt = GarageFrame().TransformPosition(GarageModel::CarAt);

	FMissionStep Lose;
	Lose.GoalHu = TEXT("R\u00e1zd le a rend\u0151r\u00f6ket");
	Lose.GoalEn = TEXT("Shake off the police");
	Lose.Target = GarageAt;
	Lose.bOnFoot = false;
	Lose.bManual = true;
	Lose.bGuide = false;
	Lose.Place = TEXT("B\u00e9rkocsis utca");
	Steps.Add(Lose);

	FMissionStep Park;
	Park.GoalHu = TEXT("\u00c1ll\u00edtsd az SSK-t a gar\u00e1zsodba, B\u00e9rkocsis utca, \u00e9s sz\u00e1llj ki");
	Park.GoalEn = TEXT("Leave the SSK in your garage on B\u00e9rkocsis utca and get out");
	Park.Target = GarageAt;
	Park.Radius = 300.f;
	Park.bOnFoot = false;
	Park.bManual = true;
	Park.Place = TEXT("B\u00e9rkocsis utca");
	Steps.Add(Park);

	Lads.SetNum(EjszakaPlan::NumLads);
}

void AMissionEjszaka::SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn)
{
	// Seconds after the line before it (or after now, if none is waiting).
	const double Now = GetWorld()->GetTimeSeconds();
	const double Last = Lines.Num() > 0 ? Lines.Last().At : Now;
	Lines.Add({ FMath::Max(Last, Now) + Seconds, Who, LineHu, LineEn });
}

void AMissionEjszaka::Hint(const FString& Text) const
{
	APestiHUD::Show(this, EjszakaPlan::HintKey, EjszakaPlan::HintSeconds, FColor(255, 210, 60), Text);
}

void AMissionEjszaka::WearOveralls(bool bOn)
{
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (!Game || Game->InOveralls() == bOn)
	{
		return;
	}
	Game->SetInOveralls(bOn);
	// On foot he changes at once; in a car, when he gets out.
	for (TActorIterator<APestiPerson> It(GetWorld()); It; ++It)
	{
		if (It->IsPlayerControlled() || Cast<APestiPerson>(GetPlayer()) == *It)
		{
			It->RefreshDress();
		}
	}
}

UCrashSound* AMissionEjszaka::SoundAt(const FVector& At)
{
	if (!Noise)
	{
		Noise = NewObject<UCrashSound>(this);
		Noise->SetupAttachment(GetRootComponent());
		Noise->bAllowSpatialization = true;
		Noise->bOverrideAttenuation = true;
		Noise->AttenuationOverrides.bAttenuate = true;
		Noise->AttenuationOverrides.bSpatialize = true;
		Noise->AttenuationOverrides.FalloffDistance = 7000.f;
		Noise->RegisterComponent();
	}
	Noise->SetWorldLocation(At);
	if (!Noise->IsPlaying())
	{
		Noise->Start();
	}
	return Noise.Get();
}

void AMissionEjszaka::LetIn()
{
	APestiPerson* Player = Cast<APestiPerson>(GetPlayer());
	if (!Player)
	{
		return;
	}
	Say(EjszakaPlan::WatchName, TEXT("Ki az ilyenkor? ... \u00c1, G\u00e1sp\u00e1r \u00far! Megismerem az overallt. Ilyenkor is dolgozik? J\u00f6jj\u00f6n, j\u00f6jj\u00f6n, hideg van."),
		TEXT("Who's there at this hour? ... Ah, Mr. G\u00e1sp\u00e1r! I know those overalls. Working at this hour too? Come in, come in, it's cold."), 6.f);
	SayLater(6.f, EjszakaPlan::WatchName, TEXT("\u00c9n itt \u00fcl\u00f6k az asztalomn\u00e1l, ha kell valami."),
		TEXT("I'll be sitting here at my table if you need anything."));

	// A moment of black, and he is inside by the door.
	const FTransform Frame = ATattersall::Frame(GetWorld());
	const FVector At = Frame.TransformPosition(EjszakaPlan::LetInAt) + FVector(0.0, 0.0, 100.0);
	const double FaceYaw = HallYaw(EjszakaPlan::LetInYaw);
	Player->SetActorLocationAndRotation(At, FRotator(0.0, FaceYaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);
	Player->GetCharacterMovement()->StopMovementImmediately();
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetControlRotation(FRotator(-10.0, FaceYaw, 0.0));
		if (PC->PlayerCameraManager)
		{
			PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, EjszakaPlan::Fade, FLinearColor::Black);
		}
	}
	FinishStep();
}

void AMissionEjszaka::StartRow()
{
	if (bRow)
	{
		return;
	}
	bRow = true;
	const FTransform Frame = ATattersall::Frame(GetWorld());
	const double Ground = Frame.GetLocation().Z;
	for (int32 i = 0; i < EjszakaPlan::NumLads; ++i)
	{
		const FVector Local = EjszakaPlan::LaneSpot + FVector(i * 110.0 - 110.0, (i % 2) * 80.0 - 40.0, 0.0);
		const FVector At = Frame.TransformPosition(Local);
		const FTransform Place(FRotator(0.0, HallYaw(i * 120.0), 0.0), FVector(At.X, At.Y, Ground + PersonModel::MiddleHeight + 10.0));
		ARuffian* Lad = GetWorld()->SpawnActorDeferred<ARuffian>(ARuffian::StaticClass(), Place, this, nullptr,
			ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
		if (!Lad)
		{
			continue;
		}
		Lad->Kind = ERuffian::Hired;
		Lad->StreetDress = BoxingYardModel::Lad(i);
		Lad->FinishSpawning(Place);
		AddMissionActor(Lad);
		Lads[i] = Lad;
	}
	// Two go at each other, slowly, for show; the third dances round them with his fists up.
	if (Lads[0] && Lads[1])
	{
		Lads[0]->Attack(Lads[1].Get(), EjszakaPlan::LadEager);
		Lads[1]->Attack(Lads[0].Get(), EjszakaPlan::LadEager);
	}
	if (Lads[2] && Lads[0])
	{
		Lads[2]->Circle(Lads[0].Get(), Hall(EjszakaPlan::LaneSpot + FVector(150.0, -60.0, 0.0)));
	}
	const double Now = GetWorld()->GetTimeSeconds();
	NextThump = Now;
	NextShout = Now + 0.5;
	Shouts = 0;
}

void AMissionEjszaka::TickRow()
{
	if (!bRow)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Middle = Hall(EjszakaPlan::LaneSpot) + FVector(0.0, 0.0, 120.0);
	if (Now >= NextThump)
	{
		// Blows and shoves: now and then someone hits the wall or a dustbin.
		NextThump = Now + FMath::FRandRange(1.5, 3.5);
		UCrashSound* Sound = SoundAt(Middle);
		Sound->Queue(FMath::RandBool() ? CrashSynth::EKind::Bump : CrashSynth::EKind::Clang, FMath::FRandRange(0.25f, 0.6f), 0.f);
	}
	if (Now < NextShout)
	{
		return;
	}
	NextShout = Now + 4.5;
	switch (Shouts++ % 4)
	{
	case 0:
		Say(EjszakaPlan::LadName, TEXT("Mit mondt\u00e1l a h\u00fagomr\u00f3l?! Gyere ide!"), TEXT("What did you say about my sister?! Come here!"), 4.f);
		break;
	case 1:
		Say(EjszakaPlan::LadName, TEXT("Engedj el! Seg\u00edts\u00e9g! Meg\u00f6l!"), TEXT("Let go of me! Help! He'll kill me!"), 4.f);
		break;
	case 2:
		Say(EjszakaPlan::LadName, TEXT("Na, ezt kapd ki!"), TEXT("Take that!"), 3.f);
		break;
	default:
		Say(EjszakaPlan::LadName, TEXT("Rend\u0151r! Hol van ilyenkor egy rend\u0151r?!"), TEXT("Police! Where's a policeman when you need one?!"), 4.f);
		break;
	}
}

void AMissionEjszaka::TickWatchman()
{
	AStoryPerson* Watchman = nullptr;
	for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
	{
		Watchman = It->GetWatchman();
		break;
	}
	if (!Watchman || !WatchMark)
	{
		return;
	}
	if (FVector::Dist2D(Watchman->GetActorLocation(), WatchMark->GetActorLocation()) > EjszakaPlan::ArrivedNear)
	{
		return;
	}
	if (Watch == EWatch::ToDoor)
	{
		// Through the door and out into the lane, towards the row.
		const FVector Out = Hall(EjszakaPlan::DoorOutside) + FVector(0.0, 0.0, PersonModel::MiddleHeight);
		Watchman->SetActorLocation(Out);
		WatchMark->SetActorLocation(Hall(EjszakaPlan::WatchLook));
		Watch = EWatch::Outside;
		Say(EjszakaPlan::WatchName, TEXT("H\u00e9, ti ott! Takarodjatok innen, mert h\u00edvom a rend\u0151rt!"),
			TEXT("Hey, you lot! Clear off, or I'll call the police!"), 5.f);
		return;
	}
	if (Watch == EWatch::Outside)
	{
		Watchman->Follow(nullptr);
		Watchman->FaceTowards(Hall(EjszakaPlan::LaneSpot));
	}
}

void AMissionEjszaka::SpawnSsk()
{
	if (Ssk)
	{
		return;
	}
	for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
	{
		It->SetShowSsk(false);
		break;
	}
	// On the turntable, facing the doors, as it stood for the show.
	const FTransform Frame = ATattersall::Frame(GetWorld());
	const FVector At = Frame.TransformPosition(CarShowModel::Spots::Ssk) + FVector(0.0, 0.0, EjszakaPlan::SskLift);
	const FTransform Place(FRotator(0.0, HallYaw(CarShowModel::Spots::SskYaw), 0.0), At);
	Ssk = GetWorld()->SpawnActorDeferred<APestiCar>(APestiCar::StaticClass(), Place, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn);
	if (Ssk)
	{
		const CarModel::FStyle Look = CarModel::SskStyle();
		Ssk->BodyColor = Look.PaintColor;
		Ssk->SetStyle(Look);
		Ssk->FinishSpawning(Place);
		AddMissionActor(Ssk.Get());
	}
}

void AMissionEjszaka::TickBreakOut()
{
	if (!Ssk)
	{
		return;
	}
	const FTransform Frame = ATattersall::Frame(GetWorld());
	const FVector Local = Frame.InverseTransformPosition(Ssk->GetActorLocation());
	const bool bInDoorway = FMath::Abs(Local.Y) < CarShowModel::DoorHalf + 150.0;
	if (!bSmashed && bInDoorway && Local.X > EjszakaPlan::SmashFrom && Local.X < 100.0)
	{
		const double Towards = FVector::DotProduct(Ssk->GetVelocity(), Frame.GetRotation().GetForwardVector());
		const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
		const double Now = GetWorld()->GetTimeSeconds();
		if (Towards > EjszakaPlan::SmashSpeed)
		{
			bSmashed = true;
			ATattersall* Show = nullptr;
			for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
			{
				Show = *It;
				break;
			}
			if (Show)
			{
				Show->SmashDoors();
			}
			const FVector Glass = Hall(FVector(-10.0, 0.0, 150.0));
			if (ACrashBits* Bits = ACrashBits::Get(GetWorld()))
			{
				Bits->Burst(Glass, Frame.GetRotation().GetForwardVector(), 1.f, true, Frame.GetLocation().Z);
				Bits->Burst(Glass + Frame.GetRotation().GetRightVector() * 150.0, Frame.GetRotation().GetForwardVector(), 0.8f, true, Frame.GetLocation().Z);
			}
			UCrashSound* Sound = SoundAt(Glass);
			Sound->Queue(CrashSynth::EKind::Glass, 1.f, 0.f);
			Sound->Queue(CrashSynth::EKind::Crunch, 0.8f, 0.05f);
			Sound->Queue(CrashSynth::EKind::Glass, 0.7f, 0.25f);
			if (APestiAlvilagGameModeBase* Crime = APestiAlvilagGameModeBase::Get(this))
			{
				Crime->ReportCrime(EjszakaPlan::SmashStars);
			}
			Say(EjszakaPlan::WatchName, TEXT("Az aut\u00f3! Az ajt\u00f3! Rend\u0151r! Rend\u0151r!"), TEXT("The car! The door! Police! Police!"), 4.f);
		}
		else if (Towards < 50.0 && Now - LastNote > EjszakaPlan::NoteEvery && Game)
		{
			LastNote = Now;
			Hint(TEXT("Lassan nem megy. Tolass vissza, \u00e9s nekifut\u00e1sb\u00f3l hajts neki az \u00fcvegnek  (Too slow. Back up and take a run at the glass)"));
		}
	}
	if (bSmashed && Local.X > EjszakaPlan::OutPast && GetPlayer() == Ssk.Get())
	{
		FinishStep();
	}
}

bool AMissionEjszaka::TickCarTrouble()
{
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (Game && Game->GetArrests() > ArrestsAtStart)
	{
		Fail(TEXT("Elkaptak a rend\u0151r\u00f6k"), TEXT("The police caught you"));
		return true;
	}
	if (!IsValid(Ssk.Get()) || Ssk->IsWrecked())
	{
		Fail(TEXT("\u00d6sszet\u00f6rted az SSK-t"), TEXT("You wrecked the SSK"));
		return true;
	}
	if (!bWarnedWear && Ssk->GetWear() > EjszakaPlan::WearWarning)
	{
		bWarnedWear = true;
		Hint(TEXT("Vigy\u00e1zz az SSK-ra! Ha \u00f6sszet\u00f6r\u00f6d, minden hi\u00e1ba volt  (Careful with the SSK! Wreck it and it was all for nothing)"));
	}
	return false;
}

void AMissionEjszaka::OnStepStarted(int32 Step)
{
	if (Step == EjszakaPlan::DoorStep)
	{
		Hint(TEXT("Az \u00e9jjeli\u0151r este 9-t\u0151l hajnali 4-ig van a csarnokban. A K gomb el\u0151re tekeri az \u00f3r\u00e1t  (The watchman is in the hall from 9 at night to 4 in the morning)"));
		return;
	}
	if (Step == EjszakaPlan::TakeStep)
	{
		SpawnSsk();
		APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
		ArrestsAtStart = Game ? Game->GetArrests() : 0;
		if (Ssk)
		{
			SetStepTarget(Ssk->GetActorLocation());
		}
		return;
	}
	if (Step == EjszakaPlan::LoseStep)
	{
		// The lads scatter, and the watchman is left staring at the broken doors.
		for (TObjectPtr<ARuffian>& Lad : Lads)
		{
			if (Lad)
			{
				Lad->Destroy();
				Lad = nullptr;
			}
		}
		bRow = false;
	}
}

void AMissionEjszaka::OnStepDone(int32 Step)
{
	const APawn* Player = GetPlayer();
	if (Step == EjszakaPlan::TalkStep)
	{
		if (Laci && Player)
		{
			Laci->FaceTowards(Player->GetActorLocation());
		}
		WearOveralls(true);
		Say(EjszakaPlan::LaciName,
			TEXT("Ma \u00e9jjel. Vedd fel G\u00e1sp\u00e1r overallj\u00e1t, a bel\u00e9p\u0151 ott van a zseb\u00e9n. Ott\u00f3 b\u00e1csi rosszul l\u00e1t, az overallt viszont megismeri."),
			TEXT("Tonight. Put on G\u00e1sp\u00e1r's overalls, the pass is on the pocket. Old Ott\u00f3 can't see much, but he knows those overalls."), 7.f);
		SayLater(7.f, EjszakaPlan::LaciName,
			TEXT("Kilenc ut\u00e1n kopogj az oldalajt\u00f3n. Bent menj az SSK-hoz, mintha dolgozn\u00e1l. Bandi fiai rendeznek egy kis cirkuszt a sik\u00e1torban."),
			TEXT("Knock at the side door after nine. Inside, go to the SSK as if to work. Bandi's lads will put on a bit of a circus in the lane."));
		SayLater(7.f, EjszakaPlan::LaciName,
			TEXT("Ha az \u00f6reg kimegy, a p\u00f3tkulcs a ti\u00e9d, az \u00fcvegajt\u00f3 meg... h\u00e1t, az \u00fcveg. Ut\u00e1na egyenesen a gar\u00e1zsodba, ott senki nem keresi."),
			TEXT("Once the old man's out, the spare key's yours, and the glass doors... well, they're glass. Then straight to your garage, nobody will look there."));
		return;
	}
	if (Step == EjszakaPlan::WorkStep)
	{
		RowAt = GetWorld()->GetTimeSeconds() + EjszakaPlan::RowAfter;
		Hint(TEXT("T\u00e9gy \u00fagy, mintha dolgozn\u00e1l. Bandi fiai mindj\u00e1rt itt lesznek  (Look busy. Bandi's lads will be here any moment)"));
		return;
	}
	if (Step == EjszakaPlan::TakeStep)
	{
		Hint(TEXT("A p\u00f3tkulcs illik. A motor felb\u0151g  (The spare key fits. The engine roars)"));
		return;
	}
	if (Step == EjszakaPlan::OutStep)
	{
		Hint(TEXT("Kint vagy az SSK-val! Most t\u0171nj el  (You're out with the SSK! Now get away)"));
		return;
	}
	if (Step == EjszakaPlan::GarageStep)
	{
		Lines.Reset();
		// The SSK stays: the garage keeps it once its doors shut.
		bKeepSsk = true;
		if (Ssk)
		{
			KeepAfterMission(Ssk.Get());
		}
		WearOveralls(false);
		for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
		{
			It->ResetStaff();
			break;
		}
		Hint(TEXT("Az SSK a gar\u00e1zsodban van. Eg\u00e9sz Pest r\u00f3la besz\u00e9l majd  (The SSK is in your garage. All Pest will be talking about it)"));
	}
}

void AMissionEjszaka::TickStep(int32 Step, float DeltaSeconds)
{
	// Lines said a little later, in turn.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Lines.Num() > 0 && Now >= Lines[0].At)
	{
		Say(Lines[0].Who, Lines[0].Hu, Lines[0].En, 7.f);
		Lines.RemoveAt(0);
	}
	TickRow();
	TickWatchman();

	const APawn* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	const APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (Step == EjszakaPlan::DoorStep)
	{
		const bool bThere = FVector::Dist2D(Player->GetActorLocation(), Steps[Step].Target) < Steps[Step].Radius;
		if (!bThere || !Player->IsA<APestiPerson>() || !PC || !PC->WasInputKeyJustPressed(EKeys::E))
		{
			return;
		}
		if (!IsNight() || ATattersall::IsOpen(GetWorld()))
		{
			Say(EjszakaPlan::WatchName, TEXT("(Senki nem nyit. Az \u00e9jjeli\u0151r csak este 9 ut\u00e1n van bent.)"),
				TEXT("(Nobody opens. The watchman is only in after 9 at night.)"), 4.f);
			return;
		}
		const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
		if (Game && Game->GetWantedLevel() > 0)
		{
			Say(EjszakaPlan::WatchName, TEXT("Rend\u0151rs\u00edp? Ilyenkor nem nyitok ajt\u00f3t senkinek!"),
				TEXT("Police whistles? I'm not opening the door to anyone now!"), 4.f);
			return;
		}
		LetIn();
		return;
	}
	if (Step == EjszakaPlan::WaitStep)
	{
		if (Watch == EWatch::Outside)
		{
			FinishStep();
			return;
		}
		if (RowAt > 0.0 && Now >= RowAt && !bRow)
		{
			StartRow();
			AStoryPerson* Watchman = nullptr;
			for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
			{
				Watchman = It->GetWatchman();
				break;
			}
			if (Watchman)
			{
				if (!WatchMark)
				{
					WatchMark = SpawnForMission<ATargetPoint>(Hall(EjszakaPlan::DoorInside), 0.0);
				}
				if (WatchMark)
				{
					WatchMark->SetActorLocation(Hall(EjszakaPlan::DoorInside));
					Watchman->WalkSpeed = EjszakaPlan::WatchSpeed;
					Watchman->FollowDistance = 20.f;
					Watchman->Follow(WatchMark.Get());
					Watch = EWatch::ToDoor;
				}
				Say(EjszakaPlan::WatchName, TEXT("Mi a csuda ez a l\u00e1rma? Megint azok a csirkefog\u00f3k a sik\u00e1torban!"),
					TEXT("What on earth is that racket? Those rascals in the lane again!"), 4.f);
			}
			else
			{
				// Nobody to draw out: on with it.
				FinishStep();
			}
		}
		return;
	}
	if (Step == EjszakaPlan::TakeStep)
	{
		if (Ssk && Player == Ssk.Get())
		{
			FinishStep();
			return;
		}
		if (TickCarTrouble())
		{
			return;
		}
		return;
	}
	if (Step < EjszakaPlan::OutStep)
	{
		return;
	}
	if (TickCarTrouble())
	{
		return;
	}
	const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	const int32 Wanted = Game ? Game->GetWantedLevel() : 0;
	if (Step == EjszakaPlan::OutStep)
	{
		TickBreakOut();
		return;
	}
	if (Step == EjszakaPlan::LoseStep)
	{
		if (Wanted > 0)
		{
			bChased = true;
			return;
		}
		if (bChased)
		{
			Hint(TEXT("Ler\u00e1ztad \u0151ket. Most a gar\u00e1zsba vele  (You've lost them. Now to the garage)"));
		}
		FinishStep();
		return;
	}
	if (Step == EjszakaPlan::GarageStep)
	{
		if (Wanted > 0)
		{
			return;
		}
		const FVector Local = GarageFrame().InverseTransformPosition(Ssk->GetActorLocation());
		const bool bInRoom = Local.X < GarageModel::InFrom && Local.X > -GarageModel::Depth && FMath::Abs(Local.Y) < GarageModel::HalfWidth;
		const bool bStill = Ssk->GetVelocity().Size2D() < EjszakaPlan::ParkedSpeed;
		if (bInRoom && bStill && Player->IsA<APestiPerson>()
			&& FVector::Dist2D(Player->GetActorLocation(), Ssk->GetActorLocation()) < EjszakaPlan::PlayerNear)
		{
			FinishStep();
		}
	}
}

bool AMissionEjszaka::GetRetrySpot(FVector& OutAt, double& OutYaw) const
{
	const FVector Gate = LaciYardModel::Spots::Gate + FVector(300.0, 0.0, 0.0);
	const FVector2D Flat(ALaciYard::ToCity(Gate, 0.0));
	OutAt = FVector(Flat, GroundZ(Flat, 0.0) + PersonModel::MiddleHeight + 10.0);
	OutYaw = LaciYardModel::CityYaw;
	return true;
}

void AMissionEjszaka::OnFailed()
{
	Lines.Reset();
	bRow = false;
	// Out of the car, so that trying again finds him on his feet; if he
	// cannot get out, the car stays rather than vanish under him.
	if (IsValid(Ssk.Get()) && GetPlayer() == Ssk.Get() && !Ssk->ForceDriverOut())
	{
		bKeepSsk = true;
		KeepAfterMission(Ssk.Get());
	}
	if (WatchMark)
	{
		WatchMark->Destroy();
		WatchMark = nullptr;
	}
	for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
	{
		It->ResetStaff();
		break;
	}
}

void AMissionEjszaka::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed)
	{
		WearOveralls(false);
		// Not taken after all: the SSK is back on its turntable.
		const APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
		if (!bKeepSsk && !(Game && Game->IsMissionDone(MissionId)))
		{
			for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
			{
				It->SetShowSsk(true);
				break;
			}
		}
	}
	Super::EndPlay(EndPlayReason);
}
