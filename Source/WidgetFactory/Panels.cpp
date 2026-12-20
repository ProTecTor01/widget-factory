#include "GardenUI.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/ButtonSlot.h"
#include "Components/Slider.h"
#include "Components/CheckBox.h"
#include "Components/ComboBoxString.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"

namespace
{
const FLinearColor Gold(1.f,.57f,.16f);
const FLinearColor Ink(.012f,.023f,.036f);
const FLinearColor Tile(.048f,.079f,.103f);
FText Txt(const FString& S) { return FText::FromString(S); }
void Tint(UButton* B,bool Active)
{
    FButtonStyle Style;
    Style.SetNormal(FSlateRoundedBoxBrush(Active ? Gold : Tile,5.f))
         .SetHovered(FSlateRoundedBoxBrush(Active ? FLinearColor(1,.78f,.35f) : FLinearColor(.10f,.21f,.26f),5.f))
         .SetPressed(FSlateRoundedBoxBrush(FLinearColor(.42f,.29f,.14f),5.f));
    B->SetStyle(Style);
    CastChecked<UTextBlock>(B->GetContent())->SetColorAndOpacity(Active ? Ink : FLinearColor::White);
}
void Add(UPanelWidget* Parent,UWidget* Child)
{
    if (auto* Row=Cast<UHorizontalBox>(Parent))
    {
        auto* S=Row->AddChildToHorizontalBox(Child);
        S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        S->SetPadding(FMargin(3,2));
        S->SetVerticalAlignment(VAlign_Center);
    }
    else if (auto* Column=Cast<UVerticalBox>(Parent))
        Column->AddChildToVerticalBox(Child)->SetPadding(FMargin(0,4));
    else Parent->AddChild(Child);
}
}

void UFactoryButton::Release() { if (Action && IsHovered()) Action(); }
void UFactoryPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);
}
void UFactoryPanel::Back() { CastChecked<AFactoryPlayer>(GetOwningPlayerPawn())->ToggleMenu(); }
FReply UFactoryPanel::NativeOnPreviewKeyDown(const FGeometry& G,const FKeyEvent& E)
{
    if (E.GetKey()!=EKeys::Escape) return Super::NativeOnPreviewKeyDown(G,E);
    if (!E.IsRepeat()) Back();
    return FReply::Handled();
}
UTextBlock* UFactoryPanel::Label(UPanelWidget* Parent,const FString& Text,int Size,bool Accent)
{
    auto* L=WidgetTree->ConstructWidget<UTextBlock>();
    L->SetText(Txt(Text));
    auto Font=L->GetFont();
    Font.Size=Size;
    Font.TypefaceFontName="Bold";
    L->SetFont(Font);
    L->SetColorAndOpacity(Accent ? Gold : FLinearColor::White);
    Add(Parent,L);
    return L;
}
UFactoryButton* UFactoryPanel::Button(UPanelWidget* Parent,const FString& Text,TFunction<void()> Action,bool Accent)
{
    auto* B=WidgetTree->ConstructWidget<UFactoryButton>();
    B->Action=MoveTemp(Action);
    B->OnReleased.AddDynamic(B,&UFactoryButton::Release);
    Label(B,Text,14);
    CastChecked<UButtonSlot>(B->GetContent()->Slot)->SetPadding(FMargin(9,10));
    Tint(B,Accent);
    Add(Parent,B);
    return B;
}

UVerticalBox* UFactoryPanel::Panel(int Width,const FString& Caption)
{
    auto* Shade=WidgetTree->ConstructWidget<UBorder>();
    WidgetTree->RootWidget=Shade;
    Shade->SetBrushColor(FLinearColor(.003f,.009f,.016f,.62f));
    Shade->SetPadding(FMargin(20));
    auto* Fit=WidgetTree->ConstructWidget<UScaleBox>();
    Shade->AddChild(Fit);
    Fit->SetStretch(EStretch::ScaleToFit);
    Fit->SetStretchDirection(EStretchDirection::DownOnly);
    auto* Card=WidgetTree->ConstructWidget<UBorder>();
    auto* FitSlot=CastChecked<UScaleBoxSlot>(Fit->AddChild(Card));
    FitSlot->SetHorizontalAlignment(HAlign_Center);
    FitSlot->SetVerticalAlignment(VAlign_Center);
    Card->SetBrush(FSlateRoundedBoxBrush(Ink,14.f));
    Card->SetPadding(FMargin(32,24));
    auto* Box=WidgetTree->ConstructWidget<USizeBox>();
    Box->SetWidthOverride(Width);
    Card->AddChild(Box);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();
    Box->AddChild(Column);
    Label(Column,TEXT("KOYO   /   GARDEN     +     01"),11,true);
    Label(Column,Caption,30);
    return Column;
}
void UPositionPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Corner=WidgetTree->ConstructWidget<UBorder>();
    WidgetTree->RootWidget=Corner;
    Corner->SetBrushColor(FLinearColor::Transparent);
    Corner->SetHorizontalAlignment(HAlign_Left);
    Corner->SetVerticalAlignment(VAlign_Top);
    Corner->SetPadding(FMargin(22));
    auto* Card=WidgetTree->ConstructWidget<UBorder>();
    Corner->AddChild(Card);
    Card->SetBrush(FSlateRoundedBoxBrush(FLinearColor(.009f,.021f,.032f,.85f),6.f));
    Card->SetPadding(FMargin(16,10));
    Coords=Label(Card,TEXT(""),14,true);
}
void UPositionPanel::NativeTick(const FGeometry& G,float Dt)
{
    Super::NativeTick(G,Dt);
    if (auto* P=GetOwningPlayerPawn())
    {
        const auto V=P->GetActorLocation();
        Coords->SetText(Txt(FString::Printf(TEXT("X  %d     Y  %d     Z  %d"),FMath::RoundToInt32(V.X),FMath::RoundToInt32(V.Y),FMath::RoundToInt32(V.Z))));
    }
}
void UPausePanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Col=Panel(370,TEXT("Game paused"));
    Button(Col,TEXT("Resume"),[this]{ Back(); },true);
    Button(Col,TEXT("Graphics Settings"),[this]{ OpenSettings(); });
    Label(Col,TEXT("INTRA   /   TEAM"),11,true);
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
    Add(Col,Row);
    Button(Row,TEXT("syersult"),[]{
        FPlatformProcess::LaunchURL(TEXT("https://01.tomorrow-school.ai/intra/astanahub/users/4423?event=96"),nullptr,nullptr);
    });
    Button(Row,TEXT("nyestaye"),[]{
        FPlatformProcess::LaunchURL(TEXT("https://01.tomorrow-school.ai/intra/astanahub/users/4468?event=96"),nullptr,nullptr);
    });
    Button(Col,TEXT("Quit to desktop"),[this]{ UKismetSystemLibrary::QuitGame(this,GetOwningPlayer(),EQuitPreference::Quit,false); });
}
void UPausePanel::OpenSettings()
{
    if (!Settings)
    {
        Settings=CreateWidget<UUserWidget>(GetOwningPlayer(),LoadClass<UUserWidget>(nullptr,TEXT("/Game/WBP_Graphics.WBP_Graphics_C")));
        CastChecked<UGraphicsPanel>(Settings)->ParentMenu=this;
    }
    SetVisibility(ESlateVisibility::Collapsed);
    Settings->AddToViewport(20);
    Settings->SetKeyboardFocus();
}

namespace
{
const TCHAR* Groups[]={TEXT("PostProcess"),TEXT("Shadow"),TEXT("Texture"),TEXT("Effects"),TEXT("Foliage"),TEXT("ViewDistance"),TEXT("AntiAliasing")};
const TCHAR* Titles[]={TEXT("Post processing"),TEXT("Shadows"),TEXT("Textures"),TEXT("Effects"),TEXT("Foliage"),TEXT("View distance"),TEXT("Anti-aliasing")};
const TCHAR* Quality[]={TEXT("LOW"),TEXT("MEDIUM"),TEXT("HIGH"),TEXT("EPIC")};
const TCHAR* AA[]={TEXT("Off"),TEXT("2x"),TEXT("4x"),TEXT("6x")};
UGameUserSettings* Video() { return GEngine->GetGameUserSettings(); }
float ScaleValue()
{
    float N,V,Min,Max;
    Video()->GetResolutionScaleInformationEx(N,V,Min,Max);
    return V>0 ? V : 100;
}
}
void UGraphicsPanel::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Col=Panel(780,TEXT("Graphics Settings"));
    Main=WidgetTree->ConstructWidget<UVerticalBox>();
    Confirm=WidgetTree->ConstructWidget<UVerticalBox>();
    Add(Col,Main);
    Add(Col,Confirm);
    Confirm->SetVisibility(ESlateVisibility::Collapsed);
    auto Row=[this]()
    {
        auto* H=WidgetTree->ConstructWidget<UHorizontalBox>();
        Add(Main,H);
        return H;
    };
    auto* Display=Row();
    Label(Display,TEXT("Resolution"),15);
    Resolutions=WidgetTree->ConstructWidget<UComboBoxString>();
    Add(Display,Resolutions);
    Modes={{800,600},{1024,768},{1280,720},{1366,768},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
    Modes.AddUnique(Video()->GetScreenResolution());
    const auto Desktop=Video()->GetDesktopResolution();
    if (Desktop.X>0) Modes.AddUnique(Desktop);
    for (auto Size:Modes) Resolutions->AddOption(FString::Printf(TEXT("%d x %d"),Size.X,Size.Y));
    Fullscreen=WidgetTree->ConstructWidget<UCheckBox>();
    Add(Display,Fullscreen);
    Label(Fullscreen,TEXT("  Fullscreen"),15);
    Fullscreen->OnCheckStateChanged.AddDynamic(this,&UGraphicsPanel::FullscreenChanged);
    auto* ScaleRow=Row();
    Label(ScaleRow,TEXT("Resolution scale"),15);
    Scale=WidgetTree->ConstructWidget<USlider>();
    Scale->SetMinValue(50);
    Scale->SetMaxValue(100);
    Scale->SetStepSize(1);
    Scale->SetSliderHandleColor(Gold);
    Add(ScaleRow,Scale);
    Percent=Label(ScaleRow,TEXT(""),15,true);
    Scale->OnValueChanged.AddDynamic(this,&UGraphicsPanel::ScaleChanged);
    Label(Main,TEXT("QUALITY   /   LIVE PREVIEW"),11,true);
    for (int G=0;G<7;++G)
    {
        auto* H=Row();
        auto* Name=Label(H,Titles[G],14);
        auto Weight=FSlateChildSize(ESlateSizeRule::Fill);
        Weight.Value=1.6f;
        CastChecked<UHorizontalBoxSlot>(Name->Slot)->SetSize(Weight);
        for (int I=0;I<4;++I)
            Choices.Add(Button(H,G==6 ? AA[I] : Quality[I],[this,G,I]{ Choose(G,I); }));
    }
    auto* Footer=Row();
    Button(Footer,TEXT("Back"),[this]{ Back(); });
    Button(Footer,TEXT("Apply"),[this]{ Apply(); },true);
    Countdown=Label(Confirm,TEXT(""),18);
    Button(Confirm,TEXT("Keep changes"),[this]{ Finish(true); },true);
    Button(Confirm,TEXT("Revert"),[this]{ Finish(false); });
    Sync();
}
void UGraphicsPanel::Sync()
{
    Updating=true;
    auto* V=Video();
    PreviousScale=ScaleValue();
    PreviousSize=V->GetScreenResolution();
    PreviousMode=V->GetFullscreenMode();
    Scale->SetValue(PreviousScale);
    ScaleChanged(Scale->GetValue());
    Fullscreen->SetIsChecked(PreviousMode!=EWindowMode::Windowed);
    Resolutions->SetSelectedIndex(Modes.IndexOfByKey(PreviousSize));
    int Values[]={V->GetPostProcessingQuality(),V->GetShadowQuality(),V->GetTextureQuality(),V->GetVisualEffectQuality(),
        V->GetFoliageQuality(),V->GetViewDistanceQuality(),V->GetAntiAliasingQuality()};
    for (int I=0;I<Choices.Num();++I) Tint(Choices[I],I%4==FMath::Clamp(Values[I/4],0,3));
    Updating=false;
}
void UGraphicsPanel::Choose(int G,int I)
{
    auto* V=Video();
    switch(G)
    {
        case 0: V->SetPostProcessingQuality(I); break;
        case 1: V->SetShadowQuality(I); break;
        case 2: V->SetTextureQuality(I); break;
        case 3: V->SetVisualEffectQuality(I); break;
        case 4: V->SetFoliageQuality(I); break;
        case 5: V->SetViewDistanceQuality(I); break;
        case 6: V->SetAntiAliasingQuality(I); break;
    }
    RunCommand(FString::Printf(TEXT("sg.%sQuality %d"),Groups[G],I));
    if (G==6)
    {
        // UE5 uses the method and temporal quality CVars in place of the legacy AA levels.
        RunCommand(FString::Printf(TEXT("r.AntiAliasingMethod %d"),I==0 ? 0 : I==1 ? 1 : 2));
        RunCommand(FString::Printf(TEXT("r.TemporalAA.Quality %d"),FMath::Max(0,I-1)));
    }
    V->SaveSettings();
    for (int J=0;J<4;++J) Tint(Choices[G*4+J],I==J);
}
void UGraphicsPanel::ScaleChanged(float Value)
{
    Percent->SetText(Txt(FString::Printf(TEXT("   %d%%"),FMath::RoundToInt(Value))));
}
void UGraphicsPanel::FullscreenChanged(bool Checked)
{
    if (Updating) return;
    Video()->SetFullscreenMode(Checked ? EWindowMode::Fullscreen : EWindowMode::Windowed);
    Video()->ApplyResolutionSettings(false);
    Video()->ConfirmVideoMode();
    Video()->SaveSettings();
    PreviousMode=Video()->GetFullscreenMode();
}
void UGraphicsPanel::Apply()
{
    int Index=Resolutions->GetSelectedIndex();
    if (!Modes.IsValidIndex(Index)) return;
    auto* V=Video();
    V->SetScreenResolution(Modes[Index]);
    V->SetFullscreenMode(Fullscreen->IsChecked() ? EWindowMode::Fullscreen : EWindowMode::Windowed);
    V->SetResolutionScaleValueEx(FMath::RoundToFloat(Scale->GetValue()));
    V->ApplyResolutionSettings(false);
    V->ApplyNonResolutionSettings();
    Deadline=FPlatformTime::Seconds()+15;
    Main->SetVisibility(ESlateVisibility::Collapsed);
    Confirm->SetVisibility(ESlateVisibility::Visible);
    SetKeyboardFocus();
}
void UGraphicsPanel::Finish(bool Keep)
{
    auto* V=Video();
    if (!Keep)
    {
        V->SetScreenResolution(PreviousSize);
        V->SetFullscreenMode(PreviousMode);
        V->SetResolutionScaleValueEx(PreviousScale);
        V->ApplyResolutionSettings(false);
        V->ApplyNonResolutionSettings();
    }
    V->ConfirmVideoMode();
    V->SaveSettings();
    Deadline=0;
    Main->SetVisibility(ESlateVisibility::Visible);
    Confirm->SetVisibility(ESlateVisibility::Collapsed);
    Sync();
    SetKeyboardFocus();
}
void UGraphicsPanel::NativeTick(const FGeometry& G,float Dt)
{
    Super::NativeTick(G,Dt);
    if (Deadline==0) return;
    const int Seconds=FMath::CeilToInt(Deadline-FPlatformTime::Seconds());
    if (Seconds<=0) Finish(false);
    else Countdown->SetText(Txt(FString::Printf(TEXT("Keep display settings?   Reverting in %d s"),Seconds)));
}
void UGraphicsPanel::Back()
{
    if (Deadline>0) { Finish(false); return; }
    Sync();
    RemoveFromParent();
    ParentMenu->SetVisibility(ESlateVisibility::Visible);
    ParentMenu->SetKeyboardFocus();
}
