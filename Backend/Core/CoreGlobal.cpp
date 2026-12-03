#include "Core/CoreGlobal.h"

#include "Core/Logger.h"
#include "Core/ThreadManager.h"
#include "Core/SendBuffer.h"
#include "Core/Memory.h"
#include "Core/DeadLockProfiler.h"
#include "Core/GlobalQueue.h"
#include "Core/JobTimer.h"

// 공통 객체의 소유권과 생성·소멸 순서는 이 클래스에서 관리한다.
class CoreGlobal final
{
public:
	CoreGlobal() = default;
	~CoreGlobal() = default;

	CoreGlobal(const CoreGlobal&) = delete;
	CoreGlobal& operator=(const CoreGlobal&) = delete;
	CoreGlobal(CoreGlobal&&) = delete;
	CoreGlobal& operator=(CoreGlobal&&) = delete;

	// 메모리 주소는 상수 초기화로 준비해 이후 멤버 생성 중에도 사용할 수 있다.
	static constexpr Memory* GetMemory(CoreGlobal& globals) noexcept
	{
		return &globals._memory;
	}

	Logger& GetLogger() noexcept
	{
		return _logger;
	}

	ThreadManager& GetThreadManager() noexcept
	{
		return _threadManager;
	}

	SendBufferManager& GetSendBufferManager() noexcept
	{
		return _sendBufferManager;
	}

	DeadLockProfiler& GetDeadLockProfiler() noexcept { return _deadLockProfiler; }
	GlobalQueue& GetGlobalQueue() noexcept { return _globalQueue; }
	JobTimer& GetJobTimer() noexcept { return _jobTimer; }

private:
	// 멤버는 선언 순서대로 생성되고 역순으로 소멸한다.
	Memory				_memory;
	Logger				_logger;
	DeadLockProfiler	_deadLockProfiler;
	SendBufferManager	_sendBufferManager;
	GlobalQueue			_globalQueue;
	JobTimer			_jobTimer;
	ThreadManager		_threadManager;
};

// 공통 객체를 한 인스턴스에 묶어 수명을 자동 관리한다.
static CoreGlobal coreGlobal;

// 소유권은 CoreGlobal에 있고 외부에는 접근용 포인터만 제공한다.
Memory* const				GMemory = CoreGlobal::GetMemory(coreGlobal);
Logger* const				GLogger = &coreGlobal.GetLogger();
ThreadManager* const		GThreadManager = &coreGlobal.GetThreadManager();
SendBufferManager* const	GSendBufferManager = &coreGlobal.GetSendBufferManager();
DeadLockProfiler* const		GDeadLockProfiler = &coreGlobal.GetDeadLockProfiler();
GlobalQueue* const			GGlobalQueue = &coreGlobal.GetGlobalQueue();
JobTimer* const				GJobTimer = &coreGlobal.GetJobTimer();

