#include "ChukDoor.h"
#include "ChukRoomGraphSubsystem.h"
#include "ChukRoomVolume.h"
#include "Components/BoxComponent.h"

AChukDoor::AChukDoor()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(20.f, 100.f, 120.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(255, 200, 0);
	SetActorHiddenInGame(true);
}

void AChukDoor::SetLocked(bool bNewLocked)
{
	if (bLocked == bNewLocked) return;
	bLocked = bNewLocked;
	if (UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this)) Graph->NotifyDoorChanged(this);
}

float AChukDoor::GetWeight() const
{
	return IsValidLink() ? FVector::Dist(RoomA->GetRoomCenter(), RoomB->GetRoomCenter()) : 0.f;
}

bool AChukDoor::IsValidLink() const
{
	return RoomA && RoomB && RoomA != RoomB;
}

void AChukDoor::BeginPlay()
{
	Super::BeginPlay();
	if (UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this)) Graph->MarkDirty();
}
