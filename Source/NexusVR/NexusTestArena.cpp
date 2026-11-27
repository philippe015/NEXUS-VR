#include "NexusTestArena.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

ANexusTestArena::ANexusTestArena()
{
    PrimaryActorTick.bCanEverTick = false;
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("ArenaRoot"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cube = CubeAsset.Object;
    Sphere = SphereAsset.Object;
    AddBlock(TEXT("Floor"), FVector(0,0,-10), FVector(16,16,.2), true);
    AddBlock(TEXT("NorthWall"), FVector(800,0,125), FVector(.2,16,2.5));
    AddBlock(TEXT("SouthWall"), FVector(-800,0,125), FVector(.2,16,2.5));
    AddBlock(TEXT("EastWall"), FVector(0,800,125), FVector(16,.2,2.5));
    AddBlock(TEXT("WestWall"), FVector(0,-800,125), FVector(16,.2,2.5));
    AddBlock(TEXT("TableTop"), FVector(240,0,80), FVector(.8,2,.12));
    AddBlock(TEXT("TableLegA"), FVector(240,-75,37), FVector(.6,.15,.74));
    AddBlock(TEXT("TableLegB"), FVector(240,75,37), FVector(.6,.15,.74));
    AddBlock(TEXT("Obstacle"), FVector(-260,200,50), FVector(1.5,2,1));
}
UStaticMeshComponent* ANexusTestArena::AddBlock(FName Name, FVector Position, FVector Scale, bool bFloor)
{
    auto* Block = CreateDefaultSubobject<UStaticMeshComponent>(Name);
    Block->SetupAttachment(RootComponent);
    Block->SetStaticMesh(Cube);
    Block->SetRelativeLocation(Position);
    Block->SetRelativeScale3D(Scale);
    Block->SetCollisionProfileName(TEXT("BlockAll"));
    if (bFloor) Block->ComponentTags.Add(TEXT("NexusTestFloor"));
    return Block;
}
void ANexusTestArena::BeginPlay()
{
    Super::BeginPlay();
    SpawnProp(Cube, FVector(240,-50,104), FVector(.18), 0.8f);
    SpawnProp(Sphere, FVector(240,0,106), FVector(.22), 0.5f);
    SpawnProp(Cube, FVector(240,50,110), FVector(.25), 2.f);
}
void ANexusTestArena::SpawnProp(UStaticMesh* Mesh, FVector Position, FVector Scale, float Mass)
{
    if (!Mesh || !GetWorld()) return;
    FActorSpawnParameters Params;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto* Prop = GetWorld()->SpawnActor<AStaticMeshActor>(
        GetActorTransform().TransformPosition(Position), GetActorRotation(), Params);
    if (!Prop) return;
    auto* Component = Prop->GetStaticMeshComponent();
    Component->SetMobility(EComponentMobility::Movable);
    Component->SetStaticMesh(Mesh);
    Prop->SetActorScale3D(Scale);
    Component->SetCollisionProfileName(TEXT("PhysicsActor"));
    Component->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    Component->ComponentTags.Add(TEXT("NexusGrabbable"));
    Component->SetSimulatePhysics(true);
    Component->SetMassOverrideInKg(NAME_None, Mass, true);
    Component->SetUseCCD(true);
}
