#include "GardenCommandlet.h"
#include "GardenUI.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "K2Node_Event.h"
#include "K2Node_CallFunction.h"
#include "EdGraphSchema_K2.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/SavePackage.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionTextureCoordinate.h"
#include "MaterialEditingLibrary.h"
#include "Engine/Texture2D.h"

IMPLEMENT_MODULE(FDefaultModuleImpl,FactoryEditor)

void SaveGardenAsset(UObject* Asset,bool Map=false)
{
    Asset->SetFlags(RF_Public|RF_Standalone);
    auto* P=Asset->GetOutermost();
    FString Path=FPackageName::LongPackageNameToFilename(P->GetName(),Map ? TEXT(".umap") : TEXT(".uasset"));
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    if (!UPackage::SavePackage(P,Asset,*Path,Args))
        UE_LOG(LogTemp,Fatal,TEXT("Could not save %s"),*Path);
}

static void MakeBP(FString Name,UClass* Base,FName Event=NAME_None,UFunction* Call=nullptr,FName From=NAME_None,FName To=NAME_None)
{
    if (FPackageName::DoesPackageExist(TEXT("/Game/")+Name)) return;
    bool UI=Base->IsChildOf(UUserWidget::StaticClass());
    auto* P=CreatePackage(*(TEXT("/Game/")+Name));
    UBlueprint* BP=FKismetEditorUtilities::CreateBlueprint(Base,P,*Name,BPTYPE_Normal,
        UI ? UWidgetBlueprint::StaticClass() : UBlueprint::StaticClass(),
        UI ? UWidgetBlueprintGeneratedClass::StaticClass() : UBlueprintGeneratedClass::StaticClass());
    if (Call)
    {
        auto* Graph=FBlueprintEditorUtils::FindEventGraph(BP);
        FGraphNodeCreator<UK2Node_Event> NewEvent(*Graph);
        auto* E=NewEvent.CreateNode();
        E->EventReference.SetExternalMember(Event,Base);
        E->bOverrideFunction=true;
        E->NodePosY=-400;
        NewEvent.Finalize();
        FGraphNodeCreator<UK2Node_CallFunction> NewCall(*Graph);
        auto* C=NewCall.CreateNode();
        C->SetFromFunction(Call);
        C->NodePosX=400;
        C->NodePosY=-400;
        NewCall.Finalize();
        E->FindPinChecked(UEdGraphSchema_K2::PN_Then)->MakeLinkTo(C->GetExecPin());
        E->FindPinChecked(From)->MakeLinkTo(C->FindPinChecked(To));
    }
    FKismetEditorUtilities::CompileBlueprint(BP);
    if (BP->Status==BS_Error) UE_LOG(LogTemp,Fatal,TEXT("Blueprint failed %s"),*Name);
    SaveGardenAsset(BP);
}

void BuildGarden(UMaterial* Ground);

int32 UGardenCommandlet::Main(const FString& Params)
{
    if (!FParse::Param(*Params,TEXT("MapOnly"))) MakeBP(TEXT("BP_PlayerCharacter"),AFactoryPlayer::StaticClass(),"PauseWorld",
        UGameplayStatics::StaticClass()->FindFunctionByName("SetGamePaused"),"Paused","bPaused");
    if (!FParse::Param(*Params,TEXT("MapOnly"))) MakeBP(TEXT("WBP_Pause"),UPausePanel::StaticClass());
    if (!FParse::Param(*Params,TEXT("MapOnly"))) MakeBP(TEXT("WBP_Position"),UPositionPanel::StaticClass());
    if (!FParse::Param(*Params,TEXT("MapOnly"))) MakeBP(TEXT("WBP_Graphics"),UGraphicsPanel::StaticClass(),"RunCommand",
        UKismetSystemLibrary::StaticClass()->FindFunctionByName("ExecuteConsoleCommand"),"Command","Command");
    if (FPackageName::DoesPackageExist(TEXT("/Game/Koyo"))) return 0;
    if (auto* Existing=LoadObject<UMaterial>(nullptr,TEXT("/Game/M_Moss.M_Moss"))) { BuildGarden(Existing); return 0; }
    auto* P=CreatePackage(TEXT("/Game/M_Moss"));
    auto* Ground=NewObject<UMaterial>(P,TEXT("M_Moss"),RF_Public|RF_Standalone);
    using Lib=UMaterialEditingLibrary;
    auto* UV=CastChecked<UMaterialExpressionTextureCoordinate>(Lib::CreateMaterialExpression(Ground,UMaterialExpressionTextureCoordinate::StaticClass(),-650,0));
    UV->UTiling=UV->VTiling=16;
    auto* Sample=CastChecked<UMaterialExpressionTextureSample>(Lib::CreateMaterialExpression(Ground,UMaterialExpressionTextureSample::StaticClass(),-350,0));
    Sample->Texture=LoadObject<UTexture2D>(nullptr,TEXT("/Engine/StarterContent/Textures/T_ground_Moss_D.T_ground_Moss_D"));
    Lib::ConnectMaterialExpressions(UV,TEXT(""),Sample,TEXT("UVs"));
    Lib::ConnectMaterialProperty(Sample,TEXT("RGB"),MP_BaseColor);
    Ground->PostEditChange();
    SaveGardenAsset(Ground);
    BuildGarden(Ground);
    return 0;
}
