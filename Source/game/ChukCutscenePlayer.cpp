#include "ChukCutscenePlayer.h"

#include "ChukHUDWidget.h"
#include "ChukInventoryComponent.h"
#include "ChukPlayerController.h"
#include "Components/InputComponent.h"
#include "Components/TextBlock.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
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
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"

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

TSharedRef<SWidget> UChukCutsceneWidget::RebuildWidget()
{
	// 위젯 블루프린트 없이 쓸 때: 화면 아래 반투명 대사 상자 + 오른쪽 아래 안내 글씨
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
		WidgetTree->RootWidget = Root;
		UBorder* Box = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ui_box"));
		Box->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
		Box->SetPadding(FMargin(48.f, 20.f));
		UCanvasPanelSlot* BoxSlot = Root->AddChildToCanvas(Box);
		BoxSlot->SetAnchors(FAnchors(0.1f, 1.f, 0.9f, 1.f));
		BoxSlot->SetAlignment(FVector2D(0.f, 1.f));
		BoxSlot->SetOffsets(FMargin(0.f, -40.f, 0.f, 200.f));
		UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ui_vbox"));
		Box->SetContent(VBox);
		ui_speaker = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ui_speaker"));
		ui_speaker->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.8f, 0.5f)));
		VBox->AddChildToVerticalBox(ui_speaker)->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		ui_subtitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ui_subtitle"));
		ui_subtitle->SetAutoWrapText(true);
		VBox->AddChildToVerticalBox(ui_subtitle);
		ui_skiphint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ui_skiphint"));
		ui_skiphint->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 1.f, 1.f, 0.6f)));
		UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(ui_skiphint);
		HintSlot->SetAnchors(FAnchors(1.f, 1.f));
		HintSlot->SetAlignment(FVector2D(1.f, 1.f));
		HintSlot->SetAutoSize(true);
		HintSlot->SetPosition(FVector2D(-30.f, -12.f));
	}
	return Super::RebuildWidget();
}

void UChukCutsceneWidget::ApplyFont(const FSlateFontInfo& Speaker, const FSlateFontInfo& Text, const FSlateFontInfo& Hint)
{
	if (ui_speaker) ui_speaker->SetFont(Speaker);
	if (ui_subtitle) ui_subtitle->SetFont(Text);
	if (ui_skiphint) ui_skiphint->SetFont(Hint);
}

void UChukCutsceneWidget::SetSkipHint(const FText& Hint)
{
	if (ui_skiphint)
	{
		ui_skiphint->SetText(Hint);
		ui_skiphint->SetVisibility(Hint.IsEmpty() ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

AChukCutscenePlayer::AChukCutscenePlayer()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AChukCutscenePlayer::BeginPlay()
{
	Super::BeginPlay();

	const FURL& Url = GetWorld()->URL;
	if (bPlayOnBeginPlay && bSkipOnRestart && (Url.HasOption(TEXT("ChukRestart")) || Url.HasOption(TEXT("ChukLoadSave"))))
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 다시 시작이라 컷신 건너뜀"));
		if (bNightAfterCutscene) SetNightLighting(true);
		HandleSequenceFinished();
		return;
	}

	if (bPlayOnBeginPlay)
	{
		if (StartDelay > 0.f) GetWorldTimerManager().SetTimer(StartTimer, this, &AChukCutscenePlayer::PlayCutscene, StartDelay, false);
		else PlayCutscene();
	}
}

void AChukCutscenePlayer::PlayCutscene()
{
	if (bPlaying) return;
	if (!Sequence)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukCutscene] %s : Sequence 가 비어 있어서 컷신을 건너뜀"), *GetName());
		HandleSequenceFinished();
		return;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bPauseAtEnd = bClickToAdvance;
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
	bEndFadeStarted = false;
	Elapsed = 0.f;
	CurrentLine = INDEX_NONE;
	HoldTime = -1.f;
	bLinesDone = !bClickToAdvance || Lines.Num() == 0;
	PlayedVoices.Reset();

	SequencePlayer->OnFinished.AddDynamic(this, &AChukCutscenePlayer::HandleSequenceFinished);
	SequencePlayer->OnStop.AddDynamic(this, &AChukCutscenePlayer::HandleSequenceFinished);

	SetPlayerLocked(true);

	for (AActor* Actor : ShowActorsOnStart)
	{
		if (Actor) Actor->SetActorHiddenInGame(false);
	}
	if (bRestoreDayLightingOnStart)
	{
		for (TActorIterator<AChukCutscenePlayer> It(GetWorld()); It; ++It)
		{
			It->SetNightLighting(false);
		}
	}

	if (Lines.Num() > 0)
	{
		const TSubclassOf<UChukCutsceneWidget> WidgetClass = SubtitleWidgetClass ? SubtitleWidgetClass : TSubclassOf<UChukCutsceneWidget>(UChukCutsceneWidget::StaticClass());
		SubtitleWidget = CreateWidget<UChukCutsceneWidget>(UGameplayStatics::GetPlayerController(this, 0), WidgetClass);
	}
	if (SubtitleWidget)
	{
		SubtitleWidget->AddToViewport(50);
		UFont* FontObj = GetSubtitleFontObject();
		if (FontObj) SubtitleWidget->ApplyFont(FSlateFontInfo(FontObj, SpeakerFontSize), FSlateFontInfo(FontObj, SubtitleFontSize), FSlateFontInfo(FontObj, HintFontSize));
		SubtitleWidget->SetLine(FText::GetEmpty(), FText::GetEmpty());
		FText Hint = bSkippable ? SkipHintText : FText::GetEmpty();
		if (bClickToAdvance) Hint = Hint.IsEmpty() ? AdvanceHintText : FText::Format(NSLOCTEXT("Chuk", "CutsceneHints", "{0}    {1}"), AdvanceHintText, Hint);
		SubtitleWidget->SetSkipHint(Hint);
	}

	SetActorTickEnabled(true);
	SequencePlayer->Play();
	if (!bLinesDone) ShowLine(0);
	OnCutsceneStarted.Broadcast();
	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 컷신 시작: %s"), *GetNameSafe(Sequence));
}

UFont* AChukCutscenePlayer::GetSubtitleFontObject()
{
	if (UFont* Font = Cast<UFont>(SubtitleFont)) return Font;
	UFontFace* Face = Cast<UFontFace>(SubtitleFont);
	if (!Face) return nullptr;
	// 폰트 페이스만 넣었으면 실행 중에 폰트를 만들어 씀
	if (!RuntimeFont)
	{
		RuntimeFont = NewObject<UFont>(this);
		RuntimeFont->FontCacheType = EFontCacheType::Runtime;
		FTypefaceEntry& Entry = RuntimeFont->CompositeFont.DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = TEXT("Regular");
		Entry.Font = FFontData(Face);
	}
	return RuntimeFont;
}

UFont* AChukCutscenePlayer::FindGameFont(const UObject* WorldContext)
{
	UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (!World) return nullptr;
	for (TActorIterator<AChukCutscenePlayer> It(World); It; ++It)
	{
		if (UFont* Font = It->GetSubtitleFontObject()) return Font;
	}
	return nullptr;
}

void AChukCutscenePlayer::ApplyGameFontToWidget(UUserWidget* Widget)
{
	if (!Widget) return;
	UFont* Font = FindGameFont(Widget);
	if (!Font) return;

	TArray<UUserWidget*> Pending = { Widget };
	TSet<UUserWidget*> Visited;
	while (Pending.Num() > 0)
	{
		UUserWidget* Current = Pending.Pop();
		if (!Current || Visited.Contains(Current) || !Current->WidgetTree) continue;
		Visited.Add(Current);
		Current->WidgetTree->ForEachWidget([&Pending, Font](UWidget* Child)
		{
			if (UTextBlock* Text = Cast<UTextBlock>(Child))
			{
				FSlateFontInfo Info = Text->GetFont();
				if (Info.FontObject == Font) return;
				Info.FontObject = Font;
				Info.TypefaceFontName = NAME_None;
				Text->SetFont(Info);
			}
			else if (UUserWidget* Inner = Cast<UUserWidget>(Child))
			{
				Pending.Add(Inner);
			}
		});
	}
}

void AChukCutscenePlayer::SkipCutscene()
{
	if (bPlaying && bSkippable && SequencePlayer)
	{
		bLinesDone = true;
		SequencePlayer->GoToEndAndStop();
		if (bPlaying) HandleSequenceFinished();
	}
}

float AChukCutscenePlayer::GetSequenceTime() const
{
	return SequencePlayer ? (float)SequencePlayer->GetCurrentTime().AsSeconds() : 0.f;
}

float AChukCutscenePlayer::GetSequenceLength() const
{
	return SequencePlayer ? (float)SequencePlayer->GetEndTime().AsSeconds() : 0.f;
}

void AChukCutscenePlayer::ShowLine(int32 Index)
{
	CurrentLine = Index;
	const FChukCutsceneLine& Line = Lines[Index];
	if (SubtitleWidget) SubtitleWidget->SetLine(Line.Speaker, Line.Text);
	if (Line.Voice) UGameplayStatics::PlaySound2D(this, Line.Voice);
	if (Line.SequenceHoldTime >= 0.f) HoldTime = Line.SequenceHoldTime;
	ApplyHold();
	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 대사 %d / %d (시퀀스 %.1f초에서 멈춤)"), Index + 1, Lines.Num(), HoldTime);
}

void AChukCutscenePlayer::ApplyHold()
{
	if (!SequencePlayer) return;
	// 멈출 시간보다 앞이면 재생, 지났으면 그 화면에서 멈춤 (시퀀스 끝을 넘지 않게)
	const float Target = FMath::Min(HoldTime, GetSequenceLength() - 0.05f);
	if (HoldTime >= 0.f && GetSequenceTime() < Target) SequencePlayer->Play();
	else if (HoldTime >= 0.f) SequencePlayer->Pause();
}

void AChukCutscenePlayer::AdvanceLine()
{
	if (!bPlaying || bLinesDone) return;
	if (CurrentLine + 1 < Lines.Num())
	{
		ShowLine(CurrentLine + 1);
		return;
	}
	// 마지막 대사까지 봤으면 대사 상자를 닫고 시퀀스 남은 부분 재생 → 끝나면 컷신 종료
	bLinesDone = true;
	if (SubtitleWidget) SubtitleWidget->SetLine(FText::GetEmpty(), FText::GetEmpty());
	if (AfterLinesSound) UGameplayStatics::PlaySound2D(this, AfterLinesSound);
	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 대사 끝 → 시퀀스 남은 부분 재생"));
	if (SequencePlayer && GetSequenceTime() < GetSequenceLength() - 0.05f) SequencePlayer->Play();
	else HandleSequenceFinished();
}

void AChukCutscenePlayer::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bPlaying)
	{
		Elapsed += DeltaSeconds;
		if (!bClickToAdvance) UpdateSubtitle();
		else if (!bLinesDone && SequencePlayer && SequencePlayer->IsPlaying() && GetSequenceTime() >= FMath::Min(HoldTime, GetSequenceLength() - 0.05f)) SequencePlayer->Pause();
		else if (bLinesDone && SequencePlayer && SequencePlayer->IsPaused()) HandleSequenceFinished();
		if (bHideHUD) HideVisibleWidgets();

		if (FadeOutAtEndSeconds > 0.f && !bEndFadeStarted && bLinesDone && SequencePlayer)
		{
			const float Remaining = GetSequenceLength() - GetSequenceTime();
			if (Remaining <= FadeOutAtEndSeconds)
			{
				bEndFadeStarted = true;
				APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
				if (PC && PC->PlayerCameraManager) PC->PlayerCameraManager->StartCameraFade(0.f, 1.f, FMath::Max(Remaining, 0.1f), FLinearColor::Black, false, true);
			}
		}
	}
}

void AChukCutscenePlayer::UpdateSubtitle()
{
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Lines.Num(); ++Index)
	{
		const FChukCutsceneLine& Line = Lines[Index];
		if (Elapsed >= Line.StartTime && Elapsed < Line.StartTime + Line.Duration) Found = Index;
	}
	if (Found == CurrentLine) return;
	CurrentLine = Found;

	if (Found == INDEX_NONE)
	{
		if (SubtitleWidget) SubtitleWidget->SetLine(FText::GetEmpty(), FText::GetEmpty());
		return;
	}

	const FChukCutsceneLine& Line = Lines[Found];
	if (SubtitleWidget) SubtitleWidget->SetLine(Line.Speaker, Line.Text);
	if (Line.Voice && !PlayedVoices.Contains(Found))
	{
		PlayedVoices.Add(Found);
		UGameplayStatics::PlaySound2D(this, Line.Voice);
	}
}

void AChukCutscenePlayer::SetPlayerLocked(bool bLocked)
{
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	if (!PC) return;

	if (APawn* Pawn = PC->GetPawn())
	{
		if (bLocked) Pawn->DisableInput(PC);
		else Pawn->EnableInput(PC);
	}

	if (bLocked && bSkippable)
	{
		EnableInput(PC);
		if (InputComponent)
		{
			InputComponent->KeyBindings.Reset();
			InputComponent->BindKey(SkipKey, IE_Pressed, this, &AChukCutscenePlayer::SkipCutscene);
		}
	}
	if (bLocked && bClickToAdvance)
	{
		EnableInput(PC);
		if (InputComponent) InputComponent->BindKey(AdvanceKey, IE_Pressed, this, &AChukCutscenePlayer::AdvanceLine);
	}
	else if (!bLocked) DisableInput(PC);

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
				if (UUserWidget* Widget = Pair.Key.Get()) Widget->SetVisibility(Pair.Value);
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
		if (!Widget || Widget == SubtitleWidget || !Widget->IsInViewport() || !Widget->IsVisible()) continue;
		HiddenWidgets.Emplace(Widget, Widget->GetVisibility());
		Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void AChukCutscenePlayer::HandleSequenceFinished()
{
	// 좌클릭 모드에서 대사가 남았는데 시퀀스가 끝에 닿은 경우: 마지막 화면에서 대사를 마저 보여 줌
	if (bPlaying && !bLinesDone && SequencePlayer) return;
	const bool bWasPlaying = bPlaying;
	bPlaying = false;
	SetActorTickEnabled(false);

	if (bWasPlaying)
	{
		SetPlayerLocked(false);
		if (bNightAfterCutscene) SetNightLighting(true);
	}
	if (SequencePlayer)
	{
		SequencePlayer->OnFinished.RemoveAll(this);
		SequencePlayer->OnStop.RemoveAll(this);
	}
	if (SequenceActor)
	{
		SequenceActor->SetLifeSpan(0.5f);
		SequenceActor = nullptr;
	}
	SequencePlayer = nullptr;
	if (SubtitleWidget)
	{
		SubtitleWidget->RemoveFromParent();
		SubtitleWidget = nullptr;
	}

	if (bHasPlayed) return;
	bHasPlayed = true;

	if (APawn* Pawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (UChukInventoryComponent* Inventory = Pawn->FindComponentByClass<UChukInventoryComponent>())
		{
			for (const FName& ItemId : GiveItemsOnFinish) Inventory->AcquireItem(ItemId);
		}
	}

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

void AChukCutscenePlayer::SetNightLighting(bool bNight)
{
	if (bNight == bNightApplied) return;
	bNightApplied = bNight;

	if (!bNight)
	{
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
	if (!World) return;
	auto MakeMovable = [](USceneComponent* Comp)
	{
		if (Comp->Mobility != EComponentMobility::Movable) Comp->SetMobility(EComponentMobility::Movable);
	};

	for (TObjectIterator<UDirectionalLightComponent> It; It; ++It)
	{
		UDirectionalLightComponent* Sun = *It;
		if (Sun->GetWorld() != World || !Sun->IsRegistered()) continue;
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
		if (Sky->GetWorld() != World || !Sky->IsRegistered()) continue;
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
		if (Fog->GetWorld() != World || !Fog->IsRegistered()) continue;
		FSavedLight& Saved = SavedLights.AddDefaulted_GetRef();
		Saved.Comp = Fog;
		Saved.Color = Fog->FogInscatteringLuminance;
		Fog->SetFogInscatteringColor(NightFogColor);
	}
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
