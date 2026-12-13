#include "ChukNavBlockArea.h"

#include "Components/BoxComponent.h"
#include "NavAreas/NavArea_Null.h"

AChukNavBlockArea::AChukNavBlockArea()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	Box->InitBoxExtent(FVector(500.f, 500.f, 100.f));
	Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Box->SetCanEverAffectNavigation(true);
	Box->bDynamicObstacle = true;
	Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Box->ShapeColor = FColor::Red;
	RootComponent = Box;
}
