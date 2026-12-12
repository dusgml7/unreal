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

	// HUD 위젯(게이지·아이템칸) 숨기기
	if (bHideHUD)
	{
		if (const AChukPlayerController* ChukPC = Cast<AChukPlayerController>(PC))
		{
			if (UChukHUDWidget* HUD = ChukPC->GetHUDWidget())
			{
				if (bLocked)
				{
					SavedHUDVisibility = HUD->GetVisibility();
					HUD->SetVisibility(ESlateVisibility::Collapsed);
				}
				else
				{
					HUD->SetVisibility(SavedHUDVisibility);
				}
			}
		}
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

	UE_LOG(LogTemp, Log, TEXT("[ChukCutscene] 컷신 끝"));
	OnCutsceneFinished.Broadcast();
}
