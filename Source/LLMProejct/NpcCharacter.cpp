#include "NpcCharacter.h"

#include "NpcPersonaDataAsset.h"
#include "LlmRelayClient.h"
#include "Engine/GameInstance.h"

namespace
{
	// player_id는 아직 플레이어 식별 체계가 없어 임시 고정값을 사용한다.
	const FString FallbackPlayerId = TEXT("player_local");
}

void ANpcCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULlmRelayClient* Relay = GameInstance->GetSubsystem<ULlmRelayClient>())
		{
			Relay->OnChatResponse.AddDynamic(this, &ANpcCharacter::HandleChatResponse);
		}
	}
}

void ANpcCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (ULlmRelayClient* Relay = GameInstance->GetSubsystem<ULlmRelayClient>())
		{
			Relay->OnChatResponse.RemoveDynamic(this, &ANpcCharacter::HandleChatResponse);
		}
	}

	Super::EndPlay(EndPlayReason);
}

void ANpcCharacter::StartConversation(FString PlayerMessage)
{
	if (!Persona)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ANpcCharacter] %s: Persona가 지정되지 않아 대화를 시작할 수 없습니다."), *GetName());
		return;
	}

	UGameInstance* GameInstance = GetGameInstance();
	ULlmRelayClient* Relay = GameInstance ? GameInstance->GetSubsystem<ULlmRelayClient>() : nullptr;
	if (!Relay)
	{
		UE_LOG(LogTemp, Warning, TEXT("[ANpcCharacter] %s: ULlmRelayClient 서브시스템을 찾을 수 없습니다."), *GetName());
		return;
	}

	Relay->Chat(FallbackPlayerId, Persona->NpcId, Persona->SystemPrompt, Persona->Context, PlayerMessage);
}

void ANpcCharacter::HandleChatResponse(const FString& Reply, bool bOk, int32 TurnCount, const FString& Error, const FString& NpcId)
{
	// OnChatResponse는 서브시스템에 하나뿐이라 모든 NPC가 함께 수신한다.
	// 내 Persona의 NpcId와 일치하는 응답만 처리한다.
	if (!Persona || NpcId != Persona->NpcId)
	{
		return;
	}

	if (bOk)
	{
		OnNpcReplyReceived(Reply);
		OnReply.Broadcast(Reply);
		return;
	}

	if (Error == TEXT("llm_timeout"))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ANpcCharacter] %s: llama.cpp 응답 시간 초과 (llm_timeout)"), *NpcId);
	}
	else if (Error == TEXT("llm_unavailable"))
	{
		UE_LOG(LogTemp, Warning, TEXT("[ANpcCharacter] %s: llama.cpp 연결 실패/비정상 응답 (llm_unavailable)"), *NpcId);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[ANpcCharacter] %s: 대화 실패 (error=%s)"), *NpcId, *Error);
	}
}
