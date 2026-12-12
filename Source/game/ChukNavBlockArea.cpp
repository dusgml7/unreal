// 축영(逐影) - 자매가 길찾기로 들어가지 않는 구역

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
	// 충돌 없이 길찾기 지도에서만 이 구역을 "못 가는 곳" 으로 만든다
	Box->bDynamicObstacle = true;
	Box->SetAreaClassOverride(UNavArea_Null::StaticClass());
	Box->ShapeColor = FColor::Red;
	RootComponent = Box;
}
