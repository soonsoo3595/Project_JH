#include "Chat/JHChatSubsystem.h"
#include "Containers/StringConv.h"
#include "Game/JHSubsystem.h"
#include "JHMessages.h"
#include "Network/JHNetworkSubsystem.h"
#include "Subsystems/SubsystemCollection.h"

void UJHChatSubsystem::Initialize(FSubsystemCollectionBase& InCollection)
{
	Super::Initialize(InCollection);
	UJHNetworkSubsystem* Network = InCollection.InitializeDependency<UJHNetworkSubsystem>();
	JH_ASSERT(IsValid(Network), TEXT("대화에 Network 서브시스템이 필요합니다."));
	Network->OnPacketReceived.AddUObject(this, &UJHChatSubsystem::HandlePacketReceived);
}

void UJHChatSubsystem::Deinitialize()
{
	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(GetGameInstance());
	if (IsValid(Network))
	{
		Network->OnPacketReceived.RemoveAll(this);
	}
	OnTextSent.Clear();
	OnTextReceived.Clear();
	Super::Deinitialize();
}

// 반환값은 요청 접수 결과다. 서버가 처리한 결과는 OnTextSent로 알린다.
EJHStatusCode UJHChatSubsystem::SendText(const FString& InText)
{
	JH_ASSERT_DEV(IsInGameThread(), TEXT("대화 전송은 게임 스레드에서 호출해야 합니다."));
	const FString Text = InText.TrimStartAndEnd();
	if (Text.IsEmpty())
	{
		return EJHStatusCode::ChatEmptyMessage;
	}

	const FTCHARToUTF8 Utf8(*Text, Text.Len());
	// uint64 번호와 문자열 길이에 필요한 Protobuf 헤더를 최대로 잡는다.
	constexpr int32 MaxFieldBytes = 14;
	if (Utf8.Length() > FJHProtocol::MaxPacketSize - FJHProtocol::HeaderSize - MaxFieldBytes)
	{
		return EJHStatusCode::NetworkPacketTooLarge;
	}

	UJHNetworkSubsystem* Network = FJHSubsystem::Get<UJHNetworkSubsystem>(GetGameInstance());
	JH_ASSERT(IsValid(Network), TEXT("대화에 Network 서브시스템이 필요합니다."));

	Protocol::C_TEXT_REQUEST Request;
	Request.set_text(Utf8.Get(), Utf8.Length());
	return Network->SendRequest(Protocol::PACKET_ID_C_TEXT_REQUEST, Protocol::PACKET_ID_S_TEXT_RESULT,
		Request, this, &UJHChatSubsystem::HandleTextResponse);
}

void UJHChatSubsystem::HandleTextResponse(EJHStatusCode InStatusCode, const Protocol::S_TEXT_RESULT* InResponse)
{
	if (InStatusCode != EJHStatusCode::Success)
	{
		OnTextSent.Broadcast(InStatusCode);
		return;
	}

	OnTextSent.Broadcast(InResponse->result() == Protocol::TEXT_RESULT_SUCCESS
		? EJHStatusCode::Success : EJHStatusCode::ChatSendRejected);
}

// 내 메시지도 방송으로 도착하므로 대화 목록은 여기서 받은 본문으로만 갱신한다.
void UJHChatSubsystem::HandlePacketReceived(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload)
{
	if (InPacketId != Protocol::PACKET_ID_S_TEXT_BROADCAST)
	{
		return;
	}

	Protocol::S_TEXT_BROADCAST Broadcast;
	if (FJHProtocol::DeserializeMessage(InPayload, Broadcast) == false)
	{
		return;
	}

	const FUTF8ToTCHAR Text(Broadcast.text().data(), static_cast<int32>(Broadcast.text().size()));
	OnTextReceived.Broadcast(Broadcast.sender_session_id(), FString(Text.Length(), Text.Get()));
}
