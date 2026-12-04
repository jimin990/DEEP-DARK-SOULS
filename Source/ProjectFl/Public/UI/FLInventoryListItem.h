#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "FLInventoryListItem.generated.h"

UCLASS()
class PROJECTFL_API UFLInventoryListItem : public UObject
{
    GENERATED_BODY()

public:
    /*
    * TileView의 Entry에 들어갈 데이터
    */
    int32 SlotIndex = INDEX_NONE;

    int32 ItemCount = 0;
    
    // 실제 인벤토리 아이템 위치
    int32 InventoryIndex = 0;

    UPROPERTY()
    TObjectPtr<UTexture2D> ItemIcon;

    // 아이템 분류 추가
};