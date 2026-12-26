# Project JH 코딩 규약

최종 갱신: 2026-12-15 (Asia/Seoul)
상태: 이전 프로젝트 규약에서 적용 가능한 항목을 옮긴 초기 문서. 확정 규칙과 제안을 구분한다.

## 적용 범위

- 사용자 요청으로 이전 프로젝트 코드를 이식할 때는 원본 구성·함수·접근 범위를 최대한 유지한다. 현재 프로젝트 규칙과 사용자가 명시한 변경 범위에 맞춰 적용한다.

- 코드 주석의 `CHECK`는 사용자가 에이전트에게 해당 내용을 확인·검토하고 답변하도록 남긴 요청이다. 자동 코드 수정 승인은 아니며, 수정에는 기존 사용자 코드 보호·명시적 승인 규칙을 적용한다.

- 사용자가 직접 수정한 코드에 추가 변경이 필요하면 이유를 설명하고 먼저 질문하여 승인을 받는다. 사용자 지정 수정 범위만 처리하며 관련 없는 사용자 코드 정리를 함께 수행하지 않는다. CMake·StatusCode 관리 위임도 이 보호 원칙을 대체하지 않는다.

- 독립 C++17 백엔드와 UE C++·Blueprint를 구분한다. UE 타입 접두사·UObject 규칙은 백엔드에 적용하지 않는다.
- `.Build.cs`·`.Target.cs`는 UnrealBuildTool용 C#으로 UE 관례를 따른다. 이전 프로젝트의 C# 백엔드·런처 규칙은 승계하지 않는다.
- 기존·외부 코드의 출처와 권리 표기를 보존한다. 작업과 무관한 일괄 서식·이름 변경은 하지 않는다.
- 아래 미확정 제안은 사용자 선택 전 확정 규칙으로 적용하지 않는다. 이 문서는 구현·formatter·CI·리팩터링 시작 승인이 아니다.

## 이전 문서에서 승계한 사용자 확정 규칙

- 2026-12-01 Assert 분류에 따라 타입·sizeof·alignof·고정 상수 조건은 CORE_STATIC_ASSERT, 실행 시점의 내부 전제는 CORE_ASSERT로 검사한다. 필수 함수 호출은 먼저 실행하고 반환값만 검사한다. 정상 실행 중 발생할 수 있는 실패는 StatusCode로 처리하며 서버·클라이언트 Main의 Start 실패는 로그 후 종료 코드 1로 반환한다. 실행 인자인 세션 정원·버퍼 용량·풀 인덱스는 런타임 검사 대상이다.

- 2026-11-26 사용자 기준으로 std::move는 꼭 필요한 경우에만 사용한다. 현재 복사 가능한 shared_ptr·weak_ptr·std::function 보관·전달은 복사를 사용한다. Xnew/MakeShared/ObjectPool·범용 멤버 작업의 인자 전달과 이동 전용 타입 지원에 필요한 std::forward는 유지한다. LockQueue의 현재 사용 계약은 복사 가능한 값 보관이다.

- 2026-11-22 사용자 요청으로 CoreMacro.h의 CORE_ASSERT(expr)를 제공한다. Debug·Release에서 NDEBUG와 무관하게 조건을 한 번 평가하고 실패 시 식·파일·줄을 stderr에 출력·flush한 뒤 abort한다. 내부 전제 위반에 사용하며 예상 가능한 운영 실패는 기존 StatusCode 정책을 따른다. 같은 날 후속 사용자 승인으로 Core/Server의 기존 assert 24곳을 CORE_ASSERT로 전환했다. 컴파일 시점 검사는 CORE_STATIC_ASSERT(expr, message)를 사용하며 표준 static_assert((expr), message)로 확장된다. Types.h의 실수 비트수 검사 두 곳도 이 표기로 전환했다. 일반 assert는 NDEBUG에서 제거되므로 필수 실행·상태 변경을 넣지 않는다.

- bool 부정은 `!Condition` 대신 `Condition == false`로 명시한다. 긍정 비교를 명시할 때는 `Condition == true`를 사용한다. 수치·enum 비교를 불필요하게 bool 비교로 감싸지 않는다.
- UObject 계열 포인터의 사용 가능 여부는 `IsValid(Object)`로 검사한다. 부정 분기는 `IsValid(Object) == false`로 작성한다. 일반 C++ 포인터에는 UObject용 `IsValid`를 적용하지 않는다.
- 에디터에서 개발자가 반드시 사전 할당하는 에셋은 개발 단계에서 필수 할당과 타입을 확인한다. 설정 누락을 처리하려고 런타임의 반복 검사·대체 동작을 추가하지 않는다. check/ensure의 구체적인 선택과 검사 위치는 별도 논의한다.
- 사전 할당 에셋과 런타임에 생성·교체·파괴되는 객체를 구분한다. 런타임 UObject의 유효성 검사는 필요한 사용 시점에 수행한다.

이전 프로젝트의 `LogWuwa` 로그 카테고리는 승계하지 않는다. Project JH의 로그 카테고리는 미확정이다.

## 이번 논의에서 확정한 규칙

- 2026-10-31 사용자 결정에 따라 개발자가 보장하는 내부 전제 조건은 확인하되 운영용 복구 분기를 추가하지 않는다. 2026-11-22 최신 승인으로 Core/Server의 내부 전제 검사는 Release에서도 실행되는 CORE_ASSERT를 사용한다. 예상 가능한 실행 중 실패는 StatusCode로 전달한다. 현재 최대 세션 수 양수 조건은 Service 생성자의 CORE_ASSERT(maxSessionCount > 0), 실제 정원 초과는 SC_SERVICE_SESSION_LIMIT_REACHED로 구분한다. 이 결정만으로 다른 기존 API를 일괄 변경하지 않는다.

- 2026-10-24 최신 사용자 결정에 따라 프로젝트 빌드 설정은 C++17로 유지하되 직접 작성하는 코드는 C++11 문법·표준 라이브러리 범위를 사용한다. 기존 코드도 이번 명시 요청으로 정리했다. C++17의 string_view·filesystem·nodiscard는 사용하지 않는다. 문자열은 API 계약에 따라 const String&·const std::string& 또는 const char*로 받고 쓰기 버퍼는 크기를 확보한 뒤 &buffer[0]으로 접근한다. 컴파일러·도구의 언어 설정과 UTF-8 문자열 규칙은 변경하지 않는다. 구현 완료 상태와 최종 API는 status.md를 따른다.

- 코드 식별자는 영어로 작성하고 프로젝트 설명 주석과 진단 로그는 한국어로 작성한다. 외부 코드의 기존 주석은 보존한다.
- 2026-10-24 사용자 선호에 따라 `try-catch`는 가급적 지양한다. 일반적으로 예상 가능한 실패는 반환값·오류 코드로 처리하고 자원 정리는 RAII를 사용한다. 예외를 처리할 필요가 있는 경계에서만 `try-catch`를 사용한다. 예외 전면 금지나 `/EHsc` 제거·컴파일러 예외 비활성화를 의미하지 않으며 기존 오류 처리 계약의 일괄 변경은 별도 구현 요청 범위에서 진행한다.
- 업무상 실패를 판단해야 하는 백엔드 작업은 공통 `enum class StatusCode : int32`로 결과를 반환한다. 열거 항목은 `SC_` 접두사의 대문자 스네이크 표기이며 성공은 `StatusCode::SC_SUCCESS = 0`이다. 2026-10-29 최신 사용자 결정으로 번호 대역·기존 번호 고정 규칙을 폐기한다. SC_SUCCESS=0만 명시하고 나머지는 선언 순서대로 자동 증가한다. 항목 이름과 종류별 주석은 유지한다. 지역 변수는 기존 camelCase를 유지한다. 필요한 오류부터 추가하고 `GetStatusMessage()`로 한국어 설명을 제공한다. 단순 상태 판단은 bool, 값 조회와 Winsock 원본 오류 조회는 기존 반환형을 유지한다. C++11 범위에 맞춰 `[[nodiscard]]`는 제거했으며 호출자는 성공·실패를 명시적으로 확인한다. 로거는 초기화에만 StatusCode를 사용하고 `SetMinimumLevel()`·`Log()`·`Write()`·로그 매크로는 void로 호출한다. 단순 진단 출력에 오류 코드·공개 진단 구조체를 일괄 요구하지 않는다. 나머지 API 적용은 해당 구현 범위에서 진행하며 오류 반환값은 확인한다.
- 2026-10-24 사용자 결정에 따라 직접 작성하는 프로젝트 C++ 코드에 자체 named namespace와 익명 namespace를 사용하지 않는다. 기존 `jh`·`jh::detail`과 이를 보완하던 using 별칭은 제거한다. 파일 내부 전용 함수·객체는 `.cpp`의 `static`으로 범위를 제한한다. `using namespace std`는 사용하지 않고 표준 라이브러리는 `std::`로 명시한다. 표준·엔진·외부·생성 코드의 namespace는 유지하며 해당 API가 요구하는 한정 이름을 사용한다.
- `auto`는 람다·장황한 반복자 등 타입을 직접 쓰기 어려운 경우로 제한한다. 단순히 초기화식에서 타입이 드러난다는 이유만으로 일반 변수에 확대하지 않는다.
- 게임 규칙·서버 판정·네트워크 로직은 C++로 구현한다. 에셋 연결·기본값·UI·표현에는 Blueprint를 허용한다.
- 2026-12-14 사용자 승인 UI 작업 방식은 UMG 디자이너에서 배치·스타일을 구성하고 C++의 `BindWidget`으로 동작을 연결하는 것이다.
- 2026-10-23 사용자 결정에 따라 직접 작성하는 C++ 소스·헤더는 UTF-8 BOM으로 저장한다. 기존 UTF-16 규칙을 대체한다. 문서·CMake·JSON·`.proto`는 UTF-8을 사용하며 BOM 여부는 각 도구 요구사항을 따른다. 생성·외부 코드의 형식은 임의로 변환하지 않는다.
- 백엔드 내부의 일반 텍스트는 UTF-8로 다룬다. 프로젝트 `String`은 StlAllocator<char>를 사용하는 basic_string이며 std::string과 다른 타입이다. std::string API 경계에서는 명시적으로 변환한다. Protobuf `string`과 로그 파일도 UTF-8을 사용한다. 패킷 원시 데이터는 텍스트와 구분한 바이트 버퍼로 다룬다.
- UTF-16이 필요한 Windows API 및 UE 문자열 타입과는 경계에서 명시적으로 변환한다. `wchar_t` 메모리를 패킷 문자열로 그대로 전송하지 않는다. 콘솔 출력은 공통 로거의 출력 대상 처리로 다루며 시스템 전체 코드 페이지 변경을 요구하지 않는다. 현재 백엔드 로거는 실제 콘솔에 UTF-16 `WriteConsoleW`, 파일·파이프에는 UTF-8을 사용한다. 구현 범위와 제한은 `status.md` 및 `Backend/README.md`를 따른다.
- 소스 저장 인코딩과 실행 문자열 인코딩은 별개다. 기존 파일·Git 인코딩 속성·컴파일 옵션을 새 규칙으로 맞추는 실제 변경과 검증은 별도 구현 요청 범위에서 수행한다.

## 백엔드 이름·서식 — 확정

- JobQueue::Execute는 실행 동안 shared_from_this() 참조를 유지해 콜백이 마지막 외부 참조를 해제해도 큐 수명을 보장한다. 두 제품 Main의 워커는 유한 IOCP 대기 10ms 후 예약 작업 배분·현재 시각 기준 10ms 작업 예산 설정·전역 큐 실행을 수행하며 대기 타임아웃을 정상 처리한다.

- SendBufferManager::Pop의 청크 shared_ptr 제어 블록은 원본 구조에 맞춰 표준 할당자를 사용한다. 청크 객체의 Xnew·반환 삭제자·캐시 수명 계약은 유지한다. 일반 MakeShared도 2026-12-07 사용자 선택에 따라 제어 블록은 표준 할당자를 사용한다. ObjectPool 제어 블록은 아래 최신 계약을 따른다.

- 2026-11-25 승인 범위의 Logger/Service/SendBufferManager/ThreadManager/Session은 USE_LOCK 기반 읽기·쓰기 잠금을 사용한다. 상태 변경·파일 출력 구간은 WRITE_LOCK, 잠금이 필요한 읽기 전용 구간은 READ_LOCK으로 구분한다. 불변 getter·Join의 기존 호출 전제는 유지한다. DeadLockProfiler 내부는 자기 진단 재진입을 피하기 위해 표준 Mutex를 유지하며 Lock 실패 진단은 Logger를 거치지 않고 stderr로 출력한다. TLS는 LLockStack을 LSendBufferChunk보다 먼저 정의해 청크 반납 시 잠금 스택이 살아 있도록 한다. Types의 표준 동기화 별칭은 유지한다.

- Job 콜백은 예외를 전파하지 않으며 같은 JobQueue의 Execute를 직접 동시에 호출하지 않는다. ClearJobs는 Push/Execute 중단·GlobalQueue 참조 정리 후 호출한다. main 반환 전 새 작업·예약 중단, 워커 합류, GJobTimer->Clear(), GGlobalQueue->Clear(), 보유 큐 ClearJobs 순서로 정리한다. 작업 참조 정리는 타입별 ObjectPool과 CoreGlobal의 수명이 유효한 main 반환 전에 완료한다. DeadLockProfiler 자동 진단은 Debug이며 타입 이름 단위·읽기/쓰기 미구분 한계를 따른다.

- CoreGlobal은 Memory → Logger → DeadLockProfiler → SendBufferManager → GlobalQueue → JobTimer → ThreadManager 순서로 멤버를 생성하고 역순으로 소멸한다. PoolAllocator는 상수 초기화된 재할당 불가 GMemory 포인터로 접근한다. Memory::GetInstance는 사용하지 않는다. Memory 내부 컨테이너는 표준 할당자로 초기화하며 다른 번역 단위의 임의 전역 객체 생성 순서는 보장하지 않는다. 모든 외부 버퍼·TLS 참조를 반납하고 워커를 합류시킨 후 CoreGlobal을 소멸한다.

- ObjectPool<T>는 Pop으로 생성하고 Push로 소멸·반환하며 new/delete·Xnew/Xdelete와 혼용하지 않는다. ObjectPool<T>::MakeShared는 Push 삭제자와 표준 할당자 제어 블록을 사용한다. 타입별 정적 s_allocSize/s_pool에서 직접 Pop/Push하며 풀 경로 생성자는 예외를 던지지 않아야 한다. 해당 경로의 생성 예외 반납 가드는 제거됐다. PoolAllocator·기본 정렬 이하에서 타입별 풀을 사용하고 다른 정책·과도 정렬에서는 내부적으로 Xnew/Xdelete를 사용한다. 모든 객체 참조를 타입별 풀 소멸 전에 해제한다.

- SendBuffer는 GSendBufferManager->Open(size)로 얻고 같은 생산 스레드에서 작성·Close 후 다른 스레드에 전달한다. 예약 크기는 1~6000바이트이며 다음 Open 전에 이전 버퍼를 Close한다. 송신 완료까지 참조를 유지하고 게시 후 데이터를 변경하지 않는다. TLS 청크 참조는 ThreadManager::DestroyTLS에서 해제하며 청크 재사용은 마지막 버퍼·TLS 참조 해제 후 수행한다. SendBufferManager 소멸 전 모든 SendBuffer·TLS 청크 참조를 반납하고 워커를 합류시킨다. 청크 반환 삭제자는 매니저를 직접 참조하므로 매니저 수명을 넘겨 반납할 수 없다. 실제 WSASend 연동·부분 송신 처리는 후속 범위다.

- Service·ServerService·ClientService 생성자는 SessionFactory를 필수로 받는다. 서비스는 전달받은 팩토리를 복사 보관하며 내부 고정 Session 팩토리를 제공하지 않는다. 빈 팩토리는 Start/CreateSession에서 상태 코드로 거부하며 IOCP 코어 생성 책임은 서비스에 둔다.

- 2026-11-21 승인된 적용 범위에서 객체 생성은 MakeShared 또는 Xnew/Xdelete를 사용한다. MakeShared의 객체는 Xnew/Xdelete로 공통 Allocator 정책을 사용하고 shared_ptr 제어 블록은 표준 할당자를 사용한다. WString은 StlAllocator<wchar_t> 기반 basic_string으로 Windows UTF-16 경계 처리에 사용하며 일반 텍스트의 UTF-8 규칙은 유지한다. Logger 문자열 입력·파일 경로는 String을 사용한다. Memory 초기화용 컨테이너·MemoryPool 생성과 기반 CRT/OS 할당은 별도 수명·초기화 조건을 따른다.

- IOCP 결과는 StatusCode의 SC_IOCP_ 항목으로 구분하며 번호 대역은 사용하지 않는다. IocpCore는 생성자에서 초기화하고 IsInitialized로 확인하며 Register/Dispatch를 제공한다. Init·Close는 private이고 소멸 전에 모든 완료 처리와 워커 합류를 마친다. 완료 포트만 소유하며 소켓·이벤트·버퍼는 완료 처리까지 호출자가 유지한다. IocpEvent는 복사·이동하지 않고 요청 전 SetOwner로 객체 참조를 설정한다. 완료 시 콜백 직전에 이벤트 소유 참조를 비우고 지역 shared_ptr로 콜백 동안 객체 수명을 유지한다. 재요청 시 소유자를 다시 설정하고 완료 통지가 없는 즉시 실패는 호출자가 참조를 해제한다. IocpEvent::Init은 이전 I/O 완료 처리가 끝난 후 호출하며 OVERLAPPED 초기화와 SetOwner(nullptr)를 함께 수행한다. Init 후 I/O 요청 직전에 SetOwner를 설정한다. 정상·실패·취소 완료는 객체 Dispatch의 바이트 수·Windows 원본 오류로 전달하고 패킷 없는 대기 실패·타임아웃과 구분한다. 이벤트 재사용·객체 상태는 호출자가 동기화하며 소멸을 다른 호출과 동시에 실행하지 않는다.

- 출력·갱신 참조 매개변수는 out 이름 접두사 대신 `OUT` 매크로로 표시한다. 예: `CreateTcpSocket(OUT SOCKET& socket)`, `GetLocalAddress(SOCKET socket, OUT NetAddress& address)`. `OUT`은 동작을 바꾸지 않는 빈 표기이며 Types.h에서 미정의 시 정의한다. 읽기 전용 const 참조 입력에는 붙이지 않는다. 기존 값을 읽고 갱신하는 인자도 OUT으로 표시하며 원래 값에 대한 입력 조건은 함수 주석으로 명시한다.

- 네트워크 공통 오류는 StatusCode의 SC_NET_ 항목을 사용하고 설명은 GetStatusMessage로 제공한다. 번호는 공통 선언 순서의 자동 증가를 따른다. SocketUtils가 생성한 소켓은 호출자가 소유하며 소켓 정리를 마친 뒤 WinsockRuntime이 소멸해야 한다.

- `Backend/Core/Container.h`의 Vector·List·Deque·Map·Set·HashMap·HashSet·String은 StlAllocator를 통해 공통 Allocator 정책을 사용한다. Map·HashMap의 할당 원소는 std::pair<const Key, T>다. Queue·Stack·PriorityQueue는 기본 기반 컨테이너로 이를 적용하며 별도 기반 컨테이너를 지정하면 해당 타입을 따른다. Array는 별도 동적 할당 없이 std::array를 유지하고 크기는 std::size_t로 받는다. String은 std::basic_string<char, std::char_traits<char>, StlAllocator<char>>이며 UTF-8을 사용한다. 자동 인코딩 변환·동기화는 제공하지 않는다. Memory 내부 두 컨테이너는 Memory 초기화 재진입을 막기 위해 표준 할당자의 std::vector를 유지하고 Container에 의존하지 않는다.

- `Types.h`는 표준 스레드 타입의 별칭 `Atomic<T>`·`Mutex`·`CondVar`·`UniqueLock`·`LockGuard`도 제공한다. 필요한 표준 헤더를 직접 포함한다. Windows의 BYTE는 재정의하지 않으며 아직 없는 클래스의 Ref 선언·공유 포인터 매크로·축소 캐스팅 크기 매크로는 현재 도입하지 않았다.

- 프로젝트 기본 수치 타입은 `Backend/Core/Types.h`에서 정의한다. 고정 폭 정수는 `int8/16/32/64`·`uint8/16/32/64`, 실수는 `float32`·`float64`를 사용한다. 정수는 표준 고정 폭 타입의 별칭이며 실수는 float/double의 비트수를 CORE_STATIC_ASSERT로 컴파일 시점에 확인한다. bool·char·std::size_t·문자열·포인터와 Windows API 원본 타입은 유지한다. 도메인 ID 타입은 필요할 때 별도 정의한다. 현재 StatusCode 기반 타입은 int32이며 기존 코드의 모든 수치 타입을 일괄 변경한 것은 아니다.

- 일반 변수와 매개변수는 `sessionId`, `packetSize`처럼 camelCase로 작성한다.
- 멤버 변수는 camelCase 앞에 `_`를 붙여 `_sessionId`, `_packetSize`처럼 작성한다. `m` 접두사는 사용하지 않는다.
- 이번 결정은 독립 C++ 백엔드에 적용한다. UE 변수 명명 규칙으로 자동 확대하지 않는다.
- 클래스·구조체는 `Session`, `PacketHeader`처럼 PascalCase로 작성하며 UE 타입 접두사는 붙이지 않는다.
- 함수는 `SendPacket()`처럼 PascalCase로 작성한다.
- bool 변수는 별도 `b` 접두사 없이 `isConnected`처럼 작성하고 멤버는 `_isConnected`처럼 작성한다.
- 들여쓰기는 탭을 사용하고 표시 폭은 4로 설정한다.
- 중괄호는 새 줄에 작성하며 한 문장 조건문·반복문에서도 생략하지 않는다.

## 헤더 선언 순서 — 확정

- 2026-12-15 사용자 규칙: 접근 지정자는 `public` → `protected`(필요 시) → `private` 순서로 배치한다.
- 각 접근 범위 안의 함수 선언은 생성자 → 소멸자 → 가상함수(`override` 포함) → 일반 사용자 정의 함수 순서로 배치한다.
- 함수 선언부와 멤버 변수 선언부 사이에는 빈 줄을 두고 접근 지정자를 다시 명시한다. 같은 접근 권한이어도 반복한다. 예: `private:` 함수 선언들 → 빈 줄 → `private:` 멤버 변수들. 기존 접근 범위·함수 순서는 유지한다.
- 이번 규칙 확정만으로 기존 헤더를 일괄 수정하지 않는다.

## UE 이름·서식 — 확정

- 타입은 UE 접두사를 사용한다. 예: `AJHCharacter`, `UJHGameInstance`, `FPlayerData`.
- 2026-12-13 사용자 결정으로 공통 기반 C++ 클래스는 `{UE접두사}JH{역할}Base`로 명명한다. 예: `AJHGameModeBase`, `AJHPlayerControllerBase`, `AJHCharacterBase`.
- 기능별 C++ 클래스는 `{UE접두사}JH{기능}{역할}`로 명명한다. 예: `AJHLoginGameMode`, `AJHLoginPlayerController`.
- C++ 파일명은 클래스명에서 UE 접두사만 제외한다. 예: `AJHLoginGameMode`의 파일은 `JHLoginGameMode.h`·`JHLoginGameMode.cpp`다.
- 공통 기반은 공유할 책임이 있을 때, 기능별 클래스는 동작이 달라질 때만 추가한다. 명명 규칙 승인만으로 클래스 생성이나 기존 이름 일괄 변경을 진행하지 않는다.
- 함수는 `RequestMatch()`처럼 PascalCase로 작성한다.
- 일반 변수와 멤버 변수는 `SessionId`처럼 PascalCase로 작성한다. 멤버 변수에 별도 `_` 접두사를 붙이지 않는다. 매개변수는 아래 In/Out 규칙을 따른다.
- bool 변수는 `bConnected`처럼 `b` 접두사를 사용한다. bool 멤버에도 같은 규칙을 적용한다.
- 들여쓰기는 탭을 사용하고 표시 폭은 4로 설정한다.
- 중괄호는 새 줄에 작성하며 한 문장 조건문·반복문에서도 생략하지 않는다.
- 백엔드의 camelCase 및 `_` 멤버 접두사 규칙과 구분한다.

## UE C++ 선언·API 규칙 — 확정

2026-12-15 사용자 채택 항목이다. 기존 코드의 일괄 수정 승인이 아니다.

- 열거형은 `enum class EJH이름`이며 항목은 PascalCase다. 상수도 PascalCase, 매크로는 `JH_대문자_스네이크` 형식이다.
- 입력 매개변수는 항상 `In` 접두사를 붙인다. 예: `InEmail`, bool은 `bInEnabled`. 출력 매개변수는 `OutResult`, bool은 `bOutSuccess`처럼 작성한다.
- 숫자·bool·enum 입력은 값으로 전달하고, 복사 비용이 있는 읽기 전용 문자열·구조체는 `const T&`로 전달한다. UObject 입력은 포인터로 전달하며 null 허용 여부를 계약으로 명시한다.
- 단일 결과는 반환값을 우선하며 실패 사유는 enum으로 표현한다. bool 조회 함수는 `Is`·`Has`·`Can`으로 시작한다.
- 델리게이트 타입은 `FJHLoginCompleted`, 이벤트는 `OnLoginCompleted`, 처리 함수는 `HandleLoginCompleted` 형식을 따른다. 엔진 override 함수 이름은 유지한다.
- 각 접근 범위에서는 함수 선언 뒤에 변수를 배치한다. 함수 순서는 위 헤더 선언 규칙을 따른다.
- `.cpp`는 대응 헤더를 먼저 include하고 리플렉션 헤더의 `*.generated.h`는 마지막 include로 둔다. 필요한 의존성을 직접 포함하며 포인터·참조 선언은 가능한 경우 전방 선언을 활용한다.
- 변경하지 않는 입력과 멤버 함수에는 `const`를 적용한다. 포인터는 `nullptr`로 초기화하고 가능한 기본값은 선언부에 둔다.
- UObject 포인터의 null·유효성 검사는 항상 `IsValid`를 사용한다. 엔진 `IsValid`를 적용할 수 없는 일반 C++ raw 포인터까지 확대하지 않는다.

## UE 수명·비동기·오류 처리 — 확정

2026-12-15 사용자 채택 항목이다. 규칙 확정은 Auth 등 기능 구현 승인이 아니다.

- 수명을 유지할 UObject 멤버는 `UPROPERTY()`와 `TObjectPtr<T>`, 관찰 참조는 `TWeakObjectPtr<T>`를 사용한다.
- GameInstance 서브시스템은 필요할 때 조회하는 것을 기본으로 한다. Tick 등 호출 빈도가 높은 곳에서는 캐싱을 고려하며 특정 인스턴스를 관찰할 필요가 있으면 `TWeakObjectPtr<T>`를 사용한다.
- 일반 UObject는 `NewObject`, 액터는 `SpawnActor`, 위젯은 `CreateWidget`으로 생성한다.
- 델리게이트는 UObject 수명을 고려해 바인딩하고 구독 목적이 끝나면 해제한다.
- 비동기 작업에서 UObject/UI 접근과 결과 델리게이트 호출은 게임 스레드에서 수행한다. 비동기 캡처 객체는 약한 참조 또는 명시적인 수명 보장을 사용한다.
- 예상 가능한 실패는 반환값·결과 enum으로 표현하고 내부 전제는 `JH_ASSERT`·`JH_ASSERT_DBG`·`JH_ASSERT_DEV`로 검사한다. 전체 빌드용 명칭은 기존 `JH_ASSERT_ALL`에서 `JH_ASSERT`로 변경됐다. `JH_ASSERT`는 모든 빌드에서 검사하며 DBG는 Debug, DEV는 Debug/Development에서 검사하는 기존 조건을 유지한다. 반드시 실행할 동작을 Assert 안에 넣지 않는다.
- 비밀번호·토큰 등 민감정보는 로그에 남기지 않는다.
- 주석은 계약·스레드·수명·구현 이유를 중심으로 작성한다.
- 요청 API의 즉시 반환값은 접수 결과이며 비동기 델리게이트는 최종 처리 결과다.

## UE 애셋 이름 — 확정

- 2026-12-13 사용자 결정으로 임포트할 애셋 이름은 `{애셋 타입 접두사}_{대분류}_{소분류}` 형식을 사용한다. 각 항목은 밑줄로 구분한다.
- 첫 항목은 파일 확장자가 아닌 UE 애셋 종류의 접두사다. 확정 예시는 Texture/Game/Logo → `T_Game_Logo`이며 `T_Game_Icon`도 같은 구조다.
- 2026-12-13 추가 사용자 결정으로 Blueprint 자식 애셋은 `BP_{대분류}_{소분류}`로 명명한다. 예: `BP_Login_GameMode`.
- C++ 클래스와 Blueprint 액터 애셋은 기능별 Core/Login 폴더 대신 역할별 `Game`·`Player`·`Character` 폴더로 분류한다. C++은 `JHGame/Source/JHGame`, Blueprint 액터는 `JHGame/Content/Blueprints` 아래에 둔다. GameMode는 Game, PlayerController는 Player, Character는 Character에 두며 Login 클래스도 역할에 따라 배치한다. 애셋 이름은 그대로 유지하고 UI 등 다른 애셋의 폴더 구조까지 자동 확정하지 않는다.
- UI 위젯 애셋은 `WBP_{대분류}_{소분류}`로 명명한다. 예: `WBP_Login_Main`. 애셋 이름은 위 C++ 클래스·파일 이름 규칙과 구분한다.
- 확정된 `T`·`BP`·`WBP` 외 타입의 접두사 표·추가 접미사는 아직 정하지 않았다. 이번 규칙 결정만으로 기존 애셋 이름을 일괄 변경하지 않는다.

## UE UI 요소 변수 이름 — 확정

- 2026-12-14 사용자 승인으로 UI 요소 변수는 `{요소 접두사}_{용도}`로 명명한다. 용도는 PascalCase이며 UMG 디자이너 변수명과 C++ `BindWidget` 멤버 이름은 동일하게 맞춘다.
- 예: `Edt_Email`, `Edt_Password`, `Btn_Login`, `Txt_Status`. 이 규칙은 UI 요소 변수에 적용하며 일반 UE 변수·애셋 이름 규칙과 구분한다. 이번 규칙 승인만으로 기존 이름을 일괄 변경하지 않는다.

| UI 요소 타입 | 변수 접두사 |
|---|---|
| TextBlock | Txt |
| Button | Btn |
| EditableTextBox | Edt |
| Image | Img |
| CheckBox | Chk |
| ProgressBar | Prg |
| Slider | Sld |
| ScrollBox | Scr |
| CanvasPanel | Canvas |
| VerticalBox | VBox |
| HorizontalBox | HBox |
| Overlay | Overlay |
| WidgetSwitcher | Switcher |
| UserWidget | WBP |

## UE 나머지 코드 규약 제안 — 미확정

이전 문서에서 채택 제안 또는 프로젝트 선택으로 제시한 항목이다. 전체 Epic 규약을 자동 의무화하지 않으며, 구현 시 사용하는 엔진의 기술적 제약은 별도로 확인한다.

- 모듈: 실제 필요한 의존성만 선언하고 Public/Private 및 런타임/에디터 경계를 구분한다. 모듈을 미리 잘게 나누지 않는다.
- 지연 로딩 에셋에는 소프트 참조를 목적에 맞게 선택하는 것을 제안한다.
- Blueprint: 확정된 C++·Blueprint 분담을 지키며 노출 범위를 필요한 만큼만 여는 것을 제안한다.
- 네트워크: 공유 게임 상태는 서버가 최종 판단하고 클라이언트 요청을 검증한다. RPC 호출 방향·소유 연결·신뢰성 이유를 설명한다. 지속 상태와 일회성 이벤트를 구분하고 Reliable이나 전역 도착 순서를 무조건 가정하지 않는다.
- 오류 복구·개인정보 로그 처리의 세부 정책은 별도 결정한다. 위 확정된 예상 실패 처리·민감정보 로그 금지 규칙은 유지한다.

## 별도 결정할 사항

- 백엔드의 소유권·오류 처리·스레드 및 IOCP 작업 수명 규칙. 이름·서식은 위 확정 규칙을 따른다.
- UTF-8 규칙의 UE 및 다른 도구 빌드 호환성. 현재 백엔드 소스·Git 속성·컴파일 옵션 전환과 Debug·Release 빌드 확인은 완료했다.
- 로그 카테고리, 필수 에셋 검증 위치와 check/ensure 선택.

이전 프로젝트에서 확인한 엔진 문서·소스·실행 결과를 이번 프로젝트의 검증 사실로 승계하지 않는다. 구체적인 구현·검토 요청 시 실제 환경을 기준으로 확인한다.
