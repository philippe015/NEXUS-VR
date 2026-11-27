#include "NexusNetworkProp.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ANexusNetworkProp::ANexusNetworkProp()
{
    PrimaryActorTick.bCanEverTick=false;
    bReplicates=true;
    SetReplicateMovement(true);
    SetNetUpdateFrequency(30.f);
    Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PhysicsMesh"));
    RootComponent=Mesh;
    static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeAsset(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereAsset(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    Cube=CubeAsset.Object; Sphere=SphereAsset.Object;
    Mesh->SetStaticMesh(Cube);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));
    Mesh->SetCollisionResponseToChannel(ECC_Pawn,ECR_Ignore);
    Mesh->ComponentTags.Add(TEXT("NexusGrabbable"));
    Mesh->SetSimulatePhysics(true);
    Mesh->SetUseCCD(true);
}
void ANexusNetworkProp::Configure(bool bUseSphere,float Mass)
{
    if (!HasAuthority()) return;
    bSphere=bUseSphere; MassKg=FMath::Clamp(Mass,.1f,25.f);
    OnRep_Shape();
}
void ANexusNetworkProp::BeginPlay()
{
    Super::BeginPlay();
    OnRep_Shape();
}
void ANexusNetworkProp::OnRep_Shape()
{
    Mesh->SetStaticMesh(bSphere?Sphere.Get():Cube.Get());
    Mesh->SetMassOverrideInKg(NAME_None,MassKg,true);
}
void ANexusNetworkProp::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ANexusNetworkProp,bSphere);
    DOREPLIFETIME(ANexusNetworkProp,MassKg);
}

FNexusPropCheckpoint ANexusNetworkProp::CaptureCheckpoint() const
{
    FNexusPropCheckpoint P;
    P.Transform=GetActorTransform(); P.bSphere=bSphere; P.MassKg=MassKg;
    return P;
}
