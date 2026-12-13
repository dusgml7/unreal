#include "ChukSisterBase.h"

#include "AIController.h"
#include "ChukGameDirector.h"
#include "ChukHideComponent.h"
#include "ChukPatrolPoint.h"
#include "ChukAlgorithms.h"
#include "ChukRelicSubsystem.h"
#include "ChukRoomGraphSubsystem.h"
#include "ChukRoomVolume.h"
#include "DrawDebugHelpers.h"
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
	if (SoundAttenuation) SisterAudio->AttenuationSettings = SoundAttenuation;
	else
	{
		SisterAudio->bOverrideAttenuation = true;
		SisterAudio->AttenuationOverrides.bAttenuate = true;
		SisterAudio->AttenuationOverrides.bSpatialize = true;
		SisterAudio->AttenuationOverrides.AttenuationShape = EAttenuationShape::Sphere;
		SisterAudio->AttenuationOverrides.AttenuationShapeExtents = FVector(200.f, 0.f, 0.f);
		SisterAudio->AttenuationOverrides.FalloffDistance = SoundFalloffDistance;
	}

	PassThroughScanUntil = GetWorld()->GetTimeSeconds() + 15.f;
	RefreshPassThroughActors();
	GetWorldTimerManager().SetTimer(PassThroughTimer, this, &AChukSisterBase::RefreshPassThroughActors,
		PassThroughRefreshInterval, true);

	if (RunAnimation && GetMesh()) GetMesh()->PlayAnimation(RunAnimation, true);
	if (PatrolRoute.Num() == 0) SetPatrolRoute(AChukPatrolPoint::GatherLocations(this));

	if (bAutoStartSounds) StartSisterSounds();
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
	if (bSoundsRunning) return;
	bSoundsRunning = true;
	PlayNextSound();
}

void AChukSisterBase::StopSisterSounds()
{
	bSoundsRunning = false;
	if (UWorld* World = GetWorld()) World->GetTimerManager().ClearTimer(NextSoundTimer);
	if (SisterAudio) SisterAudio->Stop();
}

void AChukSisterBase::PlayNextSound()
{
	if (!bSoundsRunning || LoopSounds.Num() == 0) return;

	USoundBase* Sound = LoopSounds[FMath::RandRange(0, LoopSounds.Num() - 1)];
	if (!Sound) return;

	SisterAudio->SetSound(Sound);
	SisterAudio->Play();
	OnSisterSoundPlayed(Sound);
}

void AChukSisterBase::HandleSoundFinished()
{
	if (!bSoundsRunning) return;

	const float Delay = FMath::FRandRange(SoundIntervalMin, FMath::Max(SoundIntervalMin, SoundIntervalMax));
	if (Delay <= 0.f) PlayNextSound();
	else if (UWorld* World = GetWorld()) World->GetTimerManager().SetTimer(NextSoundTimer, this, &AChukSisterBase::PlayNextSound, Delay, false);
}

void AChukSisterBase::SetAIActive(bool bActive)
{
	bAIActive = bActive;
	if (!bActive)
	{
		if (AAIController* AI = Cast<AAIController>(GetController())) AI->StopMovement();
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
	if (bChasing == bNewChasing) return;
	bChasing = bNewChasing;
	RepathTimer = 0.f;
	bPatrolling = false;
	if (bChasing) SearchRoute.Reset();
	else if (bAIActive && !bForceChase && bUseDijkstraSearch) StartSearchFrom(LastSeenPlayerLocation);
	if (bChasing) OnChaseStarted();
	else OnChaseEnded();
}

void AChukSisterBase::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (RunAnimation && GetMesh()) GetMesh()->SetPlayRate(FMath::Clamp(GetVelocity().Size2D() / RunAnimReferenceSpeed, 0.f, 2.f));

	if (!bAIActive) return;

	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Player) return;

	const UChukHideComponent* Hide = Player->FindComponentByClass<UChukHideComponent>();
	const bool bPlayerHidden = Hide && Hide->IsHiding();
	const float Dist = FVector::Dist(GetActorLocation(), Player->GetActorLocation());

	if (bForceChase) SetChasing(true);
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
	else if (bPlayerHidden || Dist > LoseRadius) SetChasing(false);
	else if (LoseSightTime > 0.f)
	{
		bool bBlockedByDoor = false;
		UnseenTime = HasLineOfSightTo(Player, &bBlockedByDoor) ? 0.f : UnseenTime + DeltaSeconds;
		if (UnseenTime >= (bBlockedByDoor ? FMath::Min(LoseSightTime, LoseSightTimeByDoor) : LoseSightTime))
		{
			UnseenTime = 0.f;
			RedetectRemaining = RedetectCooldown;
			SetChasing(false);
		}
	}

	if (bChasing) LastSeenPlayerLocation = Player->GetActorLocation();
	if (bForceChase)
	{
		// 최종 추격전: 플레이어가 밟고 지나간 자리를 기억 (길이 막혔을 때 순간이동할 곳)
		const ACharacter* PlayerChar = Cast<ACharacter>(Player);
		if (PlayerChar && PlayerChar->GetCharacterMovement() && PlayerChar->GetCharacterMovement()->IsMovingOnGround()
			&& (PlayerTrail.Num() == 0 || FVector::Dist2D(PlayerTrail.Last(), Player->GetActorLocation()) > 150.f))
		{
			PlayerTrail.Add(Player->GetActorLocation() + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - PlayerChar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()));
			if (PlayerTrail.Num() > 80) PlayerTrail.RemoveAt(0);
		}
	}
	if (bWasPlayerHidden && !bPlayerHidden)
	{
		CatchGraceRemaining = CatchGraceAfterHide;
		bRoamWhileHidden = false;
	}
	bWasPlayerHidden = bPlayerHidden;
	CatchGraceRemaining = FMath::Max(0.f, CatchGraceRemaining - DeltaSeconds);

	if (!bPlayerHidden && CatchGraceRemaining <= 0.f && CanCatch(Player))
	{
		SetAIActive(false);
		OnCaughtPlayer(Player);
		if (AChukGameDirector* Director = AChukGameDirector::Find(this)) Director->TriggerGameOver(EChukGameOverReason::Caught);
		return;
	}

	DashRemaining = FMath::Max(0.f, DashRemaining - DeltaSeconds);
	const float Dash = DashRemaining > 0.f ? DashMultiplier : 1.f;
	const bool bCanRoam = !bChasing && !bForceChase && (!bPlayerHidden || bRoamWhileHidden);
	const bool bWantSearch = bCanRoam && SearchRoute.Num() > 0;
	const bool bWantPatrol = bPatrolWhenNotChasing && bCanRoam && !bWantSearch && PatrolRoute.Num() > 0;
	GetCharacterMovement()->MaxWalkSpeed = (bChasing ? ChaseSpeed : (bWantSearch ? SearchSpeed : (bWantPatrol ? PatrolSpeed : ApproachSpeed))) * Dash;
	if (bDrawAlgorithmDebug) DrawPatrolDebug();
	if (bWantSearch && UpdateSearch(Cast<AAIController>(GetController()), DeltaSeconds)) return;
	if (bWantPatrol && UpdatePatrol(Cast<AAIController>(GetController()), DeltaSeconds)) return;
	bPatrolling = false;

	MoveTowards(Player, bPlayerHidden && !bForceChase, DeltaSeconds);
}

void AChukSisterBase::MoveTowards(APawn* Player, bool bPlayerHidden, float DeltaSeconds)
{
	AAIController* AI = Cast<AAIController>(GetController());
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const bool bHasNav = Nav && Nav->GetDefaultNavDataInstance(FNavigationSystem::DontCreate) != nullptr;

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
				// 최종 추격전: 앞으로 순간이동도 못 하면(길이 끊김) 플레이어 근처로 옮겨서라도 계속 쫓아옴
				if (bHasNav && bForceChase && bWarpNearPlayerInForceChase && TryWarpNearPlayer(Player))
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

	if (!bPlayerHidden && GetVelocity().Size2D() < 10.f) StuckTime += DeltaSeconds;
	else StuckTime = 0.f;
	if (StuckTime > 1.f) bDirectMove = true;

	if (!AI || !bHasNav || (bDirectMove && !bPlayerHidden))
	{
		const FVector Dir = (Player->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		bool bGroundAhead = true;
		if (bHasNav)
		{
			FNavLocation Ahead;
			bGroundAhead = Nav->ProjectPointToNavigation(GetActorLocation() + Dir * DirectMoveProbeDistance, Ahead,
				FVector(50.f, 50.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 100.f));
		}
		if (bGroundAhead) AddMovementInput(Dir, 1.f);
		RepathTimer -= DeltaSeconds;
		if (RepathTimer <= 0.f)
		{
			RepathTimer = RepathInterval * 4.f;
			bDirectMove = false;
			StuckTime = 0.f;
		}
		return;
	}

	RepathTimer -= DeltaSeconds;
	const bool bIdle = AI->GetMoveStatus() == EPathFollowingStatus::Idle;
	if (RepathTimer > 0.f && !bIdle) return;
	RepathTimer = RepathInterval;

	if (bPlayerHidden)
	{
		if (!bWandering || bIdle)
		{
			FNavLocation Point;
			for (int32 Try = 0; Try < 8; ++Try)
			{
				if (!Nav->GetRandomReachablePointInRadius(Player->GetActorLocation(), HiddenWanderRadius, Point)) break;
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
	if (AI->MoveToActor(Player, CatchRadius * 0.5f, true, true, false) == EPathFollowingRequestResult::Failed) bDirectMove = true;
}

void AChukSisterBase::SetPatrolRoute(const TArray<FVector>& Route)
{
	PatrolRoute = Route;
	if (bUseTSPRoute && Route.Num() > 2)
	{
		const int32 N = Route.Num();
		const TArray<float> Dist = AChukPatrolPoint::DistanceTable(this, Route);
		TArray<int32> Order;
		for (int32 i = 0; i < N; ++i) Order.Add(i);
		const float Before = FChukAlgorithms::TourLength(Dist, N, Order);
		Order = FChukAlgorithms::TSPApproxTour(Dist, N, 0);
		PatrolRoute.Reset();
		for (const int32 i : Order) PatrolRoute.Add(Route[i]);
		UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s: 순찰 지점 %d 곳 TSP 근사 → 한 바퀴 %.0f m (받은 순서 %.0f m)"), *GetActorNameOrLabel(), N, FChukAlgorithms::TourLength(Dist, N, Order) / 100.f, Before / 100.f);
		if (bCompareTSPWithOptimal) CompareTourWithOptimal();
	}
	PatrolIndex = 0;
	bPatrolling = false;
}

void AChukSisterBase::AdvancePatrol()
{
	PatrolIndex = PatrolRoute.Num() > 0 ? (PatrolIndex + 1) % PatrolRoute.Num() : 0;
	bPatrolMoveIssued = false;
	PatrolWaitRemaining = 0.f;
}

bool AChukSisterBase::UpdatePatrol(AAIController* AI, float DeltaSeconds)
{
	if (!AI || PatrolRoute.Num() == 0) return false;
	if (!bPatrolling)
	{
		// 추격·숨기에서 돌아오면 가장 가까운 지점부터 다시 돈다
		bPatrolling = true;
		bWandering = false;
		float Best = TNumericLimits<float>::Max();
		for (int32 i = 0; i < PatrolRoute.Num(); ++i)
		{
			const float D = FVector::DistSquared2D(PatrolRoute[i], GetActorLocation());
			if (D < Best) { Best = D; PatrolIndex = i; }
		}
		bPatrolMoveIssued = false;
		PatrolWaitRemaining = 0.f;
	}
	if (PatrolWaitRemaining > 0.f)
	{
		PatrolWaitRemaining -= DeltaSeconds;
		if (PatrolWaitRemaining <= 0.f) AdvancePatrol();
		return true;
	}
	if (!bPatrolMoveIssued)
	{
		PatrolMoveTime = 0.f;
		if (AI->MoveToLocation(PatrolRoute[PatrolIndex], PatrolAcceptRadius) == EPathFollowingRequestResult::Failed) AdvancePatrol();
		else bPatrolMoveIssued = true;
		return true;
	}
	PatrolMoveTime += DeltaSeconds;
	if (AI->GetMoveStatus() == EPathFollowingStatus::Idle) PatrolWaitRemaining = FMath::Max(PatrolWaitSeconds, 0.01f);
	else if (PatrolMoveTime > PatrolMaxMoveSeconds) AdvancePatrol();
	return true;
}

float AChukSisterBase::CompareTourWithOptimal()
{
	const int32 N = PatrolRoute.Num();
	if (N < 3 || N > MaxExactTSPPoints)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s: 순찰 지점 %d 곳 → 분기 한정 비교 생략 (%d 곳 이하만)"), *GetActorNameOrLabel(), N, MaxExactTSPPoints);
		return -1.f;
	}
	const TArray<float> Dist = AChukPatrolPoint::DistanceTable(this, PatrolRoute);
	TArray<int32> Order, Best;
	for (int32 i = 0; i < N; ++i) Order.Add(i);
	const float Approx = FChukAlgorithms::TourLength(Dist, N, Order);
	const double T0 = FPlatformTime::Seconds();
	const float Optimal = FChukAlgorithms::TSPBranchAndBound(Dist, N, Best, 0);
	const double Ms = (FPlatformTime::Seconds() - T0) * 1000.0;
	const float Ratio = Optimal > 0.f ? Approx / Optimal : 1.f;
	UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s: 지금 경로 %.0f m / 분기 한정 최적 %.0f m = %.3f 배 (지점 %d 곳, 분기 한정 %.2f ms)"), *GetActorNameOrLabel(), Approx / 100.f, Optimal / 100.f, Ratio, N, Ms);
	return Ratio;
}

bool AChukSisterBase::GoInvestigate(FVector Location)
{
	if (bChasing || bForceChase || !bAIActive) return false;
	SearchRoute = { Location };
	SearchIndex = 0;
	bSearchMoveIssued = false;
	SearchWaitRemaining = 0.f;
	bRoamWhileHidden = false;
	return true;
}

bool AChukSisterBase::StartSearchFrom(FVector LostLocation)
{
	SearchRoute.Reset();
	UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this);
	AChukRoomVolume* LostRoom = Graph && Graph->HasRooms() ? Graph->FindRoomAt(LostLocation) : nullptr;
	if (!LostRoom)
	{
		static bool bLogged = false;
		if (!bLogged)
		{
			bLogged = true;
			UE_LOG(LogTemp, Log, TEXT("[ChukSister] 방 그래프가 없거나 놓친 곳이 방 밖이라 수색 없이 예전 방식으로 (다익스트라 미사용)"));
		}
		return false;
	}
	const UChukRelicSubsystem* Relics = GetWorld()->GetSubsystem<UChukRelicSubsystem>();
	const int32 Level = Relics ? Relics->GetDifficultyLevel() : 0;
	const int32 Count = SearchRoomCounts.Num() > 0 ? SearchRoomCounts[FMath::Clamp(Level, 0, SearchRoomCounts.Num() - 1)] : 0;
	// 다익스트라 확정 순서 = 놓친 방에서 가까운 순서
	for (AChukRoomVolume* Room : Graph->GetRoomsInDistanceOrder(LostRoom))
	{
		if (SearchRoute.Num() >= Count) break;
		SearchRoute.Add(Room->GetRoomCenter());
	}
	SearchIndex = 0;
	bSearchMoveIssued = false;
	SearchWaitRemaining = 0.f;
	bRoamWhileHidden = SearchRoute.Num() > 0;
	UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s: %s 방에서 놓침 → 가까운 방 %d 개 수색"), *GetActorNameOrLabel(), *LostRoom->RoomId.ToString(), SearchRoute.Num());
	return SearchRoute.Num() > 0;
}

bool AChukSisterBase::UpdateSearch(AAIController* AI, float DeltaSeconds)
{
	if (!AI || SearchRoute.Num() == 0) return false;
	auto Next = [this]()
	{
		bSearchMoveIssued = false;
		SearchWaitRemaining = 0.f;
		if (++SearchIndex >= SearchRoute.Num())
		{
			SearchRoute.Reset(); // 수색 끝 → 순찰로
			bPatrolling = false;
		}
	};
	if (SearchWaitRemaining > 0.f)
	{
		SearchWaitRemaining -= DeltaSeconds;
		if (SearchWaitRemaining <= 0.f) Next();
		return true;
	}
	if (!bSearchMoveIssued)
	{
		SearchMoveTime = 0.f;
		// 먼 곳은 걸리는 시간만큼 기다림 (거리 ÷ 속도 × 1.5, 최소 PatrolMaxMoveSeconds)
		SearchMoveLimit = FMath::Max(PatrolMaxMoveSeconds, FVector::Dist(GetActorLocation(), SearchRoute[SearchIndex]) / FMath::Max(SearchSpeed, 1.f) * 1.5f);
		if (AI->MoveToLocation(SearchRoute[SearchIndex], PatrolAcceptRadius) == EPathFollowingRequestResult::Failed) Next();
		else bSearchMoveIssued = true;
		return true;
	}
	SearchMoveTime += DeltaSeconds;
	if (AI->GetMoveStatus() == EPathFollowingStatus::Idle) SearchWaitRemaining = FMath::Max(SearchWaitSeconds, 0.01f);
	else if (SearchMoveTime > SearchMoveLimit) Next();
	return true;
}

void AChukSisterBase::DrawPatrolDebug() const
{
	for (int32 i = 0; i < SearchRoute.Num(); ++i)
	{
		const FVector A = SearchRoute[i] + FVector(0, 0, 80);
		DrawDebugString(GetWorld(), A, FString::Printf(TEXT("수색 %d"), i + 1), nullptr, i == SearchIndex ? FColor::Yellow : FColor::Orange, 0.f, true, 1.4f);
		if (i > 0) DrawDebugLine(GetWorld(), SearchRoute[i - 1] + FVector(0, 0, 80), A, FColor::Orange, false, 0.f, 0, 6.f);
	}
	const FColor Color = SisterType == EChukSisterType::Janghwa ? FColor::Red : FColor::Blue;
	for (int32 i = 0; i < PatrolRoute.Num(); ++i)
	{
		const FVector A = PatrolRoute[i] + FVector(0, 0, 50);
		const FVector B = PatrolRoute[(i + 1) % PatrolRoute.Num()] + FVector(0, 0, 50);
		DrawDebugLine(GetWorld(), A, B, Color, false, 0.f, 0, 4.f);
		DrawDebugString(GetWorld(), A + FVector(0, 0, 30), FString::FromInt(i + 1), nullptr, Color, 0.f, true, 1.2f);
	}
	if (bPatrolling && PatrolRoute.IsValidIndex(PatrolIndex)) DrawDebugSphere(GetWorld(), PatrolRoute[PatrolIndex], 60.f, 8, FColor::Yellow, false, 0.f, 0, 3.f);
}

bool AChukSisterBase::TryStuckBlink(APawn* Player)
{
	UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(this, GetActorLocation(), Player->GetActorLocation(), this);
	if (!Path || Path->PathPoints.Num() < 2) return false;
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
	if (FVector::Dist(Target, Player->GetActorLocation()) < CatchRadius * 3.f) return false;
	// 거의 제자리(1.5m 미만)로만 옮겨지면 소용없으므로 실패로 처리 → 최종 추격전이면 플레이어 근처 순간이동으로 넘어감
	if (FVector::Dist2D(Target, GetActorLocation()) < 150.f) return false;
	FVector Dest = Target + FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 5.f);
	if (!GetWorld()->FindTeleportSpot(this, Dest, GetActorRotation())) return false;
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

bool AChukSisterBase::TryWarpNearPlayer(APawn* Player)
{
	UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Nav || !Player) return false;
	const FVector PlayerLoc = Player->GetActorLocation();
	if (FVector::Dist2D(GetActorLocation(), PlayerLoc) <= ForceChaseWarpDistance * 1.2f) return false;
	// 지난번 순간이동 뒤 원래 자리로 되돌아와 있으면(떨어져서 되돌려짐) 그 자리는 실패로 기억
	if (!LastWarpDest.IsZero() && FVector::Dist2D(GetActorLocation(), LastWarpFrom) < 300.f) FailedWarpSpots.Add(LastWarpDest);

	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	float PlayerFeetZ = PlayerLoc.Z;
	if (const ACharacter* PlayerChar = Cast<ACharacter>(Player)) PlayerFeetZ -= PlayerChar->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();

	// 후보 1: 플레이어가 조금 전에 실제로 밟고 지나간 자리 (바닥이 확실함). 최근 것부터
	TArray<FVector> Candidates;
	for (int32 i = PlayerTrail.Num() - 1; i >= 0; --i)
	{
		const float D = FVector::Dist2D(PlayerTrail[i], PlayerLoc);
		if (D >= ForceChaseWarpDistance * 0.5f && D <= ForceChaseWarpDistance * 1.5f) Candidates.Add(PlayerTrail[i]);
	}
	// 후보 2: 플레이어 뒤쪽 둘레의 길찾기 바닥 (같은 높이만)
	const FVector Back = -Player->GetActorForwardVector().GetSafeNormal2D();
	for (int32 Try = 0; Try < 24; ++Try)
	{
		const float Angle = (Try % 2 == 0 ? 1.f : -1.f) * (Try / 2) * 15.f;
		const FVector Dir = Back.RotateAngleAxis(Angle, FVector::UpVector);
		const float Dist = ForceChaseWarpDistance * (Try < 12 ? 1.f : 0.6f);
		FNavLocation Point;
		const FVector Probe(PlayerLoc.X + Dir.X * Dist, PlayerLoc.Y + Dir.Y * Dist, PlayerFeetZ);
		if (!Nav->ProjectPointToNavigation(Probe, Point, FVector(300.f, 300.f, 150.f))) continue;
		if (FMath::Abs(Point.Location.Z - PlayerFeetZ) > 150.f) continue;
		Candidates.Add(Point.Location + FVector(0.f, 0.f, HalfHeight));
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSisterWarp), false, this);
	Params.AddIgnoredActor(Player);
	FVector Best = FVector::ZeroVector;
	bool bFound = false;
	bool bBestHidden = false;
	int32 RejectClose = 0, RejectFailed = 0, RejectFloor = 0, RejectSpot = 0;
	for (const FVector& C : Candidates)
	{
		if (FVector::Dist2D(C, PlayerLoc) < CatchRadius * 3.f) { ++RejectClose; continue; }
		bool bFailedBefore = false;
		for (const FVector& Failed : FailedWarpSpots) bFailedBefore |= FVector::Dist2D(Failed, C) < 300.f;
		if (bFailedBefore) { ++RejectFailed; continue; }

		// 바닥 확인: 자매 몸통 크기로 아래로 훑어서 실제로 설 수 있는 바닥이 있는지
		FHitResult Floor;
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(GetCapsuleComponent()->GetScaledCapsuleRadius(), HalfHeight);
		if (!GetWorld()->SweepSingleByChannel(Floor, C + FVector(0.f, 0.f, 50.f), C - FVector(0.f, 0.f, 150.f), FQuat::Identity, ECC_Pawn, Shape, Params)) { ++RejectFloor; continue; }
		if (Floor.bStartPenetrating || Floor.ImpactNormal.Z < 0.7f) { ++RejectFloor; continue; }
		FVector Dest = Floor.Location + FVector(0.f, 0.f, 5.f);
		const FVector Before = Dest;
		if (!GetWorld()->FindTeleportSpot(this, Dest, GetActorRotation()) || FVector::Dist(Before, Dest) > 30.f) { ++RejectSpot; continue; }

		// 플레이어 눈에 안 보이는 곳을 우선
		FHitResult Hit;
		const bool bOutOfSight = GetWorld()->LineTraceSingleByChannel(Hit, PlayerLoc + FVector(0.f, 0.f, 60.f), Dest, ECC_Visibility, Params);
		if (!bFound || (bOutOfSight && !bBestHidden))
		{
			Best = Dest;
			bFound = true;
			bBestHidden = bOutOfSight;
			if (bOutOfSight) break;
		}
	}
	if (!bFound)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s 플레이어 근처 순간이동 실패: 후보 %d (발자취 %d) / 너무 가까움 %d, 실패했던 곳 %d, 바닥 없음 %d, 자리 없음 %d"),
			*GetActorNameOrLabel(), Candidates.Num(), PlayerTrail.Num(), RejectClose, RejectFailed, RejectFloor, RejectSpot);
		return false;
	}

	const FVector From = GetActorLocation();
	SetActorLocation(Best, false, nullptr, ETeleportType::TeleportPhysics);
	GetCharacterMovement()->StopMovementImmediately();
	RepathTimer = 0.f;
	bDirectMove = false;
	StuckTime = 0.f;
	LastWarpFrom = From;
	LastWarpDest = Best;
	UE_LOG(LogTemp, Log, TEXT("[ChukSister] %s 가 길이 없어 플레이어 근처로 순간이동 (%.0f,%.0f,%.0f)->(%.0f,%.0f,%.0f) 숨은 곳=%d"),
		*GetActorNameOrLabel(), From.X, From.Y, From.Z, Best.X, Best.Y, Best.Z, bBestHidden ? 1 : 0);
	OnStuckBlink(From, Best);
	return true;
}

bool AChukSisterBase::IsPassThroughActor(const AActor* Actor) const
{
	if (!Actor || Actor == this) return false;
	if (!PassThroughTag.IsNone() && Actor->ActorHasTag(PassThroughTag)) return true;
	const FString ClassName = Actor->GetClass()->GetName();
	for (const FString& Keyword : PassThroughClassKeywords)
	{
		if (!Keyword.IsEmpty() && ClassName.Contains(Keyword)) return true;
	}
	return false;
}

void AChukSisterBase::RefreshPassThroughActors()
{
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	if (!Capsule || !GetWorld()) return;
	if (GetWorld()->GetTimeSeconds() > PassThroughScanUntil) GetWorldTimerManager().ClearTimer(PassThroughTimer);
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (IsPassThroughActor(*It)) Capsule->IgnoreActorWhenMoving(*It, true);
	}
}

bool AChukSisterBase::CanCatch(const APawn* Player) const
{
	const FVector Me = GetActorLocation();
	const FVector Target = Player->GetActorLocation();
	if (FVector::Dist2D(Me, Target) > CatchRadius || FMath::Abs(Me.Z - Target.Z) > CatchMaxHeightDiff) return false;
	if (!bCatchNeedsLineOfSight) return true;
	return HasLineOfSightTo(Player);
}

bool AChukSisterBase::HasLineOfSightTo(const APawn* Player, bool* bOutBlockedByDoor) const
{
	if (bOutBlockedByDoor) *bOutBlockedByDoor = false;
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
		if (!Comp) continue;
		const bool bSolid = Comp->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block
			&& CollisionEnabledHasPhysics(Comp->GetCollisionEnabled());
		if (!bSolid) continue;
		if (bOutBlockedByDoor) *bOutBlockedByDoor = IsPassThroughActor(Hit.GetActor());
		return false;
	}
	return true;
}

void AChukSisterBase::ApplyLook()
{
	USkeletalMeshComponent* SkMesh = GetMesh();
	if (!SkMesh) return;
	if (bOverrideMeshRotation) SkMesh->SetRelativeRotation(MeshRotation);
	if (SizeVsPlayer > 0.f)
	{
		const ACharacter* Player = Cast<ACharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
		const USkinnedAsset* Asset = SkMesh->GetSkinnedAsset();
		if (Player && Player->GetCapsuleComponent() && Asset)
		{
			const float PlayerHeight = Player->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() * 2.f;
			const float SisterHeight = Asset->GetBounds().BoxExtent.Z * 2.f * SkMesh->GetRelativeScale3D().Z;
			if (PlayerHeight > 1.f && SisterHeight > 1.f) SetActorScale3D(FVector(SizeVsPlayer * PlayerHeight / SisterHeight));
		}
	}
}
