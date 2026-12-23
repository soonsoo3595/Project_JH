// Fill out your copyright notice in the Description page of Project Settings.


#include "Auth/JHAuthSubsystem.h"
#include "Game/JHSubsystem.h"
#include "JHGame.h"
#include "JHProtocol.h"
#include "Network/JHNetworkSubsystem.h"
#include "Containers/StringView.h"
#include "Internationalization/Regex.h"
#include "Subsystems/SubsystemCollection.h"

void UJHAuthSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	Super::Initialize(InCollection);
	UJHNetworkSubsystem* Network = InCollection.InitializeDependency<UJHNetworkSubsystem>();
	JH_ASSERT(IsValid(Network), TEXT("Auth에 Network 서브시스템이 필요합니다."));
	Network->OnPacketReceived.AddUObject(this, &UJHAuthSubsystem::HandlePacketReceived);
}

void UJHAuthSubsystem::Deinitialize()
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("Auth 종료는 게임 스레드에서 수행해야 합니다."));
	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(GetGameInstance());
	if (IsValid(Network))
	{
		Network->OnPacketReceived.RemoveAll(this);
	}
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

	bLoginPending = true;
	const EJHStatusCode SendResult = SendLoginRequest(Email, InPassword);
	if (SendResult != EJHStatusCode::Success)
	{
		bLoginPending = false;
	}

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

EJHStatusCode UJHAuthSubsystem::SendLoginRequest(const FString& InEmail, const FString& InPassword)
{
	static_cast<void>(InEmail);
	static_cast<void>(InPassword);

	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(this);
	JH_ASSERT(IsValid(Network), TEXT("Auth에 Network 서브시스템이 필요합니다."));

	const FJHRequestCompleted Callback = FJHRequestCompleted::CreateUObject(this, &UJHAuthSubsystem::HandleLoginResponse);
	return Network->SendRequest(Protocol::PACKET_ID_C_TEXT_REQUEST, Protocol::PACKET_ID_S_TEXT_RESULT,
		[](uint64 InRequestId, TArray<uint8>& OutPayload)
		{
			return FJHProtocol::EncodeTextRequest(InRequestId, TEXT("로그인 패킷 전송 테스트"), OutPayload);
		}, Callback);
}

void UJHAuthSubsystem::HandleLoginResponse(const EJHStatusCode InStatusCode, bool bInSuccess)
{
	if (InStatusCode != EJHStatusCode::Success)
	{
		HandleLoginCompleted(InStatusCode);
		return;
	}

	HandleLoginCompleted(bInSuccess ? EJHStatusCode::AuthTestPacketConfirmed : EJHStatusCode::AuthTestPacketRejected);
}

void UJHAuthSubsystem::HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload)
{
	if (InPacketId != Protocol::PACKET_ID_S_TEXT_BROADCAST)
	{
		return;
	}

	uint64 SenderId = 0;
	FString Text;
	if (FJHProtocol::DecodeTextBroadcast(InPayload, SenderId, Text) == false)
	{
		UE_LOG(LogJHGame, Warning, TEXT("텍스트 전달 패킷을 역직렬화하지 못했습니다."));
		return;
	}
	UE_LOG(LogJHGame, Display, TEXT("텍스트 패킷 수신 (송신자 %llu): %s"), SenderId, *Text);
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

