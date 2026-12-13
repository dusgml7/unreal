#include "ChukFinalChaseGate.h"

#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "EngineUtils.h"
#include "ChukInteractable.h"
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
			if (Director->GetPhase() == EChukGamePhase::FinalChase) OpenForFinalChase();
		}
	}
}

void AChukFinalChaseGate::HandlePhaseChanged(EChukGamePhase NewPhase)
{
	if (NewPhase == EChukGamePhase::FinalChase) OpenForFinalChase();
}

void AChukFinalChaseGate::OpenForFinalChase()
{
	if (RandomGroup.IsNone())
	{
		OpenGate();
		return;
	}
	if (bGroupResolved) return;

	TArray<AChukFinalChaseGate*> Group;
	for (TActorIterator<AChukFinalChaseGate> It(GetWorld()); It; ++It)
	{
		if (It->RandomGroup == RandomGroup && It->bOpenOnFinalChase) Group.Add(*It);
	}
	for (AChukFinalChaseGate* Gate : Group) Gate->bGroupResolved = true;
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
		if (const UStaticMeshComponent* Comp = SMA->GetStaticMeshComponent()) Names += TEXT(" ") + GetNameSafe(Comp->GetStaticMesh());
	}
	for (const FString& Exclude : ExcludeKeywords)
	{
		if (!Exclude.IsEmpty() && Names.Contains(Exclude)) return false;
	}
	for (const FString& Keyword : DoorKeywords)
	{
		if (!Keyword.IsEmpty() && Names.Contains(Keyword)) return true;
	}
	return false;
}

void AChukFinalChaseGate::OpenGate()
{
	if (bOpened) return;
	bOpened = true;

	const FVector Center = GetActorLocation();
	const FVector Dir = GetActorForwardVector().GetSafeNormal2D();

	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		if (!Actor || FVector::Dist2D(Actor->GetActorLocation(), Center) > SearchRadius || !IsDoorLeaf(Actor)) continue;
		UStaticMeshComponent* Comp = Actor->GetStaticMeshComponent();
		if (!Comp) continue;
		Comp->SetMobility(EComponentMobility::Movable);
		if (bOpenLeavesIgnorePawns) Comp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);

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

	// 통로를 덮는 문틀 조각은 지나갈 수 있게
	for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
	{
		AStaticMeshActor* Actor = *It;
		UStaticMeshComponent* Comp = Actor ? Actor->GetStaticMeshComponent() : nullptr;
		if (!Comp || FVector::Dist2D(Actor->GetActorLocation(), Center) > SearchRadius) continue;
		FString Names = Actor->GetName() + TEXT(" ") + GetNameSafe(Comp->GetStaticMesh());
#if WITH_EDITOR
		Names += TEXT(" ") + Actor->GetActorLabel();
#endif
		bool bMatch = false;
		for (const FString& Keyword : PassThroughFrameKeywords) bMatch |= !Keyword.IsEmpty() && Names.Contains(Keyword);
		if (!bMatch || !Comp->Bounds.GetBox().ExpandBy(10.f).IsInsideXY(Center)) continue;
		Comp->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 통로를 막던 문틀 통과: %s"), *Actor->GetActorNameOrLabel());
	}

	int32 InteractDoorCount = 0;
	if (bOpenInteractDoors)
	{
		APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
		for (TActorIterator<AActor> It(GetWorld()); It; ++It)
		{
			AActor* Actor = *It;
			if (!Actor || Actor->IsA<AStaticMeshActor>() || Actor == this) continue;
			if (!Actor->GetClass()->ImplementsInterface(UChukInteractable::StaticClass())) continue;
			if (FVector::Dist2D(Actor->GetActorLocation(), Center) > SearchRadius || !IsDoorLeaf(Actor)) continue;
			IChukInteractable::Execute_Interact(Actor, Player);
			++InteractDoorCount;
			UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] E키 문 열기: %s"), *Actor->GetActorNameOrLabel());
		}
	}

	if (Leaves.Num() == 0 && InteractDoorCount == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ChukFinalChaseGate] %s 근처(%.0fcm)에 열 문짝이 없습니다. 위치·Search Radius 를 확인하세요."),
			*GetActorNameOrLabel(), SearchRadius);
	}

	if (ThresholdFill && ThresholdFill->GetUnscaledBoxExtent().GetMin() > 0.f)
	{
		ThresholdFill->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
		ThresholdFill->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ThresholdFill->SetCanEverAffectNavigation(true);
		UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 문턱 메우기 바닥 켬"));
	}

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
			UNavigationSystemV1::UpdateActorInNavOctree(*Link);
			UE_LOG(LogTemp, Log, TEXT("[ChukFinalChaseGate] 자매 길찾기 연결 추가 (%.0fcm)"), NavLinkHalfLength * 2.f);
		}
	}

	if (OpenSound) UGameplayStatics::PlaySoundAtLocation(this, OpenSound, Center);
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
	if (OpenAlpha >= 1.f) SetActorTickEnabled(false);
}
