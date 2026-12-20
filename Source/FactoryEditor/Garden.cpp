#include "CoreMinimal.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/PlayerStart.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Materials/Material.h"

void SaveGardenAsset(UObject*,bool);
void BuildGarden(UMaterial* Ground)
{
    auto* P=CreatePackage(TEXT("/Game/Koyo"));
    UWorld* W=UWorld::CreateWorld(EWorldType::Editor,false,TEXT("Koyo"),P);
    auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    auto Paint=[Base](FString Name,FString Hex)
    {
        if (auto* Existing=LoadObject<UMaterialInstanceConstant>(nullptr,*(TEXT("/Game/Palette/")+Name+TEXT(".")+Name))) return Existing;
        auto* Package=CreatePackage(*(TEXT("/Game/Palette/")+Name));
        auto* M=NewObject<UMaterialInstanceConstant>(Package,*Name,RF_Public|RF_Standalone);
        M->SetParentEditorOnly(Base);
        M->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(TEXT("Color")),FLinearColor::FromSRGBColor(FColor::FromHex(Hex)));
        M->PostEditChange();
        SaveGardenAsset(M,false);
        return M;
    };
    auto* Red=Paint(TEXT("Vermilion"),TEXT("D53814"));
    auto* Dark=Paint(TEXT("Slate"),TEXT("24303B"));
    auto* Gold=Paint(TEXT("Ochre"),TEXT("FFAA32"));
    auto* Rock=Paint(TEXT("Stone"),TEXT("758181"));
    auto* Sand=Paint(TEXT("Sand"),TEXT("BFAD94"));
    auto* Bark=Paint(TEXT("Cedar"),TEXT("52352B"));
    auto* Leaf=Paint(TEXT("Pine"),TEXT("276351"));
    auto* Far=Paint(TEXT("Hills"),TEXT("47646B"));
    Paint(TEXT("Grass"),TEXT("91AE42"));
    auto* Box=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"));
    auto* Ball=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    auto* Post=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    auto* Cone=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone"));
    auto Place=[W](UStaticMesh* Mesh,UMaterialInterface* Mat,FVector At,FVector Size,FRotator Rot=FRotator::ZeroRotator)
    {
        auto* A=W->SpawnActor<AStaticMeshActor>(At,Rot);
        auto* C=A->GetStaticMeshComponent();
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Mesh);
        C->SetMaterial(0,Mat);
        A->SetActorScale3D(Size/100.);
        C->SetMobility(EComponentMobility::Static);
        A->SetActorLabel(Mat->GetName());
    };
    Place(Box,Ground,{0,0,-45},{6000,6000,90});
    W->SpawnActor<APlayerStart>(FVector(-1550,0,110),FRotator::ZeroRotator);
    FRandomStream Rand(151);
    for(int I=-11;I<=11;++I)
    {
        double X=I*200;
        for(int Sign : {-1,1})
            Place(Box,Rand.FRand()>.5 ? Sand : Rock,{X,Sign*77.,2},{196,150,6});
        if (I%3==0)
        {
            for(int Sign : {-1,1})
            {
                double Y=Sign*235.;
                Place(Box,Dark,{X,Y,45},{30,30,90});
                Place(Box,Gold,{X,Y,108},{45,45,40});
                Place(Box,Dark,{X,Y,132},{68,68,9});
                Place(Cone,Dark,{X,Y,151},{70,70,32});
            }
        }
    }
    for (double X : {-750.,650.,1900.})
    {
        for (int S : {-1,1})
        {
            double Y=S*195.;
            Place(Post,Red,{X,Y,240},{44,44,480});
            Place(Post,Dark,{X,Y,53},{55,55,106});
            Place(Post,Gold,{X,Y,107},{56,56,8});
            Place(Box,Red,{X,Y,486},{94,96,30});
            Place(Box,Dark,{X,S*312.,536},{82,122,25},{0,0,-S*12.});
        }
        Place(Box,Red,{X,0,395},{30,574,31});
        Place(Box,Red,{X,0,491},{60,660,42});
        Place(Box,Dark,{X,0,523},{82,515,25});
        Place(Box,Gold,{X,0,442},{35,72,99});
        Place(Box,Dark,{X,0,442},{38,60,85});
    }
    for (int I=0;I<82;++I)
    {
        double X=Rand.FRandRange(-2600,2600),Y=Rand.FRandRange(480,2600)*(I%2 ? 1 : -1);
        double H=Rand.FRandRange(260,740);
        Place(Post,Bark,{X,Y,H*.34},{42,42,H*.68});
        if (I%3)
            for (int J=0;J<3;++J)
                Place(Cone,Leaf,{X,Y,H*(.54+.18*J)},{H*(.67-.11*J),H*(.67-.11*J),H*.56});
        else
            for (int J=0;J<5;++J)
                Place(Ball,J%3 ? Red : Gold,{X+Rand.FRandRange(-125,125),Y+Rand.FRandRange(-125,125),H*.7+Rand.FRandRange(-60,60)},{300,290,175});
        Place(Ball,Rock,{X-120,Y-75,12},{165,120,130},{25,30,0});
    }
    for(int I=0;I<36;++I)
    {
        auto Dir=FRotator(0,I*10,0).Vector();
        Place(Box,Dark,Dir*2830+FVector(0,0,70),{70,525,140},{0,I*10.,0});
        Place(Cone,Far,Dir*5600+FVector(0,0,450),{4500,4500,Rand.FRandRange(2700,5600)});
    }
    W->SpawnActor<ASkyAtmosphere>();
    auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,900),FRotator(-33,42,0));
    auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
    Light->SetMobility(EComponentMobility::Movable);
    Light->SetAtmosphereSunLight(true);
    Light->SetIntensity(6);
    Light->SetLightColor(FLinearColor(1,.84f,.65f));
    auto* Sky=W->SpawnActor<ASkyLight>()->GetLightComponent();
    Sky->SetMobility(EComponentMobility::Movable);
    Sky->SetRealTimeCapture(true);
    Sky->SetIntensity(1.4f);
    W->SpawnActor<AExponentialHeightFog>()->GetComponent()->SetFogDensity(.035f);
    auto* PP=W->SpawnActor<APostProcessVolume>();
    PP->bUnbound=true;
    PP->Settings.bOverride_VignetteIntensity=true;
    PP->Settings.VignetteIntensity=.38f;
    PP->Settings.bOverride_BloomIntensity=true;
    PP->Settings.BloomIntensity=.55f;
    PP->Settings.bOverride_ColorSaturation=true;
    PP->Settings.ColorSaturation=FVector4(1.06,1.04,1,1);
    SaveGardenAsset(W,true);
    W->DestroyWorld(false);
}
