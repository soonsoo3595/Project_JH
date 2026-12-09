# 백엔드 기본 템플릿

Windows IOCP 백엔드를 만들기 위한 실행 기반이다. 빌드 설정은 C++17로 유지하고 직접 작성하는 코드는 C++11의 문법·표준 라이브러리 범위로 제한한다. 서버는 127.0.0.1:7777에서 수락을 대기하고 테스트 클라이언트는 세션 하나를 생성해 연결을 요청한다. 양쪽 메인은 IOCP Dispatch와 작업 큐·예약 작업 처리를 반복한다. 실제 연결·세션 등록과 세션 단위 바이트 송수신을 구현했다. PacketHeader 기반 패킷 분리와 Protobuf 라이브러리 연결을 추가했으며 제품 메시지 정의·패킷 핸들러·정상 종료·MySQL은 후속 범위다.

## Protobuf C++ 자동 생성 — 2026-12-09

- Backend/Protocol의 Protocol.proto·Enum.proto·Struct.proto를 빌드 중 protoc로 변환한다. 생성 위치는 현재 빌드 폴더의 generated/Protocol이며 기본 프리셋에서는 Backend/out/build/windows-vs2026/generated/Protocol이다. .pb.h/.pb.cc는 자동 생성물이므로 직접 수정하거나 Git에 추가하지 않는다.
- 생성된 .pb.cc 세 개는 공통 jh_backend_core에 컴파일한다. 서버·테스트 클라이언트는 기존 Core 링크를 통해 생성 헤더 경로와 Protobuf 런타임을 함께 사용한다. 예: #include "Protocol/Protocol.pb.h", #include "Protocol/Enum.pb.h", #include "Protocol/Struct.pb.h". 생성 파일은 제품 PCH를 사용하지 않으며 Core의 Protocol/Generated 그룹에 표시한다.
- CMake는 세 원본 파일과 vcpkg의 protobuf::protoc를 생성 규칙의 의존성으로 추적한다. 어느 원본이든 변경되거나 생성 파일이 없으면 세 파일을 함께 변환하고, 변경 없는 빌드에서는 변환을 생략한다. 생성 폴더 자체가 없어도 규칙이 폴더를 다시 만든다. 새 .proto를 추가할 때는 backend_protocol_files 목록에도 등록한다.
- 현재 원본은 메시지/열거형을 아직 정의하지 않은 기본 틀이다. 제품 패킷 핸들러 생성·Session 연결·실제 Protobuf 네트워크 왕복·UE 빌드 연결은 후속 범위다. 현재 연결은 CMake의 C++ 서버/테스트 클라이언트 기준이다.
- 검증: manifest ON 구성·Debug/Release 전체 빌드·CTest 각 12/12 통과. 소비 타깃의 로컬 Protobuf 검사에서 제품 생성 헤더 세 개의 include/컴파일을 확인했다. 변경 없는 Core 빌드에서 생성 파일 6개의 수정 시각 유지, 생성 폴더를 검사 백업 위치로 옮긴 뒤 전체 복구, Enum.proto 수정 시각 갱신 시 6개 재생성을 확인했다. 원본 내용/수정 시각은 검사 후 복원했다. 기존 C4100/C4324 경고와 정상 종료·Listener·과거 원인 미확정 MemoryPool 보류 사항은 유지한다.

## Protobuf 라이브러리 연결 — 2026-12-08

- Backend/vcpkg.json에 protobuf 의존성을 추가하고 Visual Studio 내장 vcpkg 기준 SHA `1460b31b08c42cc2e9ac2c79f45ec8707e2675e2`를 builtin-baseline으로 고정했다. 이 기준은 protobuf 패키지 6.33.4#2(상위 릴리스 v33.4), abseil·utf8-range를 선택한다. 라이브러리와 protoc는 같은 vcpkg 기준에서 설치한다. 패키지 소스·생성물·DLL은 Git에 넣지 않는다.
- CMake의 find_package(Protobuf CONFIG REQUIRED)와 protobuf::libprotobuf 타깃을 사용한다. Core를 사용하는 서버·클라이언트에 include 경로·링크 설정과 구성별 DLL 복사가 전달된다. 기존 windows-vs2026 구성 프리셋을 실행하면 vcpkg가 설치를 수행한다. 첫 구성에는 다운로드와 외부 라이브러리 빌드가 필요하다.
- Protobuf 및 의존 라이브러리는 C++17을 사용한다. 프로젝트 빌드 설정은 기존 C++17이고 직접 작성하는 코드는 C++11 범위를 유지한다. 생성 코드와 외부 라이브러리에는 이 작성 규칙을 적용하지 않는다. 제품 메시지 정의·패킷 핸들러 생성 도구·Session 연결은 후속 작업이다.
- 검증: manifest ON 구성·설치 성공, protoc `libprotoc 33.4` 확인, Debug/Release 전체 빌드·CTest 각 12/12 통과. 로컬 검사 전용 .proto에서 C++를 생성하고 한글 문자열·uint64·반복 필드 직렬화/역직렬화와 잘린 입력 거부를 확인했다. 구성별 Protobuf·Abseil DLL 복사 및 실행도 확인했다. 제품 패킷의 네트워크 왕복은 아직 연결하지 않았다. 검사 소스/생성물은 Git 제외다.
- 첫 의존성 컴파일에서 MSVC D8050이 발생해 해당 구성 프로세스의 TEMP/TMP만 Backend/out/tmp로 지정해 재시도했다. 시스템 환경과 Visual Studio 설치는 변경하지 않았다. vcpkg 포트의 미사용 옵션 경고(protobuf_BUILD_TARGET_LIBPROTOC)와 기존 Listener C4100·검사 C4324는 실패와 구분한다.
- 제품 프로토콜 원본은 Backend/Protocol/의 Protocol.proto(패킷), Enum.proto(공용 열거형), Struct.proto(공유 데이터 message)로 나눈다. 현재 세 파일 모두 syntax = "proto3"와 package Protocol을 선언한 기본 틀이며 enum·message 정의는 아직 없다. Core 대상에 HEADER_FILE_ONLY로 등록하고 Protocol 소스 그룹에 표시한다. CMake 대상 뷰의 ProjectJHBackend 프로젝트 → jh_backend_core → Protocol에서 편집할 수 있다. Backend 폴더 보기의 Protocol 폴더에서도 같은 원본을 바로 편집할 수 있다. 서버·클라이언트는 이 원본을 공통으로 사용한다. 제품 원본의 C++ 자동 생성·공통 Core 링크는 위 2026-12-09 항목을 따른다. CMake 생성 프로젝트/필터 XML과 protoc 문법 검사, Debug/Release Core 빌드를 확인했다.
- 출처: [vcpkg 기준 포트](https://github.com/microsoft/vcpkg/blob/1460b31b08c42cc2e9ac2c79f45ec8707e2675e2/ports/protobuf/vcpkg.json), [Protobuf C++17 안내](https://protobuf.dev/news/v30/), [생성 코드와 런타임 버전 계약](https://protobuf.dev/support/cross-version-runtime-guarantee/).

## 전체 송신·연결 콜백·상대 주소 — 2026-12-08

- Service::Broadcast(SendBufferRef)는 Close한 양수 길이 버퍼를 호출 시점의 세션 목록에 송신한다. READ_LOCK 안에서 목록을 복사한 뒤 잠금 밖에서 Send를 호출해 송신 실패 정리가 서비스에 재진입해도 잠금이 겹치지 않도록 한다. 모든 대상에 시도하며 반환값은 첫 실패 StatusCode 또는 SC_SUCCESS다. 성공은 송신 요청 수락이며 원격 수신 완료를 보장하지 않는다. 일부 실패해도 이미 수락된 송신을 롤백하지 않는다.
- Session에 protected virtual OnConnected/OnDisconnected를 추가했다. OnConnected는 서비스 등록과 연결 상태 설정 후 첫 RegisterRecv 전에 호출한다. 콜백에서 Disconnect했다면 새 수신을 걸지 않는다. OnDisconnected는 연결 상태 해제·미제출 송신 큐 정리 후 서비스 RemoveSession 전에 호출해 원본의 순서를 유지한다. 기본 콜백은 비어 있으며 서비스·세션 잠금 밖에서 호출한다. 콜백은 예외를 전파하지 않고 다른 이벤트 처리와 동시에 실행될 수 있다.
- Session::_netAddress·SetNetAddress·GetAddress로 상대 IPv4 주소를 보관한다. 클라이언트는 Init에서 서비스의 접속 대상 서버 주소를 복사하고, 서버는 SO_UPDATE_ACCEPT_CONTEXT 성공 후 getpeername 결과를 저장한다. 따라서 OnConnected부터 상대 주소를 조회할 수 있고 OnDisconnected에서도 유지된다. 연결 중 주소를 수정하지 않는다. 조회 실패한 수락 세션은 서비스에 추가하거나 콜백을 호출하지 않고 다음 Accept를 등록한다.
- 검증: 현재 작업 소스 Debug/Release 전체 빌드·CTest 각 11/11 통과. 실제 로컬 TCP 두 클라이언트에 동일 버퍼 전체 송신, 한 서버 측 소켓을 닫은 직후 Broadcast 실패 반환·다른 대상 송신 지속·정리 재진입, 연결 콜백 안의 Send, 양쪽 콜백의 연결 상태·호출 횟수와 상대 IP/포트를 확인했다. 기존 패킷 파서·송수신·수명 검사도 통과했다. 원인 미확정 MemoryPool 이력과 정상 종료·Listener 보류는 유지한다.

## 패킷 분리와 송신 완료 처리 위치 — 2026-12-08

- 사용자 요청으로 이전 프로젝트의 PacketHeader·PacketSession을 Session.h/cpp에 추가했다. PacketHeader는 uint16 size(헤더 포함 전체 길이)와 uint16 id로 구성된 4바이트이며 원본과 같은 호스트 바이트 순서를 유지한다. 현재 Windows 환경에서는 리틀 엔디안이며 Protobuf 직렬화는 별도 작업이다.
- PacketSession의 final OnRecv는 완성된 패킷만 OnRecvPacket으로 전달한다. 파생 클래스는 OnRecvPacket(BYTE*, int32)을 구현하며 헤더를 포함한 데이터를 받는다. 포인터는 콜백 안에서만 사용한다. 미완성 데이터는 RecvBuffer에 남기며 size가 헤더보다 작으면 -1을 반환해 기존 수신 오류 경로에서 연결을 종료한다. 정렬되지 않은 헤더는 memcpy로 읽는다. 제품 Main의 기본 Session 팩토리는 그대로다.
- 사용자 승인으로 추가했던 SendEvent::OnSend를 제거하고 부분 송신 소비 로직을 Session::ProcessSend로 이동했다. SendEvent는 송신 버퍼 참조와 sendOffset만 보관한다. 원본에도 있는 Session::OnRecv/OnSend 콜백은 유지한다.
- 검증: 현재 작업 소스의 Debug/Release 전체 빌드 및 CTest 각 11/11 통과. 패킷 헤더/본문 분할, 여러 패킷 병합, 미완성 꼬리, 비정렬 시작 위치, 헤더 전용·최대 65535바이트 패킷, 0~3의 잘못된 길이와 PacketSessionRef를 검사했다. 기존 실제 TCP 송수신 검사도 통과했다. 이동한 ProcessSend는 실제 OS 완료를 받은 후 완료 길이를 작게 합성해 커서·버퍼 경계·참조 해제·재등록을 확인하고, 0/과대 완료 길이의 종료 처리를 확인했다. 이는 OS가 실제 부분 송신을 완료하도록 강제한 검사가 아니며 패킷 파서는 직접 호출 검사다. 이전 12/07의 원인 미확정 MemoryPool Assert 및 정상 종료·Listener 보류 사항은 해결됐다고 간주하지 않는다.

## 세션 바이트 송수신 — 2026-12-07

사용자 요청으로 [이전 프로젝트 Session.cpp](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/Session.cpp)의 Send/Recv 등록·완료 흐름을 현재 API에 맞춰 이식했다. 아래 12/04의 송수신 미구현 설명은 변경 전 이력이다.

- 연결 완료 후 RegisterRecv로 WSARecv를 등록한다. 완료된 바이트를 RecvBuffer에 반영하고 OnRecv가 반환한 길이만 소비한 뒤 OnInit 및 재등록한다. OnRecv는 0~전달 길이를 반환해야 한다. 남은 데이터는 다음 수신에 누적한다. 버퍼가 가득 찬 상태에서 더 소비하지 못하면 연결을 종료한다.
- 파생 Session에서 protected virtual OnRecv(BYTE*, int32), OnSend(int32)를 재정의할 수 있다. 기본 OnRecv는 받은 바이트를 모두 소비하고 OnSend는 아무 작업도 하지 않는다. 제품 Main의 기본 Session은 자동 에코나 테스트 데이터를 보내지 않는다. 콜백은 예외를 전파하지 않고, 다른 세션 이벤트의 콜백과 동시에 실행될 수 있다.
- Send는 Close가 완료된 양수 길이 SendBufferRef를 받는다. 반환 성공은 송신 큐 수락/비동기 등록이며 상대 수신 완료를 뜻하지 않는다. 버퍼를 게시한 뒤 수정하지 않는다. _isSending으로 세션당 송신 체인을 하나로 유지하며 최대64개·int32 범위의 바이트를 한 요청으로 묶는다. 전체 송신 대기 큐의 용량 제한·역압 정책은 아직 없다.
- SendEvent는 실제 데이터 참조와 첫 미완료 버퍼의 sendOffset을 보관한다. 완료 바이트만 Session::ProcessSend에서 소비하고 남은 부분을 재등록한다. WSABUF 목록은 원본처럼 호출 지역 변수로 구성하며, Windows가 요청 시 구조체를 캡처한다. 데이터 참조는 실제 완료까지 유지한다. WSASend 후 이벤트 목록을 읽는 원본 로그와 PacketHeader 의존은 가져오지 않았다.
- SC_NET_RECV_FAILED/SC_NET_SEND_FAILED를 추가했다. IOCP가 Owner를 해제하므로 완료 처리에서 다시 해제하지 않는다. 즉시 실패는 등록한 Owner를 반납하고 종료를 요청한다. 오류 완료는 성공 데이터로 처리하지 않는다. 수신0·RST·콜백 처리 길이 오류·버퍼 포화 등은 Disconnect를 요청하며, DisconnectEx 즉시 실패 시 소켓을 닫고 서비스에서 제거한다.
- 송수신 등록과 CloseSocket/Disconnect 요청은 같은 세션 락으로 직렬화한다. Disconnect 완료 시 아직 제출하지 않은 큐를 버리며 이미 제출한 송신 버퍼는 해당 완료 때 해제한다. TF_REUSE_SOCKET은 유지했지만 세션 풀 재사용·미완료 I/O 전체 회수·서비스 정상 종료는 이번 범위가 아니다. 호출 스레드는 자신이 제출한 overlapped I/O가 완료되기 전에 종료하지 않아야 한다.
- 검증: 정상 manifest ON 구성, 전체 작업 소스 및 이전 미커밋 할당자/Types 변경을 제외한 독립 송수신 소스 모두 Debug/Release 전체 빌드·CTest 각11/11 통과. 실제 바이너리 에코·200개 큐 순서/배치·4개 생산자와2개 완료 처리 스레드 동시 송수신·EOF·RST·즉시 송수신 실패·잘못된 OnRecv 길이·수신 버퍼 포화·세션 약한 참조 만료를 확인했다. 부분 송신 커서는 인위적인 완료 바이트로 경계/잔여 위치/범위 초과를 검사했으며 OS에서 부분 완료를 강제로 발생시킨 검사는 아니다.
- 중간 전체 검사에서 기존 backend_service의 종료 시 MemoryPool 미반납 Assert가1회 발생했다. 단독105회 반복에서 재현되지 않았고 임시 진단 코드를 제거한 최종 작업 소스·독립 소스 전체 검사는 통과했다. 원인은 확정하지 않았다. 제품 정상 종료·세션/소켓 풀 재사용·성능·장기 스트레스·패킷/Protobuf 검증은 미수행이다. Listener의 재귀 재시도·종료 경합과 Service::Stop 정리는 기존 보류다.
## 최신 기반 상태 — 2026-12-04

아래 과거 작업 기록에 미연결·미완료로 남은 항목 중 제품 워커의 Job 시스템 연결은 이번에 완료했다. 현재는 Recv/Send를 작성하기 전 기반 체크포인트이며 운영 기능 전체의 완료를 뜻하지 않는다.

- 두 Main의 워커는 Dispatch(10ms) → 예약 작업 배분 → LEndTickCount를 현재 시각+10ms로 설정 → GlobalQueue 실행을 반복한다. IOCP 대기 타임아웃은 정상 대기이므로 오류 로그를 남기지 않는다. I/O가 없어도 큐 작업과 예약 작업을 처리한다. 10ms 작업 예산은 큐 사이에서 확인하며 단일 콜백을 강제로 중단하는 제한은 아니다.
- JobQueue::Execute는 지역 keepAlive로 실행 중 수명을 유지한다. GlobalQueue 호출 경로는 호출자의 지역 JobQueueRef도 유지하지만, DoAsync의 즉시 실행 경로에서 콜백이 마지막 외부 참조를 해제할 수 있으므로 Execute 내부에서도 보호한다. Push의 불필요한 keepAlive는 제거한 상태다.
- 메모리·할당자·컨테이너·로거·Assert·락·TLS·스레드·작업 큐/타이머와 IOCP/서비스/세션/리스너, RecvBuffer·SendBuffer 기반이 있다. 실제 Recv/Send·패킷 처리·정상 종료/완료 회수, Listener 재귀 재시도·종료 동기화는 후속 범위다. 서비스는 프로세스에서 교체하지 않고 Start는 메인 스레드에서 한 번 호출한다.
- 최종 Debug/Release 전체 빌드·CTest 각10/10, 마지막 외부 참조를 콜백에서 해제하는 Execute 수명 검사 두 구성 통과. 실제 Main.cpp의 DoWorkerThread를 포함한 로컬 검사에서 서버/클라이언트×Debug/Release 4개 모두 빈 IOCP 상태의 큐 작업·80ms 예약 작업 실행 및 타임아웃 오류 로그 없음 확인. 무한 루프 검사 프로세스는 강제 종료했으므로 제품 정상 종료 검증으로 보지 않는다. 성능·장기 경합 스트레스·Recv/Send 검사는 미수행이다.

## 구성

- `Core/`: Winsock 초기화·해제, IPv4 주소·TCP 소켓·IOCP 기본 기능, 공통 타입·상태 코드·로거를 제공하는 라이브러리. WinsockRuntime은 복사·이동을 금지해 초기화와 해제 횟수를 맞춘다.
- `Server/`: `jh_backend_server` 실행 진입점.
- `TestClient/`: `jh_backend_test_client` 실행 진입점.
- `Tests/`: 로거·네트워크·IOCP 기본 기능을 확인하는 로컬 전용 테스트. Git에서 제외한다.
- `vcpkg.json`: manifest 모드 의존성 목록. Protobuf와 고정 builtin-baseline을 등록했다.
- `CMakePresets.json`: VS 2026 x64 구성과 Debug·Release 빌드·CTest 실행 설정.

## 준비와 빌드

Visual Studio 2026의 C++ 데스크톱 개발 도구·Windows SDK·CMake·vcpkg가 필요하다. CMake 최소 버전은 VS 2026 생성기를 지원하는 4.2다. 다음 명령은 이 `Backend` 폴더에서 실행한다.

PowerShell에서 `cmake`·`ctest`가 PATH에 없다면 Visual Studio Developer PowerShell을 사용하거나 설치된 실행 파일의 전체 경로로 호출한다. `VCPKG_ROOT`는 자신의 vcpkg 설치 경로로 설정한다. 아래 경로는 이번 PC에서 확인한 예시이며 프로젝트 설정에 하드코딩하지 않았다.

```powershell
$env:VCPKG_ROOT = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\vcpkg'
cmake --preset windows-vs2026
cmake --build --preset windows-debug
ctest --preset windows-debug
cmake --build --preset windows-release
ctest --preset windows-release
```

실행 파일은 `out/build/windows-vs2026/Debug/` 또는 `Release/`에 생성된다. 서버·클라이언트는 상시 실행하므로 단순 시작·종료 CTest는 등록하지 않는다. 로컬 `Tests/` 소스가 있으면 매크로·스레드·메모리·로거·네트워크·IOCP·서비스 검사를 각각 추가한다. 전체 개수는 로컬 테스트 소스의 유무에 따라 달라진다. 테스트 소스가 없는 체크아웃에서도 빌드할 수 있다. 새 로컬 검사 소스를 추가하면 CMake 구성을 다시 실행한다. 네트워크·IOCP 검사는 검사 프로세스 안의 루프백 소켓을 사용하며 제품의 접속·송수신 흐름 검증과 구분한다.

## 언어 사용 기준

기존 코드도 C++11 범위로 정리했다. `std::string_view` 대신 문자열은 `const std::string&`, 포맷·함수명은 `const char*`로 받는다. `std::filesystem` 대신 파일 경로를 UTF-8 `std::string`으로 받고 Windows API 경계에서 UTF-16으로 변환한다. `[[nodiscard]]`는 사용하지 않으며 오류 반환값은 호출부에서 명시적으로 확인한다. 문자열 버퍼에 쓸 때는 크기를 확보한 후 `&buffer[0]`을 사용한다.

현 MSVC에는 C++11 모드가 없어 별도 복사본에서 가장 낮은 지원 모드인 C++14로 호환성 빌드·검사를 수행했다. 이는 엄격한 C++11 모드의 컴파일 검증과는 구분한다. 원본 CMake·프리셋은 C++17을 유지한다. [MSVC 표준 모드 지원 범위](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version).

## 기본 타입

`Core/Types.h`에서 고정 폭 정수 `int8/16/32/64`, `uint8/16/32/64`와 실수 `float32/64`를 정의한다. 정수는 `<cstdint>`의 표준 타입을 사용하고 실수는 컴파일 시 비트 수를 확인한다. Core·서버·테스트 클라이언트의 PCH에 포함하며, 헤더에서 별칭을 사용하면 `Core/Types.h`를 직접 포함한다.

크기가 중요한 값에는 이 별칭을 사용한다. `bool`, 문자 `char`, 컨테이너 크기 `std::size_t`, 문자열·포인터 및 Windows API의 타입은 원래 타입을 유지한다. `StatusCode`의 기반 타입은 `int32`다. 별칭은 별도의 새 타입이나 직렬화 규칙을 만들지 않으며 패킷의 바이트 순서는 별도로 처리한다.

스레드 관련 기본 별칭으로 `Atomic<T>`, `Mutex`, `CondVar`, `UniqueLock`, `LockGuard`를 제공한다. 현재 잠금 별칭은 `Mutex`를 대상으로 한다. 클래스별 스마트 포인터 별칭은 해당 클래스 구현 시 추가하며 크기·길이를 작은 정수로 강제 변환하는 매크로는 두지 않는다.

출력·갱신 매개변수는 `out` 이름 접두사 대신 `OUT` 매크로로 표시한다. 예를 들어 `CreateTcpSocket(OUT SOCKET& socket)`, `GetLocalAddress(SOCKET socket, OUT NetAddress& address)`처럼 선언한다. `OUT`은 실행 동작을 바꾸지 않는 표기이며 Windows SDK에 정의되어 있지 않으면 `Types.h`에서 빈 매크로로 정의한다. 읽기 전용 참조 입력에는 붙이지 않는다. 소켓 종료처럼 기존 값을 읽고 갱신하는 인자에도 `OUT`을 붙이며 입력 조건은 함수 주석을 따른다.

## 컨테이너

`Core/Container.h`는 표준 컨테이너의 프로젝트 별칭을 제공한다. 동적 컨테이너 `Vector`, `List`, `Map`, `Set`, `Deque`, `HashMap`, `HashSet`은 `StlAllocator`를 사용하며 `Allocator.h`의 공통 `Allocator` 별칭으로 정책을 선택한다. `Queue`, `Stack`, `PriorityQueue`는 기본 기반 컨테이너를 통해 적용된다. 별도 할당이 없는 `Array`는 그대로 유지하며 크기는 `std::size_t`다. 정렬·해시 비교자와 어댑터의 기반 컨테이너는 템플릿 인자로 지정할 수 있다. 메모리 풀 내부 벡터는 초기화 재진입을 막기 위해 표준 할당자를 유지한다.

`String`은 UTF-8 텍스트를 위한 `std::basic_string<char, std::char_traits<char>, StlAllocator<char>>` 별칭이다. 할당자가 다른 `std::string`과는 다른 타입이므로 필요한 경계에서 데이터와 길이를 전달해 명시적으로 변환한다. 자동 인코딩 변환·검증이나 동기화를 제공하지 않는다. Windows UTF-16 API와의 변환은 기존처럼 경계에서 처리하며 해당 임시 문자열은 같은 정책의 `WString`을 사용한다. Core·서버·클라이언트 PCH에 포함하며, 헤더에서 사용하면 `Core/Container.h`를 직접 포함한다. Logger::Init/Log의 문자열 입력도 String이다. 메모리 관리 자체의 초기화 및 외부 자원용 할당은 원래 방식을 유지한다.

## 스레드 관리

`Core/ThreadManager.h`는 이전 프로젝트의 [ThreadManager](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/ThreadManager.cpp)를 현재 타입·메모리 정책에 맞춰 이식했다. `Launch(std::function<void()>)`로 작업을 실행하고 `Join()`으로 모든 작업의 종료를 기다린다. 스레드는 `Vector<std::thread>`로 보관하며 소멸자도 `Join()`을 호출한다. 종료 신호와 IOCP 완료 배출은 호출자가 담당한다. `Join()`·소멸은 관리 대상 워커 밖에서 호출하고 `Launch()`와 동시에 실행하지 않는다. 여러 스레드의 `Launch()`는 내부 뮤텍스로 보호한다.

`CoreTLS.h`의 `LThreadId`는 운영체제 ID와 별개인 내부 순번이다. 생성한 스레드는 작업 전에 `InitTLS()`, 작업 후 `DestroyTLS()`를 호출한다. 매니저 생성 스레드도 초기화하며 이미 ID가 있으면 유지한다. 작업 큐·예약 작업은 아직 없으며 SendBuffer 청크 TLS는 후속 사용자 요청으로 추가했다. DestroyTLS에서 현재 청크 참조를 해제한다. 전역 매니저와 메인 워커 루프 연결은 후속 작업이다. 현재는 메인에서 지역 객체로 생성해 모든 워커를 합류한 뒤 소멸시키면 된다.

## 주소·소켓 기본 기능

`Core/NetAddress.h`는 IPv4 주소와 포트를 보관한다. 인자 없는 생성자는 구조체의 0 초기화와 `AF_INET` 설정으로 기본 상태 `0.0.0.0:0`을 만든다. 실제 IP·포트는 `SetAddress("127.0.0.1", port)`로 지정하고 `GetIp()`·`GetPort()`로 읽는다. DNS 이름과 IPv6는 현재 지원하지 않는다. `SetAddress()` 실패 시 기존 주소를 보존하며 내부 포트는 네트워크 바이트 순서로 저장한다. `GetPort()`는 호스트 바이트 순서다.

`Core/SocketUtils.h`는 다음 정적 함수를 제공한다. 사용할 소스에서 직접 포함한다.

- `CreateTcpSocket(SOCKET&)`: IPv4 TCP 소켓 생성. IOCP에서 사용할 수 있도록 overlapped 플래그를 지정하고 핸들 상속을 끈다. 출력 변수는 `INVALID_SOCKET`으로 초기화하며 이미 열린 소켓을 덮어쓰지 않는다.
- `SetTcpNoDelay()`, `SetExclusiveAddressUse()`, `SetSendBufferSize()`, `SetReceiveBufferSize()`: TCP 옵션·주소 독점·송수신 버퍼 설정. 주소 독점 옵션은 `Bind()` 전에 지정한다. 옵션은 자동으로 켜지지 않는다.
- `SetReuseAddress()`: `SO_REUSEADDR` 활성화·비활성화. `Bind()` 전에 명시적으로 설정하며 기본 동작을 변경하지 않는다. Windows에서는 이미 사용 중인 포트에 중복 바인딩을 허용할 수 있으므로 단순 재시작 옵션으로 취급하지 않는다. `SetExclusiveAddressUse(true)`와 동시에 활성화하지 않으며 충돌 등 OS 설정 실패는 `SC_NET_SOCKET_OPTION_FAILED`로 반환한다.
- `Bind()`, `Listen()`: 주소 바인딩과 연결 대기 설정. 포트 0으로 바인딩하면 OS가 빈 포트를 할당하며 `GetLocalAddress()`로 확인한다.
- `CloseSocket(SOCKET&)`: 소켓 닫기. 성공하면 `INVALID_SOCKET`으로 바꾸고 이미 무효인 소켓에는 성공을 반환한다. 실패하면 기존 값을 유지한다.

작업 결과는 공통 `StatusCode`의 네트워크 관련 항목으로 반환한다. Winsock API 자체가 실패한 경우 원본 번호가 필요하면 반환 직후 `WSAGetLastError()`를 읽는다. 인수 검증 실패에는 원본 Winsock 오류를 새로 설정하지 않는다. 공개 진단 구조체나 내부 로그 출력은 추가하지 않았다.

`WinsockRuntime` 초기화 성공 후 소켓을 만들고, 모든 소켓을 정리한 뒤 런타임을 소멸시킨다. 소켓 소유권은 호출자에게 있으며 복사한 핸들을 각각 닫지 않는다. 같은 소켓의 종료와 다른 호출을 동시에 수행하지 않는다. 향후 비동기 I/O를 붙일 때 `CloseSocket()` 성공을 I/O 완료·세션 해제와 동일하게 취급하지 않는다. 현재 이 유틸리티는 IOCP 등록·접속 수락·연결·송수신을 수행하지 않는다.

구현 근거: Microsoft의 [WSASocketW](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsasocketw), [주소 재사용·독점 옵션](https://learn.microsoft.com/en-us/windows/win32/winsock/using-so-reuseaddr-and-so-exclusiveaddruse), [closesocket](https://learn.microsoft.com/en-us/windows/win32/api/winsock/nf-winsock-closesocket) 문서.

## IOCP 기본 기능

`Core/IocpCore.h`는 완료 포트 핸들을 소유하는 `IocpCore`와 등록 객체의 인터페이스 `IocpObject`를 제공한다. `Core/IocpEvent.h`는 `OVERLAPPED`를 상속한 이벤트를 정의한다. 필요한 소스에서 직접 포함하며 전역 객체나 워커 풀을 생성하지 않는다.

| 함수 | 역할 |
| --- | --- |
| 생성자 | 내부 `Init()`으로 완료 포트를 생성한다. 동시 실행 수는 OS 기본값이며 워커를 생성하지 않는다. 생성 후 `IsInitialized()`를 확인한다. |
| `Register(iocpObject)` | 객체의 `GetHandle()`을 포트에 연결한다. 널 객체와 무효 핸들을 거부하며 소켓을 소유하거나 닫지 않는다. |
| `Dispatch(timeoutMs = INFINITE)` | 완료 패킷 하나를 기다려 이벤트의 소유 객체에 전달한다. 0ms는 즉시 확인한다. |
| 소멸자 | 내부 `Close()`로 완료 포트만 해제한다. 남은 I/O 완료 처리와 워커 합류를 먼저 마쳐야 한다. |
| `IsInitialized()` | 현재 핸들 보유 여부 조회. |

`IocpObject`는 `GetHandle()`과 `Dispatch(IocpEvent*, DWORD numOfBytes, DWORD error)`를 구현한다. 바이트 수와 오류는 Windows 원본 타입으로 전달한다. `error == ERROR_SUCCESS`이면 정상 완료이며 취소·실패 완료도 같은 콜백으로 전달하므로 해당 작업과 버퍼를 정리해야 한다. 객체 콜백 호출 후 `IocpCore::Dispatch()`의 반환값은 다음처럼 구분한다.

- `SC_SUCCESS`: 정상 완료를 전달했다. 이벤트 없는 수동 알림은 콜백 없이 성공으로 처리한다.
- `SC_IOCP_IO_FAILED`: 실패한 I/O의 완료를 원본 오류와 함께 객체에 전달했다. 반환값 확인 후 같은 작업을 다시 정리하지 않는다.
- `SC_IOCP_WAIT_TIMEOUT`: 완료 패킷 없이 제한 시간이 지났다. 콜백을 호출하지 않는다.
- `SC_IOCP_WAIT_FAILED`: 완료 패킷 없이 대기 자체가 실패했다. 콜백을 호출하지 않으며 원본 오류는 반환 직후 `GetLastError()`로 확인한다.
- `SC_IOCP_INVALID_OBJECT`: 등록 객체가 널이거나 완료 이벤트의 소유 객체가 없다. 후자는 I/O 요청 전 소유자 설정 누락에 해당한다.
- `SC_IOCP_NOT_INITIALIZED`: 생성자에서 포트 생성에 실패했다.

IOCP 결과는 공통 `StatusCode`의 IOCP 관련 항목으로 구분한다. `Register()`의 Windows API 실패 원인이 필요하면 반환 직후 `GetLastError()`를 확인한다. 인수·상태 검사에는 새 Windows 오류를 설정하지 않는다. `WSA_IO_PENDING`은 비동기 요청을 시작할 때 확인하는 값이므로 완료 대기 결과의 상태 코드로 추가하지 않는다.

I/O 요청 전 `IocpEvent::SetOwner()`로 소유 객체를 설정하고 완료 처리까지 이벤트·버퍼의 주소와 수명을 유지한다. 이벤트는 복사·이동하지 않는다. `Init()`은 이전 완료 처리 후 `OVERLAPPED` 영역만 초기화하며 종류와 소유 참조는 유지한다. 요청이 즉시 실패하고 완료 통지가 발생하지 않는 경우에는 호출자가 `SetOwner(nullptr)`로 참조를 해제한다. 소켓 종료나 취소 요청만으로 이벤트를 해제하지 않는다.

완료를 받으면 이벤트의 소유 참조를 콜백 직전에 해제하고 지역 `shared_ptr`로 콜백 동안 객체 수명을 유지한다. 객체가 이벤트를 멤버로 소유해도 완료 후 순환 참조가 남지 않게 하며 콜백이 다음 I/O를 시작한다면 소유자를 다시 설정해야 한다. 콜백 이후에는 이벤트를 다시 접근하지 않는다. 객체 내부 상태와 같은 이벤트의 재사용은 호출자가 동기화해야 한다.

새 I/O 중지와 남은 완료 처리, 워커 합류를 마친 뒤 포트를 소멸시킨다. 생성·소멸과 다른 호출을 동시에 수행하지 않는다. 현재 수동 알림 등록 API는 없으므로 워커 종료는 유한한 대기 시간과 별도 종료 조건 등으로 구성해야 한다. 제품 워커는 아직 구현하지 않았다.

현재 `IocpEvent` 기반 완료 분배까지 제공한다. `Listener`, `Session`, `AcceptEx` 로딩, 제품의 비동기 송수신 흐름은 다음 단계다. 로컬 검사는 입력 검증·이벤트 초기화·타임아웃, 실제 루프백 `WSARecv` 완료·취소, 다른 포트 중복 등록 실패, 소유자 누락 처리·콜백에서의 소유 참조 재설정·완료 후 객체 소멸을 확인한다.

구현 근거: Microsoft의 [CreateIoCompletionPort](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-createiocompletionport), [GetQueuedCompletionStatus](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-getqueuedcompletionstatus), [PostQueuedCompletionStatus](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-postqueuedcompletionstatus), [CancelIoEx](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-cancelioex) 문서.

## 작성 중인 서비스·세션

`Service`는 IOCP 코어와 세션 팩토리·`HashMap<uint64, SessionRef>`를 보관한다. 생성자는 `Service(type, address, factory, maxSessionCount)`이며 ServerService/ClientService는 `(address, factory, maxSessionCount)`로 받는다. 생성할 세션 타입은 호출부의 팩토리에서 선택하며 내부 기본 Session 팩토리는 없다. 예를 들어 `MakeShared<ServerService>(address, []() -> SessionRef { return MakeShared<GameSession>(); }, 100)`처럼 지정한다. IOCP 코어는 기존처럼 서비스 내부에서 생성한다. `ServerService`와 `ClientService`의 `Start()`는 부모의 IOCP 초기화·팩토리 설정 검사를 먼저 호출한다. 서비스는 `shared_ptr`로 소유하고 `Session`의 서비스 참조는 `weak_ptr`로 유지한다.

`CreateSession(OUT SessionRef& session)`은 `StatusCode`를 반환한다. 성공했을 때만 출력 인자를 교체하며 실패하면 기존 출력 값을 유지한다. 성공한 세션은 IOCP에 등록되고 서비스의 약한 참조를 보관한다. 해시맵에 추가하는 작업은 별도다. Session 생성자는 프로세스 공통 atomic 카운터로 1부터 ID를 한 번 발급하며 GetSessionId()로 조회한다. 삭제된 ID는 재사용하지 않고 생성·등록 실패에 따른 번호 공백은 허용한다. AddSession은 ID를 발급하지 않고 find로 중복을 검사한 뒤 정원 검사와 emplace를 같은 잠금 안에서 처리한다. RemoveSession은 StatusCode를 반환하며 nullptr는 SC_SERVICE_INVALID_SESSION, 미등록 세션은 SC_SERVICE_SESSION_NOT_FOUND, ID 기반 삭제 성공은 SC_SUCCESS다. 실제 삭제 시에만 Info 로그를 기록한다.

- `SC_SERVICE_INVALID_SESSION_FACTORY`: 세션 팩토리가 비어 있다.
- `SC_SERVICE_SESSION_CREATE_FAILED`: 팩토리가 널 세션을 반환했다.
- `SC_IOCP_NOT_INITIALIZED`: IOCP 코어가 없거나 초기화되지 않았다.
- 등록 실패: `Register()`가 반환한 기존 상태를 그대로 전달한다. `CreateSession()` 내부에서는 로그를 출력하지 않고 호출자가 반환된 상태를 확인해 기록한다.

최대 세션 수는 개발자가 지켜야 하는 생성 조건이며 생성자에서 `CORE_ASSERT(_maxSessionCount > 0)`로 확인한다. 이 검사는 Debug·Release 모두 실행하며 실패하면 진단 후 프로세스를 종료한다. 정상적으로 발생할 수 있는 정원 초과는 `AddSession()`이 `SC_SERVICE_SESSION_LIMIT_REACHED`로 반환한다. 검사와 삽입은 같은 뮤텍스 잠금 안에서 처리하며 중복 등록은 성공으로 처리하고 개수를 늘리지 않는다. 삭제도 같은 뮤텍스를 사용한다. 실제 추가·삭제 시 잠금 안에서 개수를 저장하고 잠금을 해제한 뒤 Info 로그로 기록한다. 중복 추가·미등록 세션 삭제는 기록하지 않는다. 두 개수 조회 API는 제공하지 않는다. 해당 로그는 Release에서도 활성화되며 로거의 출력 대상·최소 레벨 설정을 따른다. 여러 스레드의 로그 출력 순서가 변경 순서와 같지는 않을 수 있다. 정원은 등록된 세션 집합에 적용하며 `CreateSession()`은 자리를 예약하지 않는다. 등록 실패 시 세션 소유권은 호출자에게 남는다.

현재 제품 `Session`은 생성자에서 소켓 생성, 소멸자에서 소켓 정리 결과를 받아 실패 로그를 남긴다. 완료 처리와 접속·송수신은 아직 미구현이다.

로컬 `Tests/ServiceTests.cpp`가 있으면 `backend_service`를 조건부 등록한다. PCH 없이 공개 헤더를 컴파일하고 팩토리 누락·널 반환·무효 소켓·다른 IOCP 등록 실패·정상 등록·출력 보존·서비스 약한 참조를 확인한다. 정상 등록 검사는 테스트에서만 소켓을 소유하는 파생 세션을 사용한다. 다른 로컬 테스트 소스의 유무에 따라 전체 CTest 개수는 달라진다.

## 공통 로거

`Core/Logger.h`의 전역 `GLogger`를 사용한다. `main()`에서 출력 대상과 최소 레벨을 설정하고, 이후에는 로그 매크로만 호출한다.

```cpp
const StatusCode result = GLogger->Init(LogOutput::Both, LogLevel::Info,
    "logs/backend-server.log");
if (result != StatusCode::SC_SUCCESS)
{
    LOG_ERROR("로그 초기화 실패: %s", GetStatusMessage(result));
    return 1;
}

LOG_INFO("서버 시작");
LOG_WARNING("접속 수: %d", 100);
LOG_ERROR("연결 실패: %d", error);
```

- 출력 대상: `LogOutput::Console`, `File`, `Both`. 파일 기본 경로는 `logs/backend.log`다.
- 레벨: `Trace < Debug < Info < Warning < Error < Fatal`. 기본 최소 레벨은 `Info`이며 `SetMinimumLevel()`로 변경한다.
- 매크로: `LOG_TRACE / LOG_DEBUG / LOG_INFO / LOG_WARNING / LOG_ERROR / LOG_FATAL`. `Fatal`도 프로그램을 자동 종료하지 않는다.
- 형식: `[로컬 날짜와 시간.밀리초] [레벨] [호출 함수] 메시지`. Release에서는 `LOG_TRACE`·`LOG_DEBUG`와 그 인자 평가를 제거한다.
- UTF-8 printf 형식의 `%d`·`%s` 등을 사용한다. 동적 문자열은 `LOG_INFO("%s", message.c_str())` 또는 `GLogger->Log(LogLevel::Info, message)`로 전달한다.

`Init()`만 `StatusCode`를 반환한다. 잘못된 출력·레벨, 빈 경로, 디렉터리 생성 실패, 파일 열기 실패를 구분하며 실패 시 기존 설정을 유지한다. 개별 로그 호출은 `void`이며 반환값을 검사하지 않는다. 공개 진단 구조체와 별도 옵션 구조체는 두지 않는다. 잘못된 레벨이나 빈 형식 포인터로 출력하면 기록하지 않으며, 잘못된 최소 레벨 변경은 무시한다.

파일은 부모 폴더를 자동 생성하고 기존 파일에 UTF-8 BOM 없이 추가 기록한다. 실제 콘솔에서는 UTF-16 `WriteConsoleW`를 사용하고 리다이렉션에는 UTF-8을 유지한다. 콘솔 코드 페이지는 변경하지 않는다. `Error`·`Fatal`은 표준 오류, 나머지는 표준 출력으로 보낸다. 한글 파일 경로도 UTF-8 `std::string`으로 전달한다. 내부에서 절대 경로·UTF-16으로 변환하고 `SHCreateDirectoryExW`로 부모 폴더를 생성하므로 Windows Shell API의 경로 길이 제한을 따른다.

같은 로거의 호출은 mutex로 직렬화하며 호출한 스레드에서 출력·파일 flush를 완료한다. 콘솔 출력에 실패해도 파일 기록을 시도하고, 파일 기록에 실패하면 표준 오류에 짧게 알린다. 출력 성공을 호출부에 반환하거나 보장하지 않는다. 비동기 큐·파일 순환·보관 기간 관리는 포함하지 않는다.

서버는 `logs/backend-server.log`, 테스트 클라이언트는 `logs/backend-test-client.log`에 기록한다. 상대 경로는 실행 시 작업 디렉터리 기준이며 `logs/`는 Git에서 제외한다.

`CoreGlobal`이 로거를 멤버로 소유하고 `GLogger`는 재할당할 수 없는 접근 포인터다. 기본 상태는 콘솔·Info다. 작업 스레드는 `main()` 종료 전에 모두 종료·합류해야 한다. `GLogger`를 직접 삭제하거나 다른 전역 객체의 생성자·소멸자에서 로그를 호출하지 않는다. 독립 출력이 필요하면 지역 `Logger`를 생성해 같은 `Init()`을 사용한다.

상태 코드 항목은 `SC_대문자_스네이크` 형식으로 명명한다. 종류별 번호 대역은 사용하지 않으며 `SC_SUCCESS = 0` 이후 값은 선언 순서대로 자동 부여한다. 상태 판단에는 숫자 리터럴 대신 열거 항목을 사용한다. 공통 상태 코드는 `Core/StatusCode.h`에서 정의한다. C++11 범위에 맞춰 반환값 경고 속성은 제거했으며 호출자는 성공·실패를 명시적으로 확인한다. 성공은 `SC_SUCCESS = 0`이며 `GetStatusMessage()`로 한국어 설명을 얻는다. 업무상 실패를 판단해야 하는 작업은 오류 코드를 반환하고, 로그를 남기는 호출에는 이 규칙을 적용하지 않는다. 단순 상태 판단·값 조회 및 Winsock 원본 오류 조회도 기존 반환형을 유지한다. 프로젝트의 `try-catch`와 직접 `throw`는 사용하지 않으며 자원은 RAII로 정리한다. 표준 라이브러리의 자원 부족 예외까지 반환값으로 바꾸지는 않는다.

CTest는 레벨 필터·한글·추가 기록·동시 기록·출력 대상·초기화 실패 및 매크로 동작을 확인한다. `jh_backend_logger_tests --console`은 실제 콘솔의 한글 출력과 코드 페이지 유지 여부를 확인하며, 일반 검사는 빌드 폴더의 `logger-tests-*`에 산출물을 남긴다.

## 미리 컴파일된 헤더(PCH)

`Core/Pch.h`에 현재 사용하는 공통 타입·컨테이너·전역 로거·오류 코드 헤더와 Windows·표준 헤더를 모았다. 폴더 생성에 사용하는 Shell 헤더도 포함한다. CMake의 `target_precompile_headers`로 Core·서버·테스트 클라이언트에 적용하며 각 타깃·구성별로 PCH를 생성한다.

CMake가 PCH 생성용 소스와 자동 포함 설정을 관리하므로 별도 `Pch.cpp`나 소스별 `#include "Core/Pch.h"`는 필요하지 않다. 공개 헤더는 PCH 없이도 사용할 수 있도록 필요한 헤더를 직접 포함한다.

## 인코딩

Visual Studio CMake 출력 창에서 vcpkg의 한국어 메시지가 깨지는 경우를 피하기 위해 프리셋에 `VSLANG=1033`을 설정했다. 빌드 도구 메시지는 영어로 출력하며 IDE 표시 언어와 프로젝트가 작성한 한국어 실행 로그는 변경하지 않는다. 수정 후 Visual Studio에서 CMake 구성을 다시 실행한다. 이는 출력 인코딩을 직접 수정하는 대신 비ASCII 메시지를 피하는 우회 방법이다.

직접 작성한 C++ 소스·헤더는 UTF-8 BOM과 CRLF를 사용한다. MSVC의 `/utf-8` 옵션으로 소스 문자 집합과 실행 문자열을 UTF-8로 지정한다. 백엔드 내부 일반 텍스트는 UTF-8 `std::string`을 사용하며 Windows UTF-16 API와는 경계에서 변환한다.

이 폴더의 `.gitattributes`는 해당 C++ 파일을 텍스트로 관리하고 체크아웃 시 CRLF를 유지한다. 인코딩 재변환은 사용하지 않는다. CMake·JSON·Markdown은 UTF-8이다. 생성 코드·외부 라이브러리에는 소스 변환 규칙을 적용하지 않는다.

UTF-8 BOM과 `/utf-8`만으로 콘솔 출력 코드 페이지가 바뀌지는 않는다. 현재 공통 로거는 실제 콘솔에서 `WriteConsoleW`를 사용하므로 코드 페이지에 의존하지 않으며 두 진입점의 `SetConsoleOutputCP` 초기화는 제거했다. 파일·파이프에는 UTF-8을 유지한다.

## 다음 작업

IOCP·세션 수명·종료 절차를 설계하고, 이후 프레이밍·메시지 크기·Protobuf 스키마를 정한다. 이번 템플릿은 이 설계 선택을 확정하지 않는다. GitHub Actions 워크플로도 아직 구성하지 않았다.

## 확인 결과와 근거

2026-10-21에 MSVC 19.51.36260.0, SDK 10.0.26100.0, CMake 4.3.1-msvc1, vcpkg 2026-07-27에서 Debug·Release 빌드 및 각 CTest 시작 검사 2/2 통과를 확인했다. 서버·클라이언트 직접 실행의 한국어 출력과 UTF-16 LE BOM도 확인했다. UE·네트워크·DB·GitHub Actions는 검증하지 않았다.

2026-10-23에 직접 작성한 소스·헤더 5개의 UTF-8 BOM과 변환 전후 텍스트 동일성을 확인했다. manifest 설치 ON으로 CMake 구성 후 PCH 포함 Debug·Release 재빌드와 각 CTest 시작 검사 2/2가 통과했다. Visual Studio F5 화면은 확인하지 않았다.

- [MSVC 소스 문자 집합과 BOM 감지](https://learn.microsoft.com/en-us/cpp/build/reference/source-charset-set-source-character-set)
- [CMake VS 2026 생성기](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html)
- [Git working-tree-encoding](https://git-scm.com/docs/gitattributes)

로컬 `Tests/ServiceCapacityTests.cpp`가 있으면 `backend_service_capacity`를 조건부 등록한다. 정원 초과·중복 등록·삭제 후 재등록 및 동시 추가·삭제와 테스트 전용 파생 클래스에서 잠금으로 보호한 개수 조회를 확인한다. 기존 `backend_service`는 기본 Session의 소켓이 무효라는 이전 전제를 포함하므로 현재 검증 통과 대상으로 보고하지 않는다.

작성 중인 `Listener`는 실패한 Accept 완료의 세션을 정리하고 정상 등록을 건너뛴다. 종료 중 도착한 완료도 정리하며, 종료 중이 아닌 비취소 실패는 기존 재요청 경로를 사용한다. `Close()`는 소켓 닫기 결과를 반환하고 소멸 경로는 실패 로그를 기록한다. 주소 출력 버퍼·즉시 실패 시 owner 해제·즉시 실패 재시도·종료 동기화 및 완료 회수·이벤트 메모리 정리는 아직 별도 수정이 필요하므로 실제 연결 수락·안전한 종료가 검증된 상태는 아니다.

`WinsockRuntime` 생성자는 WSAStartup 성공 후 private SocketUtils::Init을 실행한다. 호출자는 GetSocketInitResult()로 전체 StatusCode를 한 번 확인하고 실패 시 GetWinsockError()로 원본 오류를 조회한다. WSA 시작 실패는 SC_NET_WINSOCK_STARTUP_FAILED, 확장 함수 조회 실패는 SC_NET_EXTENSION_FUNCTION_BIND_FAILED다. 확장 함수 초기화가 실패해도 WSA 시작이 성공했다면 소멸 시 WSACleanup을 호출한다. SocketUtils 생성은 금지하며 별도 자동 초기화 생성자는 제거했다. 서버·테스트 클라이언트 진입점도 통합 결과를 확인한다. 초기화는 소켓·워커 시작 전에 직렬로 수행한다. Listener의 즉시 실패 재귀 재시도는 보류 상태다.

`SocketUtils::SetUpdateAcceptSocket(socket, listenSocket)`은 AcceptEx 성공 완료 후 SO_UPDATE_ACCEPT_CONTEXT를 반영하고 StatusCode를 반환한다. Listener는 세션 등록 전에 호출하며 실패 시 로그를 남기고 수락 세션 참조를 해제한 뒤 기존 재요청 경로로 진행한다. LINGER 설정은 추가하지 않았다. 로컬 검사에서 별도 버퍼·OVERLAPPED를 사용하는 실제 루프백 AcceptEx 완료 후 컨텍스트 갱신과 getpeername 상대 주소 조회를 확인했으며, 이는 작성 중인 제품 Listener 전체 흐름의 검증과 구분한다.

`Core/SendBuffer.h`의 SendBuffer·SendBufferChunk·SendBufferManager는 [이전 프로젝트](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/SendBuffer.cpp)의 청크/TLS 구조를 현재 메모리 정책에 맞춰 이식했다. GSendBufferManager->Open(size)로 1~6000바이트를 예약한다. 스레드마다 LSendBufferChunk에 6000바이트 청크 하나를 보관하고, Close한 실제 작성 크기만큼 앞에서부터 소비한다. 청크가 부족하면 TLS 참조를 반납하고 풀에서 다른 청크를 받는다. 청크 풀은 비어 있을 때만 새로 할당하며 마지막 버퍼와 TLS 참조가 사라진 청크만 재사용한다. 잠금은 풀에서 청크를 가져오거나 반납할 때만 사용한다.

GetWritePos()/GetFreeSize()로 범위를 확인해 작성한 뒤 OnWrite(bytes)를 호출하고 Close()로 완료하거나, 직접 작성 후 Close(totalBytes)를 호출한다. Open·작성·Close는 같은 생산 스레드에서 수행하며 이전 버퍼를 Close하기 전 같은 TLS에서 다음 버퍼를 Open하지 않는다. Close 후 다른 스레드로 전달하며 송신 완료까지 SendBufferRef를 유지한다. Close 전 버퍼를 버리면 소멸자가 예약을 취소하므로 해당 해제 역시 생산 스레드에서 한다. 음수·공간 초과는 기존 상태 코드를 반환하며 완료 후 OnWrite/Close는 SC_BUFFER_ALREADY_CLOSED, GetWritePos는 CORE_ASSERT로 차단한다. 원시 포인터를 저장해 두고 완료 후 수정하지 않는다. OnWrite/Close는 이미 발생한 범위 밖 쓰기를 복구하지 않는다.

SendBufferManager는 CoreGlobal이 멤버로 소유하고 GSendBufferManager로 접근한다. 선언 순서는 Memory → Logger → SendBufferManager → ThreadManager여서 메모리가 가장 먼저 생성되고 마지막에 소멸한다. GMemory는 이 Memory를 가리키며 매니저의 강제 선행 초기화 호출은 제거했다. 매니저가 Mutex와 Vector<SendBufferChunk*>를 직접 보관하며 마지막 청크 참조가 해제되면 삭제자가 매니저의 Push로 반환한다. 캐시는 청크를 소유하고 소멸자에서 Xdelete로 해제하며 공유 포인터 재반납은 발생하지 않는다. 모든 SendBuffer·TLS 청크 참조를 반환하고 워커를 합류한 뒤 매니저를 소멸해야 한다. 매니저 소멸 이후 반환은 지원하지 않는다. ThreadManager::DestroyTLS는 LSendBufferChunk를 reset하고 일반 스레드의 TLS는 스레드 종료 시 자동 해제된다. 모든 버퍼와 워커는 공통 Memory 소멸 전에 정리해야 한다. 청크 객체·SendBuffer 객체·풀 컨테이너는 공통 Allocator 정책을 사용한다. 사용자 요청으로 청크 shared_ptr의 제어 블록은 원본처럼 표준 할당자를 사용하며 Pop에서 별도 StlAllocator를 지정하지 않는다. MakeShared/ObjectPool의 제어 블록 정책은 이번 변경 범위가 아니다.

```cpp
SendBufferRef buffer = GSendBufferManager->Open(128);
// buffer->GetWritePos()에 최대 128바이트를 작성한다.
const StatusCode result = buffer->Close(actualWriteSize);
// 성공 시에만 송신 큐에 보관하고 송신 완료까지 참조를 유지한다.
```

2026-11-23 매니저 캐시 직접 소유 변경 후 Debug·Release 전체 빌드·CTest 각 9/9 통과. 작성/취소·청크 경계·부분 작성 공간 회수·기존 데이터 보존·재사용·8스레드 TLS/타 스레드 반납·반납 후 매니저 소멸·종료 메모리 회수를 확인했다. 매니저보다 오래 사는 버퍼 검사는 이전 계약의 이력이며 현재는 적용하지 않는다. 실제 WSASend·부분 송신·세션 큐 연동과 속도/메모리 성능 비교는 아직 수행하지 않았다. 이전 단순 버퍼 구현은 Git 이력에 있으며 추후 동일 부하로 비교한다.

## 메인 연결 실행

서버를 먼저 실행한 뒤 테스트 클라이언트를 실행한다. ClientService::Start는 공통 준비 검사 후 최대 세션 수만큼 CreateSession → Connect를 요청한다. 생성/요청 즉시 실패는 원래 상태 코드로 반환하며, 성공은 연결 요청 등록까지를 의미한다. 실제 연결 완료는 Dispatch에서 처리한다. 시작 중 일부 요청 뒤 실패했을 때의 취소·완료 회수는 TODO다. 클라이언트 Main은 Start만 호출하며 디버거 연결 시 그 직전에 1초 대기한다. 이후 워커와 메인이 Dispatch를 수행하며 클라이언트는 메인을 포함한 논리 코어 수(최소 2)만큼 사용한다. 종료 요청과 정상적인 완료 배출은 아직 연결하지 않았고 Recv/Send는 빈 구현이다. 이번 Debug·Release 제품 실행에서는 양쪽 세션 등록 로그를 확인한 뒤 검사 프로세스를 강제 종료했다.

## 객체 풀

`Core/ObjectPool.h`는 [이전 프로젝트 ObjectPool](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/blob/master/ServerCore/ObjectPool.h)을 현재 정책에 맞춰 이식한 헤더 전용 템플릿이다. `ObjectPool<T>::Pop(args...)`은 타입 전용 MemoryPool 블록에 생성자를 실행하고 `Push(ptr)`는 소멸자를 실행한 뒤 블록을 반납한다. 객체의 이전 상태는 보존하지 않는다. Pop/Push끼리 사용하며 new/delete·Xnew/Xdelete와 혼용하지 않는다. `MakeShared(args...)`는 마지막 강한 참조 해제 시 Push를 호출하며 원본처럼 제어 블록은 표준 할당자를 사용한다. weak_ptr가 남아 있어도 객체는 이미 소멸·반납되고 해당 weak_ptr로 새 객체를 얻을 수 없다.

현재 PoolAllocator 정책이고 정렬이 MEMORY_ALLOCATION_ALIGNMENT 이하인 타입은 전용 MemoryPool을 사용한다. BaseAllocator·StompAllocator를 선택하거나 과도 정렬 타입이면 Xnew/Xdelete로 공통 정책을 따른다. 기존 _STOMP 매크로는 다시 도입하지 않았다. 원본처럼 정적 멤버 s_allocSize와 s_pool을 두고 Pop/Push에서 직접 처리한다. 풀 경로의 생성자는 예외를 던지지 않는 계약이며 별도 생성 실패 가드는 두지 않는다. 풀 할당 실패는 CORE_ASSERT로 종료한다. 모든 사용자는 타입별 정적 풀 소멸 전에 반납해야 한다. 공통 Memory는 CoreGlobal이 소유하며 ObjectPool에서 GetInstance를 강제로 호출하지 않는다.

SendBufferChunk::Open은 `ObjectPool<SendBuffer>::MakeShared(...)`를 사용한다. 송신 데이터 저장 청크 풀/TLS와 SendBuffer 객체의 타입별 풀은 별개다. 청크는 마지막 버퍼/TLS 참조가 없어져야 재사용하며 SendBuffer는 마지막 강한 참조가 없어지면 소멸 후 객체 풀로 반환한다. 새로 얻은 SendBuffer는 작성 크기·완료 여부·청크 참조를 생성자에서 다시 설정한다.

Debug·Release 전체 빌드·CTest 각9/9 통과. 전용 블록 재사용·생성/소멸·weak 수명·이동 전용 인자 전달·64바이트 정렬·8스레드8000회 Pop/Push·타 스레드 반납과 기존 송신 청크 검사를 포함한다. 검사용 alignas(64) 타입에 패딩 경고 C4324가 발생하며 테스트 의도에 따른 것이다. Base/Stomp로 선택한 ObjectPool의 별도 빌드·성능 비교·강제 OOM·생성자 예외 주입은 이번에 실행하지 않았다.
## 로직 작업 기반과 락

2026-11-24 사용자 요청으로 [이전 ServerCore](https://github.com/soonsoo3595/Iocp_Server_MatchMaking/tree/master/ServerCore)의 Lock/DeadLockProfiler, Job/LockQueue/GlobalQueue/JobQueue/JobTimer를 이식했다. DB·유틸리티, Session 송수신·패킷·세션 콜백은 이번 범위에 포함하지 않는다. 기존 제품 Main과 기존 클래스의 표준 Mutex 사용은 그대로 유지한다.

- Lock은 읽기/쓰기 스핀락이다. WriteLock 재진입과 쓰기 소유자의 ReadLock은 허용하며 읽기에서 쓰기 승격은 지원하지 않는다. ReadLockGuard/WriteLockGuard 및 USE_LOCK/USE_MANY_LOCKS/READ_LOCK/WRITE_LOCK 계열 매크로를 제공한다. 매크로 사용 헤더에서 Core/Lock.h를 직접 포함한다. 최대 대기 10초 후 진단·중단한다. 16비트 스레드 ID와 읽기/쓰기 카운트 범위를 검사하며 스레드 ID는 처음 사용 시 자동 초기화한다. 누적 ID가 65535를 초과하는 환경은 현재 규약 밖이다.
- DeadLockProfiler는 Debug에서 Lock의 이름별 획득 순서를 기록하고 사이클이면 진단 후 중단한다. 매크로는 타입 이름을 사용하므로 같은 타입의 서로 다른 락 인스턴스를 구분하지 못한다. 읽기/쓰기 모드를 구분하는 완전한 데드락 검출기가 아니며 잠금 순서의 잠재 사이클 진단이다. 내부 동기화는 표준 Mutex, 스레드별 획득 스택은 LLockStack을 사용한다.
- Job은 콜백 또는 소유자를 유지하는 멤버 함수와 인자를 보관한다. C++11 std::bind를 사용해 값을 저장하며 const 참조 매개변수도 값 보관 후 전달한다. 비동기 경계의 참조·포인터 수명은 호출자가 보장한다. 콜백은 예외를 밖으로 전파하지 않는 계약이다.
- LockQueue는 잠금 기반 FIFO다. PopAll은 같은 잠금 안에서 직접 꺼내며 Pop을 중첩 호출하지 않는다. Clear는 참조 소멸을 잠금 밖에서 수행한다.
- JobQueue는 같은 큐의 작업을 한 실행자가 처리한다. DoAsync는 현재 다른 큐를 실행 중이지 않으면 호출 스레드에서 바로 실행할 수 있다. 중첩 실행 또는 Push(job, true)는 GlobalQueue로 이관한다. Job·JobData는 ObjectPool을 사용한다. 큐는 shared_ptr로 생성한다. ClearJobs는 Push/Execute를 멈추고 GlobalQueue의 해당 예약 참조를 정리한 뒤 호출해야 하며 작업 수 카운트도 함께 감소한다.
- JobTimer는 밀리초 지연과 weak 대상 큐를 저장한다. Distribute는 기한이 된 항목을 꺼내 살아 있는 대상 큐에 pushOnly로 배분한다. 같은 시각의 작업 간 순서는 보장하지 않는다. 대상으로 가는 멤버 Job이 소유자를 강하게 잡았다면 타이머의 weak_ptr만으로 그 소유자가 만료되지는 않는다.

CoreGlobal 소유 순서는 Memory → Logger → DeadLockProfiler → SendBufferManager → GlobalQueue → JobTimer → ThreadManager이며 소멸은 역순이다. GDeadLockProfiler/GGlobalQueue/GJobTimer를 제공한다. 새 TLS는 LLockStack, LEndTickCount, LCurrentJobQueue다. ThreadManager::DoGlobalQueueWork와 DistributeReservedJobs를 제공하지만 제품 Main에는 자동 연결하지 않았다. 호출자가 IOCP를 유한 시간 Dispatch하고 작업 시간 예산을 갱신하는 루프에 연결해야 한다.

```cpp
LEndTickCount = ::GetTickCount64() + 64;
ThreadManager::DistributeReservedJobs();
ThreadManager::DoGlobalQueueWork();
```

종료 시 새 작업·예약을 막고 워커를 종료·합류한 다음 GJobTimer->Clear(), GGlobalQueue->Clear(), 보유 큐의 ClearJobs()로 남은 참조를 정리한다. 이 정리는 main을 반환하기 전에 수행해야 한다. 타입별 정적 ObjectPool의 수명에 의존하므로 CoreGlobal 소멸자까지 예약 작업 정리를 미룰 수 없다. JobTimer 소멸자는 미정리 예약이 없는지 검사한다. 다른 스레드가 작업을 넣거나 실행하는 동안 ClearJobs로 실행 상태를 재설정하지 않는다.

Debug·Release 전체 빌드·전체 CTest 각10/10 통과. 8스레드16000회 쓰기·재진입/읽기, PopAll, 즉시/전역/중첩 실행, 8생산자·4실행자의 4000작업 직렬 처리, 타이머 배분·취소·대상 만료, const 참조 인자 저장, 종료 메모리 회수를 확인했다. 별도 검사 프로세스에서 사이클 진단과 종료코드3도 두 구성에서 확인했다(Release는 프로파일러 직접 호출). 실제 제품 워커 연동·성능·OS 락 타임아웃·예외 주입·종합 정상 종료는 이번 미검증이다.
## 공통 잠금 적용

2026-11-25 사용자 요청으로 Service·SendBufferManager·ThreadManager·Logger·Session의 Mutex 멤버를 USE_LOCK으로 변경했다. 세션 집합 삽입/삭제, 청크 캐시 Pop/Push, 스레드 목록 추가, 로거 설정·출력은 상태를 바꾸므로 WRITE_LOCK을 사용한다. Logger의 파일 위치/출력도 변경되므로 Log/Write는 읽기 락이 아니다. Session은 아직 미사용하던 잠금 멤버만 바꿨으며 송수신 로직을 추가하지 않았다. 생성 후 변경하지 않는 값의 getter에는 불필요한 락을 추가하지 않는다. 검사에서 세션 집합을 조회하는 경로는 READ_LOCK으로 변경했다.

DeadLockProfiler 내부는 Mutex를 유지한다. 여기에 진단 대상 Lock을 쓰면 Lock→DeadLockProfiler→Lock으로 재진입하기 때문이다. Types의 표준 별칭도 이 기반 동기화와 로컬 검사 용도로 유지한다. Lock 자체의 실패 진단은 stderr에 직접 출력해 Logger의 WRITE_LOCK으로 재진입하지 않는다.

TLS 락 스택은 송신 청크보다 먼저 생성하고 나중에 소멸한다. 청크의 자동 반환 시에도 잠금 진단이 동작해야 하므로 이 순서를 유지한다. 최초 Debug 종료 검사에서 역순 때문에 실패했으며 생성 순서 조정 후 최종 Debug·Release 전체 빌드·CTest 각10/10을 통과했다. 성능 우위는 측정하지 않았다.
## 이동 사용 기준

2026-11-26 사용자 결정으로 복사 가능한 값은 기본적으로 복사하고 std::move는 이동 전용 타입 등 꼭 필요한 경우에만 사용한다. 검토 후 제품 코드 7파일의 std::move 14곳을 제거했다. 세션 팩토리(std::function), shared_ptr/weak_ptr, 콜백 보관과 현재 LockQueue의 JobRef/JobQueueRef 전달은 복사를 사용한다. LockQueue는 원본처럼 복사 가능한 값을 보관하는 계약이다. Xnew·MakeShared·ObjectPool·멤버 작업의 std::forward는 인자 전달 및 unique_ptr 같은 이동 전용 생성 인자 지원에 필요하므로 유지한다. 복사 비용의 성능 우열은 이번에 측정하지 않았다. Debug·Release 전체 빌드·CTest 각10/10 통과.
2026-12-01 사용자 요청으로 ObjectPool을 원본 형태로 단순화했다. PopImpl/PushImpl·GetPool·생성 실패 가드를 제거하고 정적 풀과 직접 Pop/Push, 표준 shared_ptr 제어 블록을 사용한다. 공통 할당 정책과 과도 정렬 타입의 Xnew/Xdelete 경로는 유지했다. 관련 ObjectPool·SendBuffer·JobSystem 타깃의 Debug/Release 빌드 및 각 검사 3/3을 확인했다. 전체 검사와 성능 비교는 이번에 실행하지 않았다.

## Assert 분류와 검토 — 2026-12-01

- `CORE_STATIC_ASSERT`: MemoryHeader/MemoryPool 정렬, 헤더 뒤 데이터 정렬, ObjectPool 헤더 포함 크기의 오버플로, RecvBuffer의 고정 배수와 SendBufferChunk 고정 크기처럼 컴파일 시점에 확정되는 조건을 검사한다. ObjectPool의 s_allocSize는 constexpr다.
- `CORE_ASSERT`: 생성자 인수·포인터·버퍼 위치·락 소유 상태·진행 중 작업·실제로 발급된 스레드 ID처럼 실행 시점에 정해지는 내부 전제를 검사한다. 최대 세션 수와 RecvBuffer 생성 용량은 호출 시 받는 값이므로 런타임 검사를 유지한다. Memory의 poolIndex도 실제 생성 루프 결과이므로 런타임 검사다. ThreadManager는 16비트 ID 범위와 TLS 정리 시 락/JobQueue 잔존 여부를 검사한다.
- 예상 가능한 실행 실패는 StatusCode와 if로 처리한다. 서버·클라이언트 Main의 Start 실패는 로그 후 반환 코드 1로 종료한다. 고정 주소 파싱은 먼저 호출한 뒤 반환값을 CORE_ASSERT로 검사한다. 타입별 할당 정책을 선택하는 std::is_same 분기는 Assert 대상이 아니다.
- Core·Server·TestClient 전체 코드를 검토했다. Listener의 CreateSession/AcceptEx 즉시 실패 재귀 재시도는 지속 실패 시 스택 소진 위험이 있고, Close와 AcceptEx 재등록 사이에는 소켓 접근 동기화가 없다. 기존 보류 항목으로 이번에는 변경하지 않았다. Service::Stop의 세션 종료·완료 회수와 제품 워커 종료 경로, Recv/Send 실제 처리는 여전히 미구현이다.
- 검증: Debug/Release 전체 빌드 및 CTest 각 10/10 통과. 제한 환경의 Debug 로컬 연결 검사 2개 실패 후 로컬 접속 허용 환경에서 전체 검사를 다시 통과했다. 별도 헤더 사본으로 BUFFER_COUNT=2 컴파일 성공/0 컴파일 실패(C2338)를 확인했고, ID 65535 허용/65536 Assert 중단(종료 코드 3)을 Debug/Release에서 확인했다. 기존 C4100 및 검사 타입 C4324 경고는 남아 있다. 제품 프로세스의 정상 종료·리스너 경합 스트레스·장기 성능·Base/Stomp 별도 정책 검사는 이번에 실행하지 않았다.

## 임시 텍스트 프로토콜 — 2026-12-09

서버와 C++ TestClient의 Protobuf 연결 확인용이다. 계약은 `docs/specs/text-protocol.md`를 따른다. 실제 게임 메시지가 자리 잡으면 임시 텍스트 메시지와 세션을 제거한다.

서버를 먼저 실행하고 TestClient를 두 번 실행한다. 각 클라이언트의 `텍스트 서버 연결 완료` 로그 이후 콘솔에 한 줄을 입력하면 UTF-8 `C_TEXT_REQUEST`를 보낸다. 요청 ID는 각 클라이언트에서 1부터 증가한다. `TEXT_RESULT`는 해당 요청의 결과만 표시하고, 텍스트는 `TEXT_BROADCAST`를 받았을 때 송신자 세션 ID와 함께 표시한다. 로컬 입력 자체를 수신 목록에 다시 추가하지 않는다. 리디렉션 입력은 UTF-8을 사용한다. EOF는 워커 종료 신호가 아니며 현재 프로그램은 기존처럼 계속 Dispatch한다.

- `Protocol/TextPacket`: 명시적 리틀엔디안 4바이트 헤더와 Protobuf 본문을 닫힌 SendBuffer로 만든다. PacketSession은 전체 길이 4~6000만 허용한다.
- `Server/TextServerSession`: 요청을 파싱하고 서버의 세션 ID를 넣어 송신자 포함 Broadcast한 뒤 요청자에게 결과를 보낸다.
- `TestClient/TextClientSession`: 요청 송신 및 결과/전달 패킷 분기. Main은 이 타입을 팩토리로 주입하고 한 개의 IOCP 워커와 콘솔 입력을 사용한다.
- `Enum.proto`: `TEXT_RESULT_SUCCESS=0`, `TEXT_RESULT_FAILURE=1`. 성공은 전체 세션에 대한 로컬 송신 요청 성공이며 원격 수신 완료 보장이 아니다. Broadcast 도중 실패하면 일부 세션에는 이미 전달됐을 수 있으며 되돌리지 않는다. 결과 패킷의 송신 자체가 실패하면 로그만 남긴다.
- 잘못된 길이·알 수 없는 ID·Protobuf 파싱 실패는 기존 연결 종료 경로를 사용한다. 과도한 직렬화 크기는 할당 전에 상태 코드로 거부한다. 요청이 6000 이내여도 전달 메시지의 직렬화 크기가 상한을 넘으면 실패 결과를 보낸다. 중복 요청·빈 문자열·공백 등 추가 업무 규칙은 없다.

검증: manifest ON 구성과 Debug/Release 전체 빌드를 완료했다. 실제 제품 서버와 TestClient 프로세스 두 개에서 한글 요청의 대응 요청 ID/성공 결과 및 양쪽의 동일 텍스트·송신자 ID를 확인했다. 잘못된 6001바이트 헤더·4바이트 미만 길이·깨진 Protobuf·알 수 없는 ID도 거부했다. 최종 CTest는 Debug/Release 각 12/12를 통과했으며 제품 직렬화 6000바이트 성공·6001바이트 거부와 파서의 분할/연속/경계 검사를 포함한다. 요청은 상한 이내지만 전달 직렬화가 초과하는 경우의 result=1도 양 구성에서 확인했다. 검증 스크립트와 로그는 Tests/out에 로컬 보관한다. 검사 후 프로세스를 강제 종료했으며 정상 종료·UE 연동·성능/장기 검증을 뜻하지 않는다.
