#pragma once

#include "Core/Session.h"
#include "Core/SendBuffer.h"
#include "Protocol/Enum.pb.h"
#include <google/protobuf/message_lite.h>

class TextPacket
{
public:
	static uint16 ReadId(const BYTE* buffer);
	static StatusCode MakeBuffer(Protocol::PacketId id, const google::protobuf::MessageLite& message, OUT SendBufferRef& buffer);
};
