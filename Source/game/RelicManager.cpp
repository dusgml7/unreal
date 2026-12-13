#include "RelicManager.h"

#include "RelicActor.h"
#include "RelicSpotComponent.h"
#include "ChukHideSpot.h"
#include "ChukRelicSubsystem.h"
#include "Components/BillboardComponent.h"
#include "Components/BoxComponent.h"
#include "Components/InputComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

ARelicManager::ARelicManager()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // 디버그 그리기 켰을 때만 Tick

	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

#if WITH_EDITORONLY_DATA
	// 에디터에서 클릭해서 고를 수 있게 아이콘 표시 (게임에서는 안 보임)
	UBillboardComponent* Sprite = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Sprite"));
	if (Sprite)
	{
		Sprite->SetupAttachment(SceneRoot);
	}
#endif

	InteractKey = EKeys::E;

	// 소품 BP 들보다 먼저 E 키를 받도록 높은 우선순위 (입력은 소비하지 않으므로 소품도 그대로 E 를 받음)
	InputPriority = 100;
}

void ARelicManager::BeginPlay()
{
	Super::BeginPlay();

	if (RandomSeed >= 0)
	{
		Stream.Initialize(RandomSeed);
	}
	else
	{
		Stream.GenerateNewSeed();
	}

	// E 키 바인딩
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		EnableInput(PC);
		if (InputComponent)
		{
			FInputKeyBinding& Binding = InputComponent->BindKey(InteractKey, IE_Pressed, this, &ARelicManager::TryInteract);
			Binding.bConsumeInput = false; // 소품 BP 의 E(열기/닫기)도 같이 동작하도록
		}
	}

	// 테스트(한 건물) 모드에서는 정답 표시 공을 그리지 않음
	SetActorTickEnabled(bDebugDrawRelicSpots && PlacementMode == ERelicPlacementMode::Random);

	// 에디터에서 Preview Spawn Offsets 로 찍어 둔 초록/빨강 점이 플레이 화면에 남지 않게 지움
	FlushPersistentDebugLines(GetWorld());

	// 모든 소품의 BeginPlay 가 끝난 다음 프레임에 배정
	GetWorldTimerManager().SetTimerForNextTick(this, &ARelicManager::AssignRelics);
}

void ARelicManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bDebugDrawRelicSpots || PlacementMode != ERelicPlacementMode::Random)
	{
		return;
	}

	for (const TWeakObjectPtr<URelicSpotComponent>& WeakSpot : ActiveSpots)
	{
		const URelicSpotComponent* Spot = WeakSpot.Get();
		if (Spot && Spot->bHasRelic && Spot->GetOwner())
		{
			const FColor Color = Spot->bAssignedAsFinal ? FColor::Red : FColor::Green;
			DrawDebugSphere(GetWorld(), Spot->GetOwner()->GetActorLocation() + FVector(0.f, 0.f, 150.f), 25.f, 12, Color, false, -1.f, 0, 2.f);
		}
	}
}

APawn* ARelicManager::GetPlayerPawn() const
{
	return UGameplayStatics::GetPlayerPawn(this, 0);
}

void ARelicManager::DebugMessage(const FString& Message, const FColor& Color) const
{
	UE_LOG(LogTemp, Log, TEXT("[Relic] %s"), *Message);
	if (bShowDebugMessages && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 6.f, Color, FString::Printf(TEXT("[유물] %s"), *Message));
	}
}

const FRelicCandidateClass* ARelicManager::FindCandidateClass(const UClass* Class) const
{
	if (!Class)
	{
		return nullptr;
	}
	for (const FRelicCandidateClass& Entry : CandidateClasses)
	{
		if (Entry.ActorClass && Class->IsChildOf(Entry.ActorClass))
		{
			return &Entry;
		}
	}
	return nullptr;
}

bool ARelicManager::IsExcluded(const AActor* Actor) const
{
	if (!Actor)
	{
		return true;
	}

	// 팀 은신처 액터(병풍, 장롱, 뒤주 등 Chuk Hide Spot)는 항상 제외
	if (Actor->IsA<AChukHideSpot>())
	{
		return true;
	}

	// 숨는 곳 태그 (액터 또는 컴포넌트 어느 쪽에 달아도 됨)
	if (!HidingSpotTag.IsNone())
	{
		if (Actor->ActorHasTag(HidingSpotTag))
		{
			return true;
		}
		TInlineComponentArray<UActorComponent*> Components(Actor);
		for (const UActorComponent* Comp : Components)
		{
			if (Comp && Comp->ComponentHasTag(HidingSpotTag))
			{
				return true;
			}
		}
	}

	// 제외 BP 종류 (장롱 등)
	for (const TSubclassOf<AActor>& Excluded : ExcludedClasses)
	{
		if (Excluded && Actor->IsA(Excluded))
		{
			return true;
		}
	}

	return false;
}

bool ARelicManager::IsInFinalArea(const FVector& Location) const
{
	return IsInArea(FinalArea, Location);
}

bool ARelicManager::IsInArea(const AActor* Area, const FVector& Location)
{
	if (!IsValid(Area))
	{
		return false;
	}

	// Box 컴포넌트가 있으면 회전까지 고려해서 정확히 검사
	TInlineComponentArray<UBoxComponent*> Boxes(Area);
	for (const UBoxComponent* Box : Boxes)
	{
		if (!Box)
		{
			continue;
		}
		// InverseTransformPosition 은 스케일도 되돌리므로 스케일 적용 전 크기와 비교
		const FVector Local = Box->GetComponentTransform().InverseTransformPosition(Location);
		const FVector Extent = Box->GetUnscaledBoxExtent();
		if (FMath::Abs(Local.X) <= Extent.X && FMath::Abs(Local.Y) <= Extent.Y && FMath::Abs(Local.Z) <= Extent.Z)
		{
			return true;
		}
	}

	// Box 가 없으면 액터 전체 크기(축 정렬 박스)로 검사
	if (Boxes.Num() == 0)
	{
		const FBox Bounds = Area->GetComponentsBoundingBox(true);
		return Bounds.IsValid && Bounds.IsInsideOrOn(Location);
	}

	return false;
}

void ARelicManager::GatherCandidates(TArray<URelicSpotComponent*>& OutFirst, TArray<URelicSpotComponent*>& OutFinal)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor == this || Actor == FinalArea || Actor == TestArea)
		{
			continue;
		}

		URelicSpotComponent* Spot = Actor->FindComponentByClass<URelicSpotComponent>();
		const FRelicCandidateClass* Entry = Spot ? nullptr : FindCandidateClass(Actor->GetClass());

		if (!Spot && !Entry)
		{
			continue; // 후보가 아닌 액터
		}

		if (IsExcluded(Actor))
		{
			continue; // 숨는 곳
		}

		if (!Spot)
		{
			// 후보 BP 인데 컴포넌트가 없으면 지금 붙여 줌
			Spot = NewObject<URelicSpotComponent>(Actor, URelicSpotComponent::StaticClass(), NAME_None, RF_Transient);
			if (USceneComponent* ActorRoot = Actor->GetRootComponent())
			{
				Spot->SetupAttachment(ActorRoot);
				Spot->SetRelativeLocation(Entry->SpawnOffset);
			}
			else
			{
				Spot->SetWorldLocation(Actor->GetActorLocation() + Actor->GetActorRotation().RotateVector(Entry->SpawnOffset));
			}
			Spot->RegisterComponent();
		}

		if (!Spot->bCanHoldRelic)
		{
			continue;
		}

		if (Spot->bIsFinalSpot || IsInFinalArea(Actor->GetActorLocation()))
		{
			OutFinal.Add(Spot);
		}
		else
		{
			OutFirst.Add(Spot);
		}
	}
}

void ARelicManager::AssignRelics()
{
	// 이전 배정 정리
	for (const TWeakObjectPtr<URelicSpotComponent>& WeakSpot : ActiveSpots)
	{
		if (URelicSpotComponent* Spot = WeakSpot.Get())
		{
			Spot->ClearRelic(true);
		}
	}
	ActiveSpots.Reset();
	FinalCandidates.Reset();
	FoundCount = 0;
	FirstAssignedCount = 0;
	bFinalActive = false;
	bFinalFound = false;

	TArray<URelicSpotComponent*> FirstPool;
	TArray<URelicSpotComponent*> FinalPool;
	GatherCandidates(FirstPool, FinalPool);

	if (PlacementMode == ERelicPlacementMode::OneBuilding)
	{
		TArray<URelicSpotComponent*> AllPool = FirstPool;
		AllPool.Append(FinalPool);
		AssignRelicsOneBuilding(AllPool);
		return;
	}

	DebugMessage(FString::Printf(TEXT("후보: 일반 %d곳, 마지막 건물 %d곳"), FirstPool.Num(), FinalPool.Num()));

	if (FirstPool.Num() < FirstRelicCount)
	{
		DebugMessage(FString::Printf(TEXT("일반 후보가 %d곳뿐이라 유물을 %d개만 숨깁니다. CandidateClasses 를 확인하세요."), FirstPool.Num(), FirstPool.Num()), FColor::Orange);
	}
	if (FinalPool.Num() == 0)
	{
		DebugMessage(TEXT("마지막 건물 후보가 0곳입니다. FinalArea 박스가 오른쪽 맨 위 건물 소품을 덮는지 확인하세요."), FColor::Orange);
	}

	// 처음 유물 배정
	ShuffleArray(FirstPool);

	TArray<TSubclassOf<ARelicActor>> RelicClasses = FirstRelicClasses;
	RelicClasses.RemoveAll([](const TSubclassOf<ARelicActor>& C) { return !C.Get(); });
	if (bShuffleFirstRelicClasses)
	{
		ShuffleArray(RelicClasses);
	}

	const int32 NumToAssign = FMath::Min(FirstRelicCount, FirstPool.Num());
	for (int32 i = 0; i < NumToAssign; ++i)
	{
		TSubclassOf<ARelicActor> RelicClass = ARelicActor::StaticClass();
		if (RelicClasses.Num() > 0)
		{
			RelicClass = RelicClasses[i % RelicClasses.Num()];
		}

		URelicSpotComponent* Spot = FirstPool[i];
		Spot->AssignRelic(RelicClass, this, false);
		ActiveSpots.Add(Spot);

		UE_LOG(LogTemp, Log, TEXT("[Relic] %d번 유물 -> %s"), i + 1, *GetNameSafe(Spot->GetOwner()));
#if !UE_BUILD_SHIPPING
		UE_LOG(LogTemp, Log, TEXT("[Relic]    (아웃라이너 이름: %s)"), *Spot->GetOwner()->GetActorNameOrLabel());
#endif
	}
	FirstAssignedCount = NumToAssign;

	for (URelicSpotComponent* Spot : FinalPool)
	{
		FinalCandidates.Add(Spot);
	}

	DebugMessage(FString::Printf(TEXT("유물 %d개를 숨겼습니다."), FirstAssignedCount), FColor::Green);

	// 일반 후보가 하나도 없으면 바로 마지막 유물로
	if (FirstAssignedCount == 0)
	{
		ActivateFinalRelic();
	}
}

void ARelicManager::ActivateFinalRelic()
{
	if (bFinalActive)
	{
		return;
	}
	bFinalActive = true;

	TArray<URelicSpotComponent*> Pool;
	for (const TWeakObjectPtr<URelicSpotComponent>& WeakSpot : FinalCandidates)
	{
		if (URelicSpotComponent* Spot = WeakSpot.Get())
		{
			Pool.Add(Spot);
		}
	}

	if (Pool.Num() == 0)
	{
		DebugMessage(TEXT("마지막 유물을 놓을 곳이 없습니다! (FinalArea 확인)"), FColor::Red);
		return;
	}

	URelicSpotComponent* Spot = Pool[Stream.RandRange(0, Pool.Num() - 1)];
	TSubclassOf<ARelicActor> RelicClass = FinalRelicClass ? FinalRelicClass : TSubclassOf<ARelicActor>(ARelicActor::StaticClass());
	Spot->AssignRelic(RelicClass, this, true);
	ActiveSpots.Add(Spot);

	UE_LOG(LogTemp, Log, TEXT("[Relic] 마지막 유물 -> %s"), *GetNameSafe(Spot->GetOwner()));
	DebugMessage(TEXT("마지막 유물이 오른쪽 맨 위 건물 어딘가에 나타났습니다."), FColor::Cyan);

	OnFinalRelicReady.Broadcast();
}

void ARelicManager::TryInteract()
{
	APawn* Pawn = GetPlayerPawn();
	APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
	UWorld* World = GetWorld();
	if (!Pawn || !PC || !World)
	{
		return;
	}

	// 플레이어가 바라보는 방향 (1인칭 카메라 기준)
	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);
	const FVector ViewDir = ViewRotation.Vector();

	// 1) 화면 가운데로 선을 쏴서 맞은 소품
	AActor* LookedActor = nullptr;
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(RelicLookTrace), false, Pawn);
		if (World->LineTraceSingleByChannel(Hit, ViewLocation, ViewLocation + ViewDir * LookTraceDistance, ECC_Visibility, Params))
		{
			LookedActor = Hit.GetActor();
		}
	}

	// 유물이 없는 다른 소품을 정면으로 보고 있으면 아무것도 줍지 않음 (옆 소품 유물이 딸려 오지 않게)
	if (LookedActor)
	{
		const URelicSpotComponent* LookedSpot = LookedActor->FindComponentByClass<URelicSpotComponent>();
		if (!LookedSpot && LookedActor->GetAttachParentActor())
		{
			LookedSpot = LookedActor->GetAttachParentActor()->FindComponentByClass<URelicSpotComponent>();
		}
		if (LookedSpot && !LookedSpot->bHasRelic)
		{
			return;
		}
	}

	// 2) 선이 소품에 안 맞았을 때(문 틈, 얇은 소품 등)를 위해, 바라보는 각도가 가장 작은 소품
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(LookMaxAngle));
	URelicSpotComponent* BestSpot = nullptr;
	float BestDot = MinDot;

	for (const TWeakObjectPtr<URelicSpotComponent>& WeakSpot : ActiveSpots)
	{
		URelicSpotComponent* Spot = WeakSpot.Get();
		AActor* SpotOwner = Spot ? Spot->GetOwner() : nullptr;
		if (!Spot || !Spot->bHasRelic || !SpotOwner)
		{
			continue;
		}
		if (!Spot->IsPlayerInRange(Pawn))
		{
			continue;
		}

		// 정면으로 보고 있는 소품이면 바로 이것
		if (LookedActor && (LookedActor == SpotOwner || LookedActor->IsAttachedTo(SpotOwner) || SpotOwner->IsAttachedTo(LookedActor)))
		{
			BestSpot = Spot;
			break;
		}

		// 소품 가운데와 유물 위치 중 더 정면에 가까운 쪽으로 판단
		const FVector Center = SpotOwner->GetComponentsBoundingBox(false).GetCenter();
		const float DotCenter = FVector::DotProduct(ViewDir, (Center - ViewLocation).GetSafeNormal());
		const float DotSpot = FVector::DotProduct(ViewDir, (Spot->GetRelicSpawnLocation() - ViewLocation).GetSafeNormal());
		const float Dot = FMath::Max(DotCenter, DotSpot);
		if (Dot >= BestDot)
		{
			BestDot = Dot;
			BestSpot = Spot;
		}
	}

	if (BestSpot)
	{
		BestSpot->OnInteracted();
	}
}

void ARelicManager::CollectRelic(URelicSpotComponent* Spot)
{
	if (!Spot || !Spot->bHasRelic || !IsValid(Spot->SpawnedRelic))
	{
		return;
	}

	ARelicActor* Relic = Spot->SpawnedRelic;
	const bool bWasFinal = Spot->bAssignedAsFinal;

	ActiveSpots.RemoveAll([Spot](const TWeakObjectPtr<URelicSpotComponent>& W) { return !W.IsValid() || W.Get() == Spot; });
	Spot->ClearRelic(false); // 유물은 아래에서 직접 처리

	++FoundCount;

	DebugMessage(FString::Printf(TEXT("%s 획득! (%d / %d)"), *Relic->RelicName.ToString(), FoundCount, GetTotalCount()), FColor::Green);

	// UI 가 유물 정보를 읽을 수 있게 지우기 전에 알림
	OnRelicFound.Broadcast(FoundCount, GetTotalCount(), Relic);

	// 팀 유품 시스템에 알림 → 난이도 상승, 숨기 횟수 초기화, 4개 다 찾으면 최종 추격전
	if (Relic->bReportToChukRelicSubsystem)
	{
		if (UChukRelicSubsystem* ChukRelics = GetWorld() ? GetWorld()->GetSubsystem<UChukRelicSubsystem>() : nullptr)
		{
			if (!ChukRelics->FindRelic(Relic->RelicType))
			{
				DebugMessage(FString::Printf(TEXT("%s 의 Relic Type 이 이미 찾은 유품과 겹칩니다. 유물 BP 4개의 Relic Type 을 서로 다르게 지정하세요."), *GetNameSafe(Relic->GetClass())), FColor::Red);
			}
		}
	}

	Relic->HandleCollected(GetPlayerPawn());

	if (bWasFinal)
	{
		bFinalFound = true;
	}

	// 테스트 모드에서는 마지막 유물을 먼저 주울 수도 있으니 개수로 판단
	if (bFinalFound && FoundCount >= GetTotalCount())
	{
		DebugMessage(TEXT("모든 유물을 찾았습니다!"), FColor::Cyan);
		OnAllRelicsFound.Broadcast();
	}
	else if (!bFinalActive && FoundCount >= FirstAssignedCount)
	{
		ActivateFinalRelic();
	}
}

void ARelicManager::AssignRelicsOneBuilding(TArray<URelicSpotComponent*>& Pool)
{
	if (!IsValid(TestArea))
	{
		DebugMessage(TEXT("[테스트 모드] 테스트 건물 박스가 비어 있습니다! RelicManager 의 '테스트 건물 박스'에 Trigger Box 를 지정하세요."), FColor::Red);
		return;
	}

	// 테스트 박스 안의 후보만 남김
	Pool.RemoveAll([this](const URelicSpotComponent* Spot)
	{
		return !Spot || !Spot->GetOwner() || !IsInArea(TestArea, Spot->GetOwner()->GetActorLocation());
	});
	ShuffleArray(Pool);

	// 처음 유물들 + 마지막 유물을 한 번에 전부 배정
	TArray<TSubclassOf<ARelicActor>> RelicClasses = FirstRelicClasses;
	RelicClasses.RemoveAll([](const TSubclassOf<ARelicActor>& C) { return !C.Get(); });
	while (RelicClasses.Num() < FirstRelicCount)
	{
		RelicClasses.Add(ARelicActor::StaticClass());
	}
	RelicClasses.SetNum(FirstRelicCount);
	const int32 TotalWanted = RelicClasses.Num() + 1; // + 마지막 유물

	DebugMessage(FString::Printf(TEXT("[테스트 모드] 테스트 건물 안 후보 %d곳에 유물 %d개를 몰아넣습니다."), Pool.Num(), TotalWanted), FColor::Cyan);

	if (Pool.Num() == 0)
	{
		DebugMessage(TEXT("[테스트 모드] 테스트 건물 박스 안에 후보 소품이 하나도 없습니다. 박스가 서랍장·선반 같은 소품을 덮는지 확인하세요."), FColor::Red);
		return;
	}
	if (Pool.Num() < TotalWanted)
	{
		DebugMessage(FString::Printf(TEXT("[테스트 모드] 후보가 %d곳뿐이라 유물을 %d개만 놓습니다. 박스를 더 크게 하거나 소품을 더 넣으세요."), Pool.Num(), Pool.Num()), FColor::Orange);
	}

	int32 PoolIndex = 0;

	// 마지막 유물(비녀)은 꼭 들어가도록 먼저
	{
		URelicSpotComponent* Spot = Pool[PoolIndex++];
		TSubclassOf<ARelicActor> FinalClass = FinalRelicClass ? FinalRelicClass : TSubclassOf<ARelicActor>(ARelicActor::StaticClass());
		Spot->AssignRelic(FinalClass, this, true);
		ActiveSpots.Add(Spot);
		bFinalActive = true;
		UE_LOG(LogTemp, Log, TEXT("[Relic] [테스트] 마지막 유물 -> %s"), *Spot->GetOwner()->GetActorNameOrLabel());
	}

	for (int32 i = 0; i < RelicClasses.Num() && PoolIndex < Pool.Num(); ++i)
	{
		URelicSpotComponent* Spot = Pool[PoolIndex++];
		Spot->AssignRelic(RelicClasses[i], this, false);
		ActiveSpots.Add(Spot);
		++FirstAssignedCount;
		UE_LOG(LogTemp, Log, TEXT("[Relic] [테스트] %d번 유물 -> %s"), i + 1, *Spot->GetOwner()->GetActorNameOrLabel());
	}

	if (bTestRevealImmediately)
	{
		for (const TWeakObjectPtr<URelicSpotComponent>& WeakSpot : ActiveSpots)
		{
			if (URelicSpotComponent* Spot = WeakSpot.Get())
			{
				Spot->RevealRelicNow();
			}
		}
	}

	DebugMessage(FString::Printf(TEXT("[테스트 모드] 유물 %d개를 한 건물에 놓았습니다."), FirstAssignedCount + 1), FColor::Green);
}

void ARelicManager::PreviewSpawnOffsets()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	FlushPersistentDebugLines(World);

	int32 NumFirst = 0;
	int32 NumFinal = 0;
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		AActor* Actor = *It;
		if (!IsValid(Actor) || Actor == this || Actor == FinalArea)
		{
			continue;
		}

		const URelicSpotComponent* Spot = Actor->FindComponentByClass<URelicSpotComponent>();
		const FRelicCandidateClass* Entry = Spot ? nullptr : FindCandidateClass(Actor->GetClass());
		if (!Spot && !Entry)
		{
			continue;
		}
		if (IsExcluded(Actor) || (Spot && !Spot->bCanHoldRelic))
		{
			continue;
		}

		const FVector Base = Actor->GetActorLocation();
		const FVector Point = Spot ? Spot->GetRelicSpawnLocation() : Base + Actor->GetActorRotation().RotateVector(Entry->SpawnOffset);
		const bool bFinal = (Spot && Spot->bIsFinalSpot) || IsInFinalArea(Base);
		const FColor Color = bFinal ? FColor::Red : FColor::Green;

		DrawDebugLine(World, Base, Point, Color, true, -1.f, 0, 1.f);
		DrawDebugSphere(World, Point, 8.f, 12, Color, true, -1.f, 0, 1.5f);
		bFinal ? ++NumFinal : ++NumFirst;
	}

	UE_LOG(LogTemp, Log, TEXT("[Relic] 위치 미리보기: 일반 %d곳, 마지막 건물 %d곳"), NumFirst, NumFinal);
}

void ARelicManager::ClearSpawnPreview()
{
	if (UWorld* World = GetWorld())
	{
		FlushPersistentDebugLines(World);
	}
}
