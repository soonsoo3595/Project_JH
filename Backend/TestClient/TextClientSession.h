#pragma once

#include "Core/Session.h"
#include <string>

class TextClientSession : public PacketSession
{
public:
	StatusCode SendText(uint64 requestId, const std::string& text);

protected:
	void OnConnected() override;
	bool ProcessRecvPacket(BYTE* buffer, int32 length) override;
};
