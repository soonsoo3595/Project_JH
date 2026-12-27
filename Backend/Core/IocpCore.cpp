#include "Core/IocpCore.h"

#include "Core/IocpEvent.h"
#include "Core/Logger.h"

IocpCore::IocpCore()
{
	const StatusCode result = Init();
	if (result != StatusCode::SC_SUCCESS)
	{
		const DWORD nativeError = ::GetLastError();
		LOG_ERROR("IOCP 초기화 실패: %s (Windows 오류: %lu)", GetStatusMessage(result), nativeError);
	}
}

IocpCore::~IocpCore()
{
	const StatusCode result = Close();
	if (result != StatusCode::SC_SUCCESS)
	{
		const DWORD nativeError = ::GetLastError();
		LOG_ERROR("IOCP 해제 실패: %s (Windows 오류: %lu)", GetStatusMessage(result), nativeError);
	}
}

StatusCode IocpCore::Register(IocpObjectRef iocpObject) const
{
	if (_handle == INVALID_HANDLE_VALUE)
	{
		return StatusCode::SC_IOCP_NOT_INITIALIZED;
	}

	if (iocpObject == nullptr)
	{
		return StatusCode::SC_IOCP_INVALID_OBJECT;
	}

	const HANDLE handle = iocpObject->GetHandle();
	if (handle == INVALID_HANDLE_VALUE)
	{
		return StatusCode::SC_NET_INVALID_SOCKET;
	}

	if (::CreateIoCompletionPort(handle, _handle, 0, 0) == nullptr)
	{
		return StatusCode::SC_IOCP_REGISTER_FAILED;
	}

	return StatusCode::SC_SUCCESS;
}

StatusCode IocpCore::Dispatch(uint32 timeoutMs) const
{
	if (_handle == INVALID_HANDLE_VALUE)
	{
		return StatusCode::SC_IOCP_NOT_INITIALIZED;
	}

	DWORD numOfBytes = 0;
	ULONG_PTR key = 0;
	OVERLAPPED* overlapped = nullptr;

	// GetQueuedCompletionStatus가 FALSE를 반환한다고 아무런 이벤트가 없다는 의미는 아니다. 실패한 I/O의 완료일 수 있다.
	const BOOL succeeded =
		::GetQueuedCompletionStatus(_handle, OUT & numOfBytes, OUT & key, OUT & overlapped, timeoutMs);
	const DWORD error = succeeded != FALSE ? ERROR_SUCCESS : ::GetLastError();

	if (overlapped == nullptr)
	{
		// 수동 알림은 이벤트가 없을 수 있다.
		if (succeeded != FALSE)
		{
			return StatusCode::SC_SUCCESS;
		}
		return error == WAIT_TIMEOUT ? StatusCode::SC_IOCP_WAIT_TIMEOUT : StatusCode::SC_IOCP_WAIT_FAILED;
	}

	// FALSE여도 이벤트가 있으면 실패한 I/O의 완료이므로 소유 객체에 전달한다.
	IocpEvent* iocpEvent = static_cast<IocpEvent*>(overlapped);
	IocpObjectRef iocpObject = iocpEvent->GetOwner();
	if (iocpObject == nullptr)
	{
		return StatusCode::SC_IOCP_INVALID_OBJECT;
	}

	// 지역 참조로 콜백 동안 수명을 보장한다. 콜백은 새 I/O의 소유자를 다시 설정할 수 있다.
	iocpEvent->SetOwner(nullptr);
	_dispatchCount.fetch_add(1);
	iocpObject->BeginDispatch(iocpEvent);
	iocpObject->Dispatch(iocpEvent, numOfBytes, error);
	iocpObject->EndDispatch(iocpEvent);
	_dispatchCount.fetch_sub(1);
	return succeeded != FALSE ? StatusCode::SC_SUCCESS : StatusCode::SC_IOCP_IO_FAILED;
}

StatusCode IocpCore::Init(uint32 concurrentThreadCount)
{
	if (_handle != INVALID_HANDLE_VALUE)
	{
		return StatusCode::SC_IOCP_ALREADY_INITIALIZED;
	}

	const HANDLE handle = CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, concurrentThreadCount);
	if (handle == nullptr)
	{
		return StatusCode::SC_IOCP_CREATE_FAILED;
	}

	_handle = handle;
	return StatusCode::SC_SUCCESS;
}

StatusCode IocpCore::Close()
{
	if (_handle == INVALID_HANDLE_VALUE)
	{
		return StatusCode::SC_SUCCESS;
	}

	if (CloseHandle(_handle) == FALSE)
	{
		return StatusCode::SC_IOCP_CLOSE_FAILED;
	}

	_handle = INVALID_HANDLE_VALUE;
	return StatusCode::SC_SUCCESS;
}
