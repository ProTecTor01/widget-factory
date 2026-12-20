#include "GardenUI.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Engine/World.h"
#include "Engine/Engine.h"

#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Components/ComboBoxString.h"
#include "Components/Slider.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UnrealClient.h"

static void PlantGrass(AActor* Owner)
{
    auto* Grass=NewObject<UHierarchicalInstancedStaticMeshComponent>(Owner);
    Grass->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cone.Cone")));
    Grass->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Palette/Grass.Grass")));
    Grass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Grass->SetCastShadow(false);
    Grass->SetCullDistances(1400,2400);
    Grass->bEnableDensityScaling=true;
    Grass->RegisterComponent();
    FRandomStream R(155);
    TArray<FTransform> Blades;
    for (int I=0;I<4200;++I)
    {
        FVector At(R.FRandRange(-2500,2500),R.FRandRange(170,1900)*(I%2 ? 1 : -1),0);
        for (int J=0;J<5;++J)
        {
            float H=R.FRandRange(12,45);
            Blades.Emplace(FRotator(R.FRandRange(-35,35),R.FRandRange(0,360),0),
                At+FVector(R.FRandRange(-14,14),R.FRandRange(-14,14),H*.42),FVector(.06,.025,H*.01));
        }
    }
    Grass->AddInstances(Blades,false,true,false);
}

#if !UE_BUILD_SHIPPING
static void AuditGame(AFactoryPlayer* P,UPausePanel* Menu)
{
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateWeakLambda(P,[P,Menu,Step=0](float) mutable
    {
        auto* PC=CastChecked<APlayerController>(P->GetController());
        auto Key=[PC](FKey K,EInputEvent Event)
        {
            PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,Event,FPlatformTime::Cycles64()));
        };
        auto* Graphics=Cast<UGraphicsPanel>(Menu->Settings);
        UE_LOG(LogTemp,Display,TEXT("GardenAudit %d %s %s"),Step,*P->GetActorLocation().ToString(),*PC->GetControlRotation().ToString());
        switch (++Step)
        {
            case 1:
                FScreenshotRequest::RequestScreenshot(TEXT("Garden.png"),true,false);
                Key(EKeys::W,IE_Pressed); break;
            case 2: Key(EKeys::W,IE_Released); Key(EKeys::D,IE_Pressed); break;
            case 3: Key(EKeys::D,IE_Released); Key(EKeys::A,IE_Pressed); break;
            case 4: Key(EKeys::A,IE_Released); Key(EKeys::S,IE_Pressed); break;
            case 5:
                Key(EKeys::S,IE_Released);
                PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),EKeys::MouseX,60.f,.016f,1,FPlatformTime::Cycles64()));
                break;
            case 6: Key(EKeys::Escape,IE_Pressed); break;
            case 7:
                Key(EKeys::Escape,IE_Released);
                FScreenshotRequest::RequestScreenshot(TEXT("Pause.png"),true,false);
                break;
            case 8: Menu->OpenSettings(); break;
            case 9: FScreenshotRequest::RequestScreenshot(TEXT("Settings.png"),true,false); break;
            case 10:
                for (int G=0;G<7;++G) Graphics->Choose(G,2);
                Graphics->Scale->SetValue(70);
                Graphics->Resolutions->SetSelectedIndex(0);
                Graphics->Apply();
                break;
            case 11: FScreenshotRequest::RequestScreenshot(TEXT("Keep.png"),true,false); break;
            case 24:
                ensure(Graphics->Deadline==0);
                FScreenshotRequest::RequestScreenshot(TEXT("Restored.png"),true,false);
                Graphics->Back();
                break;
            case 25: P->ToggleMenu(); break;
            case 26: FPlatformMisc::RequestExit(false); return false;
        }
        return true;
    }),1.2f);
}
#endif
AFactoryMode::AFactoryMode()
{
    static ConstructorHelpers::FClassFinder<APawn> Player(TEXT("/Game/BP_PlayerCharacter"));
    DefaultPawnClass = Player.Succeeded() ? Player.Class.Get() : AFactoryPlayer::StaticClass();
}

AFactoryPlayer::AFactoryPlayer()
{
    auto* Camera = CreateDefaultSubobject<UCameraComponent>("Eyes");
    Camera->SetupAttachment(RootComponent);
    Camera->SetRelativeLocation(FVector(0,0,68));
    Camera->bUsePawnControlRotation = true;
    GetCharacterMovement()->MaxWalkSpeed = 440;
    bUseControllerRotationYaw = true;
}

void AFactoryPlayer::SetupPlayerInputComponent(UInputComponent* Input)
{
    Super::SetupPlayerInputComponent(Input);
    Input->BindAxis("Forward",this,&AFactoryPlayer::Forward);
    Input->BindAxis("Right",this,&AFactoryPlayer::Right);
    Input->BindAxis("Yaw",this,&APawn::AddControllerYawInput);
    Input->BindAxis("Pitch",this,&APawn::AddControllerPitchInput);
    Input->BindKey(EKeys::Escape, IE_Pressed,this,&AFactoryPlayer::ToggleMenu).bExecuteWhenPaused=true;
}
void AFactoryPlayer::Forward(float Value) { AddMovementInput(GetActorForwardVector(), Value); }
void AFactoryPlayer::Right(float Value) { AddMovementInput(GetActorRightVector(), Value); }

void AFactoryPlayer::BeginPlay()
{
    Super::BeginPlay();
    auto* PC = Cast<APlayerController>(Controller);
    if (!PC || !PC->IsLocalController()) return;
    auto* Settings = GEngine->GetGameUserSettings();
    if (GetWorld()->WorldType==EWorldType::Game && Settings->GetLastGPUBenchmarkResult()<0
        && FApp::CanEverRender() && !FParse::Param(FCommandLine::Get(),TEXT("NoBenchmark")))
    {
        Settings->RunHardwareBenchmark(3);
        const float Score = Settings->GetLastGPUBenchmarkResult();
        FIntPoint Desktop = Settings->GetDesktopResolution();
        if (Desktop.X>0 && Desktop.Y>0)
        {
            const int Cap = Score<50 ? 1280 : Score<120 ? 1920 : Score<250 ? 2560 : 3840;
            const double Ratio = FMath::Min(1.,double(Cap)/Desktop.X);
            Settings->SetScreenResolution(FIntPoint(FMath::RoundToInt(Desktop.X*Ratio),FMath::RoundToInt(Desktop.Y*Ratio)));
            Settings->SetFullscreenMode(EWindowMode::Fullscreen);
            Settings->SetResolutionScaleValueEx(FMath::Clamp(Settings->GetLastGPUBenchmarkResult(),65.f,100.f));
            Settings->ApplySettings(false);
            Settings->ConfirmVideoMode();
            Settings->SaveSettings();
        }
    }
    const int AA=Settings->GetAntiAliasingQuality();
    PC->ConsoleCommand(FString::Printf(TEXT("r.AntiAliasingMethod %d"),AA==0 ? 0 : AA==1 ? 1 : 2));
    PC->ConsoleCommand(FString::Printf(TEXT("r.TemporalAA.Quality %d"),FMath::Clamp(AA-1,0,2)));
    Hud = CreateWidget<UUserWidget>(PC,LoadClass<UUserWidget>(nullptr,TEXT("/Game/WBP_Position.WBP_Position_C")));
    Menu = CreateWidget<UUserWidget>(PC,LoadClass<UUserWidget>(nullptr,TEXT("/Game/WBP_Pause.WBP_Pause_C")));
    if (Hud) Hud->AddToViewport();
    PC->SetInputMode(FInputModeGameOnly());
    PC->bShowMouseCursor=false;
    PlantGrass(GetWorld()->GetWorldSettings());
#if !UE_BUILD_SHIPPING
    if (FParse::Param(FCommandLine::Get(),TEXT("GardenAudit"))) AuditGame(this,CastChecked<UPausePanel>(Menu));
#endif
}

void AFactoryPlayer::ToggleMenu()
{
    if (!Menu || !Hud) return;
    auto* PC = CastChecked<APlayerController>(Controller);
    const bool Open = !Menu->IsInViewport();
    if (auto* Pause=Cast<UPausePanel>(Menu); !Open && Pause && Pause->Settings && Pause->Settings->IsInViewport())
    {
        CastChecked<UGraphicsPanel>(Pause->Settings)->Back();
        return;
    }
    PauseWorld(Open);
    PC->bShowMouseCursor=Open;
    Hud->SetVisibility(Open ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (Open)
    {
        Menu->AddToViewport(10);
        PC->SetInputMode(FInputModeGameAndUI().SetWidgetToFocus(Menu->TakeWidget()).SetHideCursorDuringCapture(false));
    }
    else
    {
        Menu->RemoveFromParent();
        PC->SetInputMode(FInputModeGameOnly());
    }
    UE_LOG(LogTemp,Display,TEXT("Factory pause=%d cursor=%d"),UGameplayStatics::IsGamePaused(this),PC->bShowMouseCursor);
}
