// Fill out your copyright notice in the Description page of Project Settings.


#include "Auth/JHAuthSubsystem.h"
#include "Containers/StringView.h"
#include "Game/JHSubsystem.h"
#include "JHMessages.h"
#include "Network/JHNetworkSubsystem.h"
#include "Internationalization/Regex.h"

void UJHAuthSubsystem::Deinitialize()
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Auth 종료는 게임 스레드에서 수행해야 합니다."));
	bLoginPending = false;
	bLoggedIn = false;
	OnLoginCompleted.Clear();
	Super::Deinitialize();
}

EJHStatusCode UJHAuthSubsystem::RequestLogin(const FString& InEmail, const FString& InPassword)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("로그인 요청은 게임 스레드에서 호출해야 합니다."));
	if (bLoginPending)
	{
		return EJHStatusCode::AuthAlreadyPending;
	}

	const FString Email = InEmail.TrimStartAndEnd();
	const EJHStatusCode ValidationResult = ValidateLoginInput(Email, InPassword);
	if (ValidationResult != EJHStatusCode::Success)
	{
		return ValidationResult;
	}

	const EJHStatusCode SendResult = SendLoginRequest();
	bLoginPending = SendResult == EJHStatusCode::Success;
	return SendResult;
}

bool UJHAuthSubsystem::IsLoginPending() const
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Auth 상태는 게임 스레드에서 조회해야 합니다."));
	return bLoginPending;
}

bool UJHAuthSubsystem::IsLoggedIn() const
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Auth 상태는 게임 스레드에서 조회해야 합니다."));
	return bLoggedIn;
}

EJHStatusCode UJHAuthSubsystem::SendLoginRequest()
{
	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(GetGameInstance());
	JH_ASSERT(IsValid(Network), TEXT("Auth에 Network 서브시스템이 필요합니다."));

	Protocol::C_LOGIN_REQUEST Request;
	return Network->SendRequest(Protocol::PACKET_ID_C_LOGIN_REQUEST, Protocol::PACKET_ID_S_LOGIN_RESULT,
		Request, this, &UJHAuthSubsystem::HandleLoginResponse);
}

void UJHAuthSubsystem::HandleLoginResponse(const EJHStatusCode InStatusCode, const Protocol::S_LOGIN_RESULT* InResponse)
{
	if (InStatusCode != EJHStatusCode::Success)
	{
		HandleLoginCompleted(InStatusCode);
		return;
	}

	HandleLoginCompleted(InResponse->success() ? EJHStatusCode::Success : EJHStatusCode::AuthLoginRejected);
}

void UJHAuthSubsystem::HandleLoginCompleted(const EJHStatusCode InStatusCode)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("로그인 결과는 게임 스레드에서 전달해야 합니다."));
	if (bLoginPending == false)
	{
		return;
	}

	bLoginPending = false;
	bLoggedIn = InStatusCode == EJHStatusCode::Success;
	OnLoginCompleted.Broadcast(InStatusCode);
}

EJHStatusCode UJHAuthSubsystem::ValidateLoginInput(const FString& InEmail, const FString& InPassword) const
{
	const FRegexPattern Pattern(TEXT("^[A-Za-z0-9_+%'-]+(?:\\.[A-Za-z0-9_+%'-]+)*@[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?(?:\\.[A-Za-z0-9](?:[A-Za-z0-9-]*[A-Za-z0-9])?)+$"));
	FRegexMatcher Matcher(Pattern, InEmail);
	if (Matcher.FindNext() == false)
	{
		return EJHStatusCode::AuthInvalidEmail;
	}

	if (FStringView(InPassword).TrimStartAndEnd().IsEmpty())
	{
		return EJHStatusCode::AuthMissingPassword;
	}
	return EJHStatusCode::Success;
}

