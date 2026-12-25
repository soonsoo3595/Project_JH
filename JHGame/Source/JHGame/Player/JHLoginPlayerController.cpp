#include "JHLoginPlayerController.h"
#include "Auth/JHAuthSubsystem.h"
#include "Game/JHSubsystem.h"
#include "UI/JHChatWidget.h"

AJHLoginPlayerController::AJHLoginPlayerController()
{
	bShowMouseCursor = true;
}

void AJHLoginPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalPlayerController() == false)
	{
		return;
	}

	LoginWidget = CreateWidget<UJHUserWidgetBase>(this, LoginWidgetClass);
	JH_ASSERT(IsValid(LoginWidget), TEXT("로그인 위젯을 생성하지 못했습니다."));
	UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	JH_ASSERT(IsValid(Auth), TEXT("화면 전환에 Auth 서브시스템이 필요합니다."));
	Auth->OnLoginCompleted.AddUObject(this, &AJHLoginPlayerController::HandleLoginCompleted);
	LoginWidget->Open();
}

void AJHLoginPlayerController::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	UJHAuthSubsystem* Auth = FJHSubsystem::Get<UJHAuthSubsystem>(this);
	if (IsValid(Auth))
	{
		Auth->OnLoginCompleted.RemoveAll(this);
	}
	if (IsValid(ChatWidget))
	{
		ChatWidget->Unload();
		ChatWidget = nullptr;
	}
	if (IsValid(LoginWidget))
	{
		LoginWidget->Unload();
		LoginWidget = nullptr;
	}

	Super::EndPlay(InEndPlayReason);
}

// 로그인 화면을 먼저 닫아야 대화 입력창이 포커스를 유지한다.
void AJHLoginPlayerController::HandleLoginCompleted(EJHStatusCode InStatusCode)
{
	if (InStatusCode != EJHStatusCode::Success || IsValid(LoginWidget) == false || LoginWidget->IsOpen() == false)
	{
		return;
	}

	if (IsValid(ChatWidget) == false)
	{
		ChatWidget = CreateWidget<UJHChatWidget>(this, ChatWidgetClass);
		if (IsValid(ChatWidget) == false)
		{
			UE_LOG(LogTemp, Error, TEXT("BP_Login_PlayerController에 WBP_Chat_Main을 지정해 주세요."));
			return;
		}
	}

	LoginWidget->Close();
	ChatWidget->Open();
}
