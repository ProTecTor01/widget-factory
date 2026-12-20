#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "Components/Button.h"
#include "GardenUI.generated.h"

UCLASS()
class WIDGETFACTORY_API AFactoryMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AFactoryMode();
};

UCLASS()
class WIDGETFACTORY_API AFactoryPlayer : public ACharacter
{
    GENERATED_BODY()
public:
    AFactoryPlayer();
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
    UFUNCTION(BlueprintImplementableEvent)
    void PauseWorld(bool Paused);
    void ToggleMenu();
private:
    void Forward(float Value);
    void Right(float Value);
    UPROPERTY() TObjectPtr<UUserWidget> Hud;
    UPROPERTY() TObjectPtr<UUserWidget> Menu;
};

UCLASS()
class WIDGETFACTORY_API UFactoryButton : public UButton
{
    GENERATED_BODY()
public:
    TFunction<void()> Action;
    UFUNCTION() void Release();
};

UCLASS()
class WIDGETFACTORY_API UFactoryPanel : public UUserWidget
{
    GENERATED_BODY()
public:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry&, const FKeyEvent&) override;
    virtual void Back();
    class UVerticalBox* Panel(int Width, const FString& Caption);
    class UTextBlock* Label(class UPanelWidget* Parent, const FString& Text, int Size, bool Accent=false);
    UFactoryButton* Button(UPanelWidget* Parent, const FString& Text, TFunction<void()> Action, bool Accent=false);
};

UCLASS()
class WIDGETFACTORY_API UPositionPanel : public UFactoryPanel
{
    GENERATED_BODY()
public:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry&, float) override;
    UPROPERTY() TObjectPtr<UTextBlock> Coords;
};

UCLASS()
class WIDGETFACTORY_API UPausePanel : public UFactoryPanel
{
    GENERATED_BODY()
public:
    virtual void NativeOnInitialized() override;
    void OpenSettings();
    UPROPERTY() TObjectPtr<UUserWidget> Settings;
};

UCLASS()
class WIDGETFACTORY_API UGraphicsPanel : public UFactoryPanel
{
    GENERATED_BODY()
public:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry&, float) override;
    virtual void Back() override;
    UFUNCTION(BlueprintImplementableEvent) void RunCommand(const FString& Command);
    UFUNCTION() void ScaleChanged(float Value);
    UFUNCTION() void FullscreenChanged(bool Checked);
    void Apply();
    void Finish(bool Keep);
    void Choose(int Group, int Index);
    void Sync();
    UPROPERTY() TObjectPtr<UPausePanel> ParentMenu;
    UPROPERTY() TObjectPtr<class UComboBoxString> Resolutions;
    UPROPERTY() TObjectPtr<class USlider> Scale;
    UPROPERTY() TObjectPtr<class UCheckBox> Fullscreen;
    UPROPERTY() TObjectPtr<UTextBlock> Percent;
    UPROPERTY() TObjectPtr<UTextBlock> Countdown;
    UPROPERTY() TObjectPtr<UVerticalBox> Main;
    UPROPERTY() TObjectPtr<UVerticalBox> Confirm;
    UPROPERTY() TArray<TObjectPtr<UFactoryButton>> Choices;
    TArray<FIntPoint> Modes;
    double Deadline=0;
    float PreviousScale=100;
    FIntPoint PreviousSize;
    EWindowMode::Type PreviousMode=EWindowMode::Windowed;
    bool Updating=false;
};
