#pragma once

#include "Core/Session.h"
#include "Core/SendBuffer.h"
#include <google/protobuf/message_lite.h>

// 통신 확인용 임시 패킷 ID. 본문의 문자열은 UTF-8이다.
enum class TextPacketId : uint16
{
	C_TEXT_REQUEST = 1000,
	S_TEXT_RESULT = 1001,
	S_TEXT_BROADCAST = 1002
};

class TextPacket
{
public:
	static uint16 ReadId(const BYTE* buffer);
	static StatusCode MakeBuffer(TextPacketId id, const google::protobuf::MessageLite& message, OUT SendBufferRef& buffer);
};
