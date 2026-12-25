#include "Core/StatusCode.h"
#include "Core/CoreMacro.h"
#include "Core/WinsockRuntime.h"
#include "Core/Service.h"
#include "Core/ThreadManager.h"
#include "Core/CoreTLS.h"
#include "Core/Memory.h"
#include "Core/Session.h"
#include "Server/TextServerSession.h"

void DoWorkerThread(ServerServiceRef& service)
{
	const uint32 dispatchTimeoutMs = 10;
	const uint64 jobTimeSliceMs = 10;

	while (true)
	{
		const StatusCode dispatchResult = service->Dispatch(dispatchTimeoutMs);
		if (dispatchResult != StatusCode::SC_SUCCESS && dispatchResult != StatusCode::SC_IOCP_WAIT_TIMEOUT)
		{
			LOG_ERROR("Server Dispatch Failed : %s", GetStatusMessage(dispatchResult));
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
		"logs/backend-server.log");
	if (logInitResult != StatusCode::SC_SUCCESS)
	{
		LOG_FATAL("서버 로그 초기화에 실패했습니다. 코드=%d (%s)",
			static_cast<int>(logInitResult), GetStatusMessage(logInitResult));
		return 1;
	}

	const WinsockRuntime winsockRuntime;
	const StatusCode winsockInitResult = winsockRuntime.GetSocketInitResult();
	if (winsockInitResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("서버 Winsock 초기화 실패: %s (오류: %d)", GetStatusMessage(winsockInitResult), winsockRuntime.GetWinsockError());
		return 1;
	}

	// ServerService
	NetAddress serverAddress;
	const StatusCode addressResult = serverAddress.SetAddress("127.0.0.1", 7777);
	CORE_ASSERT(addressResult == StatusCode::SC_SUCCESS);

	ServerServiceRef serverService = MakeShared<ServerService>(
		serverAddress,
		MakeShared<TextServerSession>,
		100
	);

	const StatusCode startResult = serverService->Start();
	if (startResult != StatusCode::SC_SUCCESS)
	{
		LOG_ERROR("서버 서비스 시작 실패: %s", GetStatusMessage(startResult));
		return 1;
	}

	// Thread
	int32 workerThreadCount = static_cast<int32>(std::thread::hardware_concurrency());
	if (workerThreadCount < 2)
	{
		workerThreadCount = 2;
	}

	for (int32 i = 0; i < workerThreadCount - 1; ++i)
	{
		GThreadManager->Launch([&serverService]()
			{
				DoWorkerThread(serverService);
			});
	}

	DoWorkerThread(serverService);
	GThreadManager->Join();

	return 0;
}
