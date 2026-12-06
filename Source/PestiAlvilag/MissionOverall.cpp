// Fill out your copyright notice in the Description page of Project Settings.

#include "MissionOverall.h"

#include "CarShowModel.h"
#include "CrashBits.h"
#include "CrashSound.h"
#include "Engine/TargetPoint.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "LaciYard.h"
#include "LaciYardModel.h"
#include "PersonModel.h"
#include "PestiAlvilagGameModeBase.h"
#include "PestiHud.h"
#include "PestiPerson.h"
#include "StoryPerson.h"
#include "Tattersall.h"

namespace OverallPlan
{
	constexpr int32 TalkStep = 0;
	constexpr int32 ShowStep = 1;
	constexpr int32 LookStep = 2;
	constexpr int32 KidStep = 3;
	constexpr int32 GrabStep = 4;
	constexpr int32 BackStep = 5;

	constexpr float TalkRadius = 250.f;
	constexpr float ShowRadius = 600.f;
	// The back of the hall counts from this near the hook (cm).
	constexpr float LookRadius = 450.f;
	constexpr float KidRadius = 200.f;
	constexpr float GrabRadius = 130.f;

	// Pityu on the pavement before the hall, where he runs to throw, and where he runs off to (the hall's frame).
	const FVector KidSpot(700.0, -760.0, 0.0);
	constexpr double KidYaw = 160.0;
	const FVector ThrowSpot(160.0, -120.0, 0.0);
	const FVector RunOff(1600.0, 1500.0, 0.0);
	// Gáspár's way to the doors and back, by the aisle between the SSK and the left-hand cars; Weisz's from his place.
	const FVector GasparWay[] = { FVector(-3050.0, -470.0, 0.0), FVector(-400.0, -470.0, 0.0), FVector(-180.0, -220.0, 0.0) };
	const FVector WeiszLook(-200.0, 160.0, 0.0);
	// Pityu goes when the player is this near the hook (cm); the staff look out this long (s).
	constexpr double InPlace = 1300.0;
	constexpr double LookSeconds = 9.0;
	// Gáspár catches a hand at the hook from this near (cm).
	constexpr double CaughtNear = 700.0;
	// How fast they go (cm/s), and how close they keep to their marker.
	constexpr float KidSpeed = 380.f;
	constexpr float StaffSpeed = 190.f;
	constexpr float MarkClose = 25.f;
	constexpr double ArrivedNear = 45.0;

	// Fifty fillér for Pityu, each time.
	constexpr int32 KidFee = 50;

	constexpr double ShutHintEvery = 10.0;
	constexpr int32 HintKey = 39;
	constexpr int32 NoteKey = 83;
	constexpr float HintSeconds = 6.f;
	constexpr float NoteSeconds = 4.f;
	constexpr double NoteEvery = 3.5;

	const TCHAR* const LaciName = TEXT("Laci");
	const TCHAR* const GasparName = TEXT("G\u00e1sp\u00e1r");
	const TCHAR* const WeiszName = TEXT("Weisz \u00far");
	const TCHAR* const KidName = TEXT("Pityu");
}

AMissionOverall::AMissionOverall()
{
	// Must match PestiStart::Overall in the game mode.
	MissionId = TEXT("Overall");
	Reward = 600;
	TitleHu = TEXT("Az overall");
	TitleEn = TEXT("The overalls");
	Number = 0;
}

FVector AMissionOverall::Hall(const FVector& Local) const
{
	return ATattersall::ToCity(GetWorld(), Local);
}

void AMissionOverall::SetUpMission()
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
	Talk.Radius = OverallPlan::TalkRadius;
	Talk.bPressE = true;
	Talk.Place = TEXT("Szerdahelyi utca");
	Talk.SceneSeconds = 18.f;
	Talk.SceneWith = Laci.Get();
	Steps.Add(Talk);
	bStartsAtRing = true;
	StartLetter = TEXT("L");

	FMissionStep Show;
	Show.GoalHu = TEXT("Menj a Tattersallba nyitvatart\u00e1si id\u0151ben, Kerepesi \u00fat");
	Show.GoalEn = TEXT("Go to the Tattersall while it is open, Kerepesi \u00fat");
	Show.Target = Hall(CarShowModel::Spots::OutOfDoors);
	Show.Radius = OverallPlan::ShowRadius;
	Show.bOnFoot = false;
	Show.bManual = true;
	Show.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Show);

	FMissionStep Look;
	Look.GoalHu = TEXT("Keresd meg G\u00e1sp\u00e1rt, a szerel\u0151t, a csarnok h\u00e1ts\u00f3 r\u00e9sz\u00e9ben");
	Look.GoalEn = TEXT("Find G\u00e1sp\u00e1r the mechanic at the back of the hall");
	Look.Target = Hall(CarShowModel::Workshop::Grab);
	Look.Radius = OverallPlan::LookRadius;
	Look.bManual = true;
	Look.bGuide = false;
	Look.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Look);

	FMissionStep KidAsk;
	KidAsk.GoalHu = TEXT("Fizess Pityunak, az \u00fajs\u00e1gos fi\u00fanak a csarnok el\u0151tt, hogy csapjon zajt (E)");
	KidAsk.GoalEn = TEXT("Pay Pityu the newsboy outside the hall to make a racket (E)");
	KidAsk.Target = Hall(OverallPlan::KidSpot);
	KidAsk.Radius = OverallPlan::KidRadius;
	KidAsk.bPressE = true;
	KidAsk.bManual = true;
	KidAsk.bGuide = false;
	KidAsk.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(KidAsk);

	FMissionStep Grab;
	Grab.GoalHu = TEXT("\u00c1llj G\u00e1sp\u00e1r padja mell\u00e9. Ha mindenki kin\u00e9z, vedd le az overallt a fogasr\u00f3l (E)");
	Grab.GoalEn = TEXT("Stand by G\u00e1sp\u00e1r's bench. When everyone looks away, take the overalls off the hook (E)");
	Grab.Target = Hall(CarShowModel::Workshop::Grab);
	Grab.Radius = OverallPlan::GrabRadius;
	Grab.bPressE = true;
	Grab.bManual = true;
	Grab.bGuide = false;
	Grab.Place = TEXT("Kerepesi \u00fat");
	Steps.Add(Grab);

	FMissionStep Back;
	Back.GoalHu = TEXT("Vidd az overallt Lacinak");
	Back.GoalEn = TEXT("Take the overalls to Laci");
	Back.Target = LaciAt;
	Back.Radius = OverallPlan::TalkRadius;
	Back.bPressE = true;
	Back.Place = TEXT("Szerdahelyi utca");
	Back.SceneSeconds = 13.f;
	Back.SceneWith = Laci.Get();
	Steps.Add(Back);

	Routes.SetNum(3);
	Walkers.SetNum(3);
	Marks.SetNum(3);
}

void AMissionOverall::SayLater(float Seconds, const FString& Who, const FString& LineHu, const FString& LineEn)
{
	// Seconds after the line before it (or after now, if none is waiting).
	const double Now = GetWorld()->GetTimeSeconds();
	const double Last = Lines.Num() > 0 ? Lines.Last().At : Now;
	Lines.Add({ FMath::Max(Last, Now) + Seconds, Who, LineHu, LineEn });
}

void AMissionOverall::Hint(const FString& Text) const
{
	APestiHUD::Show(this, OverallPlan::HintKey, OverallPlan::HintSeconds, FColor(255, 210, 60), Text);
}

void AMissionOverall::HintShut()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Now - LastShutHint > OverallPlan::ShutHintEvery)
	{
		LastShutHint = Now;
		Hint(TEXT("A ki\u00e1ll\u00edt\u00e1s z\u00e1rva. Reggel 9-kor nyit, este 7-kor z\u00e1r  (The show is shut. It opens at 9 in the morning and shuts at 7 in the evening)"));
	}
}

void AMissionOverall::PutKidOnPavement()
{
	const FTransform Frame = ATattersall::Frame(GetWorld());
	const FVector At = Hall(OverallPlan::KidSpot);
	const FVector2D Flat(At);
	const FVector Spot(Flat, GroundZ(Flat, At.Z) + PersonModel::MiddleHeight);
	const double Yaw = Frame.Rotator().Yaw + OverallPlan::KidYaw;
	if (!Kid)
	{
		Kid = SpawnForMission<AStoryPerson>(Spot, Yaw);
		if (Kid)
		{
			Kid->SetOutfit(CarShowModel::Urchin());
			Kid->WalkSpeed = OverallPlan::KidSpeed;
		}
		return;
	}
	Kid->Follow(nullptr);
	Kid->SetInWorld(true);
	Kid->SetActorLocationAndRotation(Spot, FRotator(0.0, Yaw, 0.0));
	Routes[0] = FRoute();
}

bool AMissionOverall::PayKid()
{
	APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this);
	if (!Game)
	{
		return false;
	}
	if (Game->GetMoney() < OverallPlan::KidFee)
	{
		Say(OverallPlan::KidName, TEXT("Ingyen? Azt a nagyapja csin\u00e1lja, uram!"), TEXT("For nothing? Not on your life, mister!"), 4.f);
		return false;
	}
	Game->AddMoney(-OverallPlan::KidFee);
	if (Kid)
	{
		if (const APawn* Player = GetPlayer())
		{
			Kid->FaceTowards(Player->GetActorLocation());
		}
	}
	Say(OverallPlan::KidName, TEXT("\u00d6tven fill\u00e9r? Egy pet\u00e1rd\u00e1t dobok az \u00fcvegajt\u00f3hoz, olyat sz\u00f3l, hogy a Keletiben is hallj\u00e1k! Sz\u00f3ljon, ha a hely\u00e9n van."),
		TEXT("Fifty fill\u00e9r? I'll throw a banger at the glass doors, so loud they'll hear it at Keleti! Get yourself in place."), 6.f);
	Phase = EPhase::Waiting;
	bNeedPay = false;
	return true;
}

void AMissionOverall::SendAlong(int32 Slot, AStoryPerson* Who, const TArray<FVector>& Points)
{
	if (!Who || !Routes.IsValidIndex(Slot) || Points.Num() == 0)
	{
		return;
	}
	Walkers[Slot] = Who;
	FRoute& Route = Routes[Slot];
	Route.Points = Points;
	Route.Next = 0;
	Route.ArrivedAt = -1.0;
	if (!Marks[Slot])
	{
		Marks[Slot] = SpawnForMission<ATargetPoint>(Hall(Points[0]), 0.0);
	}
	if (Marks[Slot])
	{
		Marks[Slot]->SetActorLocation(Hall(Points[0]));
	}
	Who->FollowDistance = OverallPlan::MarkClose;
	Who->Follow(Marks[Slot].Get());
}

void AMissionOverall::TickRoutes()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Slot = 0; Slot < Routes.Num(); ++Slot)
	{
		FRoute& Route = Routes[Slot];
		AStoryPerson* Who = Walkers[Slot].Get();
		ATargetPoint* Mark = Marks[Slot].Get();
		if (!Who || !Mark || Route.Points.Num() == 0 || Route.ArrivedAt >= 0.0)
		{
			continue;
		}
		if (FVector::Dist2D(Who->GetActorLocation(), Mark->GetActorLocation()) > OverallPlan::ArrivedNear)
		{
			continue;
		}
		if (Route.Next + 1 < Route.Points.Num())
		{
			++Route.Next;
			Mark->SetActorLocation(Hall(Route.Points[Route.Next]));
		}
		else
		{
			Route.ArrivedAt = Now;
			Who->Follow(nullptr);
		}
	}
}

bool AMissionOverall::HasArrived(int32 Slot) const
{
	return Routes.IsValidIndex(Slot) && Routes[Slot].Points.Num() > 0 && Routes[Slot].ArrivedAt >= 0.0;
}

void AMissionOverall::Bang()
{
	const FVector At = Hall(OverallPlan::ThrowSpot + FVector(-40.0, 0.0, 30.0));
	const FTransform Frame = ATattersall::Frame(GetWorld());
	if (ACrashBits* Bits = ACrashBits::Get(GetWorld()))
	{
		Bits->Burst(At, Frame.GetRotation().GetForwardVector(), 0.8f, false, Frame.GetLocation().Z);
	}
	if (!Firecracker)
	{
		Firecracker = NewObject<UCrashSound>(this);
		Firecracker->SetupAttachment(GetRootComponent());
		Firecracker->bAllowSpatialization = true;
		Firecracker->bOverrideAttenuation = true;
		Firecracker->AttenuationOverrides.bAttenuate = true;
		Firecracker->AttenuationOverrides.bSpatialize = true;
		Firecracker->AttenuationOverrides.FalloffDistance = 9000.f;
		Firecracker->RegisterComponent();
	}
	Firecracker->SetWorldLocation(At);
	if (!Firecracker->IsPlaying())
	{
		Firecracker->Start();
	}
	Firecracker->Queue(CrashSynth::EKind::Crunch, 1.f, 0.f);
	Firecracker->Queue(CrashSynth::EKind::Clang, 0.7f, 0.12f);
	Firecracker->Queue(CrashSynth::EKind::Bump, 0.9f, 0.3f);
}

void AMissionOverall::OnStepStarted(int32 Step)
{
	if (Step == OverallPlan::KidStep)
	{
		PutKidOnPavement();
		Hint(TEXT("Pityu az \u00fajs\u00e1gos fi\u00fa a csarnok el\u0151tt. \u00d6tven fill\u00e9r\u00e9rt b\u00e1rmit megcsin\u00e1l  (Pityu the newsboy is outside the hall. He'll do anything for fifty fill\u00e9r)"));
		return;
	}
	if (Step == OverallPlan::GrabStep)
	{
		Phase = EPhase::Waiting;
		bNeedPay = false;
		Hint(TEXT("Menj vissza G\u00e1sp\u00e1r padj\u00e1hoz. Pityu akkor dob, ha m\u00e1r ott vagy  (Go back to G\u00e1sp\u00e1r's bench. Pityu throws once you're there)"));
	}
}

void AMissionOverall::OnStepDone(int32 Step)
{
	const APawn* Player = GetPlayer();
	if (Step == OverallPlan::TalkStep)
	{
		if (Laci && Player)
		{
			Laci->FaceTowards(Player->GetActorLocation());
		}
		Say(OverallPlan::LaciName,
			TEXT("Kulcs megvan. De \u00e9jjel ott az \u00e9jjeli\u0151r. Egyvalakit enged be b\u00e1rmikor: G\u00e1sp\u00e1rt, a ki\u00e1ll\u00edt\u00e1s szerel\u0151j\u00e9t."),
			TEXT("We have the key. But at night there's the watchman. There's one man he lets in at any hour: G\u00e1sp\u00e1r, the show's mechanic."), 6.f);
		SayLater(6.f, OverallPlan::LaciName,
			TEXT("G\u00e1sp\u00e1r overallja a padja melletti fogason l\u00f3g, rajta a bel\u00e9p\u0151. Az kell nek\u00fcnk, overall \u00e9s bel\u00e9p\u0151."),
			TEXT("G\u00e1sp\u00e1r's overalls hang on a hook by his bench, with his pass clipped on. That's what we need, overalls and pass."));
		SayLater(6.f, OverallPlan::LaciName,
			TEXT("Csak h\u00e1t G\u00e1sp\u00e1r eg\u00e9sz nap ott pepecsel mellette. Valahogy el kell csalni onnan."),
			TEXT("Only G\u00e1sp\u00e1r potters about right beside it all day. You'll have to get him away from there somehow."));
		return;
	}
	if (Step == OverallPlan::ShowStep)
	{
		Hint(TEXT("A szerel\u0151 a csarnok h\u00e1tulj\u00e1ban dolgozik, a karzat alatt  (The mechanic works at the back of the hall, under the gallery)"));
		return;
	}
	if (Step == OverallPlan::LookStep)
	{
		for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
		{
			if (AStoryPerson* Gaspar = It->GetMechanic())
			{
				if (Player)
				{
					Gaspar->FaceTowards(Player->GetActorLocation());
				}
			}
			break;
		}
		Say(OverallPlan::GasparName, TEXT("L\u00e1togat\u00f3 a m\u0171helybe nem j\u00f6het, uram. Ha a motor \u00e9rdekli, Weisz \u00far sz\u00edvesen megmutatja."),
			TEXT("Visitors aren't allowed in the workshop, sir. If it's the engine you're after, Mr. Weisz will gladly show you."), 6.f);
		return;
	}
	if (Step == OverallPlan::GrabStep)
	{
		Say(OverallPlan::GasparName, TEXT("K\u00f6lyk\u00f6k! Egyszer m\u00e9g elkapom azt a kis..."), TEXT("Kids! One day I'll catch that little..."), 5.f);
		Hint(TEXT("Megvan az overall \u00e9s a bel\u00e9p\u0151. Senki sem l\u00e1tta  (You have the overalls and the pass. Nobody saw)"));
		return;
	}
	if (Step == OverallPlan::BackStep)
	{
		Lines.Reset();
		if (Laci && Player)
		{
			Laci->FaceTowards(Player->GetActorLocation());
		}
		Say(OverallPlan::LaciName,
			TEXT("G\u00e1sp\u00e1r Ferenc, szerel\u0151. Ezzel a c\u00e9dul\u00e1val \u00e9jjel is bejutsz. M\u00e1r csak az kell, hogy az \u00e9jjeli\u0151r kimenjen."),
			TEXT("Ferenc G\u00e1sp\u00e1r, mechanic. With this card you'll get in at night too. All we need now is for the watchman to step outside."), 6.f);
		SayLater(6.f, OverallPlan::LaciName,
			TEXT("Ahhoz kell egy kis cirkusz az utc\u00e1n. Bandi fiai \u00e9rtenek az ilyesmihez."),
			TEXT("For that we need a bit of a circus in the street. Bandi's lads know all about that sort of thing."));
	}
}

void AMissionOverall::TickDistraction()
{
	ATattersall* Show = nullptr;
	for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
	{
		Show = *It;
		break;
	}
	AStoryPerson* Gaspar = Show ? Show->GetMechanic() : nullptr;
	AStoryPerson* Weisz = Show ? Show->GetSalesman() : nullptr;
	const APawn* Player = GetPlayer();
	if (!Show || !Player)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Hook = Hall(CarShowModel::Workshop::Grab);
	const double FromHook = FVector::Dist2D(Player->GetActorLocation(), Hook);
	const bool bOpen = ATattersall::IsOpen(GetWorld());

	switch (Phase)
	{
	case EPhase::Waiting:
		// Pityu goes once the player is in place at the back, and the show is open.
		if (!bNeedPay && bOpen && FromHook < OverallPlan::InPlace && Kid)
		{
			TArray<FVector> Way;
			Way.Add(OverallPlan::ThrowSpot);
			SendAlong(0, Kid.Get(), Way);
			Phase = EPhase::Running;
		}
		break;
	case EPhase::Running:
		if (HasArrived(0))
		{
			Bang();
			TArray<FVector> Off;
			Off.Add(OverallPlan::RunOff);
			SendAlong(0, Kid.Get(), Off);
			if (Gaspar)
			{
				TArray<FVector> Way;
				for (const FVector& Point : OverallPlan::GasparWay)
				{
					Way.Add(Point);
				}
				Gaspar->WalkSpeed = OverallPlan::StaffSpeed;
				SendAlong(1, Gaspar, Way);
			}
			if (Weisz)
			{
				TArray<FVector> Way;
				Way.Add(OverallPlan::WeiszLook);
				Weisz->WalkSpeed = OverallPlan::StaffSpeed;
				SendAlong(2, Weisz, Way);
			}
			Say(OverallPlan::GasparName, TEXT("Mi volt ez?! Az ajt\u00f3!"), TEXT("What was that?! The door!"), 3.f);
			SayLater(3.f, OverallPlan::WeiszName, TEXT("J\u00e9zusm\u00e1ria, az \u00fcveg! G\u00e1sp\u00e1r, j\u00f6jj\u00f6n, n\u00e9zze!"), TEXT("Good heavens, the glass! G\u00e1sp\u00e1r, come and look!"));
			Phase = EPhase::Away;
		}
		break;
	case EPhase::Away:
		// Pityu is off down the street and out of sight.
		if (HasArrived(0) && Kid)
		{
			Kid->SetInWorld(false);
		}
		// They look out a while, then come back by the same way.
		if (HasArrived(1) && Now - Routes[1].ArrivedAt > OverallPlan::LookSeconds && Gaspar)
		{
			TArray<FVector> Way;
			for (int32 i = static_cast<int32>(UE_ARRAY_COUNT(OverallPlan::GasparWay)) - 2; i >= 0; --i)
			{
				Way.Add(OverallPlan::GasparWay[i]);
			}
			Way.Add(CarShowModel::Workshop::Gaspar);
			SendAlong(1, Gaspar, Way);
			if (Weisz)
			{
				TArray<FVector> Home;
				Home.Add(CarShowModel::SalesmanSpot);
				SendAlong(2, Weisz, Home);
			}
			Say(OverallPlan::GasparName, TEXT("Csak egy pet\u00e1rda. Az \u00fcveg kib\u00edrta, h\u00e1la istennek."), TEXT("Only a banger. The glass held, thank God."), 4.f);
			Phase = EPhase::Back;
		}
		break;
	case EPhase::Back:
		if (HasArrived(1))
		{
			Show->ResetStaff();
			// Back at his bench, and the overalls still there: Pityu again.
			bNeedPay = true;
			Phase = EPhase::Waiting;
			PutKidOnPavement();
			Steps[OverallPlan::GrabStep].GoalHu = TEXT("G\u00e1sp\u00e1r visszaj\u00f6tt. Fizess Pityunak m\u00e9g egyszer (E)");
			Steps[OverallPlan::GrabStep].GoalEn = TEXT("G\u00e1sp\u00e1r is back. Pay Pityu once more (E)");
			SetStepTarget(Hall(OverallPlan::KidSpot));
		}
		break;
	default:
		break;
	}

	// E at the hook, or by Pityu when he wants paying again.
	const APlayerController* PC = Cast<APlayerController>(Player->GetController());
	if (!PC || !Player->IsA<APestiPerson>() || !PC->WasInputKeyJustPressed(EKeys::E))
	{
		return;
	}
	if (bNeedPay && Kid && FVector::Dist2D(Player->GetActorLocation(), Kid->GetActorLocation()) < OverallPlan::KidRadius)
	{
		if (PayKid())
		{
			Steps[OverallPlan::GrabStep].GoalHu = TEXT("\u00c1llj G\u00e1sp\u00e1r padja mell\u00e9. Ha mindenki kin\u00e9z, vedd le az overallt a fogasr\u00f3l (E)");
			Steps[OverallPlan::GrabStep].GoalEn = TEXT("Stand by G\u00e1sp\u00e1r's bench. When everyone looks away, take the overalls off the hook (E)");
			SetStepTarget(Hook);
		}
		return;
	}
	if (FromHook > OverallPlan::GrabRadius)
	{
		return;
	}
	const bool bGasparNear = Gaspar && bOpen && FVector::Dist2D(Gaspar->GetActorLocation(), Hook) < OverallPlan::CaughtNear;
	if (bGasparNear)
	{
		Gaspar->FaceTowards(Player->GetActorLocation());
		Say(OverallPlan::GasparName, TEXT("H\u00e9! Az az \u00e9n overallom! Weisz \u00far, rend\u0151rt!"), TEXT("Hey! Those are my overalls! Mr. Weisz, call the police!"), 4.f);
		if (APestiAlvilagGameModeBase* Game = APestiAlvilagGameModeBase::Get(this))
		{
			Game->ReportCrime(1);
		}
		Fail(TEXT("G\u00e1sp\u00e1r rajtakapott"), TEXT("G\u00e1sp\u00e1r caught you at it"));
		return;
	}
	Show->SetOverallsOnHook(false);
	FinishStep();
}

void AMissionOverall::TickStep(int32 Step, float DeltaSeconds)
{
	// Lines said a little later, in turn.
	const double Now = GetWorld()->GetTimeSeconds();
	if (Lines.Num() > 0 && Now >= Lines[0].At)
	{
		Say(Lines[0].Who, Lines[0].Hu, Lines[0].En, 7.f);
		Lines.RemoveAt(0);
	}
	TickRoutes();

	const APawn* Player = GetPlayer();
	if (!Player)
	{
		return;
	}
	const double Distance = FVector::Dist2D(Player->GetActorLocation(), Steps[Step].Target);
	const bool bThere = Distance < Steps[Step].Radius;
	const bool bOpen = ATattersall::IsOpen(GetWorld());
	if (Step == OverallPlan::ShowStep)
	{
		if (bThere && bOpen)
		{
			FinishStep();
		}
		else if (bThere)
		{
			HintShut();
		}
		return;
	}
	if (Step == OverallPlan::LookStep)
	{
		if (!bOpen)
		{
			if (Distance < OverallPlan::ShowRadius * 6.0)
			{
				HintShut();
			}
			return;
		}
		if (bThere && Player->IsA<APestiPerson>())
		{
			FinishStep();
		}
		return;
	}
	if (Step == OverallPlan::KidStep)
	{
		const APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (Kid && bThere && Player->IsA<APestiPerson>() && PC && PC->WasInputKeyJustPressed(EKeys::E) && PayKid())
		{
			FinishStep();
			return;
		}
		if (bThere && Now - LastNote > OverallPlan::NoteEvery)
		{
			LastNote = Now;
			const FString Money = APestiAlvilagGameModeBase::FormatMoney(OverallPlan::KidFee);
			APestiHUD::Show(this, OverallPlan::NoteKey, OverallPlan::NoteSeconds, FColor(255, 210, 60),
				FString(TEXT("E: fizetsz Pityunak, ")) + Money + TEXT("  (E: pay Pityu, ") + Money + TEXT(")"));
		}
		return;
	}
	if (Step == OverallPlan::GrabStep)
	{
		TickDistraction();
	}
}

bool AMissionOverall::GetRetrySpot(FVector& OutAt, double& OutYaw) const
{
	const FVector Gate = LaciYardModel::Spots::Gate + FVector(300.0, 0.0, 0.0);
	const FVector2D Flat(ALaciYard::ToCity(Gate, 0.0));
	OutAt = FVector(Flat, GroundZ(Flat, 0.0) + PersonModel::MiddleHeight + 10.0);
	OutYaw = LaciYardModel::CityYaw;
	return true;
}

void AMissionOverall::OnFailed()
{
	Lines.Reset();
	for (TActorIterator<ATattersall> It(GetWorld()); It; ++It)
	{
		It->ResetStaff();
		break;
	}
}
