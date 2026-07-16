#include "LlmRelayClient.h"

#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	FString SerializeBody(const TSharedRef<FJsonObject>& Body)
	{
		FString Out;
		const TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
		FJsonSerializer::Serialize(Body, Writer);
		return Out;
	}

	// 응답 파싱. 서버 미도달(bWasSuccessful=false) 또는 JSON 파싱 실패 시 nullptr.
	// 서버는 항상 200이므로 여기서 HTTP 상태코드는 검사하지 않는다.
	TSharedPtr<FJsonObject> ParseJson(FHttpResponsePtr Response, bool bWasSuccessful)
	{
		if (!bWasSuccessful || !Response.IsValid())
		{
			return nullptr;
		}

		TSharedPtr<FJsonObject> Json;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Response->GetContentAsString());
		if (!FJsonSerializer::Deserialize(Reader, Json) || !Json.IsValid())
		{
			return nullptr;
		}
		return Json;
	}
}

void ULlmRelayClient::Chat(const FString& PlayerId, const FString& NpcId, const FString& SystemPrompt, const FString& Context, const FString& Message)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("player_id"), PlayerId);
	Body->SetStringField(TEXT("npc_id"), NpcId);
	Body->SetStringField(TEXT("system_prompt"), SystemPrompt);
	Body->SetStringField(TEXT("context"), Context);
	Body->SetStringField(TEXT("message"), Message);

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BaseUrl + TEXT("/chat"));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(SerializeBody(Body));

	const TWeakObjectPtr<ULlmRelayClient> WeakThis(this);
	const FString RequestedNpcId = NpcId;
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis, RequestedNpcId](FHttpRequestPtr, FHttpResponsePtr Response, bool bWasSuccessful)
		{
			ULlmRelayClient* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}

			const TSharedPtr<FJsonObject> Json = ParseJson(Response, bWasSuccessful);
			if (!Json.IsValid())
			{
				Self->OnChatResponse.Broadcast(FString(), false, 0, TEXT("request_failed"), RequestedNpcId);
				return;
			}

			FString Reply;
			Json->TryGetStringField(TEXT("reply"), Reply);

			bool bOk = false;
			Json->TryGetBoolField(TEXT("ok"), bOk);

			int32 TurnCount = 0;
			Json->TryGetNumberField(TEXT("turn_count"), TurnCount);

			// error는 성공 시 null이므로 TryGetStringField가 false를 반환하고 빈 문자열로 남는다.
			FString Error;
			Json->TryGetStringField(TEXT("error"), Error);

			FString NpcId;
			if (!Json->TryGetStringField(TEXT("npc_id"), NpcId))
			{
				NpcId = RequestedNpcId;
			}

			Self->OnChatResponse.Broadcast(Reply, bOk, TurnCount, Error, NpcId);
		});

	Request->ProcessRequest();
}

void ULlmRelayClient::Reset(const FString& PlayerId, const FString& NpcId)
{
	const TSharedRef<FJsonObject> Body = MakeShared<FJsonObject>();
	Body->SetStringField(TEXT("player_id"), PlayerId);
	Body->SetStringField(TEXT("npc_id"), NpcId);

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BaseUrl + TEXT("/reset"));
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetContentAsString(SerializeBody(Body));

	const TWeakObjectPtr<ULlmRelayClient> WeakThis(this);
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis](FHttpRequestPtr, FHttpResponsePtr Response, bool bWasSuccessful)
		{
			ULlmRelayClient* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}

			const TSharedPtr<FJsonObject> Json = ParseJson(Response, bWasSuccessful);
			bool bOk = false;
			if (Json.IsValid())
			{
				Json->TryGetBoolField(TEXT("ok"), bOk);
			}
			Self->OnResetResponse.Broadcast(bOk);
		});

	Request->ProcessRequest();
}

void ULlmRelayClient::Health()
{
	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(BaseUrl + TEXT("/health"));
	Request->SetVerb(TEXT("GET"));

	const TWeakObjectPtr<ULlmRelayClient> WeakThis(this);
	Request->OnProcessRequestComplete().BindLambda(
		[WeakThis](FHttpRequestPtr, FHttpResponsePtr Response, bool bWasSuccessful)
		{
			ULlmRelayClient* Self = WeakThis.Get();
			if (!Self)
			{
				return;
			}

			const TSharedPtr<FJsonObject> Json = ParseJson(Response, bWasSuccessful);
			bool bServer = false;
			bool bLlama = false;
			if (Json.IsValid())
			{
				Json->TryGetBoolField(TEXT("server"), bServer);
				Json->TryGetBoolField(TEXT("llama"), bLlama);
			}
			Self->OnHealthResponse.Broadcast(bServer, bLlama);
		});

	Request->ProcessRequest();
}
