// 축영(逐影) - 아이템 랜덤 생성 지점 / 생성기 (실내·실외 구분 + 리스폰)

#include "ChukItemSpawnPoint.h"

#include "ChukItemPickup.h"
#include "ChukRelicSubsystem.h"
#include "ChukSightHazard.h"
#include "Components/ArrowComponent.h"
#include "Components/BillboardComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/MessageDialog.h"
#include "TimerManager.h"

namespace ChukSpawn
{
	const TCHAR* ZoneName(EChukSpawnZone Zone)
	{
		switch (Zone)
		{
		case EChukSpawnZone::Indoor:	return TEXT("실내");
		case EChukSpawnZone::Outdoor:	return TEXT("실외");
		default:						return TEXT("상관없음");
		}
	}

	/** 에디터 버튼 결과를 보여 줌 (에디터에서는 창으로, 그 밖에는 로그로) */
	void ShowMessage(const FString& Message)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukItemSpawner]\n%s"), *Message);
#if WITH_EDITOR
		if (GIsEditor)
		{
			FMessageDialog::Open(EAppMsgType::Ok, FText::FromString(Message));
		}
#endif
	}
}

// ===================== AChukItemSpawnPoint =====================

AChukItemSpawnPoint::AChukItemSpawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
	}
	Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(RootComponent);
	}
#endif
}

bool AChukItemSpawnPoint::AllowsClass(TSubclassOf<AChukItemPickup> PickupClass) const
{
	if (AllowedPickupClasses.Num() == 0)
	{
		return true;
	}
	for (const TSubclassOf<AChukItemPickup>& Allowed : AllowedPickupClasses)
	{
		if (Allowed && PickupClass && PickupClass->IsChildOf(Allowed))
		{
			return true;
		}
	}
	return false;
}

bool AChukItemSpawnPoint::MatchesZone(EChukSpawnZone Wanted) const
{
	return Wanted == EChukSpawnZone::Any || Zone == EChukSpawnZone::Any || Zone == Wanted;
}

void AChukItemSpawnPoint::AutoDetectZone()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// 바닥·소품에 바로 맞지 않도록 1m 위에서 시작해 위로 쏜다
	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 100.f);
	const FVector End = GetActorLocation() + FVector(0.f, 0.f, RoofCheckHeight);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSpawnPointRoof), true, this); // 복잡한 콜리전(메시 모양)까지 검사
	FHitResult Hit;
	const bool bHitRoof = World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params);

	Modify();
	Zone = bHitRoof ? EChukSpawnZone::Indoor : EChukSpawnZone::Outdoor;
	UpdateEditorColor();
}

void AChukItemSpawnPoint::SnapToFloor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const FVector Start = GetActorLocation() + FVector(0.f, 0.f, 50.f);
	const FVector End = GetActorLocation() - FVector(0.f, 0.f, 2000.f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSpawnPointFloor), true, this);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Params))
	{
		Modify();
		FVector NewLocation = GetActorLocation();
		NewLocation.Z = Hit.ImpactPoint.Z;
		SetActorLocation(NewLocation);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukItemSpawnPoint] %s: 아래 20m 안에 바닥(콜리전)이 없습니다"), *GetName());
	}
}

void AChukItemSpawnPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateEditorColor();
}

void AChukItemSpawnPoint::UpdateEditorColor()
{
#if WITH_EDITORONLY_DATA
	if (Arrow)
	{
		switch (Zone)
		{
		case EChukSpawnZone::Indoor:	Arrow->SetArrowColor(FLinearColor(0.1f, 0.35f, 1.f)); break;	// 파랑
		case EChukSpawnZone::Outdoor:	Arrow->SetArrowColor(FLinearColor(0.1f, 0.9f, 0.2f)); break;	// 초록
		default:						Arrow->SetArrowColor(FLinearColor(0.5f, 0.5f, 0.5f)); break;	// 회색
		}
	}
#endif
}

// ===================== AChukItemSpawner =====================

AChukItemSpawner::AChukItemSpawner()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

#if WITH_EDITORONLY_DATA
	Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(RootComponent);
	}
#endif
}

void AChukItemSpawner::BeginPlay()
{
	Super::BeginPlay();

	// 유품 4개를 모두 찾으면(최종 추격) 리스폰 멈춤
	if (UWorld* World = GetWorld())
	{
		if (UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
		{
			Relics->OnAllRelicsFound.AddUniqueDynamic(this, &AChukItemSpawner::HandleAllRelicsFound);
		}
	}

	if (bSpawnOnBeginPlay)
	{
		SpawnItems();
	}
}

void AChukItemSpawner::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 레벨이 끝날 때도 아이템들의 OnDestroyed 가 불리므로, 그때는 리스폰하지 않도록 표시
	bShuttingDown = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
		if (UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
		{
			Relics->OnAllRelicsFound.RemoveDynamic(this, &AChukItemSpawner::HandleAllRelicsFound);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void AChukItemSpawner::CollectPoints()
{
	AllPoints.Reset();
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AChukItemSpawnPoint> It(World); It; ++It)
		{
			AllPoints.Add(*It);
		}
	}
}

TArray<AChukItemPickup*> AChukItemSpawner::SpawnItems()
{
	TArray<AChukItemPickup*> Spawned;
	if (!GetWorld())
	{
		return Spawned;
	}

	CollectPoints();

	// 비어 있는 지점 모으고 섞기
	TArray<AChukItemSpawnPoint*> FreePoints;
	for (const TWeakObjectPtr<AChukItemSpawnPoint>& Point : AllPoints)
	{
		if (Point.IsValid() && !OccupiedPoints.Contains(Point))
		{
			FreePoints.Add(Point.Get());
		}
	}
	for (int32 i = FreePoints.Num() - 1; i > 0; --i)
	{
		FreePoints.Swap(i, FMath::RandRange(0, i));
	}

	for (int32 EntryIndex = 0; EntryIndex < SpawnEntries.Num(); ++EntryIndex)
	{
		const FChukSpawnEntry& Entry = SpawnEntries[EntryIndex];
		if (!Entry.PickupClass)
		{
			continue;
		}
		for (int32 n = 0; n < Entry.Count; ++n)
		{
			const int32 PointIndex = FreePoints.IndexOfByPredicate([&Entry](const AChukItemSpawnPoint* P)
			{
				return P->MatchesZone(Entry.Zone) && P->AllowsClass(Entry.PickupClass);
			});
			if (PointIndex == INDEX_NONE)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ChukItemSpawner] %s 구역 지점이 모자랍니다: %s %d/%d 개만 생성"),
					ChukSpawn::ZoneName(Entry.Zone), *GetNameSafe(Entry.PickupClass), n, Entry.Count);
				break;
			}

			AChukItemSpawnPoint* Point = FreePoints[PointIndex];
			FreePoints.RemoveAt(PointIndex);
			if (AChukItemPickup* Pickup = SpawnAt(EntryIndex, Point, false))
			{
				Spawned.Add(Pickup);
			}
		}
	}
	return Spawned;
}

AChukItemPickup* AChukItemSpawner::SpawnAt(int32 EntryIndex, AChukItemSpawnPoint* Point, bool bIsRespawn)
{
	UWorld* World = GetWorld();
	if (!World || !Point || !SpawnEntries.IsValidIndex(EntryIndex))
	{
		return nullptr;
	}
	const FChukSpawnEntry& Entry = SpawnEntries[EntryIndex];

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	// 지점이 마루(올린 바닥) 밑 땅에 있으면 마루 위로 올려서 생성한다
	FTransform SpawnTransform = Point->GetActorTransform();
	if (bLiftAboveRaisedFloor)
	{
		const FVector Base = SpawnTransform.GetLocation();
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(ChukSpawnRaisedFloor), true, Point);
		FHitResult UpHit;
		// 위로 쏴서 바로 위(MaxRaisedFloorHeight 안)에 막는 것이 있으면 = 마루 밑
		if (World->LineTraceSingleByChannel(UpHit, Base + FVector(0, 0, 5.f), Base + FVector(0, 0, MaxRaisedFloorHeight), ECC_Visibility, TraceParams))
		{
			FHitResult DownHit;
			const FVector From = UpHit.ImpactPoint + FVector(0, 0, 80.f);
			if (World->LineTraceSingleByChannel(DownHit, From, Base, ECC_Visibility, TraceParams) && DownHit.ImpactNormal.Z > 0.7f)
			{
				SpawnTransform.SetLocation(FVector(Base.X, Base.Y, DownHit.ImpactPoint.Z));
			}
		}
	}
	AChukItemPickup* Pickup = World->SpawnActor<AChukItemPickup>(Entry.PickupClass, SpawnTransform, Params);
	if (!Pickup)
	{
		return nullptr;
	}

	FActiveSpawn& Active = ActiveSpawns.Add(Pickup);
	Active.EntryIndex = EntryIndex;
	Active.Point = Point;
	OccupiedPoints.Add(Point);
	Pickup->OnDestroyed.AddUniqueDynamic(this, &AChukItemSpawner::HandleSpawnedActorDestroyed);

	// 보고 발동하는 물체가 발동 후 사라지지 않으면 리스폰 신호가 오지 않는다
	if (Entry.bRespawn)
	{
		if (const AChukSightHazard* Hazard = Cast<AChukSightHazard>(Pickup))
		{
			if (!Hazard->bDestroyAfterSeen)
			{
				UE_LOG(LogTemp, Warning, TEXT("[ChukItemSpawner] %s 는 Destroy After Seen 이 꺼져 있어 리스폰되지 않습니다. 블루프린트에서 켜 주세요."),
					*GetNameSafe(Entry.PickupClass));
			}
		}
	}

	if (bLogSpawns)
	{
		UE_LOG(LogTemp, Log, TEXT("[ChukItemSpawner] %s %s → %s (%s)"),
			bIsRespawn ? TEXT("리스폰") : TEXT("생성"), *GetNameSafe(Entry.PickupClass), *Point->GetName(), ChukSpawn::ZoneName(Point->Zone));
	}

	OnItemSpawned.Broadcast(Pickup, Point, bIsRespawn);
	return Pickup;
}

void AChukItemSpawner::HandleSpawnedActorDestroyed(AActor* DestroyedActor)
{
	if (bShuttingDown)
	{
		return;
	}
	const UWorld* World = GetWorld();
	if (!World || World->bIsTearingDown)
	{
		return;
	}

	FActiveSpawn Active;
	if (!ActiveSpawns.RemoveAndCopyValue(DestroyedActor, Active))
	{
		return;
	}
	OccupiedPoints.Remove(Active.Point);

	if (!SpawnEntries.IsValidIndex(Active.EntryIndex))
	{
		return;
	}
	const FChukSpawnEntry& Entry = SpawnEntries[Active.EntryIndex];
	if (Entry.bRespawn)
	{
		ScheduleRespawn(Active.EntryIndex, Active.Point.Get(), CalcRespawnDelay(Entry));
	}
}

float AChukItemSpawner::CalcRespawnDelay(const FChukSpawnEntry& Entry) const
{
	float Delay = Entry.RespawnDelay + FMath::FRandRange(-Entry.RespawnRandomRange, Entry.RespawnRandomRange);

	if (Entry.bFasterWithDifficulty)
	{
		if (const UWorld* World = GetWorld())
		{
			if (const UChukRelicSubsystem* Relics = World->GetSubsystem<UChukRelicSubsystem>())
			{
				Delay *= FMath::Pow(Entry.DifficultyDelayMultiplier, static_cast<float>(Relics->GetDifficultyLevel()));
			}
		}
	}
	return FMath::Max(Delay, 1.f);
}

void AChukItemSpawner::ScheduleRespawn(int32 EntryIndex, AChukItemSpawnPoint* FreedPoint, float Delay)
{
	UWorld* World = GetWorld();
	if (!World || bShuttingDown)
	{
		return;
	}

	FTimerHandle Handle; // 한 번만 실행되는 타이머라 따로 보관하지 않음 (EndPlay 에서 전부 정리)
	const FTimerDelegate Delegate = FTimerDelegate::CreateUObject(
		this, &AChukItemSpawner::TryRespawn, EntryIndex, TWeakObjectPtr<AChukItemSpawnPoint>(FreedPoint));
	World->GetTimerManager().SetTimer(Handle, Delegate, Delay, false);
}

void AChukItemSpawner::TryRespawn(int32 EntryIndex, TWeakObjectPtr<AChukItemSpawnPoint> FreedPoint)
{
	if (bShuttingDown || !SpawnEntries.IsValidIndex(EntryIndex))
	{
		return;
	}

	// 멈춘 동안에는 보관했다가 Resume 때 다시 생성
	if (bRespawnStopped)
	{
		DeferredRespawns.FindOrAdd(EntryIndex)++;
		return;
	}

	// 이미 정해진 개수만큼 있으면 더 만들지 않음 (Count 를 줄인 경우 등)
	int32 Alive = 0;
	for (const TPair<const AActor*, FActiveSpawn>& Pair : ActiveSpawns)
	{
		if (Pair.Value.EntryIndex == EntryIndex)
		{
			++Alive;
		}
	}
	if (Alive >= SpawnEntries[EntryIndex].Count)
	{
		return;
	}

	AChukItemSpawnPoint* Point = PickRespawnPoint(EntryIndex, FreedPoint.Get());
	if (!Point)
	{
		// 조건에 맞는 자리가 없음 (플레이어가 가까이 있거나 다 보이는 곳 등) → 잠시 뒤 다시 시도
		ScheduleRespawn(EntryIndex, FreedPoint.Get(), RetryInterval);
		return;
	}
	SpawnAt(EntryIndex, Point, true);
}

AChukItemSpawnPoint* AChukItemSpawner::PickRespawnPoint(int32 EntryIndex, const AChukItemSpawnPoint* FreedPoint) const
{
	const FChukSpawnEntry& Entry = SpawnEntries[EntryIndex];
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);

	TArray<AChukItemSpawnPoint*> Candidates;
	for (const TWeakObjectPtr<AChukItemSpawnPoint>& WeakPoint : AllPoints)
	{
		AChukItemSpawnPoint* Point = WeakPoint.Get();
		if (!Point || Point == FreedPoint || OccupiedPoints.Contains(WeakPoint))
		{
			continue;
		}
		if (!Point->MatchesZone(Entry.Zone) || !Point->AllowsClass(Entry.PickupClass))
		{
			continue;
		}
		if (Player)
		{
			if (FVector::Dist(Point->GetActorLocation(), Player->GetActorLocation()) < MinDistanceFromPlayer)
			{
				continue;
			}
			if (bAvoidPlayerView && IsVisibleToPlayer(Point->GetActorLocation()))
			{
				continue;
			}
		}
		Candidates.Add(Point);
	}

	return Candidates.Num() > 0 ? Candidates[FMath::RandRange(0, Candidates.Num() - 1)] : nullptr;
}

bool AChukItemSpawner::IsVisibleToPlayer(const FVector& Location) const
{
	const UWorld* World = GetWorld();
	const APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (!PC)
	{
		return false;
	}

	FVector EyeLocation;
	FRotator EyeRotation;
	PC->GetPlayerViewPoint(EyeLocation, EyeRotation);

	const FVector Target = Location + FVector(0.f, 0.f, 30.f); // 바닥에 가려지지 않게 살짝 위

	// 카메라 뒤쪽이면 안 보임
	if (FVector::DotProduct(EyeRotation.Vector(), Target - EyeLocation) <= 0.f)
	{
		return false;
	}

	// 화면 안에 들어오는지
	FVector2D ScreenPos;
	int32 ViewX = 0, ViewY = 0;
	PC->GetViewportSize(ViewX, ViewY);
	if (ViewX <= 0 || ViewY <= 0 || !PC->ProjectWorldLocationToScreen(Target, ScreenPos))
	{
		return false;
	}
	if (ScreenPos.X < 0.f || ScreenPos.X > ViewX || ScreenPos.Y < 0.f || ScreenPos.Y > ViewY)
	{
		return false;
	}

	// 사이에 벽이 있으면 안 보임
	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukSpawnerView), false, PC->GetPawn());
	FHitResult Hit;
	return !World->LineTraceSingleByChannel(Hit, EyeLocation, Target, ECC_Visibility, Params);
}

void AChukItemSpawner::StopRespawning()
{
	bRespawnStopped = true;
}

void AChukItemSpawner::ResumeRespawning()
{
	if (!bRespawnStopped)
	{
		return;
	}
	bRespawnStopped = false;

	for (const TPair<int32, int32>& Pair : DeferredRespawns)
	{
		for (int32 n = 0; n < Pair.Value; ++n)
		{
			ScheduleRespawn(Pair.Key, nullptr, RetryInterval);
		}
	}
	DeferredRespawns.Reset();
}

void AChukItemSpawner::HandleAllRelicsFound()
{
	if (bStopRespawnOnFinalChase)
	{
		StopRespawning();
	}
}

// ===================== 에디터 버튼 =====================

void AChukItemSpawner::CheckSpawnPoints()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AChukItemSpawnPoint*> Points;
	int32 NumIndoor = 0, NumOutdoor = 0, NumAny = 0;
	for (TActorIterator<AChukItemSpawnPoint> It(World); It; ++It)
	{
		Points.Add(*It);
		switch (It->Zone)
		{
		case EChukSpawnZone::Indoor:	++NumIndoor; break;
		case EChukSpawnZone::Outdoor:	++NumOutdoor; break;
		default:						++NumAny; break;
		}
	}

	FString Message = FString::Printf(TEXT("생성 지점 %d개 (실내 %d · 실외 %d · 상관없음 %d)\n"),
		Points.Num(), NumIndoor, NumOutdoor, NumAny);
	if (NumAny > 0)
	{
		Message += TEXT("※ '상관없음' 지점은 실내·실외 아이템 모두 생길 수 있습니다. [레벨 전체 실내/실외 자동 판정]으로 정해 주세요.\n");
	}
	Message += TEXT("\n");

	for (const FChukSpawnEntry& Entry : SpawnEntries)
	{
		if (!Entry.PickupClass)
		{
			Message += TEXT("· (Pickup Class 비어 있음)\n");
			continue;
		}
		int32 Usable = 0;
		for (const AChukItemSpawnPoint* P : Points)
		{
			if (P->MatchesZone(Entry.Zone) && P->AllowsClass(Entry.PickupClass))
			{
				++Usable;
			}
		}

		FString Line = FString::Printf(TEXT("· %s: %s 구역, 동시에 %d개, 쓸 수 있는 지점 %d개"),
			*Entry.PickupClass->GetName(), ChukSpawn::ZoneName(Entry.Zone), Entry.Count, Usable);
		if (Entry.bRespawn)
		{
			Line += FString::Printf(TEXT(", 리스폰 %.0f초 ± %.0f%s"), Entry.RespawnDelay, Entry.RespawnRandomRange,
				Entry.bFasterWithDifficulty ? *FString::Printf(TEXT(" (난이도마다 x%.2f)"), Entry.DifficultyDelayMultiplier) : TEXT(""));
		}
		if (Usable < Entry.Count)
		{
			Line += TEXT("  ← 지점 부족!");
		}
		else if (Entry.bRespawn && Usable < Entry.Count * 3)
		{
			Line += TEXT("  ← 리스폰용으로 지점을 더 두는 걸 추천 (개수의 3배 이상)");
		}
		Message += Line + TEXT("\n");
	}

	ChukSpawn::ShowMessage(Message);
}

void AChukItemSpawner::AutoDetectAllZones()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 NumIndoor = 0, NumOutdoor = 0, NumSkipped = 0;
	for (TActorIterator<AChukItemSpawnPoint> It(World); It; ++It)
	{
		if (It->Zone != EChukSpawnZone::Any)
		{
			++NumSkipped;
			continue;
		}
		It->AutoDetectZone();
		(It->Zone == EChukSpawnZone::Indoor) ? ++NumIndoor : ++NumOutdoor;
	}

	ChukSpawn::ShowMessage(FString::Printf(
		TEXT("자동 판정 완료: 실내 %d개, 실외 %d개\n이미 정해져 있어 건너뛴 지점 %d개\n\n화살표 색(파랑 = 실내, 초록 = 실외)을 보고 틀린 것만 Zone 을 고쳐 주세요."),
		NumIndoor, NumOutdoor, NumSkipped));
}

void AChukItemSpawner::SnapAllPointsToFloor()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	int32 Count = 0;
	for (TActorIterator<AChukItemSpawnPoint> It(World); It; ++It)
	{
		It->SnapToFloor();
		++Count;
	}
	ChukSpawn::ShowMessage(FString::Printf(TEXT("생성 지점 %d개를 바닥에 붙였습니다. (바닥을 못 찾은 지점은 Output Log 에 경고)"), Count));
}
