#pragma once

#include "CoreMinimal.h"

#pragma push_macro("verify")
#undef verify

THIRD_PARTY_INCLUDES_START
#include "Enum.pb.h"
#include "google/protobuf/message_lite.h"
THIRD_PARTY_INCLUDES_END

#pragma pop_macro("verify")

struct JHPROTOCOL_API FJHProtocol
{
public:
	static bool					SerializeMessage(const google::protobuf::MessageLite& InMessage, TArray<uint8>& OutPayload);
	static bool					DeserializeMessage(const TArray<uint8>& InPayload, google::protobuf::MessageLite& OutMessage);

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
