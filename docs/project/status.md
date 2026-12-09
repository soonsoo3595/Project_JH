# Project JH 현재 상태

최종 갱신: 2026-12-09 (Asia/Seoul)
상태 관리: 현재 PM 채팅

## 현재 단계

2026-12-09 사용자 승인으로 임시 텍스트 Protobuf 프로토콜과 C++ 서버/TestClient 연결·동작 확인을 완료했다. [명세](../specs/text-protocol.md)에 4바이트 리틀 엔디안 size/id·전체 최대 6000바이트·UTF-8, ID 1000 요청/1001 결과/1002 전달과 필드·처리 순서를 기록했다. 성공 0·실패 1을 사용하고 서버는 Broadcast 요청 후 요청자에게 결과를 보낸다. 성공은 로컬 송신 요청 결과이며 원격 수신 ACK가 아니다. 일부 대상 실패 시 부분 전달이 가능하고 롤백하지 않는다. 임시 프로토콜은 실제 게임 프로토콜이 자리 잡으면 제거하는 방향이다.

백엔드 보고 기준 manifest ON·Debug/Release 전체 빌드·CTest 각 12/12 및 실제 제품 서버/TestClient 두 개의 한글 요청·응답·송신자 포함 양측 각 1회 전달을 확인했다. 6000/6001 경계·리틀 엔디안·잘못된 길이/파싱/ID의 연결 종료를 확인했으며 전체 6000바이트 요청의 전달 메시지가 6002바이트가 된 경우 실패 결과를 확인했다. UTF-8 리디렉션 입력을 검사했고 대화형 키보드·UE·제품 정상 종료는 미검증이다. 검사 프로세스는 강제 종료했으며 기존 Listener/ServiceStop·과거 원인 미확정 MemoryPool·성능 보류는 유지한다. 현 브랜치는 codex/issue-3-text-protocol이며 기존 운영규칙·cpp.hint를 보존했다. 커밋·push·PR·이슈 종료는 미수행이다. 아래 메시지 없는 proto·제품 왕복 미구현 설명은 이전 기반 단계의 이력이다. PM은 명세와 보고를 대조했으며 별도 빌드·실행·리뷰는 수행하지 않았다.

2026-12-09 현재 단계는 백엔드 초기 기반 구축 완료, 실제 언리얼 연동 검증 대기다. IOCP 접속·세션 송수신/패킷 기반·작업 큐/타이머·공통 메모리/락·Protobuf 의존성과 제품 C++ 생성 경로를 마련했다. 최종 백엔드 보고 기준 Debug/Release 전체 빌드·CTest 각 12/12 및 생성 생략/누락 복구/원본 변경 재생성 검증을 통과했다. 제품 proto는 메시지/enum 없는 기본 틀이므로 실제 메시지 왕복·UE Build Tool/클라이언트 연결·핸들러/Session 연동은 후속 범위다. 정상 종료·ServiceStop·Listener 재귀/종료 경합·과거 원인 미확정 MemoryPool Assert 이력과 성능 미측정은 계속 보류한다.

사용자 명시 승인에 따라 Git 세션이 남은 작업을 커밋·push한 뒤 현재 작업 브랜치를 dev에 통합·push하고 최종 체크아웃을 dev로 전환할 예정이다. 아직 Git 완료 보고는 없으며 완료까지 추적 문서 편집을 중단한다. 아래 개별 항목의 커밋·push 미수행 기록은 당시 이력이다.

2026-12-09 사용자 승인으로 제품 proto 3개의 C++ 자동 생성을 CMake에 연결했다. 같은 vcpkg protobuf::protoc로 한 번에 생성하고 빌드 디렉터리 generated/Protocol에 .pb.h/.pb.cc 6개를 둔다. 원본 3개와 protoc를 DEPENDS로 추적하고 생성 디렉터리도 복구한다. 생성 cc는 Core에서 컴파일하며 generated 공개 include 경로·PCH 제외·Protocol/Generated 그룹을 적용한다. 제품 3개 타깃·필터·Main과 원본 proto 내용은 유지했고 새 라이브러리 타깃·배치 파일은 추가하지 않았다. 아래 제품 자동 코드 생성 미연결 설명은 변경 전 이력이다.

백엔드 보고 기준 manifest ON 구성·Debug/Release 전체 빌드·CTest 각 12/12가 통과했다. 로컬 소비 검사에서 제품 생성 헤더 3개의 공개 include·컴파일을 확인했고 변경 없는 빌드의 생성 생략·생성 폴더 제거 후 6개 복구·Enum.proto 시각 갱신에 따른 6개 재생성을 검사했다. 원본 내용 해시·수정 시각을 복원하고 양 구성 전체 재링크도 확인했다. 원본은 여전히 메시지/enum 없는 기본 틀이므로 제품 직렬화·실제 Protobuf TCP 왕복·UE Build Tool 연결·패킷 핸들러 생성/Session 연결은 미구현이다. 생성물·검사·로그는 Git 제외이며 이번 커밋·push는 미수행이다. 기존 경고와 정상 종료·Listener·과거 원인 미확정 MemoryPool 보류는 유지한다. PM은 CMake 생성·include 설정을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-12-08 사용자 승인으로 제품 Protocol.proto·Enum.proto·Struct.proto를 Shared/Protocol에서 Backend/Protocol로 이동했다. 세 파일 내용의 SHA256은 전후 동일하며 빈 Shared/Protocol·Shared를 제거했다. CMake·README 경로를 갱신하고 Core HEADER_FILE_ONLY·Protocol 그룹 등록은 유지한다. 개요 구조·저장소 기준도 현재 위치로 갱신했으며 아래 Shared 경로 기록은 이동 전 이력이다. 백엔드 보고 기준 manifest ON 재구성·새 위치 protoc 문법 검사·filters XML 세 파일 등록/이전 경로 없음·Debug/Release Core 빌드를 확인했고 실제 VS Backend 폴더 보기의 Protocol 표시도 확인했다. 내용·런타임 변화가 없어 CTest는 재실행하지 않았다. 메시지 정의·제품 자동 코드 생성·세션 연결은 여전히 미구현이며 커밋·push는 미수행이다. PM은 CMake 새 경로와 문서를 대조했다.

2026-12-08 추가 사용자 요청으로 Shared/Protocol/Enum.proto·Struct.proto 기본 파일을 생성했다. 둘 다 proto3·package Protocol과 용도 주석만 있으며 enum/message 타입·필드는 아직 없다. Struct.proto는 공유 데이터를 Protobuf message로 정의할 위치다. 기존 Protocol.proto 원문을 유지하고 CMake에 세 파일을 명시해 Core HEADER_FILE_ONLY·Protocol 그룹으로 등록했다. 백엔드 보고 기준 manifest ON 재구성·세 파일 protoc descriptor 문법 검사·filters XML 등록 3개·Debug/Release Core 빌드와 실제 Visual Studio CMake 대상 뷰의 세 파일 표시를 확인했다. 런타임 변경이 없어 CTest는 재실행하지 않았다. 구체적 메시지·제품 자동 코드 생성·Session 연결과 커밋·push는 후속 범위다. PM은 두 파일과 CMake 목록을 대조했다.

2026-12-08 추가 사용자 승인으로 Shared/Protocol/Protocol.proto 기본 틀을 생성했다. syntax="proto3"·package Protocol만 선언하며 메시지는 아직 없다. CMake에서 Core PRIVATE·HEADER_FILE_ONLY·Protocol source_group으로 등록해 기존 3개 프로젝트 필터의 Core 아래 표시되도록 했다. 제품 C++ 자동 생성·링크·패킷 핸들러·Session 연결은 후속 범위다. 백엔드 보고 기준 manifest ON 재구성·생성 vcxproj/filters XML·protoc descriptor 문법 검사·Debug/Release Core 빌드가 통과했다. 런타임 변경이 없어 이번 CTest는 재실행하지 않았으며 직전 라이브러리 도입의 전체 12/12와 구분한다. 후속 사용자 화면 확인에서 Backend 폴더 보기로는 루트 밖 Shared/Protocol이 보이지 않음을 확인했다. 백엔드가 실제 Visual Studio의 보기 전환 → CMake 대상 뷰 → ProjectJHBackend → jh_backend_core → Protocol에서 Protocol.proto 표시·편집기 열기를 확인했다. 파일 이동·CMake 변경 없이 README 안내만 보완했고 빌드·검사는 재실행하지 않았다. 최초 XML 확인은 실제 화면 검증과 구분하지 못한 안내였으며 이 확인으로 보완했다. 커밋·push는 미수행이다. PM은 파일 내용과 CMake 등록을 대조했다.

2026-12-08 사용자 요청으로 vcpkg manifest의 첫 외부 의존성 protobuf를 추가하고 VS 내장 vcpkg embedded SHA 1460b31b08c42cc2e9ac2c79f45ec8707e2675e2를 builtin-baseline으로 고정했다. 실제 설치는 protobuf 6.33.4#2(상위 v33.4)·abseil 20260107.1#3·utf8-range 6.33.4이며 protoc libprotoc 33.4·생성 C++ 버전 6.33.4를 확인했다. CMake CONFIG 검색과 Core PUBLIC protobuf::libprotobuf 링크로 서버/클라이언트에 전파하고 x64-windows Debug/Release DLL 자동 복사를 확인했다. 라이브러리·도구는 C++17 빌드 설정을 사용하며 직접 작성 코드의 C++11 범위는 유지한다.

백엔드 보고 기준 manifest ON 설치·구성과 Debug/Release 전체 빌드·CTest 각 12/12가 통과했다. Git 제외 ProtobufSmoke.proto/Tests.cpp가 있을 때만 검사를 등록하고 protoc 생성 C++로 한글·uint64·반복 필드 직렬화/역직렬화·잘린 입력 거부·DLL 실행을 확인했다. 생성물·라이브러리·검사는 Git 제외이며 당시 제품 .proto는 미생성이었으며 이후 기본 파일·IDE 등록을 완료했다. 메시지 정의·패킷 생성 도구·핸들러·Session 연결·실제 Protobuf TCP 왕복은 미구현이다. VS 자동 CMake와 수동 구성의 vcpkg 잠금 대기 후 Abseil MSVC 검사 D8050 실패가 있었고 수동 구성 프로세스의 TEMP/TMP만 Backend/out/tmp로 지정한 재시도로 통과했다. 시스템 환경·VS 설치는 유지했다. vcpkg 포트 미사용 변수 protobuf_BUILD_TARGET_LIBPROTOC 및 기존 C4100/C4324 경고는 남았다. 정상 종료·Listener·과거 원인 미확정 MemoryPool 보류는 유지하며 이번 커밋·push는 미수행이다. PM은 manifest·CMake 연결을 대조하고 저장소 기준을 갱신했으며 빌드·실행은 재수행하지 않았다.

2026-12-08 후속 사용자 지정으로 Service::Broadcast(SendBufferRef), Session::OnConnected/OnDisconnected와 세션별 상대 주소를 추가했다. Broadcast는 READ_LOCK에서 현재 세션 목록을 복사한 뒤 잠금 밖에서 모든 Send를 시도하고 첫 실패 코드 또는 성공을 반환한다. 일부 실패 롤백·원격 수신 보장은 없다. OnConnected는 등록/연결 상태 설정 후 첫 Recv 전에, OnDisconnected는 상태 해제/미제출 큐 정리 후 RemoveSession 전에 잠금 밖에서 호출한다. 기본 콜백은 비어 있고 OnConnected에서 Disconnect하면 첫 Recv를 생략한다. 클라이언트는 Init에서 서버 주소를 저장하고 서버는 Accept 컨텍스트 갱신 후 상대 주소를 조회·저장한다. 주소 조회 실패 세션은 게시하지 않고 다음 Accept를 등록한다. GetAddress는 연결 중 읽기 전용 계약이다.

백엔드 보고 기준 현재 Debug/Release 전체 빌드·CTest 각 11/11이 통과했다. 실제 두 클라이언트 전체 송신·한 서버 세션 소켓 종료 직후 첫 실패 반환/다른 대상 송신 지속·서비스 정리 재진입·OnConnected 안의 Send·양쪽 콜백 상태/횟수·상대 IP/포트를 검증했다. 기존 패킷·송수신 검사는 유지했고 새 경고는 없으며 기존 Listener C4100은 남았다. 정상 종료·Listener 기존 위험·원인 미확정 MemoryPool 이력은 보류한다. README·로컬 로그를 갱신했고 기존 변경을 보존했다. 이번 사용자 커밋·push 요청이 없어 Git에는 요청하지 않았다. PM은 공개 선언을 대조했으며 빌드·실행·별도 리뷰는 수행하지 않았다.

2026-12-08 사용자 요청으로 PacketHeader·PacketSession을 이식하고 별도 승인으로 SendEvent::OnSend 로직을 Session::ProcessSend로 이동했다. 헤더는 uint16 size(헤더 포함)·id의 4바이트이며 원본의 Windows 리틀 엔디안 호스트 순서를 유지한다. PacketSession은 OnRecv final·순수 가상 OnRecvPacket·GetPacketSessionRef와 PacketSessionRef를 제공한다. 미완성 패킷은 남기고 선언된 size가 4 미만이면 -1을 반환해 기존 수신 실패 종료 경로로 전달한다. 비정렬 헤더는 memcpy로 읽는다. SendEvent는 버퍼 참조·offset 데이터만 유지하고 기존 Session OnRecv/OnSend 콜백은 유지한다. Main 팩토리·Protobuf는 변경하지 않았다.

백엔드 보고 기준 현재 작업 소스 Debug/Release 전체 빌드·최종 CTest 각 11/11이 통과했다. 파서를 직접 호출해 분할·병합·미완성 꼬리·비정렬·4바이트 전용·최대 65535·잘못된 길이 0~3과 Ref를 확인했고 기존 실제 TCP 검사도 통과했다. ProcessSend는 실제 OS 완료 후 바이트 수를 작게 합성해 커서·버퍼 경계·해제·재등록을 검사하고 0/과대 완료의 종료를 확인했다. OS 실제 부분 완료 강제·패킷 프레이밍의 실제 TCP 왕복 검증은 미수행이다. 이전 원인 미확정 MemoryPool Assert와 Listener·정상 종료 보류는 유지한다. 기존 할당자/Types 서식 변경은 보존했으며 이번 커밋·push 요청이 없어 Git에는 전달하지 않았다. PM은 헤더·파서 API를 대조했으며 빌드·실행·별도 리뷰는 수행하지 않았다.

2026-12-07 사용자 명시 승인으로 이전 Session.cpp를 참고한 Recv/Send 이식을 완료했다. Session::Send·WSARecv/WSASend, protected OnRecv/OnSend와 SendEvent의 데이터 보관·부분 완료 커서를 추가했다. 수신 0·RST·즉시/비동기 오류·소비 길이 오류·버퍼 포화를 처리하고 최대 64버퍼·int32 합산을 적용한다. 같은 Session 락으로 등록/CloseSocket/Disconnect를 직렬화하며 실패 종료와 DisconnectEx 즉시 실패 fallback을 제공한다. IOCP의 Owner 해제 계약은 유지한다. 기본 OnRecv는 받은 데이터를 전부 소비하며 Main의 기본 Session은 에코하지 않는다. PacketSession·패킷 헤더·Protobuf와 다른 콜백은 이번 범위에 포함하지 않았다.

백엔드 보고 기준 전체 작업 소스 및 HEAD 2add4d3에 이번 제품 7파일만 적용한 독립 선별 소스 모두 Debug/Release 전체 빌드·CTest 각 11/11이 통과했다. 로컬 검사에서 바이너리 에코 200개·배치·4생산자/2완료 워커·합성 부분 완료 커서·EOF/RST·즉시 송수신 실패·소비 길이 오류·포화·weak 수명 회수를 확인했다. OS 부분 송신 강제·정상 종료/재사용·역압·성능·장기 스트레스는 미실행이다. 중간 Debug backend_service 종료에서 MemoryPool 미반납 Assert가 한 번 발생했으나 단독 5회·임시 진단 100회 재현되지 않았고 진단 바이트 복원 후 최종 전체/독립 검사는 통과했다. 원인은 미확정이며 README에 기록했다. 기존 Listener 재귀/종료 경합과 ServiceStop·종합 정상 종료는 보류한다. 백엔드는 이번 제품/관련 문서만 선별 커밋·push를 요청할 예정이며 앞선 미커밋 메모리 정책·Types 변경은 제외·보존한다. PM은 공개 API와 검증 보고를 대조했으며 빌드·실행·추가 리뷰는 수행하지 않았다.

2026-12-07 추가 사용자 명시 요청으로 StlAllocator의 타입 별칭은 value_type만 유지했다. pointer/const_pointer/size_type/difference_type·rebind와 propagate_on_container_move_assignment를 제거하고 함수와 내부 표현에 T*·std::size_t를 직접 사용한다. allocator_traits의 기본 추론을 사용하며 상태 없는 현재 할당자의 비교 동등성은 유지한다. 이동 대입 전파 특성은 기본 false다. 백엔드 보고 기준 Debug/Release 전체 빌드와 컨테이너·메모리를 포함한 CTest 각 10/10이 통과했다. 기존 사용자 Types.h와 직전 MakeShared 변경은 보존했고 새 커밋·push는 미수행이다. PM은 할당자 선언을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-12-07 사용자 명시 요청으로 Memory.h 일반 MakeShared의 StlAllocator 인자를 제거했다. 객체는 Xnew/Xdelete·공통 Allocator를 사용하고 shared_ptr 제어 블록은 표준 할당자를 사용한다. 청크·ObjectPool의 앞선 제어 블록 선택과 일치시켰으며 Memory.md를 갱신했다. 아래 일반 MakeShared 제어 블록의 공통 할당자 적용 설명은 변경 전 이력이다. 백엔드 보고 기준 Debug/Release 전체 빌드·CTest 각 10/10이 통과했으며 기존 C4100/C4324 경고는 유지한다. 사용자 Types.h·cpp.hint 변경은 보존했고 이번 커밋·push는 요청이 없어 미수행이다. PM은 MakeShared 정의와 규약을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-12-04 후속 사용자 명시 승인으로 JobQueue::Execute의 keepAlive 한 줄을 복원하고 두 Main의 작업 큐·타이머를 연결했다. Push에는 수명 유지 참조를 추가하지 않았다. 워커는 Dispatch(10ms) → 타임아웃 정상 처리 → DistributeReservedJobs → LEndTickCount=현재+10ms → DoGlobalQueueWork 순서로 실행한다. 아래 수명 문제·Main 미연결에 따른 보류 기록은 수정 전 이력이며 해당 차단 문제는 재검증으로 해소했다.

백엔드 보고 기준 최종 Debug/Release 전체 빌드·등록 CTest 각 10/10과 별도 --release-owner 수명 검사 두 구성의 정상 종료가 통과했다. 실제 두 Main.cpp의 DoWorkerThread를 포함한 로컬 별도 검사에서 서버/클라이언트 × Debug/Release 네 조합 모두 빈 IOCP 상태의 pushOnly 작업과 80ms 예약 작업 실행·타임아웃 오류 로그 없음을 확인했다. 무한 루프 검사 프로세스는 강제 종료했으며 제품 정상 종료 검증은 아니다. Listener 재귀/종료 경합·ServiceStop·Recv/Send·정상 종료는 미완료다. 이번 범위는 Recv/Send 이전 기반 체크포인트로 기록하며 백엔드는 기존 사용자 요청에 따라 남은 작업의 분할 커밋·현재 브랜치 origin push를 Git 세션에 요청할 예정이다. 아직 해당 커밋·push 완료 보고는 없다. PM은 수명 유지 참조와 Main 호출 순서를 대조했으며 별도 리뷰·빌드·실행은 재수행하지 않았다.

2026-12-04 사용자 요청에 따른 백엔드 전체 검토에서 JobQueue::Execute의 수명 유지 참조 누락을 차단 문제로 보고했다. 콜백이 마지막 외부 참조를 해제하면 실행 중 큐가 소멸한다. Git 제외 JobSystemTests의 --release-owner 재현에서 Debug/Release 모두 destroyed == false 단정 실패·종료 코드 3을 확인했다. 전체 빌드와 등록 CTest 각 10/10은 통과했으나 별도 수명 경로 검사는 실패했다. 당시 백엔드는 keepAlive 복원 승인을 질문하고 조건부 커밋·push를 보류했다. 이후 승인·수정·재검증 결과는 위 최신 체크포인트 항목을 따른다.

수정 전 제품 Main은 Dispatch만 수행해 작업 실행·예약 배분이 미연결이었다. 이후 연결됐으며 Recv/Send·정상 종료는 미완료다. Listener 재귀 재시도·종료 경합도 기존 보류 사항이다. 위 검토·검증은 백엔드 보고 기준이며 PM은 상태 기록만 갱신하고 별도 코드 리뷰·실행·수정은 수행하지 않았다.

2026-12-01 사용자 요청으로 백엔드가 Core/Server/TestClient 전체 코드와 Assert를 검토·분류했다. 소스 9개에서 CoreMacro 지침·MemoryPool 정렬 static 검사 3개·ObjectPool 크기 합산 static 검사/constexpr s_allocSize·RecvBuffer/SendBuffer 양수 고정 상수 static 검사·ThreadManager 16비트 ID 범위/TLS 종료 상태 runtime 검사·Service::Register 코어 포인터 검사를 반영했다. 두 Main은 필수 주소 설정 호출과 검사, Start 실행과 실패 로그/return 1을 분리했다. maxSessionCount·생성 용량·poolIndex 등 실행값 검사는 유지한다. Listener 재귀 재시도의 스택 소진과 Close/AcceptEx 동시 소켓 접근 위험은 기존 보류 사항으로 남았으며 Stop/Recv/Send/제품 정상 종료는 미완료다.

백엔드 보고 기준 최종 Debug/Release 전체 빌드·CTest 각 10/10이 통과했다. 잘못된 고정 버퍼 상수의 컴파일 실패 C2338, ID 65535 허용·65536에서 두 구성 Assert 종료 코드 3을 확인했다. 제한 환경 Debug 연결 검사 2개 실패 후 로컬 접속 허용 환경에서 전체 검사를 통과했다. 기존 C4100/C4324 경고는 유지한다. 스트레스·성능·제품 정상 종료·별도 정책 빌드·커밋은 이번 미수행이다. PM은 매크로 지침·검사 호출·Main 반환 처리를 대조했으며 별도 코드 리뷰·빌드·실행은 수행하지 않았다.

2026-12-01 사용자 명시 요청으로 ObjectPool을 원본과 비슷하게 단순화했다. PopImpl/PushImpl/GetPool을 제거하고 타입별 정적 s_allocSize/s_pool에서 직접 Pop/Push한다. ObjectPool::MakeShared의 제어 블록은 표준 할당자를 사용한다. 기존 Allocator 정책·과도 정렬 타입의 Xnew/Xdelete 경로와 nullptr Push 처리는 유지한다. 생성 예외용 가드는 제거했으며 풀 경로의 생성자는 예외를 던지지 않아야 한다. 헤더·README에 계약을 명시했다. 아래 함수 지역 static 풀·생성 예외 RAII·ObjectPool 공통 할당자 제어 블록 설명은 이전 구현 이력이다.

백엔드 보고 기준 ObjectPool/SendBuffer/JobSystem 관련 타깃 Debug/Release 빌드·선택 CTest 각 3/3이 통과했다. 기존 검사 타입 패딩 경고 C4324는 유지했다. 이번 전체 검사·성능·별도 정책 빌드·커밋은 미수행이며 기존 미커밋 작업은 보존했다. PM은 ObjectPool 정의와 규약을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-26 사용자 명시 요청으로 GlobalQueue/Job/JobQueue/JobTimer/LockQueue/SendBuffer/Service의 std::move 14곳을 복사로 전환했다. 현재 대상은 복사 가능한 shared_ptr·weak_ptr·std::function이며 LockQueue도 현재 JobRef/JobQueueRef를 복사 보관한다. 제품 코드의 직접 std::move 사용은 남지 않았고 범용 인자 전달·unique_ptr 등 이동 전용 타입 지원에 필요한 std::forward는 유지했다. 불필요한 utility include와 README 기준을 정리했다. 백엔드 보고 기준 Debug/Release 전체 빌드·전체 CTest 각 10/10이 통과했고 이동 전용 인자 검사도 유지했다. 성능·제품 Main 별도 실행·커밋은 미수행이다. PM은 move/forward 사용과 기존 팩토리 규약을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-25 추가 사용자 요청으로 SendBufferManager::Pop의 SendBufferChunkRef 생성에서 StlAllocator 인자를 제거했다. 원본처럼 청크 shared_ptr 제어 블록은 표준 할당자를 사용한다. 청크의 Xnew 생성·반환 람다·캐시와 다른 MakeShared/ObjectPool 정책은 유지한다. README 예외 설명을 갱신했다. 백엔드 보고 기준 Debug/Release Core·송신 검사 타깃 빌드 및 선택 CTest 각 1/1 통과이며 이번 전체 빌드·전체 CTest·커밋은 미수행이다. PM은 청크 참조 생성 호출을 대조했다.

2026-11-25 사용자 요청으로 Logger/Service/SendBufferManager/ThreadManager/Session의 Mutex 멤버를 USE_LOCK으로 전환했다. 기존 제품 잠금 구간은 상태 변경·파일 출력이므로 WRITE_LOCK을 적용하고 로컬 파생 Service 조회는 READ_LOCK을 사용한다. 불변 getter와 Join 계약은 유지하며 Session은 미사용 잠금 필드만 변경해 송수신 로직은 건드리지 않았다. DeadLockProfiler 내부 Mutex는 자기 진단 재진입을 피하기 위해 유지하고 Types 표준 동기화 별칭도 유지한다. Lock 실패 진단은 Logger 재진입을 막기 위해 stderr 직접 출력으로 변경했다. README에 정책·예외·TLS 순서를 기록했다.

최초 Debug service_capacity 검사 종료 시 SegFault가 발생했고 Release는 통과했다. 백엔드는 TLS LLockStack이 청크보다 먼저 소멸해 청크 반환의 WRITE_LOCK 진단이 소멸한 스택에 접근하는 원인을 확인했다. 정의 순서를 LLockStack → LSendBufferChunk로 바꿔 청크를 먼저 소멸하도록 수정했다. 최종 Debug/Release 전체 빌드·전체 CTest 각 10/10이 통과했으며 로거 파일/스레드 출력·청크 반납·작업 큐·서비스 연결을 포함한다. 기존 EOF 빈 줄은 보존했다. 성능·제품 Main 별도 실행·종합 정상 종료·강제 타임아웃·커밋은 미수행이다. PM은 잠금 선언·TLS 정의 순서·진단 출력을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-24 사용자 명시 요청으로 Lock/DeadLockProfiler와 Job/LockQueue/GlobalQueue/JobQueue/JobTimer 원본 13파일을 이식했다. CoreGlobal 생성 순서는 Memory → Logger → DeadLockProfiler → SendBufferManager → GlobalQueue → JobTimer → ThreadManager이며 역순으로 소멸한다. GDeadLockProfiler/GGlobalQueue/GJobTimer와 TLS LEndTickCount/LLockStack/LCurrentJobQueue, ThreadManager::DoGlobalQueueWork/DistributeReservedJobs를 추가했다. CMake·PCH·타입 매크로·README와 로컬 JobSystemTests 조건부 등록을 갱신했다. 멤버 작업 인자는 C++11 std::bind로 값 보관하고 Job/JobData는 ObjectPool을 사용한다. 원본 중복 잠금·스레드 ID 범위·쓰기 잠금 해제·작업 카운트 등을 보완했다. 자동 데드락 진단은 Debug에서 실행하며 타입 이름 단위·읽기/쓰기 미구분 한계가 있다.

작업 콜백은 예외를 전파하지 않으며 같은 큐의 Execute를 직접 동시에 호출하지 않는다. ClearJobs는 Push/Execute를 중단하고 GlobalQueue 참조를 정리한 후 호출한다. main 반환 전 새 작업·예약 중단과 워커 합류 → GJobTimer->Clear() → GGlobalQueue->Clear() → 보유 큐 ClearJobs가 필요하다. 함수 지역 static ObjectPool이 CoreGlobal보다 먼저 소멸하므로 정리를 전역 소멸자까지 미루지 않는다. JobTimer 소멸자는 잔여 예약이 없음을 검사한다. 제품 Main은 아직 작업 helper를 호출하지 않고 INFINITE Dispatch를 사용해 자동 실행 연동이 없다. DB/유틸리티·사용자 담당 Recv/Send·패킷·세션 콜백·제품 Main은 이번에 변경하지 않았으며 기존 Mutex도 일괄 전환하지 않았다.

백엔드 보고 기준 최종 Debug/Release 전체 빌드·전체 CTest 각 10/10이 통과했다. 8스레드 16000회 쓰기·재진입 읽기·PopAll·즉시/전역/중첩 실행·8생산자/4실행자 4000작업 직렬화·예약/취소/대상 만료·const 참조 인자 보관·종료 Memory 회수를 확인했다. 별도 사이클 진단의 종료 코드 3은 두 구성에서 확인했으며 Release는 직접 프로파일러를 호출했다. 기존 경고는 유지했다. 제품 워커 연동·실제 송수신·종합 정상 종료·성능·예외/OS 타임아웃 주입·커밋은 미수행이다. PM은 CoreGlobal 소유 순서와 README 계약을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-23 사용자 요청으로 Memory를 CoreGlobal 첫 멤버로 이동했다. 생성 순서는 Memory → Logger → SendBufferManager → ThreadManager이며 역순으로 소멸한다. 재할당 불가 GMemory 포인터를 static constexpr 주소 접근자로 상수 초기화하고 PoolAllocator가 이를 사용한다. Memory::GetInstance와 ObjectPool/SendBufferManager의 강제 초기화 호출은 제거했다. Memory 내부 표준 할당자 기반 초기화는 유지한다. 다른 번역 단위의 임의 전역 객체 생성 순서는 보장하지 않으며 외부 버퍼·TLS 참조 반납과 워커 합류 후 CoreGlobal을 소멸하는 계약이다. README·Memory.md와 독립 검사 GMemory 소유 fixture를 갱신했다. 아래 함수 지역 Memory 싱글턴·강제 호출 설명은 변경 이력이다.

백엔드 보고 기준 초기 Debug LNK1236 COFF 손상은 clean-first 재생성 후 해소됐으며 원인은 단정하지 않았다. 최종 Debug/Release 전체 빌드·전체 CTest 각 9/9, Base/Pool/Stomp 독립 메모리·컨테이너 검사 각 6/6이 통과했다. GMemory/PoolAllocator 교차 할당·반납 검사도 추가했다. 기존 EOF 빈 줄은 보존했고 제품 Main 별도 실행·정상 종료·성능·OOM·커밋은 미수행이다. PM은 CoreGlobal 소유 순서와 GMemory 정의를 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-23 사용자 선호에 따라 이식 코드는 원본 구성·함수·접근 범위를 최대한 유지한다. 명시 요청으로 SendBufferChunk::Reset/Open/Close를 public으로 변경하고 SendBuffer/SendBufferManager friend 선언을 제거했다. 데이터는 private을 유지한다. 백엔드 보고 기준 Debug/Release Core 빌드·대상 공백 검사가 통과했으며 이번 접근 범위 변경의 런타임 검사는 재실행하지 않았다. 커밋은 미수행이다. PM은 공개 선언을 대조했다.

2026-11-23 사용자 승인으로 SendBufferManager의 별도 Pool/shared_ptr/weak_ptr 구조를 제거하고 Mutex·Vector<SendBufferChunk*> 캐시를 직접 소유하도록 단순화했다. Pop의 반환 삭제자는 [this]로 Push를 호출하고 소멸자는 캐시를 Xdelete해 소멸 중 재반납을 피한다. 모든 SendBuffer·TLS 청크 참조를 반납하고 워커를 합류시킨 후 매니저를 소멸해야 하며 매니저 이후 반납은 지원하지 않는다. 당시 매니저 생성자에서 Memory::GetInstance를 호출했으며 현재는 위 CoreGlobal 소유 계약으로 대체했다. CoreGlobal 소유·ObjectPool 송신 객체·TLS 정책은 유지하고 README와 로컬 수명 검사를 새 계약에 맞췄다.

백엔드 보고 기준 변경 후 Debug/Release 전체 빌드·전체 CTest 각 9/9이 통과했다. 다중 스레드 반납·캐시 재사용·모든 참조 반납 후 매니저 소멸·종료 Memory 회수를 포함한다. 대상 공백·BOM/CRLF 검사도 확인했다. 제품 Main 실행·정상 종료·성능·커밋은 미수행이다. PM은 매니저 생성/반환/소멸 구현을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-22 사용자 요청으로 이전 프로젝트의 헤더 전용 ObjectPool을 이식하고 SendBufferChunk::Open의 객체 생성을 ObjectPool<SendBuffer>::MakeShared로 변경했다. 타입별 MemoryPool에서 Pop 시 생성·Push 시 소멸하며 shared_ptr는 Push 삭제자와 StlAllocator 제어 블록을 사용한다. 타입별 함수 지역 static 풀과 생성 실패 시 RAII 블록 반환을 제공한다. 당시 Memory 강제 초기화 호출은 이후 CoreGlobal 소유 변경으로 제거했다. OOM은 abort 정책이다. PoolAllocator 선택·기본 정렬 이하에서 타입별 풀을 사용하며 Base/Stomp 선택 또는 과도 정렬 타입은 Xnew/Xdelete 경로를 따른다. SendBuffer 청크/TLS 풀과 객체 풀은 별개다. CMake·로컬 ObjectPoolTests 조건부 등록·README 출처와 계약을 추가했다.

백엔드 보고 기준 Debug/Release 전체 빌드·전체 CTest 각 9/9이 통과했다. 객체 재사용·생성/소멸·weak 수명·이동 인자·64바이트 정렬·8스레드 8000회 Pop/Push·다른 스레드 반납과 기존 청크 TLS·종료 Memory 검사를 확인했다. align64 검사 타입의 C4324는 의도된 패딩 경고로 남았다. Base/Stomp 별도 ObjectPool 빌드·성능·강제 OOM·생성자 예외 주입·실제 송수신·커밋은 미수행이다. PM은 ObjectPool 공개 계약과 SendBuffer 생성 호출을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-22 추가 사용자 요청으로 SendBufferManager 소유권을 CoreGlobal로 이동했다. 멤버는 Logger → SendBufferManager → ThreadManager 순서로 생성하고 역순으로 소멸한다. 외부 접근은 GSendBufferManager->Open이며 SendBufferManager::GetInstance는 제거했다. 당시 매니저 Pool의 MakeShared로 Memory를 선행 초기화했으며 weak 풀 반환을 사용했다. 현재 직접 캐시 소유·Memory 명시 초기화·종료 계약은 위 11/23 항목을 따른다. 백엔드 보고 기준 변경 후 Debug/Release 전체 빌드·전체 CTest 각 8/8이 통과했으며 전역 매니저·청크 TLS·종료 메모리 회수를 포함한다. 제품 별도 실행·성능·정상 종료 검증·커밋은 미수행이다. PM은 CoreGlobal 소유 순서와 전역 접근 정의를 대조했다.

2026-11-22 사용자 명시 요청으로 이전 프로젝트를 참고해 SendBuffer/SendBufferChunk/SendBufferManager를 구현했다. 6000바이트 청크를 필요 시 생성하고 TLS LSendBufferChunk로 관리한다. GSendBufferManager->Open(size) → 작성 → Close 후 게시하며 실제 작성 크기만 청크에서 소비한다. OnWrite/Get* API는 유지하고 Close/IsClosed·SC_BUFFER_ALREADY_CLOSED를 추가했다. 공간 부족 시 TLS 참조를 반환하고 풀에서 청크를 가져오며 마지막 버퍼·TLS 참조 해제 후 재사용한다. CoreTLS와 ThreadManager::DestroyTLS 정리, 로컬 SendBufferTests 조건부 등록·README를 갱신했다. 공통 Allocator를 사용하며 이번 Main·Session WSASend·서비스 코드는 변경하지 않았다.

11/22 당시 청크 반환 삭제자는 weak_ptr<Pool>을 캡처하고 풀이 이미 소멸했으면 Xdelete했다. 이 구조와 매니저 이후 버퍼 생존 지원은 11/23 변경으로 제거됐다. 초기 강한 캡처는 청크 enable_shared_from_this의 내부 weak 제어 블록과 순환해 종료 시 MemoryPool useCount 검사가 실패했으며 weak 캡처로 수정했다. 백엔드 보고 기준 최종 Debug/Release 전체 빌드·전체 CTest 각 8/8이 통과했다. 부분 작성·취소·경계·재사용·데이터 보존, 8스레드 1024버퍼 TLS·스레드 종료 후 데이터 유지·다른 스레드 반납, 매니저보다 오래 사는 버퍼와 종료 메모리 회수를 확인했다. BOM/CRLF·대상 공백 검사도 통과했다. 실제 WSASend/부분 송신·단순 버퍼와 성능 비교·OOM·제품 정상 종료·커밋은 미수행이다. PM은 공개 API와 비교 계획을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-22 사용자 요청으로 Backend/ProjectJHBackend.slnf를 추가했다. 상대 경로 out/build/windows-vs2026/ProjectJHBackend.slnx를 참조해 Core·Server·TestClient 프로젝트 3개만 선택한다. 기존 솔루션 원본은 유지하며 필터 사용에는 해당 경로의 CMake 생성 솔루션이 필요하다. 로컬 바로가기를 필터 대상으로 바꾸고 ProjectJHBackend.slnf.lnk로 이름을 변경했다. 앞선 사용자 요청으로 .gitignore에 *.lnk를 추가해 바로가기는 로컬 전용이다. 백엔드 보고 기준 JSON/XML 대조·필터 MSBuild Debug 빌드·CMake 재생성 후 필터 해시 보존·필터 Release 빌드 확인이 통과했다. 실제 Visual Studio 화면·다중 시작 설정은 미확인이고 커밋은 미수행이다. PM은 필터 내용과 제외 규칙을 대조했다.

2026-11-22 사용자 요청으로 ClientService::Start가 최대 세션 수만큼 CreateSession → Connect를 반복한다. 생성·연결 요청 실패 시 원래 상태 코드를 즉시 반환하며 중복 nullptr 검사·내부 로그·변수 가리기를 제거했다. Start 성공은 비동기 연결 요청 등록 성공이며 실제 연결 완료는 아니다. 부분 시작 실패 시 앞서 요청한 연결의 취소·완료 회수는 TODO다. 추가 승인으로 TestClient Main의 중복 CreateSession/Connect를 제거하고 디버거 연결 시 1초 대기를 Start 직전으로 옮겼다. 아래 Main의 직접 연결·Connect 직전 지연 설명은 변경 전 이력이다. README 계약과 로컬 통합 검사를 갱신했다.

백엔드 보고 기준 이번 Debug/Release 전체 빌드·등록 CTest 각 7/7이 통과했다. 실제 Start → Connect/Accept·Disconnect와 팩토리 nullptr 반환 시 중단·원래 등록 오류 전달을 확인했다. 제품 서버/클라이언트 실행 파일 동시 재실행과 디버거 검사는 이번에 미수행이며 커밋은 하지 않았다. PM은 Start 구현과 Main 호출 순서를 대조했으며 실행 검증은 재수행하지 않았다.

2026-11-22 추가 사용자 요청으로 테스트 클라이언트는 Connect 직전에 디버거가 연결된 경우(IsDebuggerPresent) 1초 대기한다. 일반 실행에는 지연이 없으며 고정 대기는 서버 준비 완료 확인·연결 재시도를 제공하지 않는다. 백엔드 보고 기준 Debug/Release 클라이언트 타깃 빌드·대상 공백 검사 통과이며 Visual Studio 실제 동시 디버깅은 미실행이다. 커밋은 미수행이다. PM은 지연 조건과 호출 위치를 대조했다.

2026-11-22 사용자 명시 요청으로 TestClient/Main.cpp에 ClientService(127.0.0.1:7777, MakeShared<Session>, 최대 1)를 연결했다. Start → CreateSession → Connect 후 메인·워커에서 Dispatch를 계속 실행한다. 메인 포함 논리 코어 수(최소 2)로 실행하며 준비 검사는 CORE_ASSERT를 사용한다. ClientService::Start와 사용자 서버 코드는 이번 변경에서 유지했다. 서버·클라이언트가 상시 실행하므로 10초 내 종료를 기대하던 시작 CTest 등록을 제거하고 README를 갱신했다. 아래 ThreadManager 최초 이식 시 제품 워커 미연결·클라이언트 미적용 설명은 이후 진행으로 대체한다.

백엔드 보고 기준 이번 최종 Debug/Release 전체 빌드와 실제 등록된 CTest 각 7/7이 통과했다. 두 구성 모두 실제 서버·클라이언트 실행 파일을 동시에 실행해 서버 세션 추가 1/100·클라이언트 1/1 로그를 확인했다. 검사 프로세스는 강제 종료했으며 정상 종료 검증은 미수행이다. Recv/Send·정상 종료 신호 및 완료 처리·연결 실패 자동 종료/재시도는 미구현이고 커밋은 아직 하지 않았다. PM은 클라이언트 진입점과 시작 검사 등록 제거를 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-22 추가 사용자 요청으로 CoreMacro.h에 CORE_STATIC_ASSERT(expr, message)를 도입하고 Types.h의 float32/float64 비트수 검사 두 곳을 전환했다. 표준 static_assert((expr), message)로 확장해 컴파일 시점 검사의 의미를 유지한다. 아래 기존 static_assert 유지 설명은 이 표기 변경 이전 이력이다. 백엔드 보고 기준 최종 Debug/Release 전체 빌드·대상 공백 검사 통과이며 이번 표기 변경의 런타임 검사는 재실행하지 않았다. 커밋은 미수행이다. PM은 매크로 정의와 두 호출부를 대조했다.

2026-11-22 후속 사용자 명시 승인으로 Core/Server 소스 10파일의 기존 assert 24곳을 CORE_ASSERT로 전환했다. 필요한 직접 include·cassert 정리와 README 최대 세션 수 설명을 갱신했으며 static_assert는 유지했다. 아래 매크로 최초 추가 시점의 기존 assert 유지 설명은 이 변경으로 대체한다. 백엔드 보고 기준 Debug/Release 전체 빌드와 backend_server_startup을 제외한 CTest 각 8/8이 통과했다. 현재 서버가 상시 루프이므로 시작 검사는 제외했으며 서버 실행·정상 종료·클라이언트 서비스 적용은 아직 미완료다. 사용자 최신 Main에는 Session.h·메인 Dispatch/Join이 추가돼 있으나 이번 코드 변경은 assert 전환 범위다. 관련 코드 공백 검사는 통과했고 커밋은 미수행이다. PM은 Core/Server의 일반 assert 호출 잔존 검색과 규약 갱신을 수행했으며 빌드·실행은 재수행하지 않았다.

2026-11-22 사용자 명시 요청으로 CoreMacro.h에 CORE_ASSERT(expr)를 추가하고 Pch.h·CMake에 등록했다. Debug/Release에서 NDEBUG와 무관하게 조건을 한 번 평가하며 실패 시 stderr에 식·파일·줄을 출력·flush한 뒤 abort한다. 내부 전제 위반용이며 예상 가능한 운영 실패의 StatusCode 정책과 기존 assert는 유지한다. 사용자 Main 코드는 이번 변경에서 수정하지 않았다. 백엔드 보고 기준 Debug/Release Core·로컬 CoreMacroTests 빌드와 정상 평가·if/else 결합·실패 진단·종료 코드 3 확인이 통과했다. 전체 제품 빌드·실행·전체 CTest·커밋은 이번에 미수행이다. 관련 변경 공백 검사는 통과했으며 전체 검사에서 나온 기존 사용자 CoreGlobal.cpp의 EOF 빈 줄은 보존했다. 사용자가 직접 수정 중인 서버 Main의 최신 상태와 클라이언트 적용은 아직 재검증하지 않았다. PM은 매크로 정의와 규약을 대조했으며 실행 검증은 재수행하지 않았다.

2026-11-22 사용자 명시 요청으로 이전 본인 프로젝트의 ThreadManager·CoreTLS를 이식했다. Launch(function<void()>), Join·소멸자 합류, TLS LThreadId 순번 초기화·해제를 제공한다. Vector<std::thread>로 공통 할당 정책을 적용하고 내부 Mutex로 동시 Launch를 보호한다. Join·소멸은 관리 워커 밖에서 Launch와 동시에 실행하지 않으며 종료 요청은 호출자가 먼저 전달한다. 작업 큐·예약 작업·SendBuffer 청크 TLS·전역 GThreadManager·제품 Main 워커 연결은 추가하지 않았다. CMake 소스·로컬 ThreadManagerTests 조건부 등록과 README 설명을 추가했다. 기존 사용자 Main.cpp·cpp.hint 변경은 보존했다.

백엔드 보고 기준 manifest ON 구성·Debug/Release 전체 빌드 및 backend_thread_manager 선택 CTest 각 1/1이 통과했다. 동시 Launch·고유 TLS ID·Join 완료/재사용/중복 호출·소멸자 합류를 확인했다. 이번 전체 CTest·실제 제품 서비스 워커 검증·커밋은 미수행이다. PM은 공개 API와 TLS 선언을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-21 후속 사용자 명시 요청으로 SessionFactory를 서비스 생성자에 필수 주입한다. Service(type, address, factory, maxSessionCount), ServerService/ClientService(address, factory, maxSessionCount) 형태이며 내부 고정 Session 팩토리는 제거했다. 팩토리는 현재 11/26 기준으로 복사 전달·보관하며 빈 팩토리의 Start/CreateSession 오류 검사는 유지한다. IOCP 코어는 기존처럼 서비스 내부에서 생성한다. Service.h/cpp·README와 로컬 검사 fixture를 갱신했다. 백엔드 보고 기준 이번 변경의 Debug/Release 전체 빌드·CTest 각 7/7 통과이며 실제 연결 검사에서 서버·클라이언트의 서로 다른 파생 Session 타입과 빈 팩토리의 전용 상태 반환을 확인했다. 별도 SocketReuse fixture는 호출 인자만 수정하고 독립 재실행은 하지 않았다. 제품 Main의 서비스 호출은 아직 없어 변경하지 않았고 커밋은 미수행이다. PM은 생성자 선언·팩토리 보관을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-21 추가 사용자 승인으로 기존 객체 생성·로거 할당도 공통 정책에 연결했다. Service의 IocpCore·Listener 생성은 MakeShared를 사용하며 MakeShared는 객체에 Xnew/Xdelete, 제어 블록에 StlAllocator를 적용한다. AcceptEvent는 Xnew로 생성하고 모든 Owner 완료 후 Listener 소멸자에서 Xdelete로 해제한다. Logger의 문자열·UTF-16·버퍼·스트림도 String/WString/Vector와 할당자 지정 스트림으로 전환했으며 Init/Log 문자열 입력은 String이다. WString은 StlAllocator<wchar_t> 기반으로 Windows UTF-16 경계 처리에 사용한다. Memory 초기화용 표준 vector·MemoryPool 생성, 블록 기반 CRT/OS 할당과 FILE의 fclose는 유지한다. README·Memory.md에 적용 범위를 반영했다.

백엔드 보고 기준 최종 Debug/Release 전체 빌드·전체 CTest 각 7/7이 통과했다. 기본 Pool 정책의 로컬 통합 검사에서 긴 한글·스레드 로그, 실제 Server/ClientService 기본 팩토리와 ConnectEx/AcceptEx·양측 DisconnectEx, Stop 후 Accept 2건 취소 완료 처리·리스너/이벤트/weak 수명을 확인했다. Base/Pool/Stomp별 메모리 헬퍼·Container 검사는 Debug 6/6·Release 6/6 통과이며 weak 제어 블록 수명 검사를 추가했다. 구형 API·Service 생성자와 맞지 않던 로컬 검사 fixture를 검사 코드에서 정정했으며 제외한 검사는 없다고 보고했다. 제품 Main 흐름·Recv/Send·성능·강제 OOM·생성자 예외 주입·커밋은 미수행이다. PM은 공개 타입·MakeShared 구현과 변경 범위를 대조했으며 실행 검증은 재수행하지 않았다.

2026-11-21 사용자 명시 요청으로 Container의 Vector/List/Deque/Map/Set/HashMap/HashSet/String에 StlAllocator를 적용했다. Queue/Stack/PriorityQueue는 기본 기반 컨테이너를 통해 적용하며 Array는 유지한다. String은 이제 StlAllocator<char>를 사용하는 basic_string으로 std::string과 다른 타입이며 API 경계에서 명시적으로 변환한다. Memory 내부 두 컨테이너는 표준 할당자 std::vector로 유지하고 Container 의존을 제거해 초기화 자기 재진입을 방지했다. README·Memory.md와 로컬 컨테이너 검사 조건부 등록을 갱신했다. 아래 이전 Container 표준 할당·String=std::string 설명은 변경 이력이다. 해당 컨테이너 전환 이후 객체 생성 경로도 아래와 같이 추가 적용했다.

백엔드 보고 기준 이번 변경의 Debug/Release Core·서버·클라이언트 빌드 및 메모리·컨테이너 CTest 각 2/2, Base/Pool/Stomp 독립 선택 검사 Debug 6/6·Release 6/6이 통과했다. allocator_type·최초 생성·성장/복사/이동·노드/버킷 rebind·어댑터·64바이트 정렬·긴 String/String 키 해시·다른 스레드 소멸을 확인했다. BOM/CRLF·diff 검사도 통과했다. 실제 네트워크·성능·강제 OOM·전역 종료 순서·커밋은 미수행이다. PM은 Container·Memory 타입 선언을 대조하고 규약을 갱신했으며 빌드·실행은 재수행하지 않았다.

2026-11-20 후속 사용자 승인으로 공통 할당 정책을 Allocator.h의 using Allocator = PoolAllocator 한 곳에서 선택하도록 통일했다. Xnew/Xdelete·생성 실패 시 RAII 반납·StlAllocator는 이 별칭을 사용하고 MakeShared도 Xnew를 통해 적용된다. Base/Pool/Stomp는 Alloc(size, alignment)/Release(ptr, alignment) 인터페이스를 공유하며 Base의 과도 정렬과 Stomp의 페이지 이상 정렬·보호 페이지 배치를 지원한다. Memory의 USE_STOMP_ALLOCATOR와 CMake JH_USE_STOMP_ALLOCATOR 옵션·관련 검사 정의를 제거했다. 현재 Memory는 풀 관리만 담당하며 내부 컨테이너는 표준 할당자를 유지한다. 정책 선택은 빌드 전 별칭을 변경하고 프로그램 전체를 다시 빌드하는 방식이다. 아래 11/17 CMake 옵션 설명은 최초 이식 이력이다.

백엔드 보고 기준 이번 변경 후 기본 프로젝트 Debug/Release Core·서버·테스트 클라이언트 빌드 및 메모리 CTest 각 1/1이 통과했다. Git 제외 Tests/AllocatorPolicies에서 별칭만 Base/Pool/Stomp로 바꾼 메모리 모듈 전체 빌드·검사는 Debug 3/3·Release 3/3 통과다. Xnew/shared/STL·정렬 1~131072·nullptr 해제·Stomp 보호 페이지를 확인했다. 전체 기존 CTest·성능·강제 OOM·생성자 예외 주입·네트워크·커밋은 미수행이다. PM은 별칭 선언과 사용설명을 대조했으며 빌드·실행은 재수행하지 않았다.

2026-11-20 사용자 요청으로 Memory::_pools와 _poolTable을 std::array에서 std::vector로 변경했다. 생성자에서 각각 48칸·4097칸을 확보하고 조회표는 nullptr로 초기화한다. unique_ptr 소유권과 풀 조회 동작은 유지한다. 백엔드 보고 기준 Debug Core·메모리 검사 빌드 및 전용 CTest 1/1 통과이며 이번 변경의 Release·Stomp·성능 측정·커밋은 미수행이다. PM은 타입 선언과 변경 범위를 확인했으며 빌드·실행은 재수행하지 않았다.

2026-11-17 사용자 명시 요청으로 이전 본인 프로젝트의 Memory·MemoryPool·Allocator를 현재 Backend/Core에 이식했다. 원본 6파일을 확인해 현 타입·C++11 범위에 맞췄으며 크기별 48개 풀(헤더 포함 4096바이트 이하)·Windows SLIST·함수 지역 Memory 싱글턴, Base/Pool/Stomp/StlAllocator와 Xnew/Xdelete/MakeShared를 제공한다. 크기 오버플로·SLIST/페이로드 정렬·과도 정렬 직접 할당·객체 생성 실패 시 RAII 반납을 보완했다. 원시 할당 실패는 nullptr, Xnew/StlAllocator의 할당 실패·크기 초과는 abort 정책이다. [사용설명](../../Backend/Core/Memory.md), CMake 소스 등록·JH_USE_STOMP_ALLOCATOR 옵션과 로컬 MemoryTests 조건부 등록을 추가했다. 이번 범위에서 프로젝트 개요의 기존 메모리 풀 코드 재사용 금지 방향을 변경했다. 최초 이식 시 기존 호출부는 유지했으며 Container·Session 팩토리 등 추가 적용은 위 11/21 항목을 따른다.

백엔드 보고 기준 기본 모드 Debug·Release Core/서버/테스트 클라이언트 빌드가 통과했다. 메모리 전용 CTest는 기본/Stomp × Debug/Release 각 1/1 통과다. 0~8192바이트·오버플로·블록 재사용·16/64바이트 정렬·STL rebind·shared 소멸·다른 스레드 반납·8스레드 8만 회·가상 보호 페이지 및 MEM_FREE를 확인했다. 새 소스 6개의 BOM/CRLF·diff 검사도 통과했다고 보고했다. 전체 기존 CTest·성능 측정·강제 OOM·생성자 예외 주입·실제 세션 할당 전환은 미수행이며 커밋은 아직 하지 않았다. PM은 사용설명과 파일 변경 범위를 확인했으며 코드 리뷰·빌드·실행은 수행하지 않았다.

2026-11-12 후속 사용자 승인으로 ProcessConnect/ProcessDisconnect를 간소화했다. AddSession/RemoveSession 실패 시 (void)CloseSocket을 호출하고 원래 상태 코드를 반환한다. 중첩 소켓 종료 실패 로그는 제거했으며 소멸자의 최종 종료·실패 로그는 유지한다. ProcessConnect는 확보한 servicePtr를 사용하고 성공 후 RegisterRecv 결과를 직접 반환한다. ProcessDisconnect는 연결·종료 진행 플래그를 갱신한 뒤 서비스 제거 결과를 반환한다. 폐기 대상의 재사용 초기화·복구는 추가하지 않았다. 백엔드 보고 기준 이번 변경의 Debug Core 빌드·diff 검사·로컬 정상 3회 재연결·즉시 실패·완료 실패·Add/Remove 실패 검사가 통과했다. 실제 풀 폐기와 진행 중 Recv/Send 처리는 후속 범위다. PM은 두 함수 구현을 대조했으며 실행 검증은 재수행하지 않았다.

2026-11-12 최신 사용자 승인으로 RegisterDisconnect의 즉시 실패 처리를 간소화했다. 완료 통지가 없는 즉시 실패 시 이벤트 Owner와 진행 플래그만 해제하고 SC_NET_DISCONNECT_FAILED를 반환하며 소켓과 서비스 등록은 유지한다. 실패 세션 폐기는 반환값을 받는 상위 호출부 책임이며 해당 제품 호출부는 아직 없다. Disconnect 완료 실패의 Dispatch 정리는 유지한다. 앞선 변경으로 무인자가 된 ProcessDisconnect는 연결 상태 갱신·서비스 세션 제거와 제거 실패 시 소켓 종료를 담당한다. 정상 소켓 재사용 정책은 유지한다.

백엔드 보고 기준 이번 변경의 Debug Core 빌드·diff 검사와 로컬 즉시 실패 2회 주입 검사가 통과했다. 플래그 해제·Owner 참조 수 복구·소켓 및 서비스 등록 유지를 확인한 뒤 정상 Disconnect도 확인했다. 기존 3회 재연결·실패 정리 검사도 통과했다. 앞선 회차의 요청 즉시 실패 주입 미재실행 기록은 이번 검사 결과로 갱신한다. PM은 RegisterDisconnect 구현을 대조했으며 실행 검증은 재수행하지 않았다.

2026-11-12 최신 사용자 계약에 따라 CreateSession은 프로세스 초기 세션 수만큼 생성할 때 호출하고 Session::Init은 세션별 최초 1회만 수행한다. 최신 책임 분리 결정에 따라 IOCP 등록은 Service가 담당한다. Service::CreateSession은 팩토리 → SetService → Init → Register → 출력 전달 순서다. Init은 최초 소켓 생성·클라이언트 옵션/Bind만 담당한다. 새 소켓 여부 검사·등록 생략 분기는 없으며 정상 재사용이 CreateSession/Init을 다시 거치지 않아 중복 등록하지 않는다. 플래그·버퍼·큐는 생성자 초기값을 사용하고 이벤트는 요청 직전에 Init한다. Session::Init의 반복 상태 초기화·기존 소켓 재사용 분기와 미사용 RecvBuffer::Reset을 제거했다. 정상 재연결은 CreateSession/Init 재호출이나 별도 Reset 없이 같은 세션·소켓을 사용한다.

AddSession/RemoveSession 실패 세션은 폐기하고 풀에 반환하지 않으며 정상 종료한 세션·소켓만 재사용한다. RemoveSession 실패 시 소켓을 닫고 원래 오류를 반환한다. 풀 자체와 실제 Recv/Send 처리·데이터 정리·풀 반환은 미구현이다. _isBound/_canReuseSocket 관리·서비스 일치 검사·중복 Init 방어는 이전 요청으로 제거한 상태다.

백엔드 보고 기준 Service 등록 책임 복원 후 Debug Core 빌드·diff 검사·Git 제외 로컬 SocketReuse 검사가 통과했다. CreateSession/Init 최초 1회 후 동일 세션으로 실제 3회 재연결하며 ID·핸들·포트 유지와 AddSession/RemoveSession 실패 정리를 확인했다. 이전 검사의 반복 Init·Recv 위치 초기화 기대는 현재 계약에 적용하지 않는다. 실제 풀 폐기·반환, 진행 중 Recv/Send 완료 처리, 서버 Listener 경로는 미검증이다. PM은 Init 구현과 Reset 제거를 대조했으며 실행 검증은 재수행하지 않았다.

11/12 변경 과정에서 기존 소켓을 매번 IOCP에 등록하는 시도는 두 번째 준비에서 Windows 오류 87로 실패했다. 백엔드가 결과 확인 전에 보낸 성공 보고는 철회됐다. 순수 WSASocketW/CreateIoCompletionPort probe에서도 동일 소켓·동일 완료 포트 첫 등록 성공 후 두 번째 등록에서 nullptr/GetLastError=87을 재현했다고 보고했다. 중간 구현의 동일 Session 반환 팩토리·등록 생략 분기는 변경 이력이며, 현재 재사용 검사는 최초 생성 후 동일 세션 재연결을 사용한다. 당시 기본 팩토리는 매번 새 세션을 만들었으며 현재는 생성자로 전달하는 필수 SessionFactory 계약을 따른다.

11/11 변경 이력으로 소켓 생성 책임을 생성자에서 명시적 Init으로 분리하고 소멸자의 CloseSocket 및 실패 로그를 유지했다. 당시 반복 Init의 플래그·이벤트·Recv 위치·송신 큐 초기화와 RecvBuffer::Reset은 11/12 최신 계약으로 제거됐다. ProcessConnect의 AddSession 실패 시 소켓 종료와 원래 오류 반환은 유지하며 실패 세션 재사용은 폐기 정책으로 대체했다. IocpEvent::Init의 OVERLAPPED 초기화·SetOwner(nullptr), 요청 직전 Owner 설정 및 즉시 실패·IOCP 완료 시 참조 해제 규약은 유지한다.

2026-11-06 사용자 요청으로 단순 SendBuffer를 구현했다. 고정 Vector 저장소와 데이터/쓰기 위치·크기/여유 공간 API, 크기 오류 상태 반환을 제공한다. 백엔드 보고 기준 Debug·Release Core·로컬 검사 빌드와 선택 CTest 각 1/1 통과다. 실제 WSASend·부분 송신·세션 큐 연동과 청크·TLS 비교는 아직 수행하지 않았다.

2026-11-05 사용자 명확화에 따라 RecvBuffer의 OnRead/OnWrite 상태 코드 TODO 두 곳을 구현했다. 음수 크기·읽기 범위 초과·쓰기 공간 부족을 구분하고 실패 시 위치를 보존한다. 백엔드 보고 기준 Debug·Release Core·로컬 검사 빌드와 backend_service_capacity 선택 검사 각 1/1 통과다. RecvBuffer는 계속 사용자 구현 단계이며 제품 송수신·전체 CTest 검증은 아니다.

2026-11-04 사용자 지정으로 세션 생성 시 ID 발급과 ID 기반 등록·삭제를 추가했다. 사용자 HashMap<uint64, SessionRef>·reserve 변경을 유지하고 생성/IOCP 등록과 연결 성공 후 집합 추가는 분리했다. 백엔드 보고 기준 지정 대상 Debug·Release 빌드·선택 CTest 각 3/3 통과이며 제품 Listener 전체·전체 CTest 검증은 아니다.

2026-11-01 사용자 승인 후 TestClient의 LOG_ERROR 오타·SocketUtils 주석·README getter 설명을 수정해 이전 컴파일 실패·커밋 보류를 해소했다. 백엔드 보고 기준 Debug·Release Core·서버·클라이언트·로컬 검사 대상 빌드 및 선택 CTest 각 3/3 통과. 승인된 Winsock/SocketUtils 변경은 9f6222f, README 두 단락은 278d3da로 선택 커밋했다. Service/Listener/Session과 관련 공통 문서 등은 미커밋으로 유지한다. 스테이징은 비어 있고 push·PR·병합은 없으며 전체 CTest·제품 Listener 전체 검증을 의미하지 않는다. PM은 커밋 이력·잔여 상태·현재 호출부를 대조했고 빌드·실행은 재수행하지 않았다. 아래 오타 실패·보류 기록은 수정 전 이력이다.

2026-11-01 최신 WinsockRuntime/SocketUtils 확인에서는 테스트 클라이언트 Main.cpp:18의 GetWinSockErrorLOG_ERROR 오타로 Debug C3861 컴파일 오류가 발생해 사용자 요청의 커밋을 보류했다. 사용자 코드 사전 승인 원칙에 따라 자동 수정하지 않았고 Git 채팅에 커밋 실행을 요청하지 않았다. Core·서버·로컬 검사 빌드와 선택 검사 통과는 테스트 클라이언트 포함 전체 빌드 성공을 의미하지 않는다.

2026-11-01 사용자 승인으로 WinsockRuntime에 WSAStartup→SocketUtils::Init을 통합하고 두 제품 진입점이 전체 초기화 결과를 검사하도록 변경했다. 이전 제품 확장 함수 초기화 호출부 부재는 해소됐으며 실제 제품 Listener 전체 연결·종료 검증은 별도로 남아 있다.

2026-11-01 사용자 요청으로 SocketUtils::SetUpdateAcceptSocket과 Listener::ProcessAccept의 세션 등록 전 컨텍스트 갱신을 추가했다. 실패하면 로그·수락 세션 참조 정리 후 기존 재요청 경로로 진행한다. 백엔드 보고 기준 지정 대상 빌드와 선택 CTest 각 3/3 통과지만 제품 Listener의 주소 버퍼·종료·완료 회수·재귀 재시도 문제는 아직 미수정·미검증이다.

2026-10-31 후속 요청으로 SocketUtils::Init을 StatusCode 반환으로 변경하고 소켓 생성·확장 함수 조회·정리 실패 전달을 구현했다. 세 확장 함수 포인터는 전체 성공 시 반영하며 생성자는 실패를 로그로 남긴다. 제품 main의 초기화 호출 연결은 아직 없고 실제 AcceptEx 동작도 미검증이다. 기존 초기화의 assert 내부 실행 지적은 이 변경으로 대체하되 제품 호출부 부재는 남아 있다.

2026-10-31 후속 요청으로 Listener 리뷰의 실패 완료 처리·Close 결과 전달 두 항목만 수정했다. 실패·취소·종료 중 완료는 세션을 정리하고 정상 등록을 건너뛰며 Close는 소켓 닫기 결과를 반환한다. 백엔드 보고 기준 지정 대상 빌드·CTest 각 3/3 통과이며 직접 호출 검사다. 실제 AcceptEx·닫기 실패 강제 주입·종료 경쟁·오래된 ServiceTests를 포함한 전체 빌드/검사는 이번에 검증하지 않았다. 나머지 리뷰 사항은 미해결이다.

2026-10-31 사용자 작성 후의 Service/Listener는 빈 틀 단계에서 변경됐으나 최신 엄격 리뷰는 정적 확인만 수행했다. 새 코드의 빌드·실행 검증은 없으며 아래 보고된 미해결 사항이 남아 있다. 이전 대상 검사 3/3을 현재 Listener 구현의 검증 결과로 해석하지 않는다.

2026-10-31 사용자 승인으로 Service의 세션 정원 검사·집합 삽입을 같은 뮤텍스 안에서 처리했다. 내부 전제는 assert, 예상 가능한 실행 중 실패는 StatusCode로 구분하는 규칙도 확정했다. 백엔드 보고 기준 Debug·Release 전체 빌드 성공·대상 CTest 각 3/3 통과이며 정원 검사와 시작 검사 두 건만 포함한다. 기존 backend_service는 낡은 무효 소켓 기대 때문에 이번 검증에서 제외했으므로 전체 CTest 통과 결과가 아니다.

2026-10-30 사용자 요청으로 백엔드가 Service/Session 리뷰와 TODO 두 곳을 처리했으며 서비스 내부 구현은 계속 진행 중이다. 이후 Session 소켓 생성이 반영된 최신 백엔드 리뷰 보고에서는 Debug 전체 빌드 성공·CTest 2/3 통과다. backend_service는 소켓 미생성 시점의 SC_NET_INVALID_SOCKET 기대가 남은 로컬 테스트 때문에 실패했다. 제품 결함과 구분하며 테스트는 사전 승인 없이 수정하지 않았다. 이전 Debug·Release 각 3/3은 변경 전 결과이고 현재 통과 결과로 취급하지 않는다. 로거·네트워크·IOCP의 이전 로컬 검사는 이번에 재실행하지 않았다.

2026-10-29 사용자 요청으로 StatusCode 번호 대역 제거를 완료했다. SC_SUCCESS=0 이외의 명시 번호와 README의 고정 번호 설명을 제거하고 선언 순서 자동 증가로 정리했다. SC_ 이름·종류별 주석·GetStatusMessage는 유지한다. 과거 검증 기록의 번호는 당시 이력이다.

2026-10-29 사용자가 IOCP 코드 검토 결과의 전체 조치를 명시 요청해 백엔드 세션이 IocpObject·IocpEvent 및 Register/Dispatch 구조를 유지하면서 CMake 등록·생성자/반환/헤더·실패 I/O 완료 전달·입력 검사 수정을 완료했다. 최종 manifest ON 구성과 Debug·Release CTest 각 5/5 통과는 백엔드 보고 기준이다. 사용자는 앞으로 자신의 백엔드 코드에 맞춘 CMake·StatusCode 관리를 백엔드 세션에 맡겼으며 역할 합의를 team.md·repository.md에 반영했다. 별도 리뷰·QA를 새로 배정하지 않았다.

2026-10-25 사용자 요청으로 ErrorCode를 StatusCode, EC_를 SC_, GetErrorMessage를 GetStatusMessage로 변경 완료했다. 아래 현재 API 표기는 새 명칭을 기준으로 하며 동작·C++11 사용 범위와 nodiscard 미사용을 유지한다. 현재 숫자 정책은 아래 최신 결정을 따른다. 검증 이력의 옛 명칭은 당시 상태를 나타낸다.

최신 사용자 결정으로 빌드 설정은 C++17을 유지하되 직접 작성하는 코드는 C++11 범위로 제한하고 기존 코드도 전환한다. 백엔드 세션이 string_view·filesystem·nodiscard·가변 string::data 사용 등을 정리 완료했다. NetAddress와 Logger의 문자열 입력은 현재 String을 사용하며 Logger의 const char* 경로도 유지한다. 로거 파일 경로는 UTF-8 String으로 받고 내부 Windows UTF-16·절대 경로 변환과 SHCreateDirectoryExW/GetFileAttributesW/_wfsopen으로 처리한다. shell32 링크와 PCH Shell 헤더를 추가했으며 경로 길이 제한은 Backend/README.md를 따른다. 아래 이전 구현·nodiscard 적용 기록은 전환 전 상태다.

백엔드 기반을 먼저 검증한 뒤 UE를 연동한다. 사용자가 백엔드 기본 템플릿 구현을 명시적으로 요청하여 `build/backend-template` 브랜치에 최소 빌드·실행 기반을 구성했다. 별도 코드 리뷰·QA 요청이나 다음 네트워크 기능 구현으로 범위를 확대하지 않는다.

첫 목표는 [백엔드 첫 목표](../specs/backend-first-slice.md)의 IOCP 연결·TCP/Protobuf 송수신·종료 처리다. [Backend/README.md](../../Backend/README.md)에 템플릿 빌드·실행 절차를 정리했다. 서버·테스트 클라이언트는 공통 Winsock 초기화·해제 후 종료하며 제품 연결·송수신 흐름·Protobuf·DB는 아직 구현하지 않았으며 IOCP 완료 큐 기반은 구현했다.

2026-10-22에 백엔드 세션이 사용자 요청으로 `Backend/Core/Pch.h`와 타깃별 PCH 설정을 추가했다. Core·서버·테스트 클라이언트에서 같은 헤더 목록을 사용하되 PCH 산출물은 각각 생성한다. 아래 추가 검증 결과는 백엔드 세션 보고 기준이며 PM이 빌드를 재실행하지 않았다.

같은 날 F5 실행 시 한글 깨짐 보고에 대응해 백엔드 세션이 서버·테스트 클라이언트 진입점에 콘솔 연결 여부 확인과 `SetConsoleOutputCP(CP_UTF8)` 초기화를 추가했다. UTF-8 실행 문자열 및 UTF-16 LE BOM 소스는 유지했다. Visual Studio F5 화면의 수정 결과는 아직 직접 확인하지 않았다.

2026-10-24에 사용자가 콘솔 한글 깨짐을 다시 보고했다. 백엔드 세션은 당시 두 진입점에 콘솔 초기화가 모두 없는 것을 확인하고, 콘솔이 연결된 경우 `SetConsoleOutputCP(CP_UTF8)`를 호출하도록 추가했다. 설정 실패 시 오류 코드 출력 후 종료하고 콘솔이 없으면 건너뛴다. UTF-8 BOM·CRLF·MSVC `/utf-8`은 유지하며 시스템 전체 설정과 공통 로거 설계는 변경하지 않았다. PM은 공유 소스와 README의 반영 상태를 확인했으며 빌드·실행은 다시 수행하지 않았다.

## 확정한 사항

- 초기 단순 SendBuffer는 생성 시 양수 용량 assert와 고정 Vector를 사용했다. 현재 청크/TLS API는 위 2026-11-22 항목을 따른다. OnWrite·GetWritePos·GetDataSize 틀을 구현하고 GetFreeSize·가변/const GetData와 SendBufferRef를 추가했다. OnWrite는 음수·남은 공간 초과에 기존 버퍼 상태 코드를 반환하고 실패 시 크기를 유지하며 0은 성공이다. 송신 완료까지 참조를 유지하고 송신 중 데이터를 변경하지 않는 수명 계약을 명시했다. 초기 빈 틀 생성 기록은 과거 상태다.

- RecvBuffer::OnRead/OnWrite는 음수에 SC_BUFFER_INVALID_SIZE, 읽기 범위 초과에 SC_BUFFER_INSUFFICIENT_DATA, 쓰기 공간 부족에 SC_BUFFER_INSUFFICIENT_SPACE를 반환한다. 한국어 상태 설명을 추가했고 실패 시 읽기/쓰기 위치를 유지하며 0·허용 경계는 성공 처리한다. 사용자 생성·압축 로직은 변경하지 않았고 생성 용량 상한은 이번 요청 범위에서 제외했다. 이전 RecvBuffer 빈 틀 설명은 최초 생성 시점의 이력이며 현재 API는 이 항목을 따른다.

- 2026-11-04 사용자 요청으로 `Core/RecvBuffer.h·cpp`와 `SendBuffer.h·cpp`에 빈 생성자·소멸자만 추가하고 CMake Core 목록에 등록했다. 실제 버퍼 관리·송수신 로직은 아직 없으며 Listener의 Accept 주소 버퍼 문제도 이 파일 생성만으로 해결되지 않는다. 백엔드 보고 기준 정상 CMake 구성·Debug Core 빌드·공백 검사 통과, 소스 BOM·CRLF 적용. 실행·새 테스트·Release·커밋은 미수행이다. PM은 기본 파일 내용·CMake 등록만 대조했고 코드 수정·빌드·실행·QA는 하지 않았다.

- Session 생성자는 static Atomic<uint64>로 ID를 한 번 발급하고 private _sessionId·GetSessionId만 제공한다. setter는 없다. Service의 세션 저장소는 HashMap<uint64, SessionRef>이며 AddSession은 같은 잠금 안에서 ID find→정원 검사→emplace를 수행한다. operator[]로 빈 항목을 만들지 않고 중복 등록은 개수를 늘리지 않는다. 최신 요청으로 RemoveSession은 StatusCode를 반환한다. nullptr는 SC_SERVICE_INVALID_SESSION, 미등록 ID는 새 SC_SERVICE_SESSION_NOT_FOUND, 실제 ID erase 성공은 SC_SUCCESS와 기존 Info 로그로 구분한다. 제품 호출부는 아직 없다. CreateSession의 생성·IOCP 등록과 연결 성공 후 AddSession은 분리하며 정원을 예약하지 않는다.

- 2026-11-02 사용자 지정으로 Listener::ProcessAccept에서 AddSession 반환값을 확인한다. 실패하면 상태 설명·코드를 Warning 로그로 남기고 지역 세션 참조를 해제한 뒤 기존 RegisterAccept를 호출하고 반환한다. 백엔드 보고 기준 Debug Core 빌드·공백 검사 통과. 새 테스트·실제 Accept 실패 주입·Release·커밋은 미수행이다. 기존 주소 버퍼·재귀 재시도·종료 동기화·이벤트 해제 보류 사항은 이번에 변경하지 않았다. PM은 실패 분기만 대조했고 코드 수정·빌드·실행·QA는 하지 않았다.

- 2026-11-02 사용자 지정으로 ServerService::Start의 리스너 시작 실패 분기는 기존 사용자 구현 Stop을 호출하고 _listener를 reset한 뒤 원래 listenerResult를 반환한다. 종료 실패 로그는 Stop 내부에 모으고 정리 결과로 시작 오류를 덮어쓰지 않는다. 백엔드 보고 기준 Debug Core 빌드·대상 공백 검사 통과. 실행·Release·새 테스트·커밋은 미수행이며 기존 Listener/Session 미사용 매개변수 경고와 Accept·종료 완료 회수 과제는 유지한다. PM은 해당 분기만 대조하고 코드 수정·빌드·실행·QA는 하지 않았다.

- WinsockRuntime은 GetInitResult(StatusCode)·GetNativeError를 제공하며 GetStartupError는 WSAStartup만의 결과를 반환하는 호환 API로 유지한다. SocketUtils는 생성할 수 없고 Init은 private·friend WinsockRuntime으로 제한한다. WSAStartup 성공 여부에 따라 소멸 정리하므로 확장 함수 초기화 실패에도 WSACleanup을 수행한다. SC_NET_WINSOCK_STARTUP_FAILED를 추가했고 서버·테스트 클라이언트는 전체 결과를 검사한다.

- SetUpdateAcceptSocket(socket, listenSocket)은 SO_UPDATE_ACCEPT_CONTEXT를 설정하고 StatusCode를 반환한다. 기존 SC_NET_SOCKET_OPTION_FAILED·SC_NET_INVALID_SOCKET을 사용한다. Listener는 세션 집합 등록 전에 호출하며 실패 시 기존 재요청 경로를 사용한다. LINGER는 기본값을 유지한다.

- SocketUtils::Init은 임시 소켓 생성·세 확장 함수 조회·소켓 정리 결과를 StatusCode로 반환한다. BindWindowsFunction의 WSAIoctl 실패는 SC_NET_EXTENSION_FUNCTION_BIND_FAILED로 구분하고 정리 후에도 원본 Winsock 오류를 보존한다. 포인터는 전체 초기화 성공 시 반영한다. 사용자 RegisterAccept의 SetOwner 위치 변경은 백엔드가 확인만 했으며 이번에 수정하지 않았다. 재귀 재시도 수정은 사용자 보류이고 Accept 주소 출력 버퍼는 향후 recv/send 버퍼와 별개로 실제 실행 전에 준비해야 한다.

- Listener::Dispatch는 종료 중 완료와 실패·취소 완료에서 세션 정리 후 정상 등록을 생략한다. 종료 중이 아닌 비취소 실패는 기존 RegisterAccept로 재요청한다. Close는 CloseSocket 결과를 반환하며 Listener·ServerService 소멸 경로는 닫기 실패를 로그로 남긴다. 요청별 owner 재설정·RegisterAccept 종료 검사·재귀 재시도는 이번 지정 범위 밖으로 미수정이며 이벤트 해제는 사용자 보류다. AcceptEx의 OVERLAPPED 인자는 수정됐으나 출력 버퍼에 이벤트를 전달하는 오류는 남아 있다.

- 2026-10-31 사용자 요청으로 `Core/Listener.h·cpp`에 빈 생성자·소멸자만 추가하고 CMake Core 목록에 등록했다. 이는 최초 빈 틀 등록 시점의 이력이다. 이후 사용자 구현이 추가됐으며 현재 상태와 미해결 사항은 최신 Service/Listener 리뷰 보고를 따른다. 백엔드 보고 기준 정상 CMake 재구성·Debug Core 빌드 통과, 새 파일 BOM·CRLF 적용. Release·실행·새 테스트·커밋은 미수행이다. PM은 파일 내용과 CMake 등록만 대조하고 빌드·실행은 하지 않았다.

- 2026-10-31 후속 사용자 요청으로 세션 수·정원 조회 API를 제거하고 실제 AddSession/RemoveSession 변경 시 현재 수/정원을 Info 로그로 남긴다. 개수는 집합 변경 잠금 안에서 저장하고 로그는 잠금 밖에서 출력한다. 중복 추가·미등록 삭제는 로그가 없고 개수 저장의 _DEBUG 조건도 제거하여 Release에서도 로거 설정에 따라 기록한다. 다중 스레드의 로그 순서는 실제 집합 변경 순서와 다를 수 있다. 테스트의 개수 확인은 테스트 전용 파생 클래스가 잠금 안에서 수행한다.

- Service::AddSession은 StatusCode를 반환하며 동일 뮤텍스 안에서 중복 여부·정원을 확인하고 삽입한다. 중복 추가는 성공이며 개수는 유지한다. RemoveSession도 같은 잠금을 사용한다. 최신 요청으로 GetCurrentSessionCount·GetMaxSessionCount 공개 조회 API는 제거했다. CreateSession은 정원을 예약하지 않고 등록 실패 시 세션 소유권은 호출자에게 남는다. 최대 세션 수는 개발자가 보장하는 양수 조건으로 생성자 assert(maxSessionCount > 0)에서만 검사한다. Start/AddSession의 양수 런타임 검사와 SC_SERVICE_INVALID_MAX_SESSION_COUNT는 제거했다. 정원 초과 SC_SERVICE_SESSION_LIMIT_REACHED와 널 세션 오류는 유지한다. 당시 Mutex·LockGuard를 사용했으며 현재 잠금 방식은 위 2026-11-25 항목을 따른다.

- 2026-10-30 사용자 지침으로 사용자 직접 수정 코드의 추가 변경은 이유 설명·사전 질문·승인을 거치도록 team.md와 coding-standards.md에 반영했다. 이번 지정 변경은 IocpCore 생성자·소멸자가 Init/Close 반환값을 확인하고 실패 시 상태 설명·Windows 원본 오류를 LOG_ERROR로 기록하는 것뿐이다. 기존 생성자 초기화·소멸자 해제 구조는 유지한다. 백엔드 보고 기준 Debug Core 빌드·대상 diff 검사 통과, Session::Dispatch의 C4100 경고는 유지한다. 실패 강제 주입·실행·새 테스트·Release·커밋은 미수행이다. PM은 IocpCore 반영 상태를 확인했고 코드 수정·빌드·실행은 하지 않았다.

- 현재 Service는 IOCP 코어·세션 팩토리·세션 집합을 보관하며 ServerService/ClientService의 Start는 기반 Start의 IOCP·팩토리 검사를 먼저 호출하고 실패를 반환한다. `CreateSession(OUT SessionRef& session)`은 StatusCode를 반환하고 IOCP·팩토리·널 결과를 검사하며 실패 시 기존 출력을 보존한다. 등록 실패는 원래 상태 코드를 반환한다. 최신 사용자 요청으로 CreateSession 내부 로그·Logger include·GetLastError 조회는 제거하고 호출자가 상태를 확인해 로그 한 줄을 남기도록 책임을 정했다. SC_SERVICE_INVALID_SESSION_FACTORY·SC_SERVICE_SESSION_CREATE_FAILED를 자동 번호로 추가했다. 서비스는 shared_ptr로 소유해야 하고 세션은 서비스의 weak_ptr를 보관한다. 생성 성공과 세션 집합 추가는 별도다.
- Session 소켓 수명과 최초 초기화·Service의 IOCP 등록 책임은 위 2026-11-12 항목을 따른다. 생성자의 소켓 생성·실패 로그는 이전 구현 이력이며, 현재는 Service::CreateSession이 명시적으로 소켓 생성 결과를 확인한다. 소멸자의 소켓 종료·실패 로그는 유지한다. 집합 동기화·최대 수 제한과 내부 전제 처리는 위 2026-10-31 항목을 따른다. 제품 접속·송수신·종료 흐름의 전체 완료 검증은 남아 있다.

- 2026-10-29 사용자 요청으로 `Core/Service.h·cpp`에 기본 생성자·가상 소멸자만 둔 Service 틀을 추가하고 CMake Core 목록에 등록했다. 이는 최초 빈 틀 추가 시점의 이력이며 현재 Service/Session 구현 상태는 위 2026-10-30 항목을 따른다. 백엔드 보고 기준 CMake 자동 재구성·Debug 빌드 성공, diff 공백 검사·새 파일 BOM/CRLF 확인. 실행·새 테스트·Release 빌드·커밋은 미수행이다. PM은 파일 내용·CMake 등록만 대조하고 빌드·실행은 재수행하지 않았다.

- 현재 IOCP API는 IocpObject/IocpEvent와 IocpCore::Register/Dispatch 구조다. 생성자에서 private Init을 호출하고 IsInitialized로 확인하며 소멸자에서 private Close를 호출한다. 이전 Wait/Post/IocpCompletion API는 현재 계약에서 제외한다. IocpObject는 GetHandle과 Dispatch(IocpEvent*, DWORD numOfBytes, DWORD error)를 구현하고 정상·실패·취소 완료를 모두 받는다. GQCS FALSE라도 이벤트가 있으면 실패 완료를 전달하며 패킷 없는 실패·타임아웃과 구분한다. 콜백 직전에 이벤트 owner를 비우고 지역 shared_ptr로 콜백 수명을 유지해 완료 후 순환 참조를 끊는다. 재요청에는 SetOwner가 필요하고 즉시 실패해 완료가 오지 않으면 호출자가 해제한다. 이벤트 복사·이동은 금지하며 완료 처리·워커 합류 후 포트를 소멸시킨다. 널 객체·무효 핸들을 검사하고 SC_IOCP_INVALID_OBJECT를 추가했다. IOCP 결과는 SC_IOCP_ 항목으로 구분한다. Service/Session 기반은 위 2026-10-30 항목을 따르며 Listener·제품 워커·접속/송수신 흐름은 미구현이다.

- 2026-10-26 사용자 요청으로 출력·갱신 참조에 out 접두사 대신 OUT을 적용했다. Types.h에 미정의 시 빈 매크로를 제공하며 SocketUtils의 소켓 생성·주소 조회·종료와 Logger 내부 출력 참조에 적용했다. 읽기 전용 입력 참조에는 사용하지 않으며 입출력 인자의 기존 값 조건은 주석을 따른다.
- SocketUtils에 `SetReuseAddress(SOCKET, bool)`를 추가했다. SO_REUSEADDR을 Bind 전에 명시적으로 설정하며 자동 활성화하지 않는다. 주소 독점 옵션은 유지하고 두 옵션을 동시에 활성화하지 않는다. Windows의 중복 바인딩 의미는 README를 따르며 OS 설정 실패는 기존 SC_NET_SOCKET_OPTION_FAILED로 반환한다.

- 2026-10-25 사용자 요청으로 NetAddress 생성자는 포트 인자 없는 `NetAddress() noexcept`로 정리했다. 멤버 값 초기화로 IP·포트는 0이고 생성자는 sin_family=AF_INET만 설정한다. 기본 주소는 0.0.0.0:0이며 실제 IP·포트는 SetAddress로 지정한다. 설정 실패 시 기존 값 보존 계약은 유지한다. 백엔드 보고 기준 Debug·Release 빌드 및 기존 backend_network_basics 각 1/1이 통과했다. 전체 CTest·새 테스트·F5·별도 리뷰·QA·커밋은 미수행이며 PM은 생성자 선언·구현·README만 대조했다.

- 사용자 요청으로 `Core/NetAddress.h·cpp`와 `SocketUtils.h·cpp`를 추가했다. NetAddress는 IPv4 숫자 주소·포트 설정/조회·sockaddr_in 변환을 지원하며 기본은 0.0.0.0:0, 설정 실패 시 기존 주소를 보존한다. DNS·IPv6는 미지원이다. SocketUtils는 IPv4 TCP overlapped·상속 금지 소켓 생성, TCP_NODELAY·주소 독점·송수신 버퍼 설정, Bind·Listen·GetLocalAddress·CloseSocket을 제공한다. 열린 출력 핸들 덮어쓰기를 거부하며 닫기 성공 시 INVALID_SOCKET으로 복원하고 반복 종료는 성공 처리한다. 소켓 소유권은 호출자에게 있고 소켓 정리 후 WinsockRuntime을 종료한다. 네트워크 오류는 SC_NET_ 항목으로 구분한다. 제품 진입점은 여전히 초기화 후 종료하며 IOCP 완료 큐 기반은 아래 별도 구현 사항을 따르며 실제 제품 연결 흐름은 미구현이다.

- 사용자 요청으로 `Core/Container.h`에 Array·Vector·List·Map·Set·Deque·Queue·Stack·PriorityQueue·HashMap·HashSet·String을 추가하고 CMake·PCH·README에 연결했다. 최초 추가 시 표준 할당자를 사용했고 String은 std::string이었다. 현재 동적 컨테이너 할당자와 String 타입은 위 2026-11-21 항목을 따른다. Array 크기는 std::size_t다. 비교자·해시·기반 컨테이너 인자를 지원한다. 당시 커스텀 Allocator는 미도입이었으며 wchar_t String은 도입하지 않았고 자동 동기화·인코딩 변환은 제공하지 않는다. 백엔드 보고 기준 Debug·Release 빌드와 기존 CTest 각 3/3 및 diff 공백 검사를 통과했다. PM은 헤더·연결 문서를 대조했고 빌드·실행은 재수행하지 않았다. 새 테스트·F5·별도 리뷰·QA·커밋은 미수행이다.

- 사용자 제공 참고에 따라 `Types.h`에 표준 스레드 별칭 `Atomic<T>`·`Mutex`·`CondVar`·`UniqueLock`·`LockGuard`를 추가했다. atomic·condition_variable·mutex 헤더를 직접 포함한다. BYTE는 Windows 타입을 유지하며 미구현 클래스의 Ref 선언·USING_SHARED_PTR와 축소 캐스팅 size/len 매크로는 도입하지 않았다. 백엔드 보고 기준 이 추가 후 Debug·Release 빌드와 기존 CTest 각 3/3이 통과했다. PM은 타입 헤더 제공 목록을 확인했고 빌드·실행은 재수행하지 않았다. 새 테스트·F5·별도 리뷰·QA·커밋은 미수행이다.

- 사용자 요청으로 `Backend/Core/Types.h`에 `int8/16/32/64`·`uint8/16/32/64`·`float32/64`를 정의했다. CMake Core 소스 목록과 PCH에 연결했고 `StatusCode.h`가 직접 include하여 기반 타입을 int32로 사용한다. 당시 타입 변경에서는 오류 항목·번호를 유지했다. bool·char·std::size_t·문자열·포인터·Windows API 원본 타입은 유지하며 도메인 ID를 미리 추가하지 않았다.

- 사용자 요청으로 테스트 소스를 로컬 전용으로 관리한다. `/Backend/Tests/`를 Git에서 제외하고 기존 로컬 파일은 보존했다. `Backend/TestClient/`는 계속 버전 관리 대상이다. 로거 테스트는 `Tests/LoggerTests.cpp`·`LoggerCaller.cpp`가 모두 있을 때, 네트워크 검사는 `Tests/NetworkTests.cpp`가 있을 때 CMake에 등록한다. IOCP·Service 검사도 소스 존재 시 조건부 등록한다. 현재 ServiceTests.cpp만 있어 CTest는 3개이며 로컬 테스트가 전혀 없으면 시작 검사 2개만 등록된다.

- 2026-10-24 사용자 요청으로 `Backend/Core/Logger.h·cpp`의 공통 로거를 구현했다. 두 진입점은 직접 출력과 코드 페이지 설정 대신 로거를 사용한다. 현재 동작과 사용법은 [Backend/README.md](../../Backend/README.md)의 공통 로거 항목을 따른다.
- 같은 날 사용자 확정에 따라 전역 로거·`Init`·`LOG_*` 매크로 구조로 변경했다. `CoreGlobal.h·cpp`의 객체가 자동 소유하며 재할당 불가 `GLogger` 포인터로 접근한다. 두 진입점은 `GLogger->Init(LogOutput::Console/File/Both, 최소 레벨, 선택 파일 경로)`로 설정한다. 재초기화 성공 시 설정을 직렬화해 교체하고 실패하면 기존 설정을 유지한다. 기존 `LoggerOptions`·`Log()`와 지역 인스턴스 사용도 유지한다.
- 후속 사용자 요청으로 `CoreGlobal.cpp`의 final `CoreGlobal` 클래스가 첫 멤버 `Logger _logger`를 직접 소유하도록 변경했다. 파일 내부 static 인스턴스가 수명을 관리하며 `Logger* const GLogger` 접근 API는 유지한다. CoreGlobal은 복사·이동을 금지한다. 멤버 선언 순서로 생성하고 역순으로 소멸하며 향후 로거 의존 객체는 로거 아래에 선언한다. 현재 DB·워커 객체를 추가하지 않았고 main의 Init·종료 전 워커 합류·전역 생성자/소멸자 로그 금지 조건은 유지한다.
- `Write()`와 매크로는 UTF-8 printf 형식을 지원하고 `LOG_TRACE/DEBUG/INFO/WARNING/ERROR/FATAL`은 호출 함수명을 자동 기록한다. Release에서는 Trace·Debug 매크로만 인자 평가 없이 제거하고 Info 이상은 최소 레벨에 따라 유지한다. 직접 `Write()`·`Log()` 호출에는 이 컴파일 단계 제거가 적용되지 않는다. 전역 로거를 수동 삭제하지 않으며 모든 워커를 main 종료 전에 합류시키고 전역 객체 생성자·소멸자에서는 로그를 호출하지 않는다.
- 로거 enum 두 이름만 using으로 노출한 단계 이후, 사용자 요청으로 프로젝트 전반의 자체 namespace 제거를 완료했다. 직접 작성한 C++ 소스·헤더 11개에서 `jh`·`jh::detail`·익명 namespace와 using 별칭·`using namespace std`를 제거했다. 파일 내부 전용 함수·객체는 static, Release 무동작 함수는 `SkipLogForRelease` inline으로 유지한다. 표준 라이브러리의 `std::`와 외부·생성 코드의 namespace는 유지한다.
- 로거는 Trace·Debug·Info·Warning·Error·Fatal, 최소 레벨 필터와 실행 중 변경, 콘솔·파일 선택 및 동시 출력을 지원한다. 날짜·시간·밀리초·레벨을 기록하며 인스턴스별 mutex로 동기식 출력을 보호한다. 파일은 UTF-8 append와 레코드별 flush, 실제 콘솔은 UTF-16 변환 후 `WriteConsoleW`, 리다이렉션은 UTF-8 바이트 출력을 사용한다. 콘솔 코드 페이지는 변경하지 않는다. Error·Fatal은 stderr로 출력하고 Fatal 자체는 종료를 수행하지 않는다.
- 서버·테스트 클라이언트의 파일 로그는 실행 작업 디렉터리 기준 `logs/backend-server.log`·`logs/backend-test-client.log`다. `logs/`는 Git에서 제외한다. 사용자 의도에 맞춰 로거를 단순화하여 `Init()`만 StatusCode 반환, `SetMinimumLevel()`·`Log()`·`Write()`·로그 매크로는 void로 변경했다. 개별 출력 반환값 검사와 원본 category/value 출력은 제거했다. 초기화 실패 시 기존 설정을 보존하고 두 진입점은 실패 로그 후 종료 코드 1을 반환한다. 콘솔 실패와 관계없이 파일 기록을 시도하고 파일 쓰기 실패는 stderr에 짧게 알린다. 가변 인수 목록과 FILE 핸들은 RAII로 정리한다.
- 업무상 실패를 판단할 작업에 공통 `StatusCode : int32`를 사용하며 단순 로그 출력과 구분한다. `Core/StatusCode.h·cpp`는 `SC_SUCCESS=0`과 한국어 `GetStatusMessage()`를 제공한다. 항목 이름은 SC_ 대문자 스네이크 표기다. 2026-10-29 최신 결정에 따라 번호 대역과 기존 번호 고정 규칙을 제거하고 SC_SUCCESS=0 이외에는 선언 순서 자동 증가를 사용한다. 종류별 주석과 GetStatusMessage는 유지한다. 상태 bool·값 조회·Winsock 원본 int 조회는 유지한다. `LoggerOptions`·`LoggerDiagnostics`와 개별 출력 오류 코드는 제거했다. 파일은 `_wfsopen` append binary와 unique_ptr 삭제자로 관리하며 UTF-8·동기식 보호·6레벨·함수명·Release 상세 매크로 제거는 유지한다.

- 독립 C++17 Windows IOCP 백엔드, UE 클라이언트·Dedicated Server, MySQL을 기본 기술 방향으로 한다.
- PC와 Android 사용자가 함께 플레이하는 크로스플레이를 지원한다. PC 버전을 먼저 완성한 뒤 Android를 지원한다.
- PC 클라이언트는 Windows만 지원한다. 개발 환경은 사용자 전달 기준 Visual Studio 2026·UE 5.8이다. 실제 설치 및 빌드 호환성은 미검증이다.
- CI는 GitHub Actions로 확정했다. 초기 범위는 GitHub 제공 Windows 실행 환경에서 백엔드 빌드·테스트 자동화다. 실제 워크플로 생성·실행은 수행하지 않았다.
- 독립 백엔드는 CMake + vcpkg manifest 모드(`vcpkg.json`)로 구성했다. 외부 의존성 목록은 현재 비어 있다. 백엔드 세션 보고 기준 VS 2026 x64 Debug·Release 빌드와 이전 각 구성의 CTest 3개 통과 후 Session 변경이 있었고 최신 Debug는 2/3이다(시작 검사 2개 통과·Service 검사 1개 실패). 최신 상태의 Release 재검증은 미수행이다. 이전 로거·네트워크·IOCP 검사 결과는 검증 이력을 따른다. UE는 Unreal 빌드 체계를 유지하며 이번에 검증하지 않았다.
- 자체 백엔드 통신은 TCP + Protobuf를 사용한다. 프레이밍·스키마는 미확정이다.
- 게임 플레이 흐름 및 구현 단계·완료 기준은 언제든 변경 가능한 초안이다.
- 사용자는 단독 개발자이자 최종 의사결정자다. 현재 채팅은 PM 역할이며 역할별 세션은 필요할 때 확장한다.
- 구현·코드 리뷰·QA는 각각 사용자 명시 요청에 따라 진행한다. 지정된 프로젝트 세션 간 메시지 전달은 허용한다.
- 공통 지침·운영 문서·작업 로그 템플릿을 작성했다.
- 세션 로그는 역할별 하루 한 파일에 누적하며 중요한 결정·실수·어려웠던 점과 해결 과정 위주로 기록한다. 기존 PM 로그 두 개를 당일 PM.md로 통합했다.
- 날짜별 세션 로그는 로컬 전용으로 Git 추적에서 제외한다. 공통 템플릿은 계속 추적한다. 사용자 요청으로 Git을 새로 초기화해 날짜별 로그를 첫 커밋부터 제외한다.
- 버전 관리는 Git으로 변경했다. 작업 브랜치 → dev(PR 통합) → release(배포 검증) → main 흐름을 적용하며 커밋 메시지는 `태그 | 작업 내용` 형식을 사용한다.
- GitHub 공개 단일 저장소를 사용한다. 유료 에셋과 원본 공개가 허용되지 않는 외부 에셋은 `.gitignore`로 제외한다.
- 식별자는 영어, 프로젝트 주석·진단 로그는 한국어로 작성한다. `auto`는 람다·장황한 반복자 등 타입을 직접 쓰기 어려운 경우로 제한한다.
- 게임 규칙·서버 판정·네트워크 로직은 C++, 에셋 연결·기본값·UI·표현은 Blueprint를 허용한다.
- 2026-10-23에 UTF-8 사용으로 변경했다. 직접 작성하는 C++ 소스·헤더는 UTF-8 BOM, 백엔드 내부 일반 텍스트는 UTF-8 `std::string`, Protobuf 문자열과 로그 파일은 UTF-8을 사용한다. Windows UTF-16 API·UE 문자열은 경계에서 변환한다. 사용자 요청으로 기존 소스·헤더 5개를 모두 UTF-8 BOM으로 맞췄다. UTF-16 파일 4개를 변환하고 이미 UTF-8 BOM이던 서버 Main.cpp는 유지했다. Git 인코딩 재변환을 제거하고 MSVC `/utf-8`을 적용했다.
- 백엔드 일반 변수·매개변수는 camelCase(`sessionId`), 멤버 변수는 `_` 접두사(`_sessionId`)로 작성한다. 클래스·구조체·함수는 PascalCase이며 UE 타입 접두사를 사용하지 않는다. bool은 `isConnected`·`_isConnected`처럼 작성한다. 탭 폭 4와 새 줄 중괄호를 사용하며 한 문장이어도 중괄호를 생략하지 않는다.

- UE는 타입 접두사, 함수·변수·매개변수의 PascalCase와 bool의 `b` 접두사를 사용한다. 멤버에 `_`를 붙이지 않는다. 탭 폭 4, 새 줄 중괄호와 한 문장에서도 중괄호 필수 규칙을 적용한다.

## 결정 대기 및 제한

- 2026-11-06 사용자 합의로 단순 SendBuffer를 먼저 구현한 뒤 동일 부하에서 청크·TLS 방식과 할당 횟수·처리량·지연 시간·메모리 사용량을 비교할 계획이다. 이전 SendBuffer/Chunk/Manager·스레드별 청크 배정 구조는 후속 후보로 기록했다. 비동기 완료 전 재사용 금지·다른 스레드 해제도 정확성 확인 대상이다. [후속 비교 계획](../specs/send-buffer-comparison.md)에 장기 보존했으며 이후 2026-11-22 사용자 요청으로 청크/TLS 구현을 완료했으며 단순 방식과의 성능 비교는 미수행이다.

- 2026-10-26 사용자 요청으로 Git 채팅이 `build/backend-template`에서 추가 분할 로컬 커밋을 완료했다. `80bc534` 공통 타입·동기화·컨테이너 별칭, `15f49df` StatusCode·C++11 정리·TCP 유틸리티, `df90360` 관련 문서다. 이전 2026-10-24 세 커밋 이후 작업을 기록했으며 main·dev에는 아직 통합하지 않았다. Git 보고와 PM 확인 시 작업 트리·스테이징은 깨끗했다. 이 완료 사실을 기록하는 현재 status.md 수정은 후속 미커밋 변경이다. Git 보고 기준 Core·Server·TestClient 파일 해시는 커밋 전후 동일하고 로컬 테스트·산출물·로그는 제외, TEMPLATE 추적은 유지했다. 브랜치 전환·push·PR·병합·추가 빌드·테스트·리뷰·QA는 수행하지 않았다.

- 2026-10-24 사용자 요청으로 Git 담당 채팅을 생성했다. 식별자는 `01a16d0d-e967-7fa3-b4cb-f7c57bd68c6c`(local)이며 PM·백엔드와 같은 체크아웃을 공유한다. 읽기 전용 인수인계와 사용자 작업 요청 대기를 전달했다. 이번 생성으로 스테이징·커밋·브랜치 전환·원격 연결·push·PR·병합을 실행하지 않았다. 실제 역할 등록은 team.md를 따른다.

- 보유 홈서버는 사용자 전달 기준 i7-1260P·RAM 32GB·SSD 1TB 노트북이다. Windows의 Ubuntu WSL에서 Docker 웹 컨테이너를 운영하며 구매한 도메인을 사용한다. CI 용도로 사용할지는 미확정이다.
- 홈서버 참고 저장소는 [homeserver-infra](https://github.com/soonsoo3595/homeserver-infra)다. 저장소 문서에서 WSL2·Ubuntu 24.04 LTS 및 기존 Jenkins·PostgreSQL·Redis·Traefik·Cloudflare Tunnel 구성을 확인했다. 실제 서비스 실행 상태는 미검증이며 Project JH의 GitHub Actions·MySQL 선택은 유지한다.
- 홈서버의 남은 SSD 용량·WSL 자원 제한·Windows 빌드 도구·UE 설치 상태 및 실제 성능은 미확인이다. 서버 접속이나 기존 서비스 변경은 수행하지 않았다.

- 사용자 요청으로 2026-10-21에 로컬 Git을 재초기화했다. main·dev의 초기 커밋은 `d35ba04`이며 날짜별 로그는 포함하지 않았다. 현재 구현 체크아웃은 dev에서 분기한 `build/backend-template`이다. 2026-10-24 사용자 요청으로 Git 채팅이 세 로컬 커밋을 생성했다: `4cf2b32` 저장소 제외·인코딩 속성, `045638b` 백엔드 기반·로거 구현, `7ed7d56` 명세·개발 규약·상태 문서. push·PR·병합은 수행하지 않았다. Git 버전은 `2.56.0.windows.1`이다.
- Git 채팅의 커밋 완료 직후와 PM의 후속 확인 시 작업 트리·스테이징은 깨끗했다. 이 완료 사실을 반영하는 현재 status.md 수정은 후속 미커밋 문서 변경이다. Git 보고 기준 두 Main.cpp·Pch.h의 해시는 커밋 전후 동일하며 로컬 테스트·산출물·실행 로그·날짜별 일지는 제외하고 TEMPLATE.md 추적을 유지했다. 커밋 정리 과정에서 빌드·테스트·별도 리뷰·QA는 재수행하지 않았다.
- 초기 커밋은 main에 남기고 같은 기준에서 dev를 만들어 개발 기준으로 사용한다. 후속 변경은 dev에서 작업 브랜치를 분기한다. release는 배포 검증 시 구성한다.
- GitHub 원격 저장소는 아직 연결하지 않았으며 push·PR·병합은 수행하지 않았다. Git LFS는 아직 설정하지 않았다.
- 원격 저장소 이름·주소, 상세 브랜치·병합·보호 정책, Git LFS 적용 범위와 유료·비공개 에셋의 실제 제외 경로는 미확정이다.
- 백엔드 담당 채팅을 2026-10-22에 생성했다. 식별자는 `01a163b9-43b1-7c11-913a-f47d39ba8bac`(local)이며 같은 프로젝트 체크아웃을 공유한다. 초기 요청은 읽기 전용 인수인계와 사용자 요청 대기다. 추가 구현·코드 리뷰·QA를 배정하지 않았다. Git 담당 채팅은 아래 별도 등록 사항을 따르며 그 외 역할별 채팅은 미등록이다.
- 사용자 선호에 따라 `try-catch`를 가급적 지양하고 예상 가능한 실패는 반환값·오류 코드, 자원 정리는 RAII를 사용한다. 후속 명시 요청으로 기존 Logger·두 진입점·테스트의 try/catch와 직접 throw 제거를 완료했다. 표준 라이브러리의 자원 부족 등 예상 밖 예외 가능성과 컴파일러 예외 지원은 유지한다.
- 코딩 규약의 미확정 제안, 백엔드 소유권·상세 오류 처리·IOCP 수명·스레드 규칙은 별도 논의한다.
- 기존 템플릿의 UTF-8 전환과 Debug·Release 재빌드·시작 검사는 완료했다. 과거 사용자는 서버 Main.cpp를 UTF-8 BOM으로 바꾸고 코드 페이지 초기화 없이 한글이 정상 출력됐다고 보고했다. 이 관찰의 원인을 별도 재현 검증하지 않았다. 현재는 공통 로거로 출력한다. DB 문자 집합·연결 설정과 UE 빌드는 별도 설계·검증한다.
- 로거의 비동기 큐·파일 순환·보관 기간 관리, 여러 로거 인스턴스·프로세스 사이의 같은 파일 쓰기 직렬화는 미구현이다. IOCP 처리 경로에 적용할 때 동기식 출력·flush 지연을 측정하고 방식을 검토한다.
- 개발 기간·주당 투자 시간·첫 완성본 범위는 미정이다.
- Windows 지원 버전·최소 사양, Android 최소 버전·대상 기기, 입력·UI·성능 목표와 검증 시점, 크로스플레이의 세부 매칭 정책은 미확정이다.
- CMake·vcpkg 버전·의존성 버전 고정·빌드 프리셋, 툴셋·SDK, GitHub Actions 실행 이미지·트리거·구체적인 검사 항목과 UE 빌드·패키징 환경은 미확정이다.
- PCH 추가 후 정상 CMake 구성은 vcpkg 7zip v26.02 다운로드의 DNS 오류로 실패했다. 백엔드 세션은 외부 의존성이 비어 있는 상태에서 검증 중에만 `VCPKG_MANIFEST_INSTALL=OFF`로 빌드하고 이후 캐시를 ON으로 복원했다고 보고했다. 2026-10-23 PM이 샌드박스 밖 도구 캐시 접근으로 manifest 설치 ON 상태의 정상 구성을 완료했다. 제한된 실행 환경에서는 같은 다운로드 DNS 오류가 발생할 수 있다. 프리셋과 manifest 설치 설정은 유지했다.

## 검증 상태

- 백엔드 세션의 2026-11-06 기본 SendBuffer 완료 보고: Debug·Release Core·로컬 검사 빌드와 backend_service_capacity 선택 CTest 각 1/1 통과. 음수·초과·0·부분·경계·데이터 보존·공유 참조 수명을 확인했다. 실제 WSASend·부분 송신·세션 큐 연동·청크/TLS·성능 측정·전체 CTest·커밋은 미수행이다. PM은 버퍼 API·구현·별칭·README를 대조했고 코드 수정·빌드·실행·추가 리뷰·QA는 하지 않았다.

- 백엔드 세션의 2026-11-05 RecvBuffer TODO 완료 보고: Debug·Release Core 및 로컬 검사 빌드, backend_service_capacity 선택 CTest 각 1/1 통과. 로컬 검사에 버퍼 음수·초과·0·경계·실패 위치 보존을 추가했다. 전체 CTest·제품 송수신·커밋은 미수행이다. PM은 RecvBuffer 구현·상태 항목과 설명만 대조했고 코드 수정·빌드·실행·추가 리뷰·QA는 하지 않았다.

- 백엔드 세션의 2026-11-04 RemoveSession 상태 반환 후속 보고: Debug·Release 관련 4대상 빌드·선택 CTest 각 3/3 통과, 로컬 검사에서 반환값을 확인했다. 기존 Listener/Session 경고는 유지한다. 전체 CTest·제품 Listener 전체 흐름·커밋은 미수행이다. PM은 반환 분기·상태 항목·선언을 대조했고 코드 수정·빌드·실행·QA는 하지 않았다. 이전 nullptr·미등록 무시 계약은 이 변경으로 대체한다.

- 백엔드 세션의 2026-11-04 세션 ID·등록 변경 보고: Debug·Release Core·서버·클라이언트·로컬 검사 대상 빌드와 선택 CTest 각 3/3 통과. 로컬에서 8스레드×64개 생성 ID 중복 없음, ID 조회·정원·중복·삭제 후 재등록·동시 등록/삭제를 확인했다. 테스트는 Git 제외이며 제품 Listener 전체·전체 CTest·F5·커밋은 미수행이다. 기존 Listener 주소 버퍼·재귀 재시도·종료 보류 사항은 미수정이다. PM은 ID 발급·공개 조회·잠금 내부 map 처리와 README를 대조했고 코드 수정·빌드·실행·QA는 하지 않았다.

- 백엔드 세션의 2026-11-01 최신 검토 보고: Core·서버·로컬 검사 Debug·Release 빌드 및 선택 CTest 각 2/2(초기화/정리·별도 루프백 Accept 컨텍스트 검사와 서버 시작) 통과. TestClient/Main.cpp:18은 GetWinSockErrorLOG_ERROR 미정의로 Debug C3861 실패했다. SocketUtils의 AcceptEx 컨텍스트 상속·독점 옵션 기본값 주석 및 README 과거 API 명칭 수정도 승인 안내 대상으로 남겼다. 커밋은 보류이며 기존 전체 변경·보류 중인 Listener 문제가 검토를 통과한 것으로 해석하지 않는다. PM은 해당 호출부만 대조했고 코드 수정·빌드·실행·추가 리뷰·QA·커밋은 하지 않았다.

- 백엔드 세션의 2026-11-01 초기화 통합 보고: Debug·Release 관련 4대상 빌드·선택 CTest 각 3/3 통과. 자동 함수 포인터 초기화·중첩 런타임 참조 수 균형·최종 소멸 후 WSANOTINITIALISED·별도 루프백 AcceptEx 검사를 확인했다. 런타임 확장 함수 실패 강제 주입·전체 CTest·제품 Listener 전체 종료·F5·커밋은 미수행이다. PM은 런타임 API·정리 분기·SocketUtils 접근 제한·두 진입점만 대조하고 코드 수정·빌드·실행·QA는 하지 않았다. 아래 private Init 전의 API·제품 호출부 부재 기록은 당시 상태다.

- 백엔드 세션의 2026-11-01 Accept 컨텍스트 갱신 보고: Debug·Release 관련 4개 대상 빌드와 선택 CTest 각 3/3 통과. 제품 Listener 대신 별도의 올바른 버퍼/OVERLAPPED를 사용한 루프백 AcceptEx→컨텍스트 갱신→getpeername 주소 일치를 확인했다. 제한 환경의 connect 실패 후 승인된 환경에서 동일 검사를 통과했다고 보고했다. 제품 주소 버퍼·종료·완료 회수·재귀 재시도는 미수정·미검증이며 전체 CTest·F5·커밋은 미수행이다. PM은 API·호출 위치·README만 대조했고 코드 수정·빌드·실행·QA는 하지 않았다. 이전 리뷰의 컨텍스트 갱신 누락은 이 변경으로 대체한다.

- 백엔드 세션의 2026-10-31 SocketUtils 초기화 후속 구현 보고: Debug·Release Core·로컬 검사·서버·클라이언트 대상 빌드 및 선택 CTest 각 3/3 통과. Winsock 초기화 전 실패·정상/반복 초기화·세 함수 포인터·잘못된 GUID 조회 실패를 로컬에서 확인했다. 실제 AcceptEx·Close 실패 강제 주입·전체 CTest는 미수행이다. PM은 API·상태 항목·초기화 구현만 대조했으며 코드 변경·빌드·실행·QA·커밋은 하지 않았다. 이전 assert 내부 초기화·owner 누락 지적은 후속 변경과 구분하며 전체 리스너 완료를 의미하지 않는다.

- 백엔드 세션의 2026-10-31 Listener 부분 수정 보고: Debug·Release Core·로컬 검사·서버·테스트 클라이언트 대상 빌드와 대상 CTest 각 3/3 통과. 실패/취소/종료 중 성공 완료와 빈 Listener 반복 Close를 직접 호출해 확인했다. 실제 AcceptEx·Close 실패 주입·종료 경쟁은 검증하지 않았고 오래된 ServiceTests 포함 전체 빌드·전체 CTest 통과가 아니다. PM은 현재 Listener 코드·소멸 경로·README만 대조했으며 추가 리뷰·빌드·실행·QA·커밋은 하지 않았다. 아래 정적 리뷰의 실패 완료·Close 결과 지적은 이 부분 수정으로 변경됐으며 나머지 지적은 유지한다.

- 백엔드 세션의 2026-10-31 최신 Service/Listener 엄격 리뷰 보고: 코드 수정·빌드·실행 없이 정적 확인과 MS AcceptEx/closesocket 문서 대조만 수행했다. 보고된 미해결 사항은 AcceptEx 인자에서 이벤트를 출력 버퍼로 전달하고 OVERLAPPED는 nullptr인 점, 확장 함수 초기화의 assert 내부 실행 및 제품 호출부 부재, Accept 재요청 owner 설정 누락, 지속 실패 시 즉시 재귀 재시도, 완료 error 무시, _isClosing 미사용과 닫기/요청 소켓 경쟁, 완료 회수 전 서비스/IOCP 수명 종료 가능성, new AcceptEvent 해제 부재, SO_UPDATE_ACCEPT_CONTEXT와 AddSession 결과 처리 누락, Close의 닫기 실패 은폐다. 사용자 보장인 메인 스레드·인스턴스당 Start 한 번 호출을 전제로 중복/동시 Start는 결함으로 보고하지 않았다. PM은 현재 파일이 빈 틀 단계를 벗어난 사실만 대조했고 재리뷰·수정·빌드·실행·QA는 하지 않았다. 구현 조치·동작 검증 완료 보고는 아직 없다.

- 백엔드 세션의 2026-10-31 Info 로그 후속 변경 보고: Debug·Release 전체 빌드와 대상 CTest 각 3/3 통과, 각 구성 직접 실행에서 Info 추가 6건·삭제 5건 확인. 실제 변경만 기록·잠금 밖 출력은 유지한다. 오래된 backend_service는 제외되어 전체 CTest 통과는 아니다. PM은 Service.cpp와 현재 설명을 대조했고 빌드·실행은 재수행하지 않았다. F5·제품 접속/송수신·커밋은 미수행이다. 아래 Debug 전용·Release 0건 결과는 변경 전 이력이다.

- 백엔드 세션의 2026-10-31 조회 API 제거·내부 Debug 로그 변경 보고: Debug·Release 전체 빌드와 대상 CTest 각 3/3(정원 동시성·서버 시작·테스트 클라이언트 시작) 통과. 별도 실행에서 Debug 추가 로그 6건·삭제 로그 5건, Release 0건을 확인했다. 오래된 backend_service는 제외하여 전체 CTest 통과는 아니다. 사용자 SessionFactory·ServiceType 변경은 보존했다. PM은 공개 API·로그 위치·README를 대조했고 추가 빌드·실행·리뷰·QA·커밋은 하지 않았다. F5·제품 접속/송수신은 미수행이다.

- 백엔드 세션의 2026-10-31 세션 정원·assert 규칙 적용 보고: Debug·Release 전체 빌드와 대상 CTest backend_service_capacity·backend_server_startup·backend_test_client_startup 각 구성 3/3 통과, Release NDEBUG 정의 확인. 기존 backend_service는 이전 무효 소켓 기대가 남아 수정·실행 대상에서 제외했으며 전체 검사 통과로 해석하지 않는다. 강제 assert 실패 실행·F5·제품 접속/송수신·별도 리뷰·QA·커밋은 미수행이다. 정원 테스트는 로컬 Git 제외다. PM은 공개 API·잠금/조건 구현·README를 대조했으며 코드 수정·빌드·실행·별도 검토는 하지 않았다. 아래 2026-10-30 동기화·정원 미구현 기록은 당시 상태다.

- 최신 백엔드 리뷰 보고: Debug 전체 빌드 성공, CTest 2/3 통과·backend_service 실패. ServiceTests.cpp:57의 기본 Session 무효 소켓 기대가 현재 생성자 소켓 생성과 불일치한다. PM은 해당 테스트 기대와 생성자 호출을 대조했고 제품 결함으로 확정하지 않았다. 사용자 사전 승인 없이 코드·테스트를 수정하지 않았다. PCH 없는 Session.h MSVC C++14 컴파일 프로브는 통과했으나 엄격한 C++11 검증은 아니다. 다중 워커의 세션 집합 동기화 부재·최대 수 제한/입력 검증 부재는 남은 리뷰 사항이고 연결·수신·리스너·Dispatch·종료 배출은 미완료다. 이번 PM은 추가 리뷰·빌드·실행을 수행하지 않았다.

- 백엔드 세션의 2026-10-30 Session 실패 로그 추가 보고: Session.cpp만 변경해 Debug Core 빌드·대상 diff 공백 검사 통과. 빈 Dispatch의 C4100 경고는 유지한다. 실패 주입·실행·새 테스트·Release·커밋은 미수행이다. PM은 생성자·소멸자의 현재 호출과 로그만 대조하고 코드 수정·빌드·실행은 하지 않았다. 아래 Service 테스트의 무효 기본 소켓 관련 결과는 변경 전 상태다.

- 백엔드 세션의 2026-10-30 CreateSession 로그 책임 변경 보고: 내부 로그 제거 후 Debug Core 빌드·대상 diff 공백 검사 통과. 상태 반환·실패 출력 보존과 IocpCore 생성/소멸 실패 로그는 유지했다. README·로컬 테스트 기대를 수정했으나 이번 변경의 테스트 실행·Release·커밋은 미수행이다. PM은 Service.cpp·README를 대조했으며 빌드·실행은 하지 않았다. 아래 내부 로그·파일 로그 검증은 변경 전 이력이다.

- 백엔드 세션의 2026-10-30 Service/Session TODO 완료·리뷰 보고: manifest ON Debug·Release 전체 빌드·CTest 각 3/3 통과. 현재 Tests에는 ServiceTests.cpp만 있어 이전 로거·네트워크·IOCP 검사는 이번에 실행하지 않았다. 새 검사는 팩토리 누락·널 반환·무효 소켓·다른 포트 등록 실패·검사용 파생 세션의 유효 소켓 등록·출력 보존·약한 서비스 참조·파일 로그를 확인했다. PCH 없는 공개 헤더 컴파일·BOM/CRLF·공백 검사·Tests Git 제외도 확인했다고 보고했다. 빈 Session::Dispatch의 C4100 경고 3건은 남아 있다. PM은 Service 공개 API·구현·Session 참조·CMake·README를 대조했으며 추가 코드 리뷰·빌드·실행·QA·커밋은 하지 않았다.

- 백엔드 세션의 2026-10-29 StatusCode 번호 대역 폐지 완료 보고: Debug 전체 빌드와 diff 공백 검사 통과. 이번 선언 변경의 테스트 실행·Release 재빌드는 미수행이다. PM은 헤더·README를 대조했으며 빌드·실행·커밋은 하지 않았다.

- 백엔드 세션의 2026-10-29 IOCP 검토 조치 완료 보고: manifest ON 최종 구성·Debug/Release 전체 빌드·CTest 각 5/5 통과. 실제 루프백 정상 수신·취소 995 콜백 전달, 중복 등록 거부, owner 누락/재설정·완료 후 소멸 검사를 포함한다. PCH 없는 검사 컴파일·BOM/CRLF·diff 공백 검사·테스트 Git 제외도 확인했다고 보고했다. WSASocket A 별칭의 C4996은 W 명시로 수정하고 사용자 BYTE 별칭은 보존했다. PM은 공개 API·콜백 연결·README를 대조했고 빌드·실행·별도 리뷰·QA는 재수행하지 않았다. 엄격 C++11·별도 C++14 재컴파일·F5·제품 흐름·OS 실패 강제 주입·커밋은 미수행이다. 아래 2026-10-26 Wait/Post 관련 검증 기록은 당시 API의 이력이다.

- 백엔드 세션의 2026-10-26 IocpCore 완료 보고: CMake 명시 재구성 후 Debug·Release 빌드와 CTest 각 5/5 통과. 실제 루프백 WSARecv 완료·CancelIoEx 취소(native 995)와 실패 완료 보존·포인터 크기 키·수동 알림·다른 스레드 깨우기/합류·타임아웃 초기화·다른 포트 중복 등록 실패·포트 종료 후 소켓 유지를 검증했다. 로컬 Tests/IocpCoreTests.cpp는 Git 제외·소스 존재 시 조건부 등록이다. 새 검사 파일 추가 후 재구성 전에는 이전 4개만 실행돼 최종 등록 수를 확인했다. 별도 ignored 복사본의 MSVC C++14 Debug 전체 빌드·IOCP 검사 1/1도 통과했다고 보고했다. 엄격한 C++11 모드·생성/닫기 OS 실패 강제 주입·F5·제품 연결 흐름·Protobuf·DB·별도 리뷰·QA는 미수행이다. PM은 헤더·상태 코드·CMake·README만 대조했으며 빌드·실행·커밋은 하지 않았다.

- 백엔드 세션의 2026-10-26 OUT·주소 재사용 옵션 완료 보고: Debug·Release 빌드와 CTest 각 4/4 통과. 실제 옵션 on/off 조회·설정 후 바인딩·독점 충돌 실패·무효 소켓 검사를 로컬 NetworkTests에 추가했다. 수정 소스 5개 BOM·CRLF, out 접두사 잔존 없음·공백 검사도 확인했다고 보고했다. PM은 공개 헤더·구현 연결·README를 대조했으며 빌드·실행은 재수행하지 않았다. F5·별도 C++14 재빌드·별도 리뷰·QA·커밋은 미수행이다.

- 사용자 제공 [강의 IOCP 서버](https://github.com/soonsoo3595/Iocp_Server_MatchMaking)의 구조·세션·패킷·로그 경로를 읽고 [참고 정리](../architecture/iocp-course-reference.md)를 작성했다. 코드는 가져오지 않았으며 정식 리뷰·QA·실행 검증은 수행하지 않았다.
- 읽은 자료: 프로젝트 개요, 사용자가 전달한 이전 프로젝트의 team.md·repository.md·coding-standards.md.
- 수행: CMake 구성·vcpkg 빈 manifest 설치, MSVC Debug·Release 빌드, 각 구성의 CTest 시작 검사 2/2 통과, 직접 실행의 한국어 출력, 소스 BOM·Git 인코딩 속성 확인.
- 확인한 도구: Visual Studio 18 Community, MSVC 19.51.36260.0(툴셋 폴더 14.51.36231), Windows SDK 10.0.26100.0, CMake 4.3.1-msvc1, vcpkg 2026-07-27.
- 백엔드 세션의 2026-10-22 보고: 위 임시 manifest 설치 비활성 조건에서 PCH 적용 Debug·Release 빌드 및 각 CTest 시작 검사 2/2 통과, 총 6개 PCH 산출물 생성 확인. 정상 manifest 설치를 포함한 전체 구성 성공과는 구분한다.
- 콘솔 출력 수정의 백엔드 보고: 같은 임시 manifest 설치 비활성 조건에서 Debug·Release 빌드 및 각 CTest 시작 검사 2/2 통과. PTY에서 CP949를 지정한 후 두 Debug 프로그램의 한국어 출력·정상 종료 확인. 검증 후 캐시는 ON으로 복원했고 프리셋은 유지했다. Visual Studio F5 화면은 미확인이다.
- 2026-10-23 PM 수행: UTF-8 BOM 전환 전후 소스 텍스트 동일성, Git 속성에서 인코딩 재변환 제거, 생성 프로젝트의 `/utf-8` 옵션을 확인했다. manifest 설치 ON으로 CMake 구성에 성공했고 PCH를 포함해 Debug·Release를 각각 새로 빌드한 뒤 각 CTest 시작 검사 2/2 통과를 확인했다. 사용자 실행 로직은 변경하지 않았고 Visual Studio F5 화면은 확인하지 않았다.
- 백엔드 세션의 2026-10-24 보고: 콘솔 초기화 추가 후 Debug·Release 빌드와 각 CTest 시작 검사 2/2 통과. PTY에서 두 Debug 프로그램의 한국어 출력·정상 종료 및 소스 UTF-8 BOM·CRLF를 확인했다. Visual Studio F5 화면은 직접 확인하지 않았다. PM의 별도 빌드·실행·코드 리뷰·QA는 수행하지 않았다.
- 미수행: 제품 진입점 간 네트워크 연결·IOCP·Protobuf·DB·UE 검증, GitHub Actions 실행, 별도 코드 리뷰·QA.
- 백엔드 세션의 2026-10-24 네트워크 기본 유틸리티 완료 보고: Debug·Release 빌드·CTest 각 4/4 통과. 주소·인수 오류/보존·실제 소켓 옵션·핸들 상속 금지·생성 전후 조건·임시 포트 루프백 Bind/주소 조회·독점 중복 Bind 실패·Listen·테스트 내 실제 connect/accept·반복 종료를 확인했다. 제한 환경의 Release connect 오류 10013을 확인한 뒤 로컬 네트워크 허용 환경에서 두 구성을 통과했다. 네트워크 테스트는 로컬 Git 제외 대상이다. 소스 7개의 BOM·CRLF와 diff 공백 검사도 확인했다고 보고했다. PM은 공개 헤더·오류 정의·조건부 검사 등록·README를 대조했고 빌드·실행은 재수행하지 않았다. F5·제품 IOCP·Protobuf·DB·별도 리뷰·QA는 미수행이며 커밋하지 않았다.
- 백엔드 세션의 2026-10-24 기본 타입 정의 완료 보고: manifest ON Debug·Release 빌드와 기존 CTest 각 3/3 통과, 수정 헤더 3개의 UTF-8 BOM·CRLF 확인. 새 테스트·F5·별도 리뷰·QA는 미수행이다. PM은 타입 헤더·ErrorCode·PCH·CMake·README를 대조하고 빌드·실행은 재수행하지 않았다. 커밋하지 않았다.
- 백엔드 세션의 2026-10-24 테스트 로컬 전용 처리 보고: 두 테스트 소스의 Git 제외·미추적 확인, manifest ON Debug 빌드와 CTest 3/3 통과. Tests를 제외해 ignored out에 복사한 별도 소스 구성에서는 vcpkg 없이 Debug 빌드·시작 검사 2/2 통과. 이 후속 변경의 Release·F5·별도 리뷰·QA는 미수행이다. PM은 제외 경로·조건부 타깃·README만 대조하고 빌드·실행은 재수행하지 않았다.
- 백엔드 세션의 2026-10-24 로거 단순화 완료 보고: Debug·Release 빌드와 각 CTest 3/3 통과, 실제 콘솔 한글 출력·코드 페이지 불변, 소스 8개의 UTF-8 BOM·CRLF 확인. F5·별도 리뷰·QA는 미수행이다. PM은 현재 헤더·README의 반환 계약을 대조했으며 빌드·실행은 재수행하지 않았다. 이전 ErrorCode·공개 진단 검증 기록은 단순화 전 이력이다.
- 백엔드 세션의 2026-10-24 ErrorCode 적용 완료 보고: Debug·Release 빌드와 각 CTest 3/3 통과. 파일 byte-range 잠금으로 파일 단독·양쪽 출력 실패 및 원본 오류 보존을 확인했다. 두 구성×두 프로그램×디렉터리 생성/파일 열기 실패의 실행 8건에서 코드 5/6·원본 오류·종료 코드 1을 확인했다. 실제 콘솔 한글·코드 페이지 불변, UTF-8 BOM·CRLF 및 try/catch/직접 throw 없음도 확인했다고 보고했다. PM은 헤더 API·README 대조만 수행했고 빌드·실행은 재수행하지 않았다. F5·별도 리뷰·QA는 미수행이다.
- 백엔드 세션의 2026-10-24 try-catch 제거 완료 보고: Debug·Release 빌드와 각 CTest 3/3 통과, 잘못된 옵션·파일·디렉터리 실패 반환과 설정 보존 확인. logs 경로를 일반 파일로 막은 두 구성×두 프로그램의 실행 4건에서 초기화 실패 로그·종료 코드 1을 확인했다. PM은 두 Main.cpp 및 직접 작성한 Core·Server·TestClient·Tests 소스에서 try/catch/throw 잔존 0건을 확인하고 README와 대조했다. 빌드·실행은 재수행하지 않았다. F5·별도 리뷰·QA는 미수행이다.
- 백엔드 세션의 2026-10-24 CoreGlobal 소유 구조 변경 완료 보고: Debug·Release 빌드와 각 CTest 3/3 통과, UTF-8 BOM·CRLF 확인. 새 테스트 없이 기존 전역 공유·로거·시작 검사를 실행했다. PM은 소유 클래스·접근 포인터·README 반영 상태만 대조했으며 빌드·실행을 재수행하지 않았다. F5·별도 리뷰·QA는 미수행이다.
- 백엔드 세션의 2026-10-24 namespace 제거 완료 보고: Debug·Release 빌드와 각 CTest 3/3 통과, 직접 작성한 11개 소스·헤더의 UTF-8 BOM·CRLF 및 namespace·jh:: 잔존 없음 확인. 기존 공유 변경은 보존했고 커밋하지 않았다. PM은 대상 폴더의 namespace·jh:: 검색과 전역 객체·PCH 반영 상태만 대조했으며 빌드·실행·별도 리뷰·QA는 수행하지 않았다.
- 백엔드 세션의 2026-10-24 공통 로거 완료 보고: manifest 설치 ON으로 정상 CMake 구성 후 Debug·Release 빌드와 각 CTest 3/3 통과. 레벨 필터·한글 경로·UTF-8·append·4스레드 400건·stdout/stderr·출력 실패·초기화 실패를 검사했다. 실제 콘솔 핸들의 `--console` 실행에서 6레벨 한글 출력과 코드 페이지 불변을 확인했다고 보고했다. F5 화면·네트워크·별도 리뷰·QA는 미수행이다. PM은 README·CMake·진입점·제외 규칙의 반영 상태만 대조했으며 빌드·실행을 재수행하지 않았다.
- 백엔드 세션의 같은 날 전역 로거 변경 완료 보고: Debug·Release 빌드 및 각 CTest 3/3 통과. 다른 번역단위의 전역 공유, 포맷·함수명·8192문자 기록, Release 상세 매크로 인자 미평가·Info 유지, 재초기화 실패 복구·출력 교체와 기존 테스트를 확인했다. 실제 콘솔의 전역 Write·매크로·서버 한글 출력과 코드 페이지 불변도 확인했다고 보고했다. F5·네트워크·별도 리뷰·QA는 미수행이며 PM은 문서·전역 객체 선언의 반영 상태만 대조하고 빌드·실행을 재수행하지 않았다.

- 백엔드 세션의 2026-10-24 오류 코드 명명·번호 구간 변경 보고: Debug·Release 빌드와 각 CTest 3/3 통과, 이전 열거 이름 잔존 없음 및 수정 소스 6개의 UTF-8 BOM·CRLF 확인. PM은 오류 코드 선언·README를 대조했으며 빌드·실행은 재수행하지 않았다. 새 테스트·F5·별도 리뷰·QA는 미수행이다.

- 백엔드 세션의 2026-10-24 결과 무시 경고 정책 변경: 함수별 속성을 제거하고 enum class [[nodiscard]] ErrorCode : int32에 한 번 적용했다. 결과 확인 요구는 유지한다. Debug·Release 빌드·CTest 각 4/4 통과 및 임시 컴파일 프로브에서 결과 무시 C4834·결과 비교 정상 컴파일을 확인했다고 보고했다. PM은 타입 선언·공개 헤더·README를 대조하고 빌드·실행은 재수행하지 않았다. WinsockRuntime 소유권은 유지하고 AcceptEx·ConnectEx·DisconnectEx는 IOCP 단계로 남겼다. 새 영구 테스트·F5·별도 리뷰·QA·커밋은 미수행이다.

- 백엔드 세션의 2026-10-24 C++11 범위 전환 완료 보고: 원본 C++17 설정 Debug·Release 빌드와 CTest 각 4/4 통과, 실제 콘솔 한글·코드 페이지 불변, 수정 소스 8개의 BOM·CRLF·공백 검사와 C++17 기능 및 try/catch/직접 throw 잔존 검색을 확인했다. MSVC의 최저 지원 C++14 모드로 별도 복사본 Debug 빌드·CTest 4/4도 통과했다. 엄격한 C++11 모드 컴파일은 미수행이다. 사용자 PCH·using namespace std 변경은 보존하고 SDK byte 충돌은 Shell 헤더를 해당 using 전에 포함해 해결했다고 보고했다. PM은 공개 API·CMake·README를 대조하고 빌드·실행은 재수행하지 않았다. F5·별도 리뷰·QA·커밋은 미수행이다.

- 백엔드 세션의 2026-10-25 StatusCode 전환 완료 보고: Debug·Release 빌드·CTest 각 4/4 통과. NetAddress.h의 winsock2 직접 include를 보완해 PCH 없는 네트워크 검사 빌드를 해결했다. 이전 API 명칭 잔존 없음·소스 BOM/CRLF·diff 공백 검사·Tests Git 제외 확인. PM은 새 타입 선언과 이전 API 이름 검색만 대조했으며 빌드·실행은 재수행하지 않았다. 이번 변경의 별도 C++14 재검증·F5·IOCP·별도 리뷰·QA·커밋은 미수행이다.
