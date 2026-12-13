#include "ChukGaugeComponent.h"

#include "ChukGameDirector.h"

#include "ChukHideComponent.h"
#include "ChukInventoryComponent.h"
#include "ChukRoomGraphSubsystem.h"
#include "ChukRoomVolume.h"
#include "ChukSisterBase.h"
#include "DrawDebugHelpers.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Sound/SoundBase.h"

namespace
{
	float GetClampedArrayValue(const TArray<float>& Values, int32 Index, float Default)
	{
		if (Values.Num() == 0) return Default;
		return Values[FMath::Clamp(Index, 0, Values.Num() - 1)];
	}
}

UChukGaugeComponent::UChukGaugeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	HeartbeatSound.LinkedGauge = EChukGaugeType::Fear;
	HeartbeatSound.StartValue = 50.f;
	BreathSound.LinkedGauge = EChukGaugeType::Sanity;
	BreathSound.StartValue = 50.f;
}

void UChukGaugeComponent::BeginPlay()
{
	Super::BeginPlay();

	if (const ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (const UCharacterMovementComponent* Move = Character->GetCharacterMovement()) BaseWalkSpeed = Move->MaxWalkSpeed;
	}

	HeartbeatAudio = CreateGaugeAudio(HeartbeatSound);
	if (HeartbeatAudio) HeartbeatAudio->OnAudioFinished.AddDynamic(this, &UChukGaugeComponent::HandleHeartbeatFinished);

	BreathAudio = CreateGaugeAudio(BreathSound);
	if (BreathAudio) BreathAudio->OnAudioFinished.AddDynamic(this, &UChukGaugeComponent::HandleBreathFinished);
	RunStamina = MaxRunStamina;
	RefreshSisters();
	UpdateStages();
	ApplySpeed();
}

void UChukGaugeComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HeartbeatAudio) HeartbeatAudio->Stop();
	if (BreathAudio) BreathAudio->Stop();
	Super::EndPlay(EndPlayReason);
}

void UChukGaugeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	RunBlockedRemaining = FMath::Max(0.f, RunBlockedRemaining - DeltaTime);
	TimeSinceTargetRefresh += DeltaTime;
	if (TimeSinceTargetRefresh >= TargetRefreshInterval) RefreshSisters();

	bool bSeeAny = false;
	float BestHear = 0.f;
	for (const TWeakObjectPtr<AChukSisterBase>& WeakSister : CachedSisters)
	{
		const AChukSisterBase* Sister = WeakSister.Get();
		if (!Sister || !Sister->CanAffectPlayer()) continue;
		bSeeAny = bSeeAny || CanSee(Sister);
		int32 Hops = -1;
		const float Factor = GetHearingFactor(Sister, Hops);
		BestHear = FMath::Max(BestHear, Factor);
		if (bDrawAlgorithmDebug)
		{
			DrawDebugString(GetWorld(), Sister->GetActorLocation() + FVector(0, 0, 150),
				Hops >= 0 ? FString::Printf(TEXT("BFS %d칸 x%.1f"), Hops, Factor) : FString::Printf(TEXT("직선거리 x%.1f"), Factor),
				nullptr, Factor > 0.f ? FColor::Orange : FColor::White, 0.f, true, 1.3f);
		}
	}
	const bool bHearAny = BestHear > 0.f;
	HearingMultiplier = bHearAny && !bSoundBlocked ? BestHear : 0.f;

	bLookingAtSister = bSeeAny && !bSightBlocked;
	bHearingSister = bHearAny && !bSoundBlocked;

	if (AreGaugesFrozen())
	{
		LookTime = 0.f;
		DarknessTime = 0.f;
	}
	else
	{
	if (bLookingAtSister)
	{
		LookTime += DeltaTime;
		if (LookTime >= GazeTimeBeforeFearRise)
		{
			SetFearInternal(Fear + FearRisePerSecond * (IsInDarkness() ? DarkFearRiseMultiplier : 1.f) * DeltaTime);
		}
	}
	else
	{
		LookTime = 0.f;
		if (FearRecoveryPerSecond > 0.f) SetFearInternal(Fear - FearRecoveryPerSecond * DeltaTime);
	}

	if (bHearingSister)
	{
		HearTime += DeltaTime;
		if (HearTime >= HearTimeBeforeSanityDrain)
		{
			SetSanityInternal(Sanity - SanityDrainPerSecond * HearingMultiplier * (IsInDarkness() ? DarkSanityDrainMultiplier : 1.f) * DeltaTime);
		}
	}
	else
	{
		HearTime = 0.f;
		if (SanityRecoveryPerSecond > 0.f) SetSanityInternal(Sanity + SanityRecoveryPerSecond * DeltaTime);
	}

	if (PassiveSanityDrainPerSecond > 0.f) SetSanityInternal(Sanity - PassiveSanityDrainPerSecond * DeltaTime);
	if (PassiveFearRisePerSecond > 0.f) SetFearInternal(Fear + PassiveFearRisePerSecond * DeltaTime);

	const UChukHideComponent* Hide = GetOwner() ? GetOwner()->FindComponentByClass<UChukHideComponent>() : nullptr;
	const bool bHiding = Hide && Hide->IsHiding();
	if (IsInDarkness() && !bHiding && DarknessTickInterval > 0.f)
	{
		DarknessTime += DeltaTime;
		while (DarknessTime >= DarknessTickInterval)
		{
			DarknessTime -= DarknessTickInterval;
			SetSanityInternal(Sanity - DarknessSanityLoss);
			SetFearInternal(Fear + DarknessFearGain);
		}
	}
	else DarknessTime = 0.f;
	}

	{
		const ACharacter* Character = Cast<ACharacter>(GetOwner());
		const bool bMoving = Character && Character->GetVelocity().SizeSquared2D() > 1.f;
		const bool bDraining = bRunning && CanRun() && bMoving;

		const float OldStamina = RunStamina;
		const AChukGameDirector* ChaseDirector = bUnlimitedRunInFinalChase ? AChukGameDirector::Find(this) : nullptr;
		if (ChaseDirector && ChaseDirector->GetPhase() == EChukGamePhase::FinalChase)
		{
			// 최종 추격전: 달리기 게이지 무한
			RunStamina = MaxRunStamina;
			if (bRunExhausted)
			{
				bRunExhausted = false;
				ApplySpeed();
				OnRunExhaustedChanged.Broadcast(false);
			}
		}
		else if (bDraining)
		{
			RunStamina = FMath::Max(0.f, RunStamina - RunStaminaDrainPerSecond * DeltaTime);
			if (RunStamina <= 0.f)
			{
				bRunExhausted = true;
				ApplySpeed();
				OnRunExhaustedChanged.Broadcast(true);
			}
		}
		else
		{
			RunStamina = FMath::Min(MaxRunStamina, RunStamina + RunStaminaRecoveryPerSecond * DeltaTime);
			if (bRunExhausted && RunStamina >= RunExhaustRecoverThreshold)
			{
				bRunExhausted = false;
				ApplySpeed();
				OnRunExhaustedChanged.Broadcast(false);
			}
		}

		if (!FMath::IsNearlyEqual(OldStamina, RunStamina)) OnRunStaminaChanged.Broadcast(GetRunStaminaPercent());
	}

	if (bShowDebugText) DrawDebugText();
}

void UChukGaugeComponent::AddFear(float Amount)
{
	if (AreGaugesFrozen()) return;
	SetFearInternal(Fear + Amount);
}

void UChukGaugeComponent::AddSanity(float Amount)
{
	if (AreGaugesFrozen()) return;
	SetSanityInternal(Sanity + Amount);
}

bool UChukGaugeComponent::AreGaugesFrozen() const
{
	if (!bFreezeBeforeTimerStarts) return false;
	const AChukGameDirector* Director = AChukGameDirector::Find(this);
	return Director && Director->GetPhase() == EChukGamePhase::Prologue;
}

bool UChukGaugeComponent::IsInDarkness() const
{
	const UChukInventoryComponent* Inventory = GetOwner() ? GetOwner()->FindComponentByClass<UChukInventoryComponent>() : nullptr;
	return Inventory && !Inventory->IsLanternLit();
}

void UChukGaugeComponent::SetRunning(bool bRun)
{
	if (bRunning != bRun)
	{
		bRunning = bRun;
		ApplySpeed();
	}
}

float UChukGaugeComponent::GetSpeedMultiplier() const
{
	return GetClampedArrayValue(SanitySpeedMultipliers, SanityStage, 1.f);
}

void UChukGaugeComponent::RefreshSisters()
{
	TimeSinceTargetRefresh = 0.f;
	CachedSisters.Reset();

	UWorld* World = GetWorld();
	if (!World) return;
	for (TActorIterator<AChukSisterBase> It(World); It; ++It)
	{
		if (*It != GetOwner()) CachedSisters.Add(*It);
	}
}

bool UChukGaugeComponent::CanSee(const AChukSisterBase* Target) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Target) return false;

	FVector EyeLocation;
	FRotator EyeRotation;
	const APawn* Pawn = Cast<APawn>(Owner);
	if (Pawn && Pawn->GetController()) Pawn->GetController()->GetPlayerViewPoint(EyeLocation, EyeRotation);
	else Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);

	const FVector TargetLocation = Target->GetActorLocation();
	const FVector ToTarget = TargetLocation - EyeLocation;
	const float Distance = ToTarget.Size();
	if (Distance > GazeMaxDistance || Distance <= KINDA_SMALL_NUMBER) return false;

	const float CosAngle = FVector::DotProduct(EyeRotation.Vector(), ToTarget / Distance);
	if (CosAngle < FMath::Cos(FMath::DegreesToRadians(GazeHalfAngleDegrees))) return false;

	UWorld* World = GetWorld();
	if (!World) return false;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukGaze), true, Owner);
	FHitResult Hit;
	const bool bHit = World->LineTraceSingleByChannel(Hit, EyeLocation, TargetLocation, GazeTraceChannel, Params);
	return !bHit || Hit.GetActor() == Target;
}

float UChukGaugeComponent::GetHearingFactor(const AChukSisterBase* Sister, int32& OutHops) const
{
	OutHops = -1;
	const bool bInRange = CanHear(Sister);
	if (!bUseRoomBFSHearing) return bInRange ? 1.f : 0.f;

	UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this);
	AChukRoomVolume* PlayerRoom = Graph && Graph->HasRooms() ? Graph->GetRoomOfActor(GetOwner()) : nullptr;
	AChukRoomVolume* SisterRoom = PlayerRoom ? Graph->GetRoomOfActor(Sister) : nullptr;
	if (!PlayerRoom || !SisterRoom)
	{
		// 폴백: 방 그래프가 없거나 둘 중 하나가 방 밖 → 예전처럼 직선거리
		static bool bLogged = false;
		if (!bLogged && (!Graph || !Graph->HasRooms()))
		{
			bLogged = true;
			UE_LOG(LogTemp, Log, TEXT("[ChukGauge] 방 그래프가 없어 자매 소리를 직선거리로 판정 (BFS 미사용)"));
		}
		return bInRange ? 1.f : 0.f;
	}

	OutHops = Graph->GetRoomHopCount(SisterRoom, PlayerRoom);
	if (OutHops < 0 || OutHops >= HearingHopMultipliers.Num()) return 0.f;
	if (OutHops <= HearingDistanceCheckMaxHops && !bInRange) return 0.f;
	return FMath::Max(0.f, HearingHopMultipliers[OutHops]);
}

bool UChukGaugeComponent::CanHear(const AChukSisterBase* Sister) const
{
	const AActor* Owner = GetOwner();
	if (!Owner || !Sister) return false;
	// TODO(기획 확인): 자매 소리가 쉬는 사이(재생 간격)에도 듣는 것으로 볼지. 지금은 거리만으로 판정
	return FVector::DistSquared(Owner->GetActorLocation(), Sister->GetActorLocation()) <= FMath::Square(Sister->HearingRadius);
}

void UChukGaugeComponent::SetFearInternal(float NewFear)
{
	NewFear = FMath::Clamp(NewFear, 0.f, MaxGaugeValue);
	if (FMath::IsNearlyEqual(NewFear, Fear)) return;
	Fear = NewFear;
	OnFearChanged.Broadcast(Fear);

	if (Fear >= MaxGaugeValue)
	{
		if (!bFearMaxedFired)
		{
			bFearMaxedFired = true;
			OnFearMaxed.Broadcast();
		}
	}
	else bFearMaxedFired = false;

	UpdateStages();
}

void UChukGaugeComponent::SetSanityInternal(float NewSanity)
{
	NewSanity = FMath::Clamp(NewSanity, 0.f, MaxGaugeValue);
	if (FMath::IsNearlyEqual(NewSanity, Sanity)) return;
	Sanity = NewSanity;
	OnSanityChanged.Broadcast(Sanity);

	if (Sanity <= 0.f)
	{
		if (!bSanityDepletedFired)
		{
			bSanityDepletedFired = true;
			OnSanityDepleted.Broadcast();
		}
	}
	else bSanityDepletedFired = false;

	UpdateStages();
}

void UChukGaugeComponent::UpdateStages()
{
	int32 NewFearStage = 0;
	for (const float Threshold : FearStageThresholds)
	{
		if (Fear >= Threshold) ++NewFearStage;
	}

	int32 NewSanityStage = 0;
	for (const float Threshold : SanityStageThresholds)
	{
		if (Sanity <= Threshold) ++NewSanityStage;
	}

	const bool bFearChanged = NewFearStage != FearStage;
	const bool bSanityChanged = NewSanityStage != SanityStage;
	FearStage = NewFearStage;
	SanityStage = NewSanityStage;

	UpdateGaugeSound(HeartbeatAudio, HeartbeatSound);
	UpdateGaugeSound(BreathAudio, BreathSound);

	ApplySpeed();
	if (bSanityChanged) OnSanityStageChanged.Broadcast(SanityStage);
	if (bFearChanged) OnFearStageChanged.Broadcast(FearStage);
}

void UChukGaugeComponent::ApplySpeed()
{
	if (!bApplySpeedToCharacter || BaseWalkSpeed < 0.f) return;
	if (ACharacter* Character = Cast<ACharacter>(GetOwner()))
	{
		if (UCharacterMovementComponent* Move = Character->GetCharacterMovement())
		{
			const bool bActuallyRunning = bRunning && CanRun();
			Move->MaxWalkSpeed = BaseWalkSpeed * (bActuallyRunning ? RunSpeedMultiplier : 1.f) * GetSpeedMultiplier();
			Move->MaxWalkSpeedCrouched = BaseWalkSpeed * CrouchSpeedMultiplier * GetSpeedMultiplier();
		}
	}
}

int32 UChukGaugeComponent::GetStageOf(EChukGaugeType Gauge) const
{
	switch (Gauge)
	{
	case EChukGaugeType::Fear:		return FearStage;
	case EChukGaugeType::Sanity:	return SanityStage;
	default:						return 0;
	}
}

UAudioComponent* UChukGaugeComponent::CreateGaugeAudio(const FChukGaugeSoundSettings& Settings)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Settings.Sound) return nullptr;

	UAudioComponent* Audio = NewObject<UAudioComponent>(Owner);
	Audio->bAutoActivate = false;
	Audio->bAutoDestroy = false;
	Audio->bAllowSpatialization = false;
	Audio->SetSound(Settings.Sound);
	if (USceneComponent* Root = Owner->GetRootComponent()) Audio->SetupAttachment(Root);
	Audio->RegisterComponent();
	return Audio;
}

void UChukGaugeComponent::UpdateGaugeSound(UAudioComponent* Audio, const FChukGaugeSoundSettings& Settings)
{
	if (!Audio) return;

	const int32 Stage = GetStageOf(Settings.LinkedGauge);
	float Volume = Settings.LinkedGauge == EChukGaugeType::None ? 0.f : GetClampedArrayValue(Settings.VolumeByStage, Stage, 0.f);

	if (Settings.StartValue >= 0.f)
	{
		const bool bInRange = Settings.LinkedGauge == EChukGaugeType::Fear ? Fear >= Settings.StartValue
			: Settings.LinkedGauge == EChukGaugeType::Sanity ? Sanity <= Settings.StartValue
			: false;
		if (!bInRange) Volume = 0.f;
	}
	const float Pitch = GetClampedArrayValue(Settings.PitchByStage, Stage, 1.f);

	if (Volume <= 0.f)
	{
		if (Audio->IsPlaying()) Audio->Stop();
		return;
	}

	Audio->SetVolumeMultiplier(Volume);
	Audio->SetPitchMultiplier(Pitch);
	if (!Audio->IsPlaying()) Audio->Play();
}

void UChukGaugeComponent::HandleHeartbeatFinished()
{
	UpdateGaugeSound(HeartbeatAudio, HeartbeatSound);
}

void UChukGaugeComponent::HandleBreathFinished()
{
	UpdateGaugeSound(BreathAudio, BreathSound);
}

void UChukGaugeComponent::DrawDebugText() const
{
	if (!GEngine) return;
	const FString Text = FString::Printf(
		TEXT("[Chuk Gauge] Fear %.1f (Stage %d)%s | Sanity %.1f (Stage %d)%s | Speed x%.2f | SightBlocked %d SoundBlocked %d"),
		Fear, FearStage, bLookingAtSister ? TEXT(" LOOKING") : TEXT(""),
		Sanity, SanityStage, bHearingSister ? TEXT(" HEARING") : TEXT(""),
		GetSpeedMultiplier(), bSightBlocked ? 1 : 0, bSoundBlocked ? 1 : 0);
	GEngine->AddOnScreenDebugMessage(static_cast<uint64>(GetUniqueID()), 0.f, FColor::Yellow, Text);
}
