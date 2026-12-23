#include "JHLoginWidget.h"
#include "Auth/JHAuthSubsystem.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Game/JHSubsystem.h"

#define LOCTEXT_NAMESPACE "JHLogin"

void UJHLoginWidget::OnLoad()
{
	JH_ASSERT(IsValid(Edt_Email), TEXT("로그인 위젯에 이메일 입력창을 연결해야 합니다."));
	JH_ASSERT(IsValid(Edt_Password), TEXT("로그인 위젯에 비밀번호 입력창을 연결해야 합니다."));
	JH_ASSERT(IsValid(Btn_Login), TEXT("로그인 위젯에 로그인 버튼을 연결해야 합니다."));
	JH_ASSERT(IsValid(Txt_Status), TEXT("로그인 위젯에 상태 문구를 연결해야 합니다."));

	Edt_Email->OnTextCommitted.AddUniqueDynamic(this, &UJHLoginWidget::HandleEmailCommitted);
	Edt_Password->OnTextCommitted.AddUniqueDynamic(this, &UJHLoginWidget::HandlePasswordCommitted);
	Btn_Login->OnClicked.AddUniqueDynamic(this, &UJHLoginWidget::SubmitLogin);

	UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	JH_ASSERT(IsValid(Auth), TEXT("로그인 위젯에 Auth 서브시스템이 필요합니다."));
	if (Auth->OnLoginCompleted.IsBoundToObject(this) == false)
	{
		Auth->OnLoginCompleted.AddUObject(this, &UJHLoginWidget::HandleLoginCompleted);
	}
}

void UJHLoginWidget::OnUnload()
{
	UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	if (IsValid(Auth))
	{
		Auth->OnLoginCompleted.RemoveAll(this);
	}

	Edt_Email->OnTextCommitted.RemoveDynamic(this, &UJHLoginWidget::HandleEmailCommitted);
	Edt_Password->OnTextCommitted.RemoveDynamic(this, &UJHLoginWidget::HandlePasswordCommitted);
	Btn_Login->OnClicked.RemoveDynamic(this, &UJHLoginWidget::SubmitLogin);
}

void UJHLoginWidget::OnOpen()
{
	APlayerController* Controller = GetOwningPlayer();
	JH_ASSERT(IsValid(Controller), TEXT("로그인 위젯의 소유 플레이어 컨트롤러가 필요합니다."));

	RefreshLoginState();

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	if (Edt_Email->GetIsEnabled())
	{
		InputMode.SetWidgetToFocus(Edt_Email->GetCachedWidget());
	}
	Controller->bShowMouseCursor = true;
	Controller->SetInputMode(InputMode);
}

void UJHLoginWidget::OnClose()
{
	Edt_Password->SetText(FText::GetEmpty());

	APlayerController* Controller = GetOwningPlayer();
	if (IsValid(Controller) && IsValid(Controller->GetWorld()))
	{
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->bShowMouseCursor = false;
	}
}

void UJHLoginWidget::HandleEmailCommitted(const FText& InText, ETextCommit::Type InMethod)
{
	if (InMethod == ETextCommit::OnEnter)
	{
		Edt_Password->SetUserFocus(GetOwningPlayer());
	}
}

void UJHLoginWidget::HandlePasswordCommitted(const FText& InText, ETextCommit::Type InMethod)
{
	if (InMethod == ETextCommit::OnEnter)
	{
		SubmitLogin();
	}
}

void UJHLoginWidget::SubmitLogin()
{
	UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	if (IsValid(Auth) == false)
	{
		return;
	}

	const EJHStatusCode Result = Auth->RequestLogin(Edt_Email->GetText().ToString(), Edt_Password->GetText().ToString());
	if (Result != EJHStatusCode::AuthInvalidEmail && Result != EJHStatusCode::AuthMissingPassword)
	{
		Edt_Password->SetText(FText::GetEmpty());
	}
	RefreshLoginState();
	if (Result == EJHStatusCode::Success)
	{
		return;
	}

	Txt_Status->SetText(GetJHStatusMessage(Result));
	if (Result == EJHStatusCode::AuthInvalidEmail)
	{
		Edt_Email->SetUserFocus(GetOwningPlayer());
	}
	else if (Result == EJHStatusCode::AuthMissingPassword)
	{
		Edt_Password->SetUserFocus(GetOwningPlayer());
	}
}

void UJHLoginWidget::HandleLoginCompleted(const EJHStatusCode InStatusCode)
{
	if (IsOpen() == false)
	{
		return;
	}

	Edt_Password->SetText(FText::GetEmpty());
	RefreshLoginState();
	if (InStatusCode != EJHStatusCode::Success)
	{
		Txt_Status->SetText(GetJHStatusMessage(InStatusCode));
		Edt_Password->SetUserFocus(GetOwningPlayer());
	}
}

void UJHLoginWidget::RefreshLoginState()
{
	const UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	if (IsValid(Auth) == false)
	{
		return;
	}

	const bool bPending = Auth->IsLoginPending();
	const bool bLoggedIn = Auth->IsLoggedIn();
	const bool bCanEdit = bPending == false && bLoggedIn == false;
	Btn_Login->SetIsEnabled(bCanEdit);
	Edt_Email->SetIsEnabled(bCanEdit);
	Edt_Password->SetIsEnabled(bCanEdit);

	if (bPending)
	{
		Txt_Status->SetText(LOCTEXT("Pending", "로그인 요청을 처리하고 있습니다."));
	}
	else if (bLoggedIn)
	{
		Txt_Status->SetText(LOCTEXT("LoggedIn", "로그인되었습니다."));
	}
	else
	{
		Txt_Status->SetText(FText::GetEmpty());
	}
}

#undef LOCTEXT_NAMESPACE
