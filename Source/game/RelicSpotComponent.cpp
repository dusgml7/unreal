#include "RelicSpotComponent.h"

#include "RelicActor.h"
#include "RelicManager.h"
#include "Components/ShapeComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

URelicSpotComponent::URelicSpotComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetMobility(EComponentMobility::Movable);
#if WITH_EDITORONLY_DATA
	// 에디터 뷰포트에 아이콘을 보여 줘서 클릭·이동하기 쉽게
	bVisualizeComponent = true;
#endif
}

FVector URelicSpotComponent::GetRelicSpawnLocation() const
{
	return GetComponentLocation() + GetComponentRotation().RotateVector(SpawnOffset);
}

bool URelicSpotComponent::IsPlayerInRange(const AActor* Player) const
{
	const AActor* Owner = GetOwner();
	if (!Player || !Owner)
	{
		return false;
	}

	// 1) 소품의 트리거 박스(KT 소품의 "Trigger Box R" 등) 안에 플레이어가 있으면 OK
	TInlineComponentArray<UShapeComponent*> Shapes(Owner);
	for (const UShapeComponent* Shape : Shapes)
	{
		if (Shape && Shape->GetGenerateOverlapEvents() && Shape->IsOverlappingActor(Player))
		{
			return true;
		}
	}

	// 2) 트리거가 없거나 겹치지 않으면 거리로 판단
	return FVector::Dist(Owner->GetActorLocation(), Player->GetActorLocation()) <= InteractRange;
}

void URelicSpotComponent::AssignRelic(TSubclassOf<ARelicActor> InRelicClass, ARelicManager* InManager, bool bFinal)
{
	ClearRelic(true);

	RelicClass = InRelicClass;
	Manager = InManager;
	bAssignedAsFinal = bFinal;
	bHasRelic = true;
}

void URelicSpotComponent::ClearRelic(bool bDestroySpawnedRelic)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealTimerHandle);
	}

	if (bDestroySpawnedRelic && IsValid(SpawnedRelic))
	{
		SpawnedRelic->Destroy();
	}

	SpawnedRelic = nullptr;
	RelicClass = nullptr;
	bHasRelic = false;
	bAssignedAsFinal = false;
	bRevealPending = false;
}

void URelicSpotComponent::OnInteracted()
{
	if (!bHasRelic)
	{
		return;
	}

	// 이미 나타나 있으면 → 줍기
	if (IsValid(SpawnedRelic))
	{
		if (ARelicManager* M = Manager.Get())
		{
			M->CollectRelic(this);
		}
		return;
	}

	// 아직 안 나타났으면 → 서랍 열리는 시간 뒤에 등장
	if (bRevealPending)
	{
		return;
	}

	bRevealPending = true;
	UWorld* World = GetWorld();
	if (World && RevealDelay > 0.f)
	{
		World->GetTimerManager().SetTimer(RevealTimerHandle, this, &URelicSpotComponent::RevealRelic, RevealDelay, false);
	}
	else
	{
		RevealRelic();
	}
}

void URelicSpotComponent::RevealRelic()
{
	bRevealPending = false;

	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!bHasRelic || IsValid(SpawnedRelic) || !Owner || !World)
	{
		return;
	}

	const FVector SpawnLocation = GetRelicSpawnLocation();
	const FRotator SpawnRotation(0.f, GetComponentRotation().Yaw, 0.f);

	FActorSpawnParameters Params;
	Params.Owner = Owner;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	UClass* ClassToSpawn = RelicClass ? RelicClass.Get() : ARelicActor::StaticClass();
	ARelicActor* Relic = World->SpawnActor<ARelicActor>(ClassToSpawn, SpawnLocation, SpawnRotation, Params);
	if (!Relic)
	{
		return;
	}

	SpawnedRelic = Relic;
	Relic->OwningSpot = this;
	Relic->HandleRevealed();
}

void URelicSpotComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RevealTimerHandle);
	}
	Super::EndPlay(EndPlayReason);
}
