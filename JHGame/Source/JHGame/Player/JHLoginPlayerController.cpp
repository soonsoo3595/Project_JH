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
	JH_ASSERT(IsValid(LoginWidget), TEXT("로그인 위젯을 생성하지 못했습니다."));
	LoginWidget->Open();
}

void AJHLoginPlayerController::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (IsValid(LoginWidget))
	{
		LoginWidget->Unload();
		LoginWidget = nullptr;
	}

	Super::EndPlay(InEndPlayReason);
}
