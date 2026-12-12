// 축영(逐影) - 최종 추격전이 시작되면 열리는 문

#include "ChukFinalChaseGate.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Navigation/NavLinkProxy.h"
#include "NavigationSystem.h"

AChukFinalChaseGate::AChukFinalChaseGate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	OpenDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("OpenDirection"));
	OpenDirection->ArrowSize = 3.f;
	OpenDirection->ArrowColor = FColor::Cyan;
	RootComponent = OpenDirection;

	ThresholdFill = CreateDefaultSubobject<UBoxComponent>(TEXT("ThresholdFill"));
	ThresholdFill->SetupAttachment(OpenDirection);
	// 화살표(앞) 방향으로 문 안쪽~바깥쪽을 덮고, 윗면이 문 액터 높이와 같게
	ThresholdFill->InitBoxExtent(FVector(300.f, 120.f, 30.f));
	ThresholdFill->SetRelativeLocation(FVector(0.f, 0.f, -30.f));
	ThresholdFill->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThresholdFill->SetCanEverAffectNavigation(false);
	ThresholdFill->ShapeColor = FColor::Red;
}

void AChukFinalChaseGate::BeginPlay()
{
	Super::BeginPlay();

	if (bOpenOnFinalChase)
	{
		if (AChukGameDirector* Director = AChukGameDirector::Find(this))
		{
			Director->OnPhaseChanged.AddDynamic(this, &AChukFinalChaseGate::HandlePhaseChanged);
			if (Director->GetPhase() == EChukGamePhase::FinalChase)
			{
				OpenForFinalChase();
			}
		}
	}
}

void AChukFinalChaseGate::HandlePhaseChanged(EChukGamePhase NewPhase)
{
	if (NewPhase == EChukGamePhase::FinalChase)
	{
		OpenForFinalChase();
	}
}

void AChukFinalChaseGate::OpenForFinalChase()
{
	if (RandomGroup.IsNone())
	{
		OpenGate();
		return;
	}
	if (bGroupResolved)
	{
		return; // 같은 그룹의 다른 문이 이미 골랐음
	}

	TArray<AChukFinalChaseGate*> Group;
	for (TActorIterator<AChukFinalChaseGate> It(GetWorld()); It; ++It)
	{
		if (It->RandomGroup == RandomGroup && It->bOpenOnFinalChase)
		{
			Group.Add(*It);
		}
	}
	for (AChukFinalChaseGate* Gate : Group)
	{
		Gate->bGroupResolved = true;
	}
	if (Group.Num() > 0)
	{
		AChukFinalChaseGate* Chosen = Group[FMath::RandRange(0, Group.Num() - 1)];
		UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] %s 그룹 %d 개 중 %s 를 엶"), *RandomGroup.ToString(), Group.Num(), *Chosen->GetActorNameOrLabel());
		Chosen->OpenGate();
	}
}

bool AChukFinalChaseGate::IsDoorLeaf(const AActor* Actor) const
{
	FString Names = Actor->GetName();
#if WITH_EDITOR
	Names += TEXT(" ") + Actor->GetActorLabel();
#endif
	if (const AStaticMeshActor* SMA = Cast<AStaticMeshActor>(Actor))
	{
		if (const UStaticMeshComponent* Comp = SMA->GetStaticMeshComponent())
		{
			Names += TEXT(" ") + GetNameSafe(Comp->GetStaticMesh());
		}
	}
	for (const FString& Exclude : ExcludeKeywords)
	{
		if (!Exclude.IsEmpty() && Names.Contains(Exclude))
		{
			return false;
		}
	}
	for (const FString& Keyword : DoorKeywords)
	{
		if (!Keyword.IsEmpty() && Names.Contains(Keyword))
		{
			return true;
		}
	}
	return false;
}

void AChukFinalChaseGate::OpenGate()
{
	if (bOpened)
	{
		return;
	}
	bOpened = true;

	const FVector Center = GetActorLocation();
	const FVector Dir = GetActorForwardVector().GetSafeNormal2D();

	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		if (!Actor || FVector::Dist2D(Actor->GetActorLocation(), Center) > SearchRadius || !IsDoorLeaf(Actor))
		{
			continue;
		}
		UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
		if (!Comp)
		{
			continue;
		}
		// 고정(Static) 모델은 게임 중 돌릴 수 없어서 움직일 수 있게 바꾼다
		Comp->SetMobility(EComponentMobility::Movable);
		if (bOpenLeavesIgnorePawns)
		{
			Comp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		}

		// 문짝 가운데가 "열려 나갈 방향" 으로 가도록 돌리는 방향(+/-)을 고른다
		const FVector Pivot = Actor->GetActorLocation();
		const FVector ToCenter = (Actor->GetComponentsBoundingBox().GetCenter() - Pivot).GetSafeNormal2D();
		const float PlusDot = FVector::DotProduct(ToCenter.RotateAngleAxis(OpenAngle, FVector::UpVector), Dir);
		const float MinusDot = FVector::DotProduct(ToCenter.RotateAngleAxis(-OpenAngle, FVector::UpVector), Dir);

		FLeaf Leaf;
		Leaf.Actor = Actor;
		Leaf.Start = Actor->GetActorRotation();
		Leaf.Sign = PlusDot >= MinusDot ? 1.f : -1.f;
		Leaves.Add(Leaf);

		UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 문짝 열기: %s"), *Actor->GetActorNameOrLabel());
	}

	if (Leaves.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukFinalChaseGate] %s 근처(%.0fcm)에 열 문짝이 없습니다. 위치·Search Radius 를 확인하세요."),
			*GetActorNameOrLabel(), SearchRadius);
	}

	// 문턱 메우기: 충돌을 켜고 길찾기 지도에 반영
	if (ThresholdFill && ThresholdFill->GetUnscaledBoxExtent().GetMin() > 0.f)
	{
		ThresholdFill->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		ThresholdFill->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ThresholdFill->SetCanEverAffectNavigation(true);
		UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 문턱 메우기 바닥 켬"));
	}

	// 자매 길찾기: 문 안쪽 ↔ 바깥쪽을 잇는 연결
	if (NavLinkHalfLength > 0.f)
	{
		const FTransform SpawnTM(GetActorRotation(), Center);
		if (ANavLinkProxy* Link = GetWorld()->SpawnActorDeferred<ANavLinkProxy>(ANavLinkProxy::StaticClass(), SpawnTM, this))
		{
			Link->PointLinks.Reset();
			FNavigationLink NavLink(FVector(-NavLinkHalfLength, 0.f, 0.f), FVector(NavLinkHalfLength, 0.f, 0.f));
			NavLink.Direction = ENavLinkDirection::BothWays;
			Link->PointLinks.Add(NavLink);
			Link->FinishSpawning(SpawnTM);
			// 생성 직후엔 연결 정보가 비어 있는 상태로 등록되므로, 채운 뒤 길찾기 시스템에 다시 알려 줌
			UNavigationSystemV1::UpdateActorInNavOctree(*Link);
			UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 자매 길찾기 연결 추가 (%.0fcm)"), NavLinkHalfLength * 2.f);
		}
	}

	if (OpenSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, OpenSound, Center);
	}
	OnGateOpened();

	OpenAlpha = 0.f;
	SetActorTickEnabled(true);
}

void AChukFinalChaseGate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	OpenAlpha = OpenSeconds > 0.f ? FMath::Min(1.f, OpenAlpha + DeltaSeconds / OpenSeconds) : 1.f;
	const float Eased = FMath::InterpEaseOut(0.f, 1.f, OpenAlpha, 2.f);
	for (const FLeaf& Leaf : Leaves)
	{
		if (AActor* Actor = Leaf.Actor.Get())
		{
			FRotator Rot = Leaf.Start;
			Rot.Yaw += Leaf.Sign * OpenAngle * Eased;
			Actor->SetActorRotation(Rot);
		}
	}
	if (OpenAlpha >= 1.f)
	{
		SetActorTickEnabled(false);
	}
}
