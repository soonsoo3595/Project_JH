#pragma once

#include "CoreMinimal.h"

#pragma push_macro("verify")
#undef verify

THIRD_PARTY_INCLUDES_START
#include "Enum.pb.h"
THIRD_PARTY_INCLUDES_END

#pragma pop_macro("verify")

struct JHPROTOCOL_API FJHProtocol
{
public:
	static bool					EncodeTextRequest(uint64 InRequestId, const FString& InText, TArray<uint8>& OutPayload);
	static bool					DecodeResponse(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, uint64& OutRequestId, bool& bOutSuccess);
	static bool					DecodeTextBroadcast(const TArray<uint8>& InPayload, uint64& OutSenderId, FString& OutText);
	static bool					IsValidPacketId(Protocol::PacketId InPacketId);
	static bool					IsServerPacketId(Protocol::PacketId InPacketId);
	static bool					IsResponsePacketId(Protocol::PacketId InPacketId);
	static bool					MakePacket(Protocol::PacketId InPacketId, const TArray<uint8>& InPayload, TArray<uint8>& OutPacket);
	static uint16				ReadPacketSize(const uint8* InHeader);
	static Protocol::PacketId	ReadPacketId(const uint8* InHeader);

public:
	static constexpr int32		HeaderSize = 4;
	static constexpr int32		MaxPacketSize = 6000;
};
