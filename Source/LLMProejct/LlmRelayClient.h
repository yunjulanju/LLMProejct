#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "LlmRelayClient.generated.h"

/** POST /chat 응답. 서버는 항상 HTTP 200이며, 성공 여부는 bOk로 판단합니다. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnChatResponse, const FString&, Reply, bool, bOk, int32, TurnCount, const FString&, Error, const FString&, NpcId);

/** POST /reset 응답. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnResetResponse, bool, bOk);

/** GET /health 응답. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHealthResponse, bool, bServer, bool, bLlama);

/**
 * relay 서버(/chat, /reset, /health)를 FHttpModule로 호출하는 게임 인스턴스 서브시스템.
 * 각 호출은 비동기이며, 결과는 대응하는 BlueprintAssignable 델리게이트로 전달됩니다.
 * 스펙: docs/ue5-integration.md
 */
UCLASS()
class LLMPROEJCT_API ULlmRelayClient : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** relay 서버 주소. 기본값 http://127.0.0.1:8000 */
	UPROPERTY(BlueprintReadWrite, Category = "LLM Relay")
	FString BaseUrl = TEXT("http://127.0.0.1:8000");

	/** /chat 응답 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "LLM Relay")
	FOnChatResponse OnChatResponse;

	/** /reset 응답 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "LLM Relay")
	FOnResetResponse OnResetResponse;

	/** /health 응답 시 브로드캐스트. */
	UPROPERTY(BlueprintAssignable, Category = "LLM Relay")
	FOnHealthResponse OnHealthResponse;

	/** NPC와 한 턴 대화합니다. Context는 선택(빈 문자열 허용). 결과는 OnChatResponse. */
	UFUNCTION(BlueprintCallable, Category = "LLM Relay")
	void Chat(const FString& PlayerId, const FString& NpcId, const FString& SystemPrompt, const FString& Context, const FString& Message);

	/** (PlayerId, NpcId)의 대화 히스토리를 초기화합니다. 결과는 OnResetResponse. */
	UFUNCTION(BlueprintCallable, Category = "LLM Relay")
	void Reset(const FString& PlayerId, const FString& NpcId);

	/** 서버와 llama.cpp 상태를 확인합니다. 결과는 OnHealthResponse. */
	UFUNCTION(BlueprintCallable, Category = "LLM Relay")
	void Health();
};
