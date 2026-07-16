#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "NpcCharacter.generated.h"

class UNpcPersonaDataAsset;

/** 응답 성공 시 브로드캐스트되는 Event Dispatcher. UI 위젯 등이 바인딩해 사용합니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnNpcReply, const FString&, ReplyText);

UCLASS()
class LLMPROEJCT_API ANpcCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	/** 이 NPC의 페르소나. 에디터에서 지정합니다. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC")
	TObjectPtr<UNpcPersonaDataAsset> Persona;

	/** 응답 성공 시 브로드캐스트. 위젯에서 바인딩해 응답 표시에 사용합니다. */
	UPROPERTY(BlueprintAssignable, Category = "NPC")
	FOnNpcReply OnReply;

	/** 플레이어 메시지로 한 턴 대화를 시작합니다. 결과는 OnNpcReplyReceived로 전달됩니다. */
	UFUNCTION(BlueprintCallable, Category = "NPC")
	void StartConversation(FString PlayerMessage);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** relay 응답을 받았을 때 위젯 표시 등을 처리하도록 Blueprint에 던지는 이벤트. */
	UFUNCTION(BlueprintImplementableEvent, Category = "NPC")
	void OnNpcReplyReceived(const FString& ReplyText);

private:
	/**
	 * OnChatResponse 바인딩 핸들러.
	 * 시그니처는 델리게이트(Reply, bOk, TurnCount, Error, NpcId)와 정확히 일치해야 합니다.
	 */
	UFUNCTION()
	void HandleChatResponse(const FString& Reply, bool bOk, int32 TurnCount, const FString& Error, const FString& NpcId);
};
