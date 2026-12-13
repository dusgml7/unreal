#include "ChukDoorLink.h"

#include "ChukInteractable.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "EngineUtils.h"

AChukDoorLink::AChukDoorLink()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(150.f, 60.f, 150.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(255, 230, 0);
	Box->SetHiddenInGame(true);
}

FVector AChukDoorLink::GetDoorCenter(const AActor* Door)
{
	if (const UStaticMeshComponent* Mesh = Door->FindComponentByClass<UStaticMeshComponent>()) return Mesh->Bounds.Origin;
	FVector Origin, Extent;
	Door->GetActorBounds(true, Origin, Extent);
	return Origin;
}

bool AChukDoorLink::IsLinkableDoor(const AActor* Actor) const
{
	if (!Actor || Actor == this || !Actor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass())) return false;
	return DoorClassKeyword.IsEmpty() || Actor->GetClass()->GetName().Contains(DoorClassKeyword);
}

bool AChukDoorLink::ContainsDoor(const AActor* Door) const
{
	if (!Door) return false;
	const FVector Local = Box->GetComponentTransform().InverseTransformPosition(GetDoorCenter(Door));
	const FVector Ext = Box->GetUnscaledBoxExtent();
	return FMath::Abs(Local.X) <= Ext.X && FMath::Abs(Local.Y) <= Ext.Y && FMath::Abs(Local.Z) <= Ext.Z;
}

TArray<AActor*> AChukDoorLink::GetLinkedDoors(AActor* Door) const
{
	TArray<AActor*> Result;
	if (!ContainsDoor(Door) || !GetWorld()) return Result;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Other = *It;
		if (Other != Door && IsLinkableDoor(Other) && ContainsDoor(Other)) Result.Add(Other);
	}
	return Result;
}

void AChukDoorLink::BeginPlay()
{
	Super::BeginPlay();
	if (bSplitOpen) SplitDoors();
}

void AChukDoorLink::SplitDoors()
{
	const FTransform BoxXform = Box->GetComponentTransform();
	const FVector Axis = BoxXform.GetUnitAxis(EAxis::X);

	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		AActor* Door = *It;
		if (!IsLinkableDoor(Door) || !ContainsDoor(Door)) continue;
		const float CenterX = BoxXform.InverseTransformPosition(GetDoorCenter(Door)).X;
		const float HingeX = BoxXform.InverseTransformPosition(Door->GetActorLocation()).X;
		const bool bHingeOutside = (CenterX >= 0.f) ? (HingeX > CenterX) : (HingeX < CenterX);
		if (bHingeOutside) continue;
		const float Shift = 2.f * (CenterX - HingeX);
		if (USceneComponent* Root = Door->GetRootComponent()) Root->SetMobility(EComponentMobility::Movable);
		FVector Scale = Door->GetActorScale3D();
		Scale.X *= -1.f;
		Door->SetActorScale3D(Scale);
		Door->SetActorLocation(Door->GetActorLocation() + Axis * Shift, false, nullptr, ETeleportType::TeleportPhysics);
	}
}
