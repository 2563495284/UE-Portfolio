#include "StreetModel.h"
#include "Engine/Texture2D.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"

namespace
{
    FSoftObjectPath TexturePath(FName Key)
    {
        const FString Name = TEXT("T_") + Key.ToString();
        return FSoftObjectPath(TEXT("/Game/StreetUI/") + Name + TEXT(".") + Name);
    }

    TArray<FStreetSetting> DefaultSettings()
    {
        return {
            {TEXT("Graphics"), TEXT("画质预设"), TEXT("GRAPHICS PRESET"), TEXT("高"),
                EStreetSettingKind::Choice, {TEXT("低"), TEXT("中"), TEXT("高"), TEXT("极高")}},
            {TEXT("FrameRate"), TEXT("帧率上限"), TEXT("FRAME RATE LIMIT"), TEXT("60"),
                EStreetSettingKind::Choice, {TEXT("30"), TEXT("60"), TEXT("120"), TEXT("无限制")}},
            {TEXT("MotionBlur"), TEXT("动态模糊"), TEXT("MOTION BLUR"), TEXT("开"),
                EStreetSettingKind::Toggle, {TEXT("关"), TEXT("开")}},
            {TEXT("MasterVolume"), TEXT("主音量"), TEXT("MASTER VOLUME"), TEXT("70"),
                EStreetSettingKind::Slider, {}},
            {TEXT("VoiceLanguage"), TEXT("语音语言"), TEXT("VOICE LANGUAGE"), TEXT("简体中文"),
                EStreetSettingKind::Choice, {TEXT("简体中文"), TEXT("日本語"), TEXT("English")}},
            {TEXT("Vibration"), TEXT("手柄震动"), TEXT("CONTROLLER VIBRATION"), TEXT("开"),
                EStreetSettingKind::Toggle, {TEXT("关"), TEXT("开")}},
            {TEXT("Notifications"), TEXT("活动提醒"), TEXT("EVENT NOTIFICATIONS"), TEXT("开"),
                EStreetSettingKind::Toggle, {TEXT("关"), TEXT("开")}},
            {TEXT("Reset"), TEXT("恢复默认设置"), TEXT("RESET TO DEFAULTS"), TEXT("执行"),
                EStreetSettingKind::Action, {}}
        };
    }
}

void UStreetModel::Initialize()
{
    // Local demonstration copy. Poster IDs are stable across reordering.
    Events = {
        {TEXT("Concert"), TEXT("闪耀的此刻"), TEXT("LIVE HOUSE"), TEXT("07/12  -  08/04"), TEXT("聚光灯亮起，欢呼声响彻舞台。跟上节拍，一起点亮今夜的现场！"), .5f},
        {TEXT("Summer"), TEXT("盛夏的约定"), TEXT("SUMMER DAYS"), TEXT("07/15  -  08/12"), TEXT("海风吹过度假区的街角。约上伙伴，在晴空下留下一张夏日合影。"), .5f},
        {TEXT("Pinball"), TEXT("弹珠大作战"), TEXT("ARCADE"), TEXT("07/18  -  08/08"), TEXT("街机店的特别挑战开放了。瞄准机关，看准时机打出漂亮的连击。"), .5f},
        {TEXT("Fireworks"), TEXT("花火映长夜"), TEXT("FESTIVAL"), TEXT("07/20  -  08/15"), TEXT("烟花在河岸上空绽放。和朋友们在灯笼下碰头，逛逛热闹的夜市。"), .43f},
        {TEXT("Sunset"), TEXT("暮色之约"), TEXT("ENCOUNTER"), TEXT("07/22  -  08/18"), TEXT("晚霞染红天际，熟悉的身影如约而至。沿着夕阳的方向，走一段归途。"), .5f}
    };
    for (FName Name : TArray<FName>{TEXT("SixthStreet"),TEXT("Sunny"),TEXT("Track"),TEXT("Clock"),
        TEXT("Menu"),TEXT("MainAtlas"),TEXT("Wordmark"),TEXT("Orange"),
        TEXT("Agent"),TEXT("Pattern"),TEXT("Staff"),TEXT("Ticket")})
    {
        UTexture2D* Tex = Cast<UTexture2D>(TexturePath(Name).TryLoad());
        ensureMsgf(Tex,TEXT("Missing UI texture %s"),*Name.ToString());
        Art.Add(Name,Tex);
    }
    Settings = DefaultSettings();
}

UTexture2D* UStreetModel::GetArt(FName Name) const
{
    return Art.FindRef(Name);
}

int32 UStreetModel::Index() const
{
    return Events.IndexOfByPredicate([this](const FStreetEvent& Event){ return Event.Id == SelectedId; });
}

void UStreetModel::OpenEvents()
{
    bOpen = true;
    if (Events.IsEmpty()) { UE_MVVM_SET_PROPERTY_VALUE(SelectedId, NAME_None); return; }
    if (Index() == INDEX_NONE) Select(0);
    else LoadSelection();
}

void UStreetModel::InvalidateRequest()
{
    ++Generation;
    if (Request) Request->CancelHandle();
    Request.Reset();
}

void UStreetModel::CloseEvents()
{
    bOpen = false;
    InvalidateRequest();
    UE_MVVM_SET_PROPERTY_VALUE(Poster, TObjectPtr<UTexture2D>());
    UE_MVVM_SET_PROPERTY_VALUE(bLoading, false);
}

void UStreetModel::Select(int32 NewIndex)
{
    if (!bOpen || !Events.IsValidIndex(NewIndex) || Events[NewIndex].Id == SelectedId) return;
    UE_MVVM_SET_PROPERTY_VALUE(SelectedId, Events[NewIndex].Id);
    LoadSelection();
}

bool UStreetModel::CycleSetting(int32 Index, int32 Direction)
{
    if (!Settings.IsValidIndex(Index) || Settings[Index].Kind == EStreetSettingKind::Action) return false;
    FStreetSetting& Setting = Settings[Index];

    if (Setting.Kind == EStreetSettingKind::Slider)
    {
        int32 Value = FCString::Atoi(*Setting.Value);
        Value = FMath::Clamp(Value + Direction * 10, 0, 100);
        Setting.Value = FString::FromInt(Value);
        return true;
    }
    if (Setting.Options.IsEmpty()) return false;

    int32 Current = Setting.Options.IndexOfByKey(Setting.Value);
    if (Current == INDEX_NONE) Current = 0;
    int32 Next = (Current + Direction) % Setting.Options.Num();
    if (Next < 0) Next += Setting.Options.Num();
    Setting.Value = Setting.Options[Next];
    return true;
}

void UStreetModel::ResetSettings()
{
    Settings = DefaultSettings();
}

void UStreetModel::LoadSelection()
{
    InvalidateRequest();
    UE_MVVM_SET_PROPERTY_VALUE(Poster, TObjectPtr<UTexture2D>());
    UE_MVVM_SET_PROPERTY_VALUE(bLoading, true);
    const FSoftObjectPath Path = TexturePath(SelectedId);
    const uint64 Ticket = Generation;
    const FName Expected = SelectedId;
    Request = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path,
        FStreamableDelegate::CreateWeakLambda(this,[this,Ticket,Expected,Path]()
        {
            if (!bOpen || Ticket != Generation || SelectedId != Expected) return;
            UE_MVVM_SET_PROPERTY_VALUE(Poster, TObjectPtr<UTexture2D>(Cast<UTexture2D>(Path.ResolveObject())));
            UE_MVVM_SET_PROPERTY_VALUE(bLoading, false);
        }));
    if (!Request) { UE_MVVM_SET_PROPERTY_VALUE(bLoading, false); }
}
