#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NpcPersonaDataAsset.generated.h"

/**
 * NPC 페르소나 데이터 애셋.
 * 에디터에서 NPC별로 인스턴스를 만들어 relay 서버 /chat 요청에 사용합니다.
 */
UCLASS(BlueprintType)
class LLMPROEJCT_API UNpcPersonaDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	/** NPC 식별자 (relay 서버 npc_id). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NPC Persona")
	FString NpcId;

	/** 표시용 NPC 이름. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NPC Persona")
	FString NpcName;

	/** NPC 페르소나 (system 메시지). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NPC Persona", meta = (MultiLine = true))
	FString SystemPrompt;

	/** 추가 상황 정보 (선택, system에 덧붙음). 비워둘 수 있습니다. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "NPC Persona", meta = (MultiLine = true))
	FString Context;
};
