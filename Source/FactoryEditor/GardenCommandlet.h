#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "GardenCommandlet.generated.h"

UCLASS()
class UGardenCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
