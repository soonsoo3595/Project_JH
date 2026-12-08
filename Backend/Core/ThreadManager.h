#pragma once

#include "Core/Lock.h"
#include "Core/Container.h"
#include "Core/Types.h"

#include <functional>
#include <thread>

// Join과 소멸은 관리 대상 워커 밖에서 호출하며 Launch와 동시에 실행하지 않는다.
class ThreadManager
{
public:
	ThreadManager();
	~ThreadManager();

	void Launch(std::function<void()> callback);
	void Join();

	static void InitTLS();
	static void DestroyTLS();
	static void DoGlobalQueueWork();
	static void DistributeReservedJobs();

private:
	USE_LOCK;
	Vector<std::thread> _threads;
};
