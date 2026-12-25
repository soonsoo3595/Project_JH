#include "Core/StatusCode.h"
#include "Core/CoreMacro.h"
#include "Core/WinsockRuntime.h"
#include "Core/Service.h"
#include "Core/ThreadManager.h"
#include "Core/CoreTLS.h"
#include "Core/Memory.h"
#include "Core/Session.h"
#include "TestClient/TextClientSession.h"
#include <iostream>
#include <string>

void DoWorkerThread(ClientServiceRef& service)
{
	const uint32 dispatchTimeoutMs = 10;
	const uint64 jobTimeSliceMs = 10;

	while (true)
	{
		const StatusCode dispatchResult = service->Dispatch(dispatchTimeoutMs);
		if (dispatchResult != StatusCode::SC_SUCCESS && dispatchResult != StatusCode::SC_IOCP_WAIT_TIMEOUT)
		{
			LOG_ERROR("Client Dispatch Failed : %s", GetStatusMessage(dispatchResult));
		}

		ThreadManager::DistributeReservedJobs();
		// IOCP 대기 후 작업 큐에 사용할 시간 예산을 새로 설정한다.
		LEndTickCount = ::GetTickCount64() + jobTimeSliceMs;
		ThreadManager::DoGlobalQueueWork();
	}
}

int main()
{
	const StatusCode logInitResult = GLogger->Init(LogOutput::Console, LogLevel::Info,
		"logs/backend-test-client.log");
	if (logInitResult != StatusCode::SC_SUCCESS)
	{
		LOG_FATAL("테스트 클라이언트 로그 초기화에 실패했습니다. 코드=%d (%s)",
			static_cast<int>(logInitResult), GetStatusMessage(logInitResult));
		return 1;
	}

	const WinsockRuntime winsockRuntime;
	const StatusCode networkInitResult = winsockRuntime.GetSocketInitResult();
	if (networkInitResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("테스트 클라이언트 네트워크 초기화 실패: %s (Winsock 오류: %d)", GetStatusMessage(networkInitResult), winsockRuntime.GetWinsockError());
		return 1;
	}

	NetAddress serverAddress;
	const StatusCode addressResult = serverAddress.SetAddress("127.0.0.1", 7777);
	CORE_ASSERT(addressResult == StatusCode::SC_SUCCESS);

	std::shared_ptr<TextClientSession> textSession;
	ClientServiceRef clientService = MakeShared<ClientService>(
		serverAddress,
		[&textSession]() -> SessionRef
		{
			textSession = MakeShared<TextClientSession>();
			return textSession;
		},
		1
	);

	// 동시 디버깅 시작 시 서버가 Listen을 준비할 시간을 준다.
	if (::IsDebuggerPresent() != FALSE)
	{
		std::this_thread::sleep_for(std::chrono::seconds(1));
	}

	const StatusCode startResult = clientService->Start();
	if (startResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("클라이언트 서비스 시작 실패: %s", GetStatusMessage(startResult));
		return 1;
	}


	GThreadManager->Launch([&clientService]()
		{
			DoWorkerThread(clientService);
		});

	// Windows 콘솔 입력은 UTF-8로 읽는다. 리디렉션 입력도 UTF-8을 사용한다.
	(void)::SetConsoleCP(CP_UTF8);
	uint64 requestId = 1;
	std::string text;
	while (std::getline(std::cin, text))
	{
		const StatusCode sendResult = textSession->SendText(requestId++, text);
		if (sendResult != StatusCode::SC_SUCCESS)
		{
			LOG_ERROR("텍스트 요청 송신 실패: %s", GetStatusMessage(sendResult));
		}
	}

	GThreadManager->Join();

	return 0;
}
