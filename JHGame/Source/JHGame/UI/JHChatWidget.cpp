#include "UI/JHChatWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Chat/JHChatSubsystem.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Game/JHSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "Network/JHNetworkSubsystem.h"

#define LOCTEXT_NAMESPACE "JHChat"

void UJHChatWidget::OnLoad()
{
	JH_ASSERT(IsValid(Txt_Connection) && IsValid(Scr_Messages) && IsValid(Txt_Status)
		&& IsValid(Edt_Message) && IsValid(Btn_Send), TEXT("대화창의 필수 위젯을 연결해야 합니다."));

	UJHChatSubsystem* Chat = FJHSubsystem::Get<UJHChatSubsystem>(this);
	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(this);
	JH_ASSERT(IsValid(Chat) && IsValid(Network), TEXT("대화창에 Chat과 Network 서브시스템이 필요합니다."));

	Edt_Message->OnTextCommitted.AddUniqueDynamic(this, &UJHChatWidget::HandleMessageCommitted);
	Btn_Send->OnClicked.AddUniqueDynamic(this, &UJHChatWidget::SubmitMessage);
	Chat->OnTextSent.AddUObject(this, &UJHChatWidget::HandleTextSent);
	Chat->OnTextReceived.AddUObject(this, &UJHChatWidget::HandleTextReceived);
	Network->OnDisconnected.AddUObject(this, &UJHChatWidget::HandleDisconnected);

	bConnected = true;
	Txt_Connection->SetText(LOCTEXT("Connected", "서버 연결됨"));
	Txt_Status->SetText(LOCTEXT("LoggedIn", "로그인되었습니다."));
}

void UJHChatWidget::OnUnload()
{
	Edt_Message->OnTextCommitted.RemoveDynamic(this, &UJHChatWidget::HandleMessageCommitted);
	Btn_Send->OnClicked.RemoveDynamic(this, &UJHChatWidget::SubmitMessage);
	UJHChatSubsystem* Chat = FJHSubsystem::Get<UJHChatSubsystem>(this);
	if (IsValid(Chat))
	{
		Chat->OnTextSent.RemoveAll(this);
		Chat->OnTextReceived.RemoveAll(this);
	}
	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(this);
	if (IsValid(Network))
	{
		Network->OnDisconnected.RemoveAll(this);
	}
	bPending = false;
	bConnected = false;
}

void UJHChatWidget::OnOpen()
{
	APlayerController* Controller = GetOwningPlayer();
	JH_ASSERT(IsValid(Controller), TEXT("대화창의 소유 플레이어 컨트롤러가 필요합니다."));

	RefreshInput();
	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	if (Edt_Message->GetIsEnabled())
	{
		InputMode.SetWidgetToFocus(Edt_Message->GetCachedWidget());
	}
	Controller->bShowMouseCursor = true;
	Controller->SetInputMode(InputMode);
}

void UJHChatWidget::OnClose()
{
	APlayerController* Controller = GetOwningPlayer();
	if (IsValid(Controller) && IsValid(Controller->GetWorld()))
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->bShowMouseCursor = false;
	}
}

void UJHChatWidget::HandleMessageCommitted(const FText& InText, ETextCommit::Type InMethod)
{
	if (InMethod == ETextCommit::OnEnter)
	{
		SubmitMessage();
	}
}

// Enter와 전송 버튼은 같은 요청을 보낸다. 실패하면 입력한 내용을 남긴다.
void UJHChatWidget::SubmitMessage()
{
	if (IsOpen() == false || bConnected == false || bPending)
	{
		return;
	}

	UJHChatSubsystem* Chat = FJHSubsystem::Get<UJHChatSubsystem>(this);
	JH_ASSERT(IsValid(Chat), TEXT("대화 전송에 Chat 서브시스템이 필요합니다."));
	const EJHStatusCode Result = Chat->SendText(Edt_Message->GetText().ToString());
	bPending = Result == EJHStatusCode::Success;
	Txt_Status->SetText(bPending ? LOCTEXT("Sending", "전송 중…") : GetJHStatusMessage(Result));
	RefreshInput();
}

void UJHChatWidget::HandleTextSent(EJHStatusCode InStatusCode)
{
	if (bPending == false)
	{
		return;
	}

	bPending = false;
	if (InStatusCode == EJHStatusCode::Success)
	{
		Edt_Message->SetText(FText::GetEmpty());
		Txt_Status->SetText(LOCTEXT("Sent", "전송되었습니다."));
	}
	else
	{
		Txt_Status->SetText(GetJHStatusMessage(InStatusCode));
	}
	RefreshInput();
}

// 최근 100개만 남기고 새 메시지가 보이도록 스크롤한다.
void UJHChatWidget::HandleTextReceived(uint64 InSenderSessionId, const FString& InText)
{
	constexpr int32 MaxMessages = 100;
	if (Scr_Messages->GetChildrenCount() >= MaxMessages)
	{
		Scr_Messages->RemoveChildAt(0);
	}

	UTextBlock* Line = WidgetTree->ConstructWidget<UTextBlock>();
	Line->SetFont(Txt_Status->GetFont());
	Line->SetAutoWrapText(true);
	Line->SetMargin(FMargin(0.0f, 5.0f));
	Line->SetText(FText::Format(LOCTEXT("Message", "세션 {0}   {1}"),
		FText::AsNumber(InSenderSessionId, &FNumberFormattingOptions::DefaultNoGrouping()), FText::FromString(InText)));
	Scr_Messages->AddChild(Line);
	Scr_Messages->ScrollToEnd();
}

void UJHChatWidget::HandleDisconnected(EJHStatusCode InStatusCode)
{
	bConnected = false;
	bPending = false;
	Txt_Connection->SetText(LOCTEXT("Disconnected", "연결 끊김"));
	Txt_Connection->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.35f, 0.25f)));
	Txt_Status->SetText(GetJHStatusMessage(InStatusCode));
	RefreshInput();
}

void UJHChatWidget::RefreshInput()
{
	const bool bCanSend = bConnected && bPending == false;
	Edt_Message->SetIsEnabled(bCanSend);
	Btn_Send->SetIsEnabled(bCanSend);
	if (bCanSend && IsOpen())
	{
		Edt_Message->SetUserFocus(GetOwningPlayer());
	}
}

#undef LOCTEXT_NAMESPACE
