// 축영(逐影) - 플레이어 상호작용 컴포넌트

#include "ChukInteractComponent.h"

#include "ChukDoorLink.h"
#include "EngineUtils.h"

#include "ChukHideComponent.h"
#include "ChukHideSpot.h"
#include "ChukInteractable.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Components/InputComponent.h"
#include "TimerManager.h"

UChukInteractComponent::UChukInteractComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UChukInteractComponent::BeginPlay()
{
	Super::BeginPlay();
	if (bBindInteractKey)
	{
		BindInteractKey();
	}
}

void UChukInteractComponent::BindInteractKey()
{
	// 플레이어 컨트롤러가 붙을 때까지 잠깐 기다린다
	APawn* Pawn = Cast<APawn>(GetOwner());
	APlayerController* PC = Pawn ? Cast<APlayerController>(Pawn->GetController()) : nullptr;
	if (!PC || !PC->InputComponent)
	{
		if (++BindTries < 100 && GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UChukInteractComponent::BindInteractKey));
		}
		return;
	}
	PC->InputComponent->BindKey(InteractKey, IE_Pressed, this, &UChukInteractComponent::HandleInteractKey);
}

void UChukInteractComponent::HandleInteractKey()
{
	// 컷신 중처럼 캐릭터 입력이 막혀 있으면 무시
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->InputEnabled())
	{
		return;
	}
	TryInteract();
}

AActor* UChukInteractComponent::GetInteractTarget() const
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return nullptr;
	}

	// 카메라(눈) 위치에서 바라보는 방향으로
	FVector EyeLocation;
	FRotator EyeRotation;
	const APawn* Pawn = Cast<APawn>(Owner);
	if (Pawn && Pawn->GetController())
	{
		Pawn->GetController()->GetPlayerViewPoint(EyeLocation, EyeRotation);
	}
	else
	{
		Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);
	}

	// 3인칭 카메라일 수 있으므로 캐릭터 위치에서 카메라까지 거리만큼 더 멀리 쏜다
	const float CameraOffset = FVector::Dist(EyeLocation, Owner->GetActorLocation());
	const FVector End = EyeLocation + EyeRotation.Vector() * (InteractDistance + CameraOffset);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukInteract), false, Owner);
	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(Hit, EyeLocation, End, FQuat::Identity, TraceChannel,
		FCollisionShape::MakeSphere(TraceRadius), Params);
	if (!bHit)
	{
		return nullptr;
	}

	AActor* HitActor = Hit.GetActor();
	// 모형이 상호작용 액터(예: Chuk Swing Panel)에 붙어 있으면 부모를 대상으로
	while (HitActor && !HitActor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass()))
	{
		HitActor = HitActor->GetAttachParentActor();
	}
	if (!HitActor)
	{
		return nullptr;
	}

	// 잠긴 문 (Chuk Zone Blocker 가 태그를 붙임) 은 상호작용하지 않는다
	if (HitActor->ActorHasTag(TEXT("ChukLocked")))
	{
		return nullptr;
	}

	// 캐릭터 기준 거리 다시 확인
	if (FVector::Dist(Owner->GetActorLocation(), Hit.ImpactPoint) > InteractDistance)
	{
		return nullptr;
	}
	return HitActor;
}

bool UChukInteractComponent::TryInteract()
{
	// 키 한 번에 블루프린트(IA_Interact)와 C++ 키 둘 다 불러도 한 번만 실행
	if (UWorld* World = GetWorld())
	{
		const double Now = World->GetRealTimeSeconds();
		if (Now - LastInteractTime < RepeatGuardSeconds)
		{
			return false;
		}
		LastInteractTime = Now;
	}

	// 숨어 있는 중이면 바라보는 곳과 상관없이 은신처에서 나온다
	if (UChukHideComponent* Hide = GetOwner() ? GetOwner()->FindComponentByClass<UChukHideComponent>() : nullptr)
	{
		if (AChukHideSpot* Spot = Hide->GetCurrentHideSpot())
		{
			Hide->ExitHideSpot();
			OnInteracted.Broadcast(Spot);
			return true;
		}
	}

	AActor* Target = GetInteractTarget();
	if (!Target)
	{
		return false;
	}
	IChukInteractable::Execute_Interact(Target, GetOwner());

	// 양쪽 여닫이 문: 같은 Chuk Door Link 상자 안의 문도 같이 열고 닫는다
	for (TActorIterator<AChukDoorLink> It(GetWorld()); It; ++It)
	{
		for (AActor* Linked : It->GetLinkedDoors(Target))
		{
			if (!Linked->ActorHasTag(TEXT("ChukLocked")))
			{
				IChukInteractable::Execute_Interact(Linked, GetOwner());
			}
		}
	}
	OnInteracted.Broadcast(Target);
	return true;
}
