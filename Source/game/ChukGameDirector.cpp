#include "ChukGameDirector.h"
#include "ChukCutscenePlayer.h"

#include "ChukGameOverWidget.h"
#include "ChukGaugeComponent.h"
#include "ChukHideComponent.h"
#include "ChukHUDWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ChukRelicSubsystem.h"
#include "ChukRoomGraphSubsystem.h"
#include "ChukRoomVolume.h"
#include "DrawDebugHelpers.h"
#include "ChukSaveSubsystem.h"
#include "ChukSisterBase.h"
#include "ChukSisterSpawnPoint.h"
#include "ChukPatrolPoint.h"
#include "ChukAlgorithms.h"
#include "ChukWaterPuddle.h"
#include "RelicSpotComponent.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

AChukGameDirector::AChukGameDirector()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = false;

	StartTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("StartTrigger"));
	RootComponent = StartTrigger;
	StartTrigger->SetBoxExtent(FVector(200.f, 200.f, 200.f));
	StartTrigger->SetCollisionProfileName(TEXT("Trigger"));
	StartTrigger->ShapeColor = FColor::Yellow;

	BgmAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("BgmAudio"));
	BgmAudio->SetupAttachment(StartTrigger);
	BgmAudio->bAutoActivate = false;
	BgmAudio->bIsUISound = true;
	BgmAudio->bAllowSpatialization = false;
}

AChukGameDirector* AChukGameDirector::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<AChukGameDirector> It(World); It; ++It) return *It;
	return nullptr;
}

void AChukGameDirector::BeginPlay()
{
	Super::BeginPlay();

	BgmAudio->OnAudioFinished.AddUniqueDynamic(this, &AChukGameDirector::HandleBgmFinished);

	// 엔진은 모든 액터의 BeginPlay를 다 부른 "뒤에" 게임 시작 표시를 함.
	// 그 전에(여기서) 레벨 로딩을 기다리면, 그때 들어온 레벨(궐내각사 등 레벨 인스턴스)의 액터는 BeginPlay를 못 받아서
	// 아이템 생성기·유물 관리자가 동작하지 않음 (시작 화면에서 맵을 열었을 때 생기던 문제).
	// 그래서 게임 시작 표시가 끝난 다음 프레임에 나머지를 처리함
	UWorld* World = GetWorld();
	if (World->GetBegunPlay()) FinishBeginPlay();
	else World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AChukGameDirector::FinishBeginPlay));
}

void AChukGameDirector::FinishBeginPlay()
{
	UWorld* World = GetWorld();
	if (!World) return;

	if (GEngine) GEngine->BlockTillLevelStreamingCompleted(World);
	if (!World->URL.HasOption(TEXT("ChukLoadSave")))
	{
		APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		TActorIterator<APlayerStart> Start(World);
		if (Player && Start)
		{
			Player->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
			if (AController* Controller = Player->GetController()) Controller->SetControlRotation(Start->GetActorRotation());
		}
	}

	const bool bLoadingSave = World->URL.HasOption(TEXT("ChukLoadSave"));
	if (UChukSaveSubsystem* Save = World->GetSubsystem<UChukSaveSubsystem>())
	{
		if (!bLoadingSave)
		{
			Save->DeleteSavePoint();
			Save->ResetNightTime();
		}
		Save->OnSavePointLoaded.AddDynamic(this, &AChukGameDirector::HandleSavePointLoaded);
	}
	if (UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
	{
		Relics->OnAllRelicsFound.AddDynamic(this, &AChukGameDirector::HandleAllRelicsFound);
		Relics->OnDifficultyIncreased.AddDynamic(this, &AChukGameDirector::HandleDifficultyIncreased);
	}

	StartTrigger->OnComponentBeginOverlap.AddDynamic(this, &AChukGameDirector::HandleStartTriggerOverlap);

	for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
	{
		if (UExponentialHeightFogComponent* Fog = It->GetComponent())
		{
			FFogEntry Entry;
			Entry.Fog = Fog;
			Entry.BaseDensity = Fog->FogDensity;
			Fogs.Add(Entry);
		}
	}

	bool bWaitIntro = false;
	if (bBgmAfterIntroCutscene)
	{
		for (TActorIterator<AChukCutscenePlayer> It(World); It; ++It)
		{
			if (It->bPlayOnBeginPlay && It->Sequence && !It->HasFinished())
			{
				It->OnCutsceneFinished.AddDynamic(this, &AChukGameDirector::HandleIntroCutsceneFinished);
				bWaitIntro = true;
			}
		}
	}
	if (!bWaitIntro) PlayBgm(BgmSound);

	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AChukGameDirector::BindPlayer));

	if (bTestStartAtFinalRelic && !bLoadingSave)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukGameDirector] 테스트: 마지막 유물 찾기부터 시작 (Test Start At Final Relic 켜져 있음)"));
		FTimerHandle StartHandle;
		World->GetTimerManager().SetTimer(StartHandle, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			StartNight();
			TestSteps = 0;
			GetWorldTimerManager().SetTimer(TestRelicTimer, this, &AChukGameDirector::TestCollectStep, 0.5f, true);
		}), 1.f, false);
	}
}

void AChukGameDirector::TestCollectStep()
{
	URelicSpotComponent* Target = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It && !Target; ++It)
	{
		TArray<URelicSpotComponent*> Spots;
		It->GetComponents<URelicSpotComponent>(Spots);
		for (URelicSpotComponent* Spot : Spots)
		{
			if (Spot->bHasRelic && !Spot->bAssignedAsFinal)
			{
				Target = Spot;
				break;
			}
		}
	}
	if (!Target || ++TestSteps > 30)
	{
		GetWorldTimerManager().ClearTimer(TestRelicTimer);
		const UChukRelicSubsystem* Relics = GetWorld()->GetSubsystem<UChukRelicSubsystem>();
		UE_LOG(LogTemp, Warning, TEXT("[ChukGameDirector] 테스트: 처음 유물 자동 줍기 끝 (찾은 유물 %d 개). 이제 마지막 유물을 찾으면 됨"),
			Relics ? Relics->GetFoundCount() : -1);
		return;
	}
	Target->OnInteracted();
}

void AChukGameDirector::BindPlayer()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AChukGameDirector::BindPlayer));
		return;
	}
	if (UChukGaugeComponent* Gauge = Player->FindComponentByClass<UChukGaugeComponent>())
	{
		Gauge->OnFearMaxed.AddUniqueDynamic(this, &AChukGameDirector::HandleFearMaxed);
		Gauge->OnSanityDepleted.AddUniqueDynamic(this, &AChukGameDirector::HandleSanityDepleted);
	}
}

void AChukGameDirector::HandleIntroCutsceneFinished()
{
	if (Phase != EChukGamePhase::FinalChase && Phase != EChukGamePhase::Ended) PlayBgm(BgmSound);
}

void AChukGameDirector::PlayBgm(USoundBase* Sound)
{
	if (!Sound || (BgmAudio->IsPlaying() && BgmAudio->GetSound() == Sound)) return;
	BgmAudio->SetSound(Sound);
	BgmAudio->SetVolumeMultiplier(BgmVolume);
	BgmAudio->Play();
}

void AChukGameDirector::HandleBgmFinished()
{
	// 추격전이 아닐 때는 아무것도 하지 않음 (추격전이 끝나면 반복도 멈춤)
	if (Phase != EChukGamePhase::FinalChase || !FinalChaseBgmSound) return;
	// 곡을 바꾸느라 멈춘 경우에는 이미 새 곡이 재생 중이므로 무시
	if (BgmAudio->IsPlaying()) return;
	const USoundBase* Finished = BgmAudio->GetSound();
	if (Finished == FinalChaseIntroSound || Finished == FinalChaseBgmSound)
	{
		BgmAudio->SetSound(FinalChaseBgmSound);
		BgmAudio->SetVolumeMultiplier(BgmVolume);
		BgmAudio->Play();
	}
}

void AChukGameDirector::SetPhase(EChukGamePhase NewPhase)
{
	if (Phase == NewPhase) return;
	// 추격전이 끝나면 추격전 음악을 끔
	if (Phase == EChukGamePhase::FinalChase && BgmAudio->IsPlaying())
	{
		const USoundBase* Current = BgmAudio->GetSound();
		if (Current && (Current == FinalChaseIntroSound || Current == FinalChaseBgmSound))
		{
			if (FinalChaseBgmFadeOutSeconds > 0.f) BgmAudio->FadeOut(FinalChaseBgmFadeOutSeconds, 0.f);
			else BgmAudio->Stop();
		}
	}
	Phase = NewPhase;
	OnPhaseChanged.Broadcast(Phase);
}

float AChukGameDirector::GetRemainingNightTime() const
{
	const UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>();
	const float Elapsed = Save ? Save->NightTimeElapsed : 0.f;
	return FMath::Max(0.f, GetNightDuration() - Elapsed);
}

void AChukGameDirector::HandleStartTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (Phase == EChukGamePhase::Prologue && OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(this, 0)) StartNight();
}

void AChukGameDirector::StartNight()
{
	if (Phase != EChukGamePhase::Prologue) return;
	SetPhase(EChukGamePhase::Night);
	SpawnSisters();
	OnNightStarted();
}

void AChukGameDirector::SpawnSisters()
{
	if (Sisters.Num() > 0) return;

	TArray<AChukSisterSpawnPoint*> Far;
	TArray<AChukSisterSpawnPoint*> All;
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	UChukRoomGraphSubsystem* Graph = bUseFloydSpawnFilter ? UChukRoomGraphSubsystem::Get(this) : nullptr;
	AChukRoomVolume* PlayerRoom = Graph && Graph->HasRooms() && Player ? Graph->GetRoomOfActor(Player) : nullptr;
	if (bUseFloydSpawnFilter && !PlayerRoom)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] 방 그래프가 없거나 플레이어가 방 밖이라 자매 생성 위치를 직선거리로 거름 (플로이드 미사용)"));
	}
	for (TActorIterator<AChukSisterSpawnPoint> It(GetWorld()); It; ++It)
	{
		All.Add(*It);
		// 플로이드 거리 표: 생성 위치의 방 → 플레이어 방 최단 이동 거리. 갈 수 없으면(-1) 충분히 먼 것으로 봄
		AChukRoomVolume* PointRoom = PlayerRoom ? Graph->GetRoomOfActor(*It) : nullptr;
		const float RoomDist = PointRoom ? Graph->GetRoomDistance(PointRoom, PlayerRoom) : 0.f;
		const bool bFar = PointRoom ? (RoomDist < 0.f || RoomDist >= MinSpawnRoomDistance)
			: (!Player || FVector::Dist(Player->GetActorLocation(), It->GetActorLocation()) >= MinSpawnDistanceFromPlayer);
		if (bFar) Far.Add(*It);
		if (bDrawAlgorithmDebug)
		{
			const FVector L = It->GetActorLocation();
			DrawDebugSphere(GetWorld(), L, 80.f, 8, bFar ? FColor::Green : FColor::Red, false, 15.f, 0, 4.f);
			DrawDebugString(GetWorld(), L + FVector(0, 0, 120), PointRoom ? FString::Printf(TEXT("방거리 %.0f"), RoomDist)
				: FString::Printf(TEXT("직선 %.0f"), Player ? FVector::Dist(Player->GetActorLocation(), L) : 0.f), nullptr, FColor::White, 15.f, true, 1.3f);
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] 자매 생성 후보 %d / 전체 %d"), Far.Num(), All.Num());
	TArray<AChukSisterSpawnPoint*>& Points = Far.Num() > 0 ? Far : All;
	if (Points.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukGameDirector] 맵에 Chuk Sister Spawn Point 가 없어 자매를 만들 수 없습니다"));
		return;
	}
	for (int32 i = Points.Num() - 1; i > 0; --i) Points.Swap(i, FMath::RandRange(0, i));

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TSubclassOf<AChukSisterBase> Classes[2] = { JanghwaClass, HongryeonClass };
	for (int32 i = 0; i < 2; ++i)
	{
		if (!Classes[i]) continue;
		const AChukSisterSpawnPoint* Point = Points[i % Points.Num()];
		if (AChukSisterBase* Sister = GetWorld()->SpawnActor<AChukSisterBase>(Classes[i], Point->GetActorLocation(), Point->GetActorRotation(), Params))
		{
			Sisters.Add(Sister);
		}
	}
	AssignPatrolClusters();
}

int32 AChukGameDirector::FindApproachStep(float Seconds)
{
	if (ApproachSteps.Num() == 0) return INDEX_NONE;
	if (ApproachStepTimes.Num() != ApproachSteps.Num())
	{
		// 표를 시작 시간 순으로 한 번 정렬 (병합 정렬, 안정)
		FChukAlgorithms::MergeSort(ApproachSteps, [](const FChukApproachStep& A, const FChukApproachStep& B) { return A.FromSeconds < B.FromSeconds; });
		ApproachStepTimes.Reset();
		for (const FChukApproachStep& S : ApproachSteps) ApproachStepTimes.Add(S.FromSeconds);
	}
	// 이진 탐색: Seconds 보다 늦게 시작하는 첫 칸 바로 앞 칸이 지금 칸
	return FMath::Max(0, FChukAlgorithms::UpperBound(ApproachStepTimes, Seconds) - 1);
}

float AChukGameDirector::PickApproachInterval()
{
	float Min = ApproachIntervalMin, Max = ApproachIntervalMax;
	if (bUseApproachTable)
	{
		const UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>();
		const float Elapsed = Save ? Save->NightTimeElapsed : 0.f;
		const int32 Step = FindApproachStep(Elapsed);
		if (Step != INDEX_NONE)
		{
			Min = ApproachSteps[Step].MinInterval;
			Max = ApproachSteps[Step].MaxInterval;
			if (bDrawAlgorithmDebug) UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] 이진 탐색: 밤 %.0f초 → 간격 표 %d 번째 칸 (%.0f~%.0f초)"), Elapsed, Step + 1, Min, Max);
		}
	}
	return FMath::FRandRange(Min, FMath::Max(Min, Max));
}

AChukSisterBase* AChukGameDirector::DoApproach()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	const TArray<FVector> Points = AChukPatrolPoint::GatherLocations(this);
	if (!Player || Points.Num() == 0) return nullptr;

	// 차례대로 돌아가며 추격 중이 아닌 자매 하나를 고름
	AChukSisterBase* Sister = nullptr;
	for (int32 t = 0; t < Sisters.Num() && !Sister; ++t)
	{
		AChukSisterBase* S = Sisters[(ApproachTurn + t) % Sisters.Num()];
		if (S && !S->IsChasing() && S->bAIActive) Sister = S;
	}
	++ApproachTurn;
	if (!Sister) return nullptr;

	TArray<float> Dist;
	for (const FVector& P : Points) Dist.Add(AChukPatrolPoint::Distance(this, Player->GetActorLocation(), P));
	const UChukRelicSubsystem* Relics = GetWorld()->GetSubsystem<UChukRelicSubsystem>();
	const int32 Level = Relics ? Relics->GetDifficultyLevel() : 0;
	const int32 K = ApproachKByDifficulty.Num() > 0 ? FMath::Clamp(ApproachKByDifficulty[FMath::Clamp(Level, 0, ApproachKByDifficulty.Num() - 1)], 1, Points.Num()) : 1;

	int32 Pick = INDEX_NONE;
	if (bUseQuickSelect) Pick = FChukAlgorithms::QuickSelect(Dist, K - 1);
	else
	{
		TArray<int32> Order;
		for (int32 i = 0; i < Dist.Num(); ++i) Order.Add(i);
		FChukAlgorithms::MergeSort(Order, [&](int32 A, int32 B) { return Dist[A] < Dist[B]; });
		Pick = Order[K - 1];
	}
	if (Pick == INDEX_NONE || !Sister->GoInvestigate(Points[Pick])) return nullptr;

	UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] 접근 타이밍: 플레이어에서 %d 번째로 가까운 배회 지점 (%.0f m) → %s 이동 (%s, 지점 %d 곳)"),
		K, Dist[Pick] / 100.f, *Sister->GetActorNameOrLabel(), bUseQuickSelect ? TEXT("퀵 선택") : TEXT("병합 정렬"), Points.Num());
	if (bDrawAlgorithmDebug)
	{
		DrawDebugSphere(GetWorld(), Points[Pick] + FVector(0, 0, 60), 150.f, 12, FColor::Purple, false, 10.f, 0, 8.f);
		DrawDebugLine(GetWorld(), Sister->GetActorLocation(), Points[Pick], FColor::Purple, false, 10.f, 0, 6.f);
	}
	OnSisterApproach(Sister, Points[Pick]);
	return Sister;
}

float AChukGameDirector::GetPatrolDistance(FVector A, FVector B)
{
	return AChukPatrolPoint::Distance(this, A, B);
}

void AChukGameDirector::AssignPatrolClusters()
{
	if (!bUseKCenterPatrol || Sisters.Num() < 2 || !Sisters[0] || !Sisters[1]) return;
	const TArray<FVector> Points = AChukPatrolPoint::GatherLocations(this);
	const int32 N = Points.Num();
	if (N < 2) return;

	const TArray<float> Dist = AChukPatrolPoint::DistanceTable(this, Points);
	int32 First = 0;
	float Best = FChukAlgorithms::Infinity;
	for (int32 i = 0; i < N; ++i)
	{
		// 첫 중심 = 장화 생성 위치에서 가장 가까운 지점
		const float D = FVector::DistSquared(Points[i], Sisters[0]->GetActorLocation());
		if (D < Best)
		{
			Best = D;
			First = i;
		}
	}
	TArray<int32> Centers, Cluster;
	FChukAlgorithms::KCenter(Dist, N, 2, First, Centers, Cluster);
	if (Centers.Num() < 2) return;

	// 홍련이 1번 중심보다 0번 중심에 더 가까우면 두 묶음을 바꿔 줌 (각자 가까운 묶음을 맡게)
	const FVector H = Sisters[1]->GetActorLocation();
	const FVector J = Sisters[0]->GetActorLocation();
	const bool bSwap = FVector::Dist(J, Points[Centers[1]]) + FVector::Dist(H, Points[Centers[0]]) < FVector::Dist(J, Points[Centers[0]]) + FVector::Dist(H, Points[Centers[1]]);
	TArray<FVector> Routes[2];
	for (int32 i = 0; i < N; ++i) Routes[(Cluster[i] == 1) != bSwap ? 1 : 0].Add(Points[i]);
	for (int32 s = 0; s < 2; ++s)
	{
		if (Routes[s].Num() > 0) Sisters[s]->SetPatrolRoute(Routes[s]);
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] k-센터: 배회 지점 %d 곳 → %s %d 곳 / %s %d 곳"), N,
		*Sisters[0]->GetActorNameOrLabel(), Routes[0].Num(), *Sisters[1]->GetActorNameOrLabel(), Routes[1].Num());
	if (bDrawAlgorithmDebug)
	{
		for (int32 s = 0; s < 2; ++s)
		{
			const FColor C = s == 0 ? FColor::Red : FColor::Blue;
			for (const FVector& P : Routes[s]) DrawDebugSphere(GetWorld(), P + FVector(0, 0, 60), 50.f, 8, C, false, 15.f, 0, 4.f);
			DrawDebugSphere(GetWorld(), Points[Centers[(s == 1) != bSwap ? 1 : 0]] + FVector(0, 0, 60), 120.f, 12, C, false, 15.f, 0, 8.f);
		}
	}
}

void AChukGameDirector::HandleAllRelicsFound()
{
	StartFinalChase();
}

void AChukGameDirector::StartFinalChase()
{
	if (Phase == EChukGamePhase::FinalChase || Phase == EChukGamePhase::Ended) return;
	if (Phase == EChukGamePhase::Prologue)
	{
		SetPhase(EChukGamePhase::Night);
		SpawnSisters();
	}
	SetPhase(EChukGamePhase::FinalChase);

	for (AChukSisterBase* Sister : Sisters)
	{
		if (Sister)
		{
			Sister->SetAIActive(true);
			Sister->SetForceChase(true);
		}
	}

	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UChukHideComponent* Hide = Player->FindComponentByClass<UChukHideComponent>())
		{
			Hide->bHidingDisabled = true;
			if (Hide->IsHiding()) Hide->ExitHideSpot();
		}
	}

	// 시작 음악(Music1-1)을 한 번 틀고, 끝나면 HandleBgmFinished에서 반복 음악(Music1-2)으로 넘어감
	if (USoundBase* ChaseStart = FinalChaseIntroSound ? FinalChaseIntroSound.Get() : FinalChaseBgmSound.Get())
	{
		PlayBgm(ChaseStart);
	}
	NextAttackTime = FMath::FRandRange(AttackIntervalMin, FMath::Max(AttackIntervalMin, AttackIntervalMax));
	OnFinalChaseStarted();
}

void AChukGameDirector::HandleSavePointLoaded()
{
	if (const UChukRelicSubsystem* Relics = GetWorld()->GetSubsystem<UChukRelicSubsystem>())
	{
		const int32 Level = Relics->GetFoundCount();
		const float Mult = FogDensityMultipliers.IsValidIndex(Level) ? FogDensityMultipliers[Level] : 1.f;
		FogMultiplier = FogTargetMultiplier = Mult;
	}
	StartFinalChase();
}

void AChukGameDirector::HandleDifficultyIncreased(int32 Level)
{
	if (FogDensityMultipliers.Num() > 0) FogTargetMultiplier = FogDensityMultipliers[FMath::Clamp(Level, 0, FogDensityMultipliers.Num() - 1)];
}

void AChukGameDirector::HandleFearMaxed()
{
	TriggerGameOver(EChukGameOverReason::FearMaxed);
}

void AChukGameDirector::HandleSanityDepleted()
{
	TriggerGameOver(EChukGameOverReason::SanityDepleted);
}

void AChukGameDirector::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	TickDeathScene(DeltaSeconds);

	if (!FMath::IsNearlyEqual(FogMultiplier, FogTargetMultiplier))
	{
		FogMultiplier = FMath::FInterpTo(FogMultiplier, FogTargetMultiplier, DeltaSeconds, 3.f / FogChangeSeconds);
		if (FMath::Abs(FogMultiplier - FogTargetMultiplier) < 0.01f) FogMultiplier = FogTargetMultiplier;
		for (const FFogEntry& Entry : Fogs)
		{
			if (UExponentialHeightFogComponent* Fog = Entry.Fog.Get()) Fog->SetFogDensity(Entry.BaseDensity * FogMultiplier);
		}
	}

	if (Phase != EChukGamePhase::Night && Phase != EChukGamePhase::FinalChase) return;

	if (UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>())
	{
		Save->NightTimeElapsed += DeltaSeconds;
		if (Save->NightTimeElapsed >= GetNightDuration())
		{
			TriggerGameOver(EChukGameOverReason::Morning);
			return;
		}
	}

	if (Phase == EChukGamePhase::Night && bUseNightApproach)
	{
		if (NextApproachTime <= 0.f) NextApproachTime = PickApproachInterval();
		NextApproachTime -= DeltaSeconds;
		if (NextApproachTime <= 0.f)
		{
			DoApproach();
			NextApproachTime = PickApproachInterval();
		}
	}

	if (Phase == EChukGamePhase::FinalChase)
	{
		NextAttackTime -= DeltaSeconds;
		if (NextAttackTime <= 0.f)
		{
			DoAttack();
			NextAttackTime = FMath::FRandRange(AttackIntervalMin, FMath::Max(AttackIntervalMin, AttackIntervalMax));
		}
	}

	if (bShowDebugText && GEngine)
	{
		static const TCHAR* PhaseNames[] = { TEXT("Prologue"), TEXT("Night"), TEXT("FinalChase"), TEXT("Ended") };
		GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f, FColor::Cyan,
			FString::Printf(TEXT("[Director] %s  남은 시간 %.0f초  안개 x%.1f  다음 공격 %.0f초"),
				PhaseNames[static_cast<int32>(Phase)], GetRemainingNightTime(), FogMultiplier, NextAttackTime));
	}
}

void AChukGameDirector::DoAttack()
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player) return;

	if (bNextAttackIsPuddle)
	{
		FVector Dir = Player->GetVelocity().GetSafeNormal2D();
		if (Dir.IsNearlyZero()) Dir = Player->GetActorForwardVector().GetSafeNormal2D();
		const FVector Ahead = Player->GetActorLocation() + Dir * PuddleAheadDistance;
		FVector Spawn = Ahead;
		FHitResult Hit;
		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Player);
		if (GetWorld()->LineTraceSingleByChannel(Hit, Ahead + FVector(0, 0, 100.f), Ahead - FVector(0, 0, 500.f), ECC_Visibility, Params))
		{
			Spawn = Hit.ImpactPoint;
		}
		const TSubclassOf<AChukWaterPuddle> Class = PuddleClass ? PuddleClass : TSubclassOf<AChukWaterPuddle>(AChukWaterPuddle::StaticClass());
		// 물웅덩이 액터의 중심은 판정 상자 가운데라서, 바닥 위로 상자 높이의 절반만큼 올려 생성
		// (그대로 바닥에 두면 웅덩이 모델이 바닥 아래로 묻혀 안 보임)
		if (const AChukWaterPuddle* Defaults = Class->GetDefaultObject<AChukWaterPuddle>())
		{
			if (Defaults->Trigger) Spawn.Z += Defaults->Trigger->GetUnscaledBoxExtent().Z * Defaults->Trigger->GetRelativeScale3D().Z;
		}
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AChukWaterPuddle>(Class, Spawn, FRotator::ZeroRotator, SpawnParams);
	}
	else
	{
		for (AChukSisterBase* Sister : Sisters)
		{
			if (Sister) Sister->StartDash(DashSpeedMultiplier, DashDuration);
		}
	}
	bNextAttackIsPuddle = !bNextAttackIsPuddle;
}

void AChukGameDirector::TriggerGameOver(EChukGameOverReason Reason)
{
	if (Phase == EChukGamePhase::Ended) return;
	LastGameOverReason = Reason;
	PhaseBeforeEnd = Phase;
	bVictory = false;
	SetPhase(EChukGamePhase::Ended);

	for (AChukSisterBase* Sister : Sisters)
	{
		if (Sister) Sister->SetAIActive(false);
	}

	const FText* Message = &CaughtMessage;
	switch (Reason)
	{
	case EChukGameOverReason::SanityDepleted:	Message = &SanityMessage; break;
	case EChukGameOverReason::FearMaxed:		Message = &FearMessage; break;
	case EChukGameOverReason::Morning:			Message = &MorningMessage; break;
	default: break;
	}

	OnGameOver.Broadcast(Reason);

	// 시간 초과(아침): 처형 엔딩 컷신이 있으면 재생
	if (Reason == EChukGameOverReason::Morning)
	{
		for (TActorIterator<AChukCutscenePlayer> It(GetWorld()); It; ++It)
		{
			if (It->bPlayOnMorning && It->Sequence)
			{
				for (AChukSisterBase* Sister : Sisters)
				{
					if (Sister) Sister->StopSisterSounds();
				}
				It->OnCutsceneFinished.AddDynamic(this, &AChukGameDirector::HandleMorningCutsceneFinished);
				It->PlayCutscene();
				return;
			}
		}
	}

	// 정신력·공포로 죽었으면 쓰러지는 장면 → 옆 모습 확대 → 창
	const bool bGaugeDeath = Reason == EChukGameOverReason::SanityDepleted || Reason == EChukGameOverReason::FearMaxed;
	if (bGaugeDeath && PlayDeathScene())
	{
		PendingEndMessage = *Message;
		return;
	}

	// 잡혔을 때: 자매 BP의 On Caught Player 이벤트가 점프스케어를 보여 주는 동안 잠깐 기다렸다가 게임오버 화면을 띄운다.
	if (Reason == EChukGameOverReason::Caught && CaughtScareSeconds > 0.f)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			PC->SetIgnoreMoveInput(true);
			PC->SetIgnoreLookInput(true);
		}
		GetWorldTimerManager().SetTimer(CaughtScareTimer, this, &AChukGameDirector::ShowCaughtScreen, CaughtScareSeconds, false);
		return;
	}
	ShowEndScreen(GameOverTitle, *Message, RestartButtonText);
}

bool AChukGameDirector::PlayDeathScene()
{
	UWorld* World = GetWorld();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!PlayerDeathMesh || !World || !Player) return false;

	// 발밑 바닥 찾기
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukDeathScene), false, Player);
	DeathBase = Player->GetActorLocation();
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, DeathBase, DeathBase - FVector(0.f, 0.f, 500.f), ECC_Visibility, Params)) DeathBase = Hit.ImpactPoint;
	DeathFacing = FRotator(0.f, Player->GetActorRotation().Yaw, 0.f);

	// 지금 보고 있는 1인칭 시점에서 시작
	PC->GetPlayerViewPoint(DeathFallStartLoc, DeathFallStartRot);

	// 플레이어 멈추고 숨기기
	PC->SetIgnoreMoveInput(true);
	PC->SetIgnoreLookInput(true);
	if (ACharacter* Character = Cast<ACharacter>(Player))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			Move->StopMovementImmediately();
			Move->DisableMovement();
		}
	}
	Player->SetActorHiddenInGame(true);
	Player->SetActorEnableCollision(false);

	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ACameraActor* Cam = World->SpawnActor<ACameraActor>(DeathFallStartLoc, DeathFallStartRot, Spawn))
	{
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
		if (PC->PlayerCameraManager) Cam->GetCameraComponent()->SetFieldOfView(PC->PlayerCameraManager->GetFOVAngle());
		DeathFallCamera = Cam;
		PC->SetViewTarget(Cam);
	}

	if (bHideHUDDuringDeath)
	{
		TArray<UUserWidget*> Widgets;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UChukHUDWidget::StaticClass(), false);
		for (UUserWidget* Widget : Widgets)
		{
			HiddenHUDWidgets.Emplace(Widget, Widget->GetVisibility());
			Widget->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	DeathStage = 1;
	DeathStageTime = 0.f;
	UE_LOG(LogTemp, Log, TEXT("[ChukGameDirector] 죽음 연출 시작"));
	return true;
}

void AChukGameDirector::BeginDeathSideView()
{
	UWorld* World = GetWorld();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!World || !PC) return;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukDeathScene), false, PC->GetPawn());

	// 쓰러진 모델 놓기
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FRotator BodyRot = (FQuat(DeathFacing) * FQuat(DeathMeshRotation)).Rotator();
	AStaticMeshActor* Body = World->SpawnActor<AStaticMeshActor>(DeathBase + DeathFacing.RotateVector(DeathMeshOffset), BodyRot, Spawn);
	if (Body)
	{
		Body->SetMobility(EComponentMobility::Movable);
		Body->GetStaticMeshComponent()->SetStaticMesh(PlayerDeathMesh);
		Body->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetActorScale3D(DeathMeshScale);
		DeathBody = Body;
		Params.AddIgnoredActor(Body);
	}

	// 옆 카메라: 몸 가운데를 옆에서 바라봄. 벽에 막히면 앞으로 당김
	// 충돌을 꺼 둔 모델이라 true(충돌 없는 컴포넌트 포함)로 크기를 구함
	const FVector Center = Body ? Body->GetComponentsBoundingBox(true).GetCenter() : DeathBase;
	const FRotator Around(0.f, BodyRot.Yaw + DeathCameraYawOffset, 0.f);
	FVector CamLoc = Center + Around.Vector() * DeathCameraDistance + FVector(0.f, 0.f, DeathCameraHeight);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Center, CamLoc, ECC_Camera, Params))
	{
		CamLoc = Hit.Location + (Center - CamLoc).GetSafeNormal() * 20.f;
	}
	if (ACameraActor* Cam = World->SpawnActor<ACameraActor>(CamLoc, (Center - CamLoc).Rotation(), Spawn))
	{
		Cam->GetCameraComponent()->SetConstraintAspectRatio(false);
		Cam->GetCameraComponent()->SetFieldOfView(DeathCameraStartFOV);
		DeathCamera = Cam;
		PC->SetViewTarget(Cam);
	}
	if (DeathFallCamera)
	{
		DeathFallCamera->Destroy();
		DeathFallCamera = nullptr;
	}
	if (PC->PlayerCameraManager && DeathFadeSeconds > 0.f)
	{
		PC->PlayerCameraManager->StartCameraFade(1.f, 0.f, DeathFadeSeconds, FLinearColor::Black, false, false);
	}
}

void AChukGameDirector::TickDeathScene(float DeltaSeconds)
{
	if (DeathStage <= 0 || DeathStage >= 4) return;
	DeathStageTime += DeltaSeconds;
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);

	if (DeathStage == 1)
	{
		// 1인칭 시점이 점점 빨라지며 바닥으로 쓰러짐
		const float Alpha = DeathFallSeconds > 0.f ? FMath::Clamp(DeathStageTime / DeathFallSeconds, 0.f, 1.f) : 1.f;
		const float Ease = FMath::InterpEaseIn(0.f, 1.f, Alpha, 2.f);
		if (DeathFallCamera)
		{
			const FVector EndLoc(DeathFallStartLoc.X, DeathFallStartLoc.Y, DeathBase.Z + DeathFallEyeHeight);
			const FRotator EndRot(DeathFallPitch, DeathFallStartRot.Yaw, DeathFallRoll);
			DeathFallCamera->SetActorLocation(FMath::Lerp(DeathFallStartLoc, EndLoc, Ease));
			DeathFallCamera->SetActorRotation(FRotator(
				FMath::Lerp(DeathFallStartRot.Pitch, EndRot.Pitch, Ease),
				DeathFallStartRot.Yaw,
				FMath::Lerp(0.f, EndRot.Roll, Ease)));
		}
		if (Alpha >= 1.f)
		{
			DeathStage = 2;
			DeathStageTime = 0.f;
			if (PC && PC->PlayerCameraManager && DeathFadeSeconds > 0.f)
			{
				PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, DeathFadeSeconds, FLinearColor::Black, false, true);
			}
		}
		return;
	}

	if (DeathStage == 2)
	{
		// 화면이 다 어두워지면 옆 모습으로
		if (DeathStageTime >= DeathFadeSeconds)
		{
			BeginDeathSideView();
			DeathStage = 3;
			DeathStageTime = 0.f;
		}
		return;
	}

	// 옆 모습을 천천히 확대
	const float Alpha = DeathCameraSeconds > 0.f ? FMath::Clamp(DeathStageTime / DeathCameraSeconds, 0.f, 1.f) : 1.f;
	if (ACameraActor* Cam = Cast<ACameraActor>(DeathCamera))
	{
		Cam->GetCameraComponent()->SetFieldOfView(FMath::InterpEaseInOut(DeathCameraStartFOV, DeathCameraEndFOV, Alpha, 2.f));
	}
	if (Alpha >= 1.f)
	{
		DeathStage = 4;
		ShowEndScreen(GameOverTitle, PendingEndMessage, RestartButtonText);
	}
}

void AChukGameDirector::ClearDeathScene()
{
	const bool bWasPlaying = DeathStage != 0;
	DeathStage = 0;
	if (DeathBody) DeathBody->Destroy();
	if (DeathCamera) DeathCamera->Destroy();
	if (DeathFallCamera) DeathFallCamera->Destroy();
	DeathBody = nullptr;
	DeathCamera = nullptr;
	DeathFallCamera = nullptr;
	if (!bWasPlaying) return;

	// 저장 지점에서 이어 할 때(맵을 다시 읽지 않을 때) 플레이어를 원래대로
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StopCameraFade();
	APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Player) return;
	Player->SetActorHiddenInGame(false);
	Player->SetActorEnableCollision(true);
	if (ACharacter* Character = Cast<ACharacter>(Player))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement()) Move->SetMovementMode(MOVE_Walking);
	}
	PC->ResetIgnoreMoveInput();
	PC->ResetIgnoreLookInput();
	PC->SetViewTarget(Player);
	for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Pair : HiddenHUDWidgets)
	{
		if (Pair.Key.IsValid()) Pair.Key->SetVisibility(Pair.Value);
	}
	HiddenHUDWidgets.Reset();
}

void AChukGameDirector::ShowCaughtScreen()
{
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->ResetIgnoreMoveInput();
		PC->ResetIgnoreLookInput();
	}
	ShowEndScreen(GameOverTitle, CaughtMessage, RestartButtonText);
}

void AChukGameDirector::FinishGame()
{
	if (Phase == EChukGamePhase::Ended) return;
	PhaseBeforeEnd = Phase;
	bVictory = true;
	SetPhase(EChukGamePhase::Ended);

	for (AChukSisterBase* Sister : Sisters)
	{
		if (Sister)
		{
			Sister->SetAIActive(false);
			Sister->StopSisterSounds();
			if (bHideSistersOnClear)
			{
				Sister->SetActorHiddenInGame(true);
				Sister->SetActorEnableCollision(false);
			}
		}
	}
	if (UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>()) Save->DeleteSavePoint();

	OnGameCleared();

	for (TActorIterator<AChukCutscenePlayer> It(GetWorld()); It; ++It)
	{
		if (It->bPlayOnGameCleared && It->Sequence)
		{
			It->OnCutsceneFinished.AddDynamic(this, &AChukGameDirector::HandleEndingCutsceneFinished);
			It->PlayCutscene();
			return;
		}
	}

	if (EndingFadeSeconds > 0.f)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, EndingFadeSeconds, FLinearColor::Black, false, true);
		}
		GetWorldTimerManager().SetTimer(EndingFadeTimer, this, &AChukGameDirector::ShowEndingScreen, EndingFadeSeconds, false);
		return;
	}
	ShowEndingScreen();
}

void AChukGameDirector::ShowEndingScreen()
{
	ShowEndScreen(EndingTitle, EndingMessage, EndingButtonText);
}

void AChukGameDirector::HandleEndingCutsceneFinished()
{
	if (bTitleRightAfterEndingCutscene && !TitleLevel.IsNull())
	{
		FadeOutThenRestart();
		return;
	}
	ShowEndScreen(EndingTitle, EndingMessage, EndingButtonText);
}

void AChukGameDirector::HandleMorningCutsceneFinished()
{
	if (bTitleAfterMorningCutscene && !TitleLevel.IsNull())
	{
		bOpenTitleOnRestart = true;
		FadeOutThenRestart();
		return;
	}

	// 게이지·인벤토리 화면은 숨기고, 화면은 검게 둔 채로 다시 시작 창
	TArray<UUserWidget*> HUDs;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, HUDs, UChukHUDWidget::StaticClass(), false);
	for (UUserWidget* HUD : HUDs) HUD->SetVisibility(ESlateVisibility::Collapsed);
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->SetManualCameraFade(1.f, FLinearColor::Black, false);
	ShowEndScreen(GameOverTitle, MorningMessage, RestartButtonText);
}

void AChukGameDirector::FadeOutThenRestart()
{
	{
		// 어두워지는 동안 게이지·인벤토리 화면이 다시 보이지 않게
		TArray<UUserWidget*> HUDs;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, HUDs, UChukHUDWidget::StaticClass(), false);
		for (UUserWidget* HUD : HUDs) HUD->SetVisibility(ESlateVisibility::Collapsed);

		// 컷신이 이미 화면을 검게 만들었으면(Fade Out At End Seconds) 바로 시작 화면으로
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		const bool bAlreadyBlack = PC && PC->PlayerCameraManager && PC->PlayerCameraManager->FadeAmount >= 0.99f;
		if (EndingFadeSeconds > 0.f && !bAlreadyBlack)
		{
			if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, EndingFadeSeconds, FLinearColor::Black, false, true);
			GetWorldTimerManager().SetTimer(EndingFadeTimer, this, &AChukGameDirector::RestartGame, EndingFadeSeconds, false);
			return;
		}
		RestartGame();
	}
}

void AChukGameDirector::ShowEndScreen(const FText& Title, const FText& Message, const FText& ButtonText)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;
	const TSubclassOf<UChukGameOverWidget> Class = GameOverWidgetClass ? GameOverWidgetClass : TSubclassOf<UChukGameOverWidget>(UChukGameOverWidget::StaticClass());
	UChukGameOverWidget* Widget = CreateWidget<UChukGameOverWidget>(PC, Class);
	if (!Widget) return;
	Widget->SetContent(Title, Message, ButtonText);
	Widget->OnRestartRequested.AddDynamic(this, &AChukGameDirector::RestartGame);
	Widget->AddToViewport(100);

	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(Widget->TakeWidget());
	PC->SetInputMode(Mode);
	PC->SetShowMouseCursor(true);
	UGameplayStatics::SetGamePaused(this, true);
}

void AChukGameDirector::RestartGame()
{
	UGameplayStatics::SetGamePaused(this, false);
	ClearDeathScene();
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>();
	if (!bVictory && LastGameOverReason != EChukGameOverReason::Morning
		&& PhaseBeforeEnd == EChukGamePhase::FinalChase && Save && Save->HasSavePoint())
	{
		Save->LoadFromSavePoint();
		return;
	}

	if (Save) Save->DeleteSavePoint();

	// 게임을 끝까지 깼으면 시작 화면으로
	if ((bVictory || bOpenTitleOnRestart) && !TitleLevel.IsNull())
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, TitleLevel, true);
		return;
	}
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName), true, TEXT("ChukRestart"));
}
