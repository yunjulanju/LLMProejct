#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Types/SlateEnums.h"
#include "ChatInputWidget.generated.h"

class UEditableText;
class UTextBlock;
class ANpcCharacter;

/**
 * NPC 대화 입력 위젯의 C++ 베이스.
 * WBP_ChatInput을 이 클래스의 자식으로 만들고, 아래 이름의 위젯을 배치하면 자동 바인딩됩니다.
 *   - MessageInput : Editable Text Box (입력)
 *   - ReplyText    : Text Block (응답 표시)
 */
UCLASS()
class LLMPROEJCT_API UChatInputWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 대화 상대 NPC. Create Widget 시 지정(Expose on Spawn) 또는 인스턴스에서 편집. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "NPC", meta = (ExposeOnSpawn = true))
	TObjectPtr<ANpcCharacter> TargetNpc;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** 입력창. WBP에서 같은 이름의 Editable Text Box와 바인딩됩니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableText> MessageInput;

	/** 응답 표시. WBP에서 같은 이름의 Text Block과 바인딩됩니다. */
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReplyText;

private:
	UFUNCTION()
	void HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UFUNCTION()
	void HandleNpcReply(const FString& InReplyText);
};
