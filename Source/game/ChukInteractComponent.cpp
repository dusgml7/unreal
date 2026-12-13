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
	if (bBindInteractKey) BindInteractKey();
}

void UChukInteractComponent::BindInteractKey()
{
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
	APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->InputEnabled()) return;
	TryInteract();
}

AActor* UChukInteractComponent::GetInteractTarget() const
{
	AActor* Owner = GetOwner();
	UWorld* World = GetWorld();
	if (!Owner || !World) return nullptr;

	FVector EyeLocation;
	FRotator EyeRotation;
	const APawn* Pawn = Cast<APawn>(Owner);
	if (Pawn && Pawn->GetController()) Pawn->GetController()->GetPlayerViewPoint(EyeLocation, EyeRotation);
	else Owner->GetActorEyesViewPoint(EyeLocation, EyeRotation);

	const float CameraOffset = FVector::Dist(EyeLocation, Owner->GetActorLocation());
	const FVector End = EyeLocation + EyeRotation.Vector() * (InteractDistance + CameraOffset);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ChukInteract), false, Owner);
	FHitResult Hit;
	const bool bHit = World->SweepSingleByChannel(Hit, EyeLocation, End, FQuat::Identity, TraceChannel,
		FCollisionShape::MakeSphere(TraceRadius), Params);
	if (!bHit) return nullptr;

	AActor* HitActor = Hit.GetActor();
	while (HitActor && !HitActor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass())) HitActor = HitActor->GetAttachParentActor();
	if (!HitActor) return nullptr;

	if (HitActor->ActorHasTag(TEXT("ChukLocked"))) return nullptr;

	if (FVector::Dist(Owner->GetActorLocation(), Hit.ImpactPoint) > InteractDistance) return nullptr;
	return HitActor;
}

bool UChukInteractComponent::TryInteract()
{
	if (UWorld* World = GetWorld())
	{
		const double Now = World->GetRealTimeSeconds();
		if (Now - LastInteractTime < RepeatGuardSeconds) return false;
		LastInteractTime = Now;
	}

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
	if (!Target) return false;
	IChukInteractable::Execute_Interact(Target, GetOwner());

	for (TActorIterator<AChukDoorLink> It(GetWorld()); It; ++It)
	{
		for (AActor* Linked : It->GetLinkedDoors(Target))
		{
			if (!Linked->ActorHasTag(TEXT("ChukLocked"))) IChukInteractable::Execute_Interact(Linked, GetOwner());
		}
	}
	OnInteracted.Broadcast(Target);
	return true;
}
