#include "RelicActor.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

ARelicActor::ARelicActor()
{
	PrimaryActorTick.bCanEverTick = true;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	RootComponent = SceneRoot;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(SceneRoot);
	// 서랍/플레이어와 부딪히지 않게 충돌 끔
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);

	// 테스트용 임시 모양 (BP 에서 진짜 유물 메시로 교체)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaceholderMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (PlaceholderMesh.Succeeded())
	{
		Mesh->SetStaticMesh(PlaceholderMesh.Object);
		Mesh->SetRelativeScale3D(FVector(0.15f));
	}

	RelicName = FText::FromString(TEXT("유물"));
}

void ARelicActor::BeginPlay()
{
	Super::BeginPlay();
	BaseLocation = GetActorLocation();
}

void ARelicActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	RunningTime += DeltaSeconds;

	FVector NewLocation = BaseLocation;
	NewLocation.Z += FMath::Sin(RunningTime * BobSpeed) * BobHeight;

	FRotator NewRotation = GetActorRotation();
	NewRotation.Yaw += RotateSpeed * DeltaSeconds;

	SetActorLocationAndRotation(NewLocation, NewRotation);
}

void ARelicActor::HandleRevealed()
{
	if (AppearSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, AppearSound, GetActorLocation());
	}
	OnRevealed();
}

void ARelicActor::HandleCollected(APawn* Collector)
{
	if (PickupSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, PickupSound, GetActorLocation());
	}
	OnPickedUp(Collector);
	OwningSpot = nullptr;
	Destroy();
}
