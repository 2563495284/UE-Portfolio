#pragma once
#include "CoreMinimal.h"
#include "MVVMViewModelBase.h"
#include "StreetTypes.h"
#include "StreetModel.generated.h"

struct FStreamableHandle;
class UTexture2D;

struct FStreetEvent
{
    FName Id;
    FString Name, Tag, Date, Description;
    // Horizontal crop of the wide source art, expressed as a fraction.
    float Center;
};

UCLASS()
class UStreetModel final : public UMVVMViewModelBase
{
    GENERATED_BODY()
public:
    void Initialize();
    void OpenEvents();
    void CloseEvents();
    void Select(int32 Index);
    bool CycleSetting(int32 Index, int32 Direction);
    void ResetSettings();
    int32 Index() const;
    UTexture2D* GetArt(FName Name) const;

    UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
    FName SelectedId;

    UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
    TObjectPtr<UTexture2D> Poster;

    UPROPERTY(BlueprintReadOnly, FieldNotify, Category="Street")
    bool bLoading = false;

    TArray<FStreetEvent> Events;
    TArray<FStreetSetting> Settings;
    float Pan = 0.f;

private:
    UPROPERTY(Transient)
    TMap<FName,TObjectPtr<UTexture2D>> Art;

    uint64 Generation = 0;
    bool bOpen = false;
    TSharedPtr<FStreamableHandle> Request;
    void InvalidateRequest();
    void LoadSelection();
};
