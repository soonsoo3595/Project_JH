#include "JHLoginPlayerController.h"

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
	JH_ASSERT_DEV(LoginWidget != nullptr, TEXT("로그인 위젯을 생성하지 못했습니다."));
	if (LoginWidget)
	{
		LoginWidget->Open();
	}
}

void AJHLoginPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (LoginWidget)
	{
		LoginWidget->Close();
		LoginWidget = nullptr;
	}

	Super::EndPlay(EndPlayReason);
}
