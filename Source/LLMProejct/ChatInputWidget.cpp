#include "ChatInputWidget.h"

#include "NpcCharacter.h"
#include "Components/EditableText.h"
#include "Components/TextBlock.h"

void UChatInputWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (MessageInput)
	{
		MessageInput->OnTextCommitted.AddDynamic(this, &UChatInputWidget::HandleTextCommitted);
	}

	if (TargetNpc)
	{
		TargetNpc->OnReply.AddDynamic(this, &UChatInputWidget::HandleNpcReply);
	}
}

void UChatInputWidget::NativeDestruct()
{
	if (MessageInput)
	{
		MessageInput->OnTextCommitted.RemoveDynamic(this, &UChatInputWidget::HandleTextCommitted);
	}

	if (TargetNpc)
	{
		TargetNpc->OnReply.RemoveDynamic(this, &UChatInputWidget::HandleNpcReply);
	}

	Super::NativeDestruct();
}

void UChatInputWidget::HandleTextCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	// 엔터로 커밋했을 때만 전송한다. (포커스 이탈 등 다른 커밋은 무시)
	if (CommitMethod != ETextCommit::OnEnter)
	{
		return;
	}

	if (TargetNpc)
	{
		TargetNpc->StartConversation(Text.ToString());
	}

	if (MessageInput)
	{
		MessageInput->SetText(FText::GetEmpty());
	}
}

void UChatInputWidget::HandleNpcReply(const FString& InReplyText)
{
	if (ReplyText)
	{
		ReplyText->SetText(FText::FromString(InReplyText));
	}
}
