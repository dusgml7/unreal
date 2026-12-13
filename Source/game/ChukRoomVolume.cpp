#include "ChukRoomVolume.h"
#include "ChukRoomGraphSubsystem.h"
#include "Components/BoxComponent.h"

AChukRoomVolume::AChukRoomVolume()
{
	PrimaryActorTick.bCanEverTick = false;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(400.f, 400.f, 200.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetGenerateOverlapEvents(false);
	Box->SetCanEverAffectNavigation(false);
	Box->ShapeColor = FColor(80, 200, 255);
	SetActorHiddenInGame(true);
}

bool AChukRoomVolume::ContainsLocation(const FVector& Location) const
{
	const FVector Local = Box->GetComponentTransform().InverseTransformPositionNoScale(Location);
	const FVector Ext = Box->GetScaledBoxExtent();
	return FMath::Abs(Local.X) <= Ext.X && FMath::Abs(Local.Y) <= Ext.Y && FMath::Abs(Local.Z) <= Ext.Z;
}

FVector AChukRoomVolume::GetRoomCenter() const
{
	return Box->GetComponentLocation();
}

float AChukRoomVolume::GetVolumeSize() const
{
	const FVector Ext = Box->GetScaledBoxExtent();
	return Ext.X * Ext.Y * Ext.Z;
}

void AChukRoomVolume::BeginPlay()
{
	Super::BeginPlay();
	if (UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this)) Graph->MarkDirty();
}
