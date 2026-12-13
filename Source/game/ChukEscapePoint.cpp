#include "ChukEscapePoint.h"
#include "ChukRoomGraphSubsystem.h"
#include "Components/ArrowComponent.h"

AChukEscapePoint::AChukEscapePoint()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
#if WITH_EDITORONLY_DATA
	UArrowComponent* Arrow = CreateEditorOnlyDefaultSubobject<UArrowComponent>(TEXT("Arrow"));
	if (Arrow)
	{
		Arrow->SetupAttachment(Root);
		Arrow->ArrowColor = FColor(0, 255, 120);
		Arrow->ArrowSize = 2.f;
	}
#endif
}

void AChukEscapePoint::BeginPlay()
{
	Super::BeginPlay();
	if (UChukRoomGraphSubsystem* Graph = UChukRoomGraphSubsystem::Get(this)) Graph->MarkDirty();
}
