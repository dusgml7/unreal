// 축영(逐影) - 게임 진행 담당

#include "ChukGameDirector.h"
#include "ChukCutscenePlayer.h"

#include "ChukGameOverWidget.h"
#include "ChukGaugeComponent.h"
#include "ChukHideComponent.h"
#include "ChukRelicSubsystem.h"
#include "ChukSaveSubsystem.h"
#include "ChukSisterBase.h"
#include "ChukSisterSpawnPoint.h"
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
	BgmAudio->bIsUISound = true;		// 2D (어디서나 같은 크기)
	BgmAudio->bAllowSpatialization = false;
}

AChukGameDirector* AChukGameDirector::Find(const UObject* WorldContext)
{
	UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<AChukGameDirector> It(World); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void AChukGameDirector::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();

	// 맵을 다시 열었을 때 건물(레벨 인스턴스)이 늦게 불러와져 플레이어가 바닥 아래로 떨어지지 않도록
	// 먼저 다 불러온 뒤, 플레이어를 시작 위치에 다시 놓는다
	if (GEngine)
	{
		GEngine->BlockTillLevelStreamingCompleted(World);
	}
	if (!World->URL.HasOption(TEXT("ChukLoadSave")))
	{
		APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		TActorIterator<APlayerStart> Start(World);
		if (Player && Start)
		{
			Player->SetActorLocationAndRotation(Start->GetActorLocation(), Start->GetActorRotation(), false, nullptr, ETeleportType::TeleportPhysics);
			if (AController* Controller = Player->GetController())
			{
				Controller->SetControlRotation(Start->GetActorRotation());
			}
		}
	}

	// 세이브에서 다시 시작한 게 아니면 예전 세이브는 지운다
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

	// 맵에 있는 안개의 원래 짙기 기억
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

	PlayBgm(BgmSound);

	// 플레이어 컴포넌트가 준비된 뒤에 게이지 이벤트 연결
	World->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &AChukGameDirector::BindPlayer));

	// [테스트] 마지막 유물 찾기부터 시작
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
	// 마지막 유물이 아닌, 유물이 든 곳을 찾아 열고(첫 번째) 줍는다(두 번째)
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

void AChukGameDirector::PlayBgm(USoundBase* Sound)
{
	if (!Sound || (BgmAudio->IsPlaying() && BgmAudio->GetSound() == Sound))
	{
		return;
	}
	BgmAudio->SetSound(Sound);
	BgmAudio->SetVolumeMultiplier(BgmVolume);
	BgmAudio->Play();
}

void AChukGameDirector::SetPhase(EChukGamePhase NewPhase)
{
	if (Phase == NewPhase)
	{
		return;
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
	if (Phase == EChukGamePhase::Prologue && OtherActor && OtherActor == UGameplayStatics::GetPlayerPawn(this, 0))
	{
		StartNight();
	}
}

void AChukGameDirector::StartNight()
{
	if (Phase != EChukGamePhase::Prologue)
	{
		return;
	}
	SetPhase(EChukGamePhase::Night);
	SpawnSisters();
	OnNightStarted();
}

void AChukGameDirector::SpawnSisters()
{
	if (Sisters.Num() > 0)
	{
		return;
	}

	TArray<AChukSisterSpawnPoint*> Far;
	TArray<AChukSisterSpawnPoint*> All;
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	for (TActorIterator<AChukSisterSpawnPoint> It(GetWorld()); It; ++It)
	{
		All.Add(*It);
		if (!Player || FVector::Dist(Player->GetActorLocation(), It->GetActorLocation()) >= MinSpawnDistanceFromPlayer)
		{
			Far.Add(*It);
		}
	}
	TArray<AChukSisterSpawnPoint*>& Points = Far.Num() > 0 ? Far : All;
	if (Points.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukGameDirector] 맵에 Chuk Sister Spawn Point 가 없어 자매를 만들 수 없습니다"));
		return;
	}
	// 섞기
	for (int32 i = Points.Num() - 1; i > 0; --i)
	{
		Points.Swap(i, FMath::RandRange(0, i));
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const TSubclassOf<AChukSisterBase> Classes[2] = { JanghwaClass, HongryeonClass };
	for (int32 i = 0; i < 2; ++i)
	{
		if (!Classes[i])
		{
			continue;
		}
		const AChukSisterSpawnPoint* Point = Points[i % Points.Num()];
		if (AChukSisterBase* Sister = GetWorld()->SpawnActor<AChukSisterBase>(Classes[i], Point->GetActorLocation(), Point->GetActorRotation(), Params))
		{
			Sisters.Add(Sister);
		}
	}
}

void AChukGameDirector::HandleAllRelicsFound()
{
	StartFinalChase();
}

void AChukGameDirector::StartFinalChase()
{
	if (Phase == EChukGamePhase::FinalChase || Phase == EChukGamePhase::Ended)
	{
		return;
	}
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

	// 추격 중에는 숨을 수 없음
	if (APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UChukHideComponent* Hide = Player->FindComponentByClass<UChukHideComponent>())
		{
			Hide->bHidingDisabled = true;
			if (Hide->IsHiding())
			{
				Hide->ExitHideSpot();
			}
		}
	}

	if (FinalChaseBgmSound)
	{
		PlayBgm(FinalChaseBgmSound);
	}
	NextAttackTime = FMath::FRandRange(AttackIntervalMin, FMath::Max(AttackIntervalMin, AttackIntervalMax));
	OnFinalChaseStarted();
}

void AChukGameDirector::HandleSavePointLoaded()
{
	// 세이브에서 다시 시작 = 최종 추격전 직전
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
	if (FogDensityMultipliers.Num() > 0)
	{
		FogTargetMultiplier = FogDensityMultipliers[FMath::Clamp(Level, 0, FogDensityMultipliers.Num() - 1)];
	}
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

	// 안개
	if (!FMath::IsNearlyEqual(FogMultiplier, FogTargetMultiplier))
	{
		FogMultiplier = FMath::FInterpTo(FogMultiplier, FogTargetMultiplier, DeltaSeconds, 3.f / FogChangeSeconds);
		if (FMath::Abs(FogMultiplier - FogTargetMultiplier) < 0.01f)
		{
			FogMultiplier = FogTargetMultiplier;
		}
		for (const FFogEntry& Entry : Fogs)
		{
			if (UExponentialHeightFogComponent* Fog = Entry.Fog.Get())
			{
				Fog->SetFogDensity(Entry.BaseDensity * FogMultiplier);
			}
		}
	}

	if (Phase != EChukGamePhase::Night && Phase != EChukGamePhase::FinalChase)
	{
		return;
	}

	// 제한 시간
	if (UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>())
	{
		Save->NightTimeElapsed += DeltaSeconds;
		if (Save->NightTimeElapsed >= GetNightDuration())
		{
			TriggerGameOver(EChukGameOverReason::Morning);
			return;
		}
	}

	// 방해 공격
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
	if (!Player)
	{
		return;
	}

	if (bNextAttackIsPuddle)
	{
		// 플레이어 진행 방향 앞 바닥에 물웅덩이
		FVector Dir = Player->GetVelocity().GetSafeNormal2D();
		if (Dir.IsNearlyZero())
		{
			Dir = Player->GetActorForwardVector().GetSafeNormal2D();
		}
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
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		GetWorld()->SpawnActor<AChukWaterPuddle>(Class, Spawn, FRotator::ZeroRotator, SpawnParams);
	}
	else
	{
		for (AChukSisterBase* Sister : Sisters)
		{
			if (Sister)
			{
				Sister->StartDash(DashSpeedMultiplier, DashDuration);
			}
		}
	}
	bNextAttackIsPuddle = !bNextAttackIsPuddle;
}

void AChukGameDirector::TriggerGameOver(EChukGameOverReason Reason)
{
	if (Phase == EChukGamePhase::Ended)
	{
		return;
	}
	LastGameOverReason = Reason;
	PhaseBeforeEnd = Phase;
	bVictory = false;
	SetPhase(EChukGamePhase::Ended);

	for (AChukSisterBase* Sister : Sisters)
	{
		if (Sister)
		{
			Sister->SetAIActive(false);
		}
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
	ShowEndScreen(GameOverTitle, *Message, RestartButtonText);
}

void AChukGameDirector::FinishGame()
{
	if (Phase == EChukGamePhase::Ended)
	{
		return;
	}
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
	if (UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>())
	{
		Save->DeleteSavePoint();
	}

	OnGameCleared();

	// 엔딩 컷신(왕의 포상)이 있으면 먼저 보여주고, 끝나면 엔딩 화면
	for (TActorIterator<AChukCutscenePlayer> It(GetWorld()); It; ++It)
	{
		if (It->bPlayOnGameCleared && It->Sequence)
		{
			It->OnCutsceneFinished.AddDynamic(this, &AChukGameDirector::HandleEndingCutsceneFinished);
			It->PlayCutscene();
			return;
		}
	}

	// 화면을 서서히 검게 만든 뒤 엔딩 화면
	if (EndingFadeSeconds > 0.f)
	{
		if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
		{
			if (PC->PlayerCameraManager)
			{
				PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, EndingFadeSeconds, FLinearColor::Black, false, true);
			}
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
	ShowEndScreen(EndingTitle, EndingMessage, EndingButtonText);
}

void AChukGameDirector::ShowEndScreen(const FText& Title, const FText& Message, const FText& ButtonText)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}
	const TSubclassOf<UChukGameOverWidget> Class = GameOverWidgetClass ? GameOverWidgetClass : TSubclassOf<UChukGameOverWidget>(UChukGameOverWidget::StaticClass());
	UChukGameOverWidget* Widget = CreateWidget<UChukGameOverWidget>(PC, Class);
	if (!Widget)
	{
		return;
	}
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
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	UChukSaveSubsystem* Save = GetWorld()->GetSubsystem<UChukSaveSubsystem>();
	// 아침이 되어 끝났으면 세이브의 시간도 이미 다 지났으므로 항상 처음부터
	if (!bVictory && LastGameOverReason != EChukGameOverReason::Morning
		&& PhaseBeforeEnd == EChukGamePhase::FinalChase && Save && Save->HasSavePoint())
	{
		// 최종 추격전 중에 죽음 → 추격전 직전부터
		Save->LoadFromSavePoint();
		return;
	}

	// 처음부터 (맵을 다시 열면 유품·아이템 위치, 게이지, 아이템 횟수, 숨기 횟수 모두 초기화)
	if (Save)
	{
		Save->DeleteSavePoint();
	}
	const FString LevelName = UGameplayStatics::GetCurrentLevelName(this, true);
	UGameplayStatics::OpenLevel(this, FName(*LevelName), true, TEXT("ChukRestart")); // 다시 시작 표시 → 첫 컷신 건너뜀
}
