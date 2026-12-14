#include "JHLoginWidget.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"
#include "Internationalization/Regex.h"

#define LOCTEXT_NAMESPACE "JHLogin"

void UJHLoginWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	JH_ASSERT_DEV(Edt_Email != nullptr, TEXT("로그인 위젯에 이메일 입력창을 연결해야 합니다."));
	JH_ASSERT_DEV(Edt_Password != nullptr, TEXT("로그인 위젯에 비밀번호 입력창을 연결해야 합니다."));
	JH_ASSERT_DEV(Btn_Login != nullptr, TEXT("로그인 위젯에 로그인 버튼을 연결해야 합니다."));
	JH_ASSERT_DEV(Txt_Status != nullptr, TEXT("로그인 위젯에 상태 문구를 연결해야 합니다."));

	Edt_Email->OnTextCommitted.AddUniqueDynamic(this, &UJHLoginWidget::OnEmailCommitted);
	Edt_Password->OnTextCommitted.AddUniqueDynamic(this, &UJHLoginWidget::OnPasswordCommitted);
	Edt_Email->OnTextChanged.AddUniqueDynamic(this, &UJHLoginWidget::ClearStatus);
	Edt_Password->OnTextChanged.AddUniqueDynamic(this, &UJHLoginWidget::ClearStatus);
	Btn_Login->OnClicked.AddUniqueDynamic(this, &UJHLoginWidget::SubmitLogin);
}

void UJHLoginWidget::Open()
{
	APlayerController* Controller = GetOwningPlayer();
	JH_ASSERT_DEV(Controller != nullptr, TEXT("로그인 위젯의 소유 플레이어 컨트롤러가 필요합니다."));
	if (Controller == nullptr)
	{
		return;
	}

	Super::Open();

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetWidgetToFocus(Edt_Email->GetCachedWidget());
	Controller->SetInputMode(InputMode);
}

void UJHLoginWidget::Close()
{
	if (IsInViewport())
	{
		Edt_Password->SetText(FText::GetEmpty());
		Txt_Status->SetText(FText::GetEmpty());
	}

	Super::Close();
}

void UJHLoginWidget::OnEmailCommitted(const FText& Text, ETextCommit::Type Method)
{
	if (Method == ETextCommit::OnEnter)
	{
		Edt_Password->SetUserFocus(GetOwningPlayer());
	}
}

void UJHLoginWidget::OnPasswordCommitted(const FText& Text, ETextCommit::Type Method)
{
	if (Method == ETextCommit::OnEnter)
	{
		SubmitLogin();
	}
}

void UJHLoginWidget::ClearStatus(const FText& Text)
{
	Txt_Status->SetText(FText::GetEmpty());
}

void UJHLoginWidget::SubmitLogin()
{
	const FString Email = Edt_Email->GetText().ToString().TrimStartAndEnd();
	const FRegexPattern Pattern(TEXT("^[A-Za-z0-9_+%'-]+(?:\\.[A-Za-z0-9_+%'-]+)*@[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?(?:\\.[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?)+$"));
	FRegexMatcher Matcher(Pattern, Email);
	if (Matcher.FindNext() == false)
	{
		Txt_Status->SetText(LOCTEXT("InvalidEmail", "이메일 형식을 확인해 주세요."));
		Edt_Email->SetUserFocus(GetOwningPlayer());
		return;
	}

	const FText Password = Edt_Password->GetText();
	if (Password.IsEmptyOrWhitespace())
	{
		Txt_Status->SetText(LOCTEXT("MissingPassword", "비밀번호를 입력해 주세요."));
		Edt_Password->SetUserFocus(GetOwningPlayer());
		return;
	}

	// 서버 연동 전까지 자격 증명은 저장하거나 전송하지 않는다.
	Edt_Password->SetText(FText::GetEmpty());
	Txt_Status->SetText(LOCTEXT("Pending", "입력 확인 완료 · 서버에 전송하지 않았습니다."));
}

#undef LOCTEXT_NAMESPACE
