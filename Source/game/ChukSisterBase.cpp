// 축영(逐影) - 장화 / 홍련 몬스터 부모 클래스

#include "ChukSisterBase.h"

#include "AIController.h"
#include "ChukGameDirector.h"
#include "ChukHideComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkinnedAsset.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Navigation/PathFollowingComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

AChukSisterBase::AChukSisterBase()
{
	PrimaryActorTick.bCanEverTick = true;

	AIControllerClass = AAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.f, 540.f, 0.f);
	GetCharacterMovement()->MaxWalkSpeed = ApproachSpeed;
	// 경회루 1층 바닥처럼 약 57cm 높은 턱도 올라갈 수 있게 (기본 45cm 로는 막힘. 플레이어는 130cm)
	// 기획 확정(2026-12-13, 기본값으로 위임): 자매가 올라갈 수 있는 턱 높이 70cm
	GetCharacterMovement()->MaxStepHeight = 70.f;

	SisterAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SisterAudio"));
	SisterAudio->SetupAttachment(GetCapsuleComponent());
	SisterAudio->bAutoActivate = false;
}

void AChukSisterBase::BeginPlay()
{
	Super::BeginPlay();

	ApplyLook();

	SisterAudio->OnAudioFinished.AddDynamic(this, &AChukSisterBase::HandleSoundFinished);
	if (SoundAttenuation)
	{
		SisterAudio->AttenuationSettings = SoundAttenuation;
	}
	else
	{
		// 에셋 없이 거리 감쇠 직접 지정: 가까울수록 크게, Sound Falloff Distance 밖에서는 안 들림
		SisterAudio->bOverrideAttenuation = true;
		SisterAudio->AttenuationOverrides.bAttenuate = true;
		SisterAudio->AttenuationOverrides.bSpatialize = true;
		SisterAudio->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
		SisterAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(200.f, 0.f, 0.f);
		SisterAudio->AttenuationOverrides.FalloffDistance = SoundFalloffDistance;
	}

	// 문(태그 또는 BP 이름)은 통과
	RefreshPassThroughActors();
	GetWorldTimerManager().SetTimer(PassThroughTimer, this, &AChukSisterBase::RefreshPassThroughActors,
		PassThroughRefreshInterval, true);

	if (RunAnimation && GetMesh())
	{
		GetMesh()->PlayAnimation(RunAnimation, true);
	}

	if (bAutoStartSounds)
	{
		StartSisterSounds();
	}
}

void AChukSisterBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopSisterSounds();
	Super::EndPlay(EndPlayReason);
}

bool AChukSisterBase::CanAffectPlayer() const
{
	return bAffectsPlayerGauges && !IsHidden();
}

void AChukSisterBase::StartSisterSounds()
{
	if (bSoundsRunning)
	{
		return;
	}
	bSoundsRunning = true;
	PlayNextSound();
}

void AChukSisterBase::StopSisterSounds()
{
	bSoundsRunning = false;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(NextSoundTimer);
	}
	if (SisterAudio)
	{
		SisterAudio->Stop();
	}
}

void AChukSisterBase::PlayNextSound()
{
	if (!bSoundsRunning || LoopSounds.Num() == 0)
	{
		return;
	}

	USoundBase* Sound = LoopSounds[FMath::RandRange(0, LoopSounds.Num() - 1)];
	if (!Sound)
	{
		return;
	}

	SisterAudio->SetSound(Sound);
	SisterAudio->Play();
	OnSisterSoundPlayed(Sound);
}

void AChukSisterBase::HandleSoundFinished()
{
	if (!bSoundsRunning)
	{
		return;
	}

	const float Delay = FMath::FRandRange(SoundIntervalMin, FMath::Max(SoundIntervalMin, SoundIntervalMax));
	if (Delay <= 0.f)
	{
		PlayNextSound();
	}
	else if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(NextSoundTimer, this, &AChukSisterBase::PlayNextSound, Delay, false);
	}
}

// ===================== AI =====================

void AChukSisterBase::SetAIActive(bool bActive)
{
	bAIActive = bActive;
	if (!bActive)
	{
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
		SetChasing(false);
	}
}

void AChukSisterBase::SetForceChase(bool bForce)
{
	bForceChase = bForce;
	RepathTimer = 0.f;
}

void AChukSisterBase::StartDash(float Multiplier, float Duration)
{
	DashMultiplier = FMath::Max(0.1f, Multiplier);
	DashRemaining = FMath::Max(0.f, Duration);
}

void AChukSisterBase::SetChasing(bool bNewChasing)
{
	if (bChasing == bNewChasing)
	{
		return;
	}
	bChasing = bNewChasing;
	RepathTimer = 0.f;
	if (bChasing)
	{
		OnChaseStarted();
	}
	else
	{
		OnChaseEnded();
	}
}

void AChukSisterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (RunAnimation && GetMesh())
	{
		GetMesh()->SetPlayRate(FMath::Clamp(GetVelocity().Size2D() / RunAnimReferenceSpeed, 0.f, 2.f));
	}

	if (!bAIActive)
	{
		return;
	}

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player)
	{
		return;
	}

	const UChukHideComponent* Hide = Player->FindComponentByClass<UChukHideComponent>();
	const bool bPlayerHidden = Hide && Hide->IsHiding();
	const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());

	// 추격 상태
	if (bForceChase)
	{
		SetChasing(true);
	}
	else if (!bChasing)
	{
		RedetectRemaining = FMath::Max(0.f, RedetectRemaining - DeltaSeconds);
		if (!bPlayerHidden && Dist <= DetectRadius && RedetectRemaining <= 0.f
			&& (!bDetectNeedsLineOfSight || HasLineOfSightTo(Player)))
		{
			UnseenTime = 0.f;
			SetChasing(true);
		}
	}
	else if (bPlayerHidden || Dist > LoseRadius)
	{
		SetChasing(false);
	}
	else if (LoseSightTime > 0.f)
	{
		// 계속 안 보이면 어그로 풀림
		bool bBlockedByDoor = false;
		UnseenTime = HasLineOfSightTo(Player, &bBlockedByDoor) ? 0.f : UnseenTime + DeltaSeconds;
		if (UnseenTime >= (bBlockedByDoor ? FMath::Min(LoseSightTime, LoseSightTimeByDoor) : LoseSightTime))
		{
			UnseenTime = 0.f;
			RedetectRemaining = RedetectCooldown;
			SetChasing(false);
		}
	}

	// 은신처에서 막 나왔으면 잠깐 잡지 않음
	if (bWasPlayerHidden && !bPlayerHidden)
	{
		CatchGraceRemaining = CatchGraceAfterHide;
	}
	bWasPlayerHidden = bPlayerHidden;
	CatchGraceRemaining = FMath::Max(0.f, CatchGraceRemaining - DeltaSeconds);

	// 잡기 (가까움 + 같은 층 + 사이에 벽 없음)
	if (!bPlayerHidden && CatchGraceRemaining <= 0.f && CanCatch(Player))
	{
		SetAIActive(false);
		OnCaughtPlayer(Player);
		if (AChukGameDirector* Director = AChukGameDirector::Find(this))
		{
			Director->TriggerGameOver(EChukGameOverReason::Caught);
		}
		return;
	}

	// 속도
	DashRemaining = FMath::Max(0.f, DashRemaining - DeltaSeconds);
	const float Dash = DashRemaining > 0.f ? DashMultiplier : 1.f;
	GetCharacterMovement()->MaxWalkSpeed = (bChasing ? ChaseSpeed : ApproachSpeed) * Dash;

	MoveTowards(Player, bPlayerHidden && !bForceChase, DeltaSeconds);
}

void AChukSisterBase::MoveTowards(APawn* Player, bool bPlayerHidden, float DeltaSeconds)
{
	AAIController* AI = Cast<AAIController>(GetController());
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const bool bHasNav = Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) != nullptr;

	// 쫓는 중인데 한참 제자리면 (턱·문틀에 걸림) 길을 따라 앞으로 순간이동
	if (!bPlayerHidden && StuckBlinkSeconds > 0.f)
	{
		if (FVector::Dist2D(GetActorLocation(), ProgressAnchor) > 100.f)
		{
			ProgressAnchor = GetActorLocation();
			NoProgressTime = 0.f;
		}
		else
		{
			NoProgressTime += DeltaSeconds;
			if (NoProgressTime >= StuckBlinkSeconds)
			{
				NoProgressTime = 0.f;
				if (bHasNav && TryStuckBlink(Player))
				{
					ProgressAnchor = GetActorLocation();
					return;
				}
			}
		}
	}
	else
	{
		ProgressAnchor = GetActorLocation();
		NoProgressTime = 0.f;
	}

	// 쫓는 중인데 거의 움직이지 못하면 (길이 끊긴 곳 등) 잠깐 직진
	if (!bPlayerHidden && GetVelocity().Size2D() < 10.f)
	{
		StuckTime += DeltaSeconds;
	}
	else
	{
		StuckTime = 0.f;
	}
	if (StuckTime > 1.f)
	{
		bDirectMove = true;
	}

	// 길찾기 영역이 없거나 길을 못 찾으면 플레이어 쪽으로 직진 (벽에는 막힘)
	if (!AI || !bHasNav || (bDirectMove && !bPlayerHidden))
	{
		const FVector Dir = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		// 길찾기 지도가 있는 맵이면, 앞쪽에 걸을 수 있는 땅이 있을 때만 직진 (연못·낭떠러지로 걸어 들어가지 않게)
		bool bGroundAhead = true;
		if (bHasNav)
		{
			FNavLocation Ahead;
			bGroundAhead = Nav->ProjectPointToNavigation(GetActorLocation() + Dir * DirectMoveProbeDistance, Ahead,
				FVector(50.f, 50.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 100.f));
		}
		if (bGroundAhead)
		{
			AddMovementInput(Dir, 1.f);
		}
		RepathTimer -= DeltaSeconds;
		if (RepathTimer <= 0.f)
		{
			// 가끔 다시 길찾기를 시도
			RepathTimer = RepathInterval * 4.f;
			bDirectMove = false;
			StuckTime = 0.f;
		}
		return;
	}

	RepathTimer -= DeltaSeconds;
	const bool bIdle = AI->GetMoveStatus() == EPathFollowingStatus::Idle;
	if (RepathTimer > 0.f && !bIdle)
	{
		return;
	}
	RepathTimer = RepathInterval;

	if (bPlayerHidden)
	{
		// 숨은 플레이어 주변을 돌아다님 (도착하면 다음 지점)
		if (!bWandering || bIdle)
		{
			// 은신처 바로 옆은 피해서 돌아다님 (몇 번 다시 뽑아 봄)
			FNavLocation Point;
			for (int32 Try = 0; Try < 8; ++Try)
			{
				if (!Nav->GetRandomReachablePointInRadius(Player->GetActorLocation(), HiddenWanderRadius, Point))
				{
					break;
				}
				if (FVector::Dist2D(Point.Location, Player->GetActorLocation()) >= HiddenKeepDistance)
				{
					AI->MoveToLocation(Point.Location, 50.f);
					bWandering = true;
					break;
				}
			}
		}
		return;
	}

	bWandering = false;
	if (AI->MoveToActor(Player, CatchRadius * 0.5f, true, true, false) == EPathFollowingRequestResult::Failed)
	{
		bDirectMove = true;
	}
}

bool AChukSisterBase::TryStuckBlink(APawn* Player)
{
	UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, GetActorLocation(), Player->GetActorLocation(), this);
	if (!Path || Path->PathPoints.Num() < 2)
	{
		return false;
	}
	// 길을 따라 StuckBlinkDistance 만큼 간 지점
	const TArray<FVector>& Points = Path->PathPoints;
	float Left = StuckBlinkDistance;
	FVector Target = Points.Last();
	for (int32 i = 1; i < Points.Num(); ++i)
	{
		const float Seg = FVector::Dist(Points[i - 1], Points[i]);
		if (Seg >= Left)
		{
			Target = Points[i - 1] + (Points[i] - Points[i - 1]).GetSafeNormal() * Left;
			break;
		}
		Left -= Seg;
	}
	// 플레이어 바로 앞으로는 가지 않음 (억울한 잡힘 방지)
	if (FVector::Dist(Target, Player->GetActorLocation()) < CatchRadius * 3.f)
	{
		return false;
	}
	FVector Dest = Target + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f);
	if (!GetWorld()->FindTeleportSpot(this, Dest, GetActorRotation()))
	{
		return false;
	}
	const FVector From = GetActorLocation();
	SetActorLocation(Dest, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	RepathTimer = 0.f;
	bDirectMove = false;
	StuckTime = 0.f;
	UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s 가 걸려서 앞으로 순간이동 (%.0f,%.0f)->(%.0f,%.0f)"),
		*GetActorNameOrLabel(), From.X, From.Y, Dest.X, Dest.Y);
	OnStuckBlink(From, Dest);
	return true;
}

bool AChukSisterBase::IsPassThroughActor(const AActor* Actor) const
{
	if (!Actor || Actor == this)
	{
		return false;
	}
	if (!PassThroughTag.IsNone() && Actor->ActorHasTag(PassThroughTag))
	{
		return true;
	}
	const FString ClassName = Actor->GetClass()->GetName();
	for (const FString& Keyword : PassThroughClassKeywords)
	{
		if (!Keyword.IsEmpty() && ClassName.Contains(Keyword))
		{
			return true;
		}
	}
	return false;
}

void AChukSisterBase::RefreshPassThroughActors()
{
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!Capsule || !GetWorld())
	{
		return;
	}
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (IsPassThroughActor(*It))
		{
			Capsule->IgnoreActorWhenMoving(*It, true);
		}
	}
}

bool AChukSisterBase::CanCatch(const APawn* Player) const
{
	const FVector Me = GetActorLocation();
	const FVector Target = Player->GetActorLocation();
	if (FVector::Dist2D(Me, Target) > CatchRadius || FMath::Abs(Me.Z - Target.Z) > CatchMaxHeightDiff)
	{
		return false;
	}
	if (!bCatchNeedsLineOfSight)
	{
		return true;
	}
	// 가슴 높이끼리 선을 그어 벽·닫힌 문이 막고 있으면 못 잡음
	return HasLineOfSightTo(Player);
}

bool AChukSisterBase::HasLineOfSightTo(const APawn* Player, bool* bOutBlockedByDoor) const
{
	// 벽·닫힌 문처럼 "몸을 막는 것"(Pawn 채널 Block + 물리 충돌 있음)이 사이에 있으면 안 보임.
	// 문 BP 의 상호작용용 상자(Box)처럼 Visibility 만 막고 몸은 통과하는 것은 시야를 막지 않는다
	// (예전엔 이 상자가 문이 열려 있어도 시야를 막아서, 문 상태와 상관없이 판정이 이상했음).
	if (bOutBlockedByDoor)
	{
		*bOutBlockedByDoor = false;
	}
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSisterSight), false, this);
	Params.AddIgnoredActor(Player);
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);

	TArray<FHitResult> Hits;
	GetWorld()->LineTraceMultiByObjectType(Hits, GetActorLocation() + FVector(0, 0, 40), Player->GetActorLocation() + FVector(0, 0, 40), Objects, Params);
	for (const FHitResult& Hit : Hits)
	{
		const UPrimitiveComponent* Comp = Hit.GetComponent();
		if (!Comp)
		{
			continue;
		}
		const bool bSolid = Comp->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block
			&& CollisionEnabledHasPhysics(Comp->GetCollisionEnabled());
		if (!bSolid)
		{
			continue; // 상자 트리거, 통과하게 바꾼 문틀 등
		}
		if (bOutBlockedByDoor)
		{
			*bOutBlockedByDoor = IsPassThroughActor(Hit.GetActor());
		}
		return false;
	}
	return true;
}

void AChukSisterBase::ApplyLook()
{
	USkeletalMeshComponent* SkMesh = GetMesh();
	if (!SkMesh)
	{
		return;
	}
	if (bOverrideMeshRotation)
	{
		SkMesh->SetRelativeRotation(MeshRotation);
	}
	if (SizeVsPlayer > 0.f)
	{
		const ACharacter* Player = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		const USkinnedAsset* Asset = SkMesh->GetSkinnedAsset();
		if (Player && Player->GetCapsuleComponent() && Asset)
		{
			// 플레이어 키 = 캡슐 높이, 자매 키 = 메시 원래 높이
			const float PlayerHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f;
			const float SisterHeight = Asset->GetBounds().BoxExtent.Z * 2.f * SkMesh->GetRelativeScale3D().Z;
			if (PlayerHeight > 1.f && SisterHeight > 1.f)
			{
				SetActorScale3D(FVector(SizeVsPlayer * PlayerHeight / SisterHeight));
			}
		}
	}
}
