#include "JHProtocol.h"
#include "Containers/StringConv.h"

#pragma push_macro("verify")
#undef verify

THIRD_PARTY_INCLUDES_START
#include "Protocol.pb.h"
THIRD_PARTY_INCLUDES_END

#pragma pop_macro("verify")

static_assert(Protocol::PacketId_MIN >= 0 && Protocol::PacketId_MAX <= MAX_uint16, "패킷 ID는 uint16 범위여야 합니다.");

// 모든 생성 메시지가 공유하는 직렬화 경계다.
static bool SerializeMessage(const google::protobuf::MessageLite& InMessage, TArray<uint8>& OutPayload)
{
	OutPayload.Reset();
	const size_t Size = InMessage.ByteSizeLong();
	if (Size > FJHProtocol::MaxPacketSize - FJHProtocol::HeaderSize)
	{
		return false;
	}
	OutPayload.SetNumUninitialized(static_cast<int32>(Size));
	if (InMessage.SerializeToArray(OutPayload.GetData(), OutPayload.Num()) == false)
	{
		OutPayload.Reset();
		return false;
	}
	return true;
}

static bool DeserializeMessage(const TArray<uint8>& InPayload, google::protobuf::MessageLite& OutMessage)
{
	return OutMessage.ParseFromArray(InPayload.GetData(), InPayload.Num());
}

bool FJHProtocol::EncodeTextRequest(uint64 InRequestId, const FString& InText, TArray<uint8>& OutPayload)
{
	const FTCHARToUTF8 Utf8(*InText, InText.Len());
	Protocol::C_TEXT_REQUEST Request;
	Request.set_request_id(InRequestId);
	Request.set_text(Utf8.Get(), Utf8.Length());
	return SerializeMessage(Request, OutPayload);
}

bool FJHProtocol::DecodeResponse(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, uint64& OutRequestId, bool& bOutSuccess)
{
	if (IsResponsePacketId(InPacketId) == false)
	{
		return false;
	}
	Protocol::S_TEXT_RESULT Result;
	if (DeserializeMessage(InPayload, Result) == false || Protocol::TextResult_IsValid(Result.result()) == false)
	{
		return false;
	}
	OutRequestId = Result.request_id();
	bOutSuccess = Result.result() == Protocol::TEXT_RESULT_SUCCESS;
	return true;
}

bool FJHProtocol::DecodeTextBroadcast(const TArray<uint8>& InPayload, uint64& OutSenderId, FString& OutText)
{
	Protocol::S_TEXT_BROADCAST Broadcast;
	if (DeserializeMessage(InPayload, Broadcast) == false)
	{
		return false;
	}
	OutSenderId = Broadcast.sender_session_id();
	const FUTF8ToTCHAR Converted(Broadcast.text().data(), static_cast<int32>(Broadcast.text().size()));
	OutText = FString(Converted.Length(), Converted.Get());
	return true;
}

bool FJHProtocol::IsValidPacketId(Protocol::PacketId InPacketId)
{
	return Protocol::PacketId_IsValid(InPacketId) && InPacketId != Protocol::PACKET_ID_UNSPECIFIED;
}

bool FJHProtocol::IsServerPacketId(Protocol::PacketId InPacketId)
{
	return IsResponsePacketId(InPacketId) || InPacketId == Protocol::PACKET_ID_S_TEXT_BROADCAST;
}

bool FJHProtocol::IsResponsePacketId(Protocol::PacketId InPacketId)
{
	return InPacketId == Protocol::PACKET_ID_S_TEXT_RESULT;
}

bool FJHProtocol::MakePacket(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, TArray<uint8>& OutPacket)
{
	OutPacket.Reset();
	if (IsValidPacketId(InPacketId) == false || InPayload.Num() > MaxPacketSize - HeaderSize)
	{
		return false;
	}
	const int32 Size = HeaderSize + InPayload.Num();
	const uint16 PacketId = static_cast<uint16>(InPacketId);
	OutPacket.Reserve(Size);
	OutPacket.Add(static_cast<uint8>(Size & 0xff));
	OutPacket.Add(static_cast<uint8>(Size >> 8));
	OutPacket.Add(static_cast<uint8>(PacketId & 0xff));
	OutPacket.Add(static_cast<uint8>(PacketId >> 8));
	OutPacket.Append(InPayload);
	return true;
}

static uint16 ReadUInt16(const uint8* InData)
{
	return static_cast<uint16>(InData[0] | (static_cast<uint16>(InData[1]) << 8));
}

uint16 FJHProtocol::ReadPacketSize(const uint8* InHeader)
{
	return ReadUInt16(InHeader);
}

Protocol::PacketId FJHProtocol::ReadPacketId(const uint8* InHeader)
{
	return static_cast<Protocol::PacketId>(ReadUInt16(InHeader + 2));
}
