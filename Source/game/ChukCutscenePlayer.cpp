// 축영(逐影) - 카메라 컷신 재생기

#include "ChukCutscenePlayer.h"

#include "ChukHUDWidget.h"
#include "ChukInventoryComponent.h"
#include "ChukPlayerController.h"
#include "Components/InputComponent.h"
#include "Components/TextBlock.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "TimerManager.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "EngineUtils.h"
#include "Engine/PostProcessVolume.h"
#include "Blueprint/WidgetBlueprintLibrary.h"

// ===================== 자막 위젯 =====================

void UChukCutsceneWidget::SetLine(const FText& Speaker, const FText& Text)
{
	if (ui_speaker)
	{
		ui_speaker->SetText(Speaker);
		ui_speaker->SetVisibility(Speaker.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
	if (ui_subtitle)
	{
		ui_subtitle->SetText(Text);
		ui_subtitle->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
	OnLineChanged(Speaker, Text);
}

void UChukCutsceneWidget::SetSkipHint(const FText& Hint)
{
	if (ui_skiphint)
	{
		ui_skiphint->SetText(Hint);
		ui_skiphint->SetVisibility(Hint.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

// ===================== 컷신 재생기 =====================

AChukCutscenePlayer::AChukCutscenePlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AChukCutscenePlayer::BeginPlay()
{
	Super::BeginPlay();

	// 다시 시작한 판이면 컷신 없이 바로 끝난 상태로 (밤 조명·왕 숨기기·아이템 지급은 그대로)
	const FURL& Url = GetWorld()->URL;
	if (bPlayOnBeginPlay && bSkipOnRestart && (Url.HasOption(TEXT("ChukRestart")) || Url.HasOption(TEXT("ChukLoadSave"))))
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 다시 시작이라 컷신 건너뜀"));
		if (bNightAfterCutscene)
		{
			SetNightLighting(true);
		}
		HandleSequenceFinished();
		return;
	}

	if (bPlayOnBeginPlay)
	{
		if (StartDelay > 0.f)
		{
			GetWorldTimerManager().SetTimer(StartTimer, this, &AChukCutscenePlayer::PlayCutscene, StartDelay, false);
		}
		else
		{
			PlayCutscene();
		}
	}
}

void AChukCutscenePlayer::PlayCutscene()
{
	if (bPlaying)
	{
		return;
	}
	if (!Sequence)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukCutscene] %s : Sequence 가 비어 있어서 컷신을 건너뜀"), *GetName());
		HandleSequenceFinished();
		return;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bDisableMovementInput = true;
	Settings.bDisableLookAtInput = true;
	Settings.bHidePlayer = bHidePlayer;
	Settings.bHideHud = bHideHUD;

	ALevelSequenceActor* OutActor = nullptr;
	SequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(GetWorld(), Sequence, Settings, OutActor);
	SequenceActor = OutActor;
	if (!SequencePlayer)
	{
		HandleSequenceFinished();
		return;
	}

	bPlaying = true;
	Elapsed = 0.f;
	CurrentLine = INDEX_NONE;
	PlayedVoices.Reset();

	SequencePlayer->OnFinished.AddDynamic(this, &AChukCutscenePlayer::HandleSequenceFinished);
	SequencePlayer->OnStop.AddDynamic(this, &AChukCutscenePlayer::HandleSequenceFinished);

	SetPlayerLocked(true);

	if (SubtitleWidgetClass)
	{
		SubtitleWidget = CreateWidget<UChukCutsceneWidget>(UGameplayStatics::GetPlayerController(this, 0), SubtitleWidgetClass);
		if (SubtitleWidget)
		{
			SubtitleWidget->AddToViewport(50);
			SubtitleWidget->SetLine(FText::GetEmpty(), FText::GetEmpty());
			SubtitleWidget->SetSkipHint(bSkippable ? SkipHintText : FText::GetEmpty());
		}
	}

	SetActorTickEnabled(true);
	SequencePlayer->Play();
	OnCutsceneStarted.Broadcast();
	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 컷신 시작: %s"), *GetNameSafe(Sequence));
}

void AChukCutscenePlayer::SkipCutscene()
{
	if (bPlaying && bSkippable && SequencePlayer)
	{
		SequencePlayer->GoToEndAndStop();
	}
}

void AChukCutscenePlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPlaying)
	{
		Elapsed += DeltaSeconds;
		UpdateSubtitle();
		if (bHideHUD)
		{
			HideVisibleWidgets(); // 컷신 도중 새로 뜬 UI(아이템 획득 알림 등)도 숨김
		}
	}
}

void AChukCutscenePlayer::UpdateSubtitle()
{
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FChukCutsceneLine& Line = Lines[Index];
		if (Elapsed >= Line.StartTime && Elapsed < Line.StartTime + Line.Duration)
		{
			Found = Index;
		}
	}
	if (Found == CurrentLine)
	{
		return;
	}
	CurrentLine = Found;

	if (Found == INDEX_NONE)
	{
		if (SubtitleWidget)
		{
			SubtitleWidget->SetLine(FText::GetEmpty(), FText::GetEmpty());
		}
		return;
	}

	const FChukCutsceneLine& Line = Lines[Found];
	if (SubtitleWidget)
	{
		SubtitleWidget->SetLine(Line.Speaker, Line.Text);
	}
	if (Line.Voice && !PlayedVoices.Contains(Found))
	{
		PlayedVoices.Add(Found);
		UGameplayStatics::PlaySound2D(this, Line.Voice);
	}
}

void AChukCutscenePlayer::SetPlayerLocked(bool bLocked)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC)
	{
		return;
	}

	// 캐릭터 입력(이동·점프 등) 막기
	if (APawn* Pawn = PC->GetPawn())
	{
		if (bLocked)
		{
			Pawn->DisableInput(PC);
		}
		else
		{
			Pawn->EnableInput(PC);
		}
	}

	// 건너뛰기 키
	if (bLocked && bSkippable)
	{
		EnableInput(PC);
		if (InputComponent)
		{
			InputComponent->KeyBindings.Reset();
			InputComponent->BindKey(SkipKey, IE_Pressed, this, &AChukCutscenePlayer::SkipCutscene);
		}
	}
	else if (!bLocked)
	{
		DisableInput(PC);
	}

	// 화면 UI 전부 숨기기 (자막 위젯 제외) → 끝나면 원래 상태로
	if (bHideHUD)
	{
		if (bLocked)
		{
			HiddenWidgets.Reset();
			HideVisibleWidgets();
		}
		else
		{
			for (const TPair<TWeakObjectPtr<UUserWidget>, ESlateVisibility>& Pair : HiddenWidgets)
			{
				if (UUserWidget* Widget = Pair.Key.Get())
				{
					Widget->SetVisibility(Pair.Value);
				}
			}
			HiddenWidgets.Reset();
		}
	}
}

void AChukCutscenePlayer::HideVisibleWidgets()
{
	TArray<UUserWidget*> Widgets;
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
	for (UUserWidget* Widget : Widgets)
	{
		if (!Widget || Widget == SubtitleWidget || !Widget->IsInViewport() || !Widget->IsVisible())
		{
			continue;
		}
		HiddenWidgets.Emplace(Widget, Widget->GetVisibility());
		Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void AChukCutscenePlayer::HandleSequenceFinished()
{
	const bool bWasPlaying = bPlaying;
	bPlaying = false;
	SetActorTickEnabled(false);

	if (bWasPlaying)
	{
		SetPlayerLocked(false);
		if (bNightAfterCutscene)
		{
			SetNightLighting(true); // 아침 컷신이 끝나면 밤 시작
		}
	}
	if (SequencePlayer)
	{
		SequencePlayer->OnFinished.RemoveAll(this);
		SequencePlayer->OnStop.RemoveAll(this);
	}
	if (SequenceActor)
	{
		SequenceActor->SetLifeSpan(0.5f); // 재생기 콜백 안이라 바로 지우지 않음
		SequenceActor = nullptr;
	}
	SequencePlayer = nullptr;
	if (SubtitleWidget)
	{
		SubtitleWidget->RemoveFromParent();
		SubtitleWidget = nullptr;
	}

	if (bHasPlayed)
	{
		return;
	}
	bHasPlayed = true;

	// 컷신 뒤 아이템 지급
	if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UChukInventoryComponent* Inventory = Pawn->FindComponentByClass<UChukInventoryComponent>())
		{
			for (const FName& ItemId : GiveItemsOnFinish)
			{
				Inventory->AcquireItem(ItemId);
			}
		}
	}

	// 컷신 뒤 사라질 액터 (예: 왕)
	for (AActor* Actor : HideActorsOnFinish)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(true);
			Actor->SetActorEnableCollision(false);
			UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 컷신 뒤 숨김: %s"), *Actor->GetActorNameOrLabel());
		}
	}

	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 컷신 끝"));
	OnCutsceneFinished.Broadcast();
}

// ===================== 밤 조명 =====================

void AChukCutscenePlayer::SetNightLighting(bool bNight)
{
	if (bNight == bNightApplied)
	{
		return;
	}
	bNightApplied = bNight;

	if (!bNight)
	{
		// 저장해 둔 낮 값으로 되돌린다
		for (const FSavedLight& Saved : SavedLights)
		{
			if (UDirectionalLightComponent* Sun = Cast<UDirectionalLightComponent>(Saved.Comp.Get()))
			{
				Sun->SetIntensity(Saved.Intensity);
				Sun->SetLightColor(Saved.Color);
			}
			else if (USkyLightComponent* Sky = Cast<USkyLightComponent>(Saved.Comp.Get()))
			{
				Sky->SetIntensity(Saved.Intensity);
				Sky->RecaptureSky();
			}
			else if (UExponentialHeightFogComponent* Fog = Cast<UExponentialHeightFogComponent>(Saved.Comp.Get()))
			{
				Fog->SetFogInscatteringColor(Saved.Color);
			}
		}
		SavedLights.Reset();
		if (NightExposureVolume)
		{
			NightExposureVolume->Destroy();
			NightExposureVolume = nullptr;
		}
		return;
	}

	SavedLights.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	auto MakeMovable = [](USceneComponent* Comp)
	{
		if (Comp->Mobility != EComponentMobility::Movable)
		{
			Comp->SetMobility(EComponentMobility::Movable); // 고정 조명은 게임 중에 못 바꾸므로
		}
	};

	for (TObjectIterator<UDirectionalLightComponent> It; It; ++It)
	{
		UDirectionalLightComponent* Sun = *It;
		if (Sun->GetWorld() != World || !Sun->IsRegistered())
		{
			continue;
		}
		FSavedLight& Saved = SavedLights.AddDefaulted_GetRef();
		Saved.Comp = Sun;
		Saved.Intensity = Sun->Intensity;
		Saved.Color = Sun->GetLightColor();
		MakeMovable(Sun);
		Sun->SetIntensity(NightMoonIntensity);
		Sun->SetLightColor(NightMoonColor);
	}
	for (TObjectIterator<USkyLightComponent> It; It; ++It)
	{
		USkyLightComponent* Sky = *It;
		if (Sky->GetWorld() != World || !Sky->IsRegistered())
		{
			continue;
		}
		FSavedLight& Saved = SavedLights.AddDefaulted_GetRef();
		Saved.Comp = Sky;
		Saved.Intensity = Sky->Intensity;
		MakeMovable(Sky);
		Sky->SetIntensity(NightSkyLightIntensity);
		Sky->RecaptureSky();
	}
	for (TObjectIterator<UExponentialHeightFogComponent> It; It; ++It)
	{
		UExponentialHeightFogComponent* Fog = *It;
		if (Fog->GetWorld() != World || !Fog->IsRegistered())
		{
			continue;
		}
		FSavedLight& Saved = SavedLights.AddDefaulted_GetRef();
		Saved.Comp = Fog;
		Saved.Color = Fog->FogInscatteringLuminance;
		Fog->SetFogInscatteringColor(NightFogColor);
	}
	// 노출 고정: 맵 전체에 적용되는 후처리 볼륨을 하나 만든다 (게임 중에만 존재)
	if (bLockNightExposure && !NightExposureVolume)
	{
		FActorSpawnParameters Params;
		Params.ObjectFlags |= RF_Transient;
		NightExposureVolume = World->SpawnActor<APostProcessVolume>(Params);
		if (NightExposureVolume)
		{
			NightExposureVolume->bUnbound = true;
			NightExposureVolume->Priority = 100.f;
			FPostProcessSettings& PP = NightExposureVolume->Settings;
			PP.bOverride_AutoExposureMinBrightness = true;
			PP.bOverride_AutoExposureMaxBrightness = true;
			PP.AutoExposureMinBrightness = NightExposureEV100;
			PP.AutoExposureMaxBrightness = NightExposureEV100;
		}
	}
	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 밤 조명 켬 (조명·하늘·안개 %d 개)"), SavedLights.Num());
}
