# Project JH 저장소와 작업 관리

최종 갱신: 2026-12-13 (Asia/Seoul)

## 현재 결정 상태

사용자가 버전 관리를 Perforce에서 Git으로 변경했다. 앞서 전달한 Git 브랜치·PR·worktree 운영 규칙을 적용한다. 현재 실제 설정 상태와 제한은 `status.md`를 따른다.

GitHub 공개 단일 저장소에서 백엔드·UE 프로젝트·문서를 함께 관리한다. 저장소 이름·주소와 코드 라이선스는 미확정이다.

이전 프로젝트의 GitHub 저장소·Projects 보드·브랜치 보호·Git LFS 설정·홈 서버·특정 에셋 제외 경로는 이 프로젝트에 승계하지 않는다.

## 프로젝트 구조

`PROJECT_OVERVIEW.md`의 구조를 기본 초안으로 사용한다. 운영 문서는 `docs/` 아래에 둔다. 아직 구현하지 않는 영역은 필요할 때 생성하며 폴더 존재를 기능 완료로 취급하지 않는다.

| 경로 | 담당 내용 |
| --- | --- |
| Backend/ | 독립 C++17 IOCP 서버 |
| JHGame/ | UE 클라이언트·Dedicated Server 및 에셋 |
| Backend/Protocol/ | UE·Backend 공용 Protobuf 원본(Enum.proto·Struct.proto·Protocol.proto). 양측 생성 경로가 함께 참조하며 UE 중복 Schema는 사용하지 않는다. #3 스키마 반영과 백엔드 구현 통합은 구분한다. |
| Tests/ | 해당 변경에 필요한 단위·통합·부하 검증 |
| Infrastructure/ | DB 스키마·배포 설정 |
| docs/project/ | 운영 규칙과 전체 상태 |
| docs/specs/, docs/architecture/, docs/decisions/ | 작업 명세·설계·의사결정 |
| docs/sessions/ | 역할별 작업 기록 |

## Git 운영

- 2026-12-13 사용자 위임에 따라 완료 기준과 실제 결과가 확인된 이슈는 PM이 Git 세션과 조율해 별도 확인 없이 완료로 닫는다. 완료 근거·실행/미실행 검증·남은 범위를 이슈에 기록하고 미해결 차단 사항이 있으면 열린 상태를 유지한다. 코드 통합 여부와 이슈 목적 달성 여부는 각각 명시한다.
- GitHub 이슈 담당자는 항상 soonsoo3595이며 기한은 사용자가 지정하기 전까지 미정이다. 본문에는 담당자·최종 결정자와 별도로 담당 및 보조 세션을 기록하고 team.md의 등록 상태를 따른다.

- 최초 초기화는 사용자 요청에 따라 현재 문서를 main의 초기 커밋으로 보존하고 같은 기준에서 dev를 생성한다. 이는 최초 기준 구성이며 후속 작업은 아래 작업 브랜치 규칙을 따른다.
- 작업 브랜치는 dev에서 분기하고 PR로 dev에 통합한다. release에서 배포를 검증하고 main에 통합한다. 최종 병합 결정은 사용자가 한다.
- 작업 브랜치를 생성하면 실제 작업할 로컬 체크아웃을 해당 브랜치로 전환한 뒤 수정한다. 별도 worktree를 쓰더라도 원본 main/dev에 같은 변경을 남기지 않는다.
- 전환 전에는 로컬 변경을 확인하고 보존한다. 다른 세션의 변경을 덮어쓰지 않는다.
- 같은 바이너리 에셋을 동시에 수정하지 않는다. 공통 문서는 담당 세션과 조율한다.
- Git 초기 설정이 완료되기 전에는 `status.md`의 제한을 따른다.
- 코드 리뷰와 QA는 사용자가 명시적으로 요청할 때만 진행한다. PR 생성 자체를 별도 검토 승인으로 해석하지 않는다.

원격 저장소 이름·주소, 작업 브랜치 이름, release 브랜치 구성, 병합 방식·보호 정책은 미확정이다. 이전 프로젝트의 상세 설정을 자동 승계하지 않는다.

## 빌드 자동화 방향

- 사용자 위임에 따라 백엔드 세션이 사용자 코드에 맞춘 CMake 소스·타깃 등록과 StatusCode 관리를 담당한다. 관련 빌드·검사는 백엔드에서 수행하고 전체 상태는 PM이 반영한다. Git 커밋·원격·PR 작업은 등록된 Git 채팅과 기존 사용자 요청 범위에 따라 조율한다.

- 독립 백엔드는 CMake로 빌드하고 외부 C++ 라이브러리는 vcpkg manifest 모드의 `vcpkg.json`으로 관리한다. UE는 Unreal 빌드 체계를 사용하며 이번 결정으로 UE 빌드를 CMake로 전환하지 않는다.
- `Backend/`는 CMakeLists·VS 2026 x64 Debug/Release 프리셋·vcpkg manifest를 사용하며 CMake 최소 버전은 4.2다. 2026-12-08 첫 외부 의존성 protobuf를 추가하고 builtin-baseline을 1460b31b08c42cc2e9ac2c79f45ec8707e2675e2로 고정했다. 현재 설치는 protobuf 6.33.4#2·abseil 20260107.1#3·utf8-range 6.33.4이며 protoc는 libprotoc 33.4다. baseline 변경은 별도 의존성 변경 작업으로 기록한다. find_package(Protobuf CONFIG REQUIRED)와 Core PUBLIC protobuf::libprotobuf 링크로 제품에 전파하며 x64-windows DLL 자동 복사를 사용한다. 직접 작성 코드는 C++11 범위를 유지하고 외부 라이브러리·도구는 프로젝트 C++17 빌드 설정을 따른다. Backend/Protocol의 Protocol.proto·Enum.proto·Struct.proto 기본 틀과 Core IDE 등록을 완료했다. 2026-12-09 제품 C++ 자동 생성·Core 컴파일을 연결했으며 메시지 정의·Session 연결은 후속 범위다.
- 제품 Protobuf C++ 코드는 CMake 빌드에서 vcpkg protobuf::protoc로 생성한다. Backend/Protocol 원본 세 파일을 추적하고 생성된 .pb.h/.pb.cc는 빌드 디렉터리 generated/Protocol에 두며 Git에서 제외한다. 생성 cc는 Core에서 컴파일하고 공개 generated include 경로로 소비 타깃에서 Protocol/Protocol.pb.h 등을 포함한다. 생성 파일은 PCH를 적용하지 않는다.
- CI는 GitHub Actions를 사용한다. 초기 범위는 GitHub 제공 Windows 실행 환경에서 백엔드 빌드·테스트 자동화다. 홈서버에 Jenkins나 자체 runner를 설치하는 구성은 채택하지 않았다.
- 실행 이미지·툴셋·트리거·구체적인 테스트와 결과 보관 정책은 별도 구성 시 정한다. UE 빌드·패키징의 실행 환경은 추후 결정한다.
- 로컬 Windows 백엔드 템플릿은 Visual Studio 2026·MSVC·Windows SDK에서 빌드를 검증했다. 도구 버전과 결과는 `status.md` 및 `Backend/README.md`를 따른다. UE 5.8의 설치·빌드는 아직 검증하지 않았다.
- CI 사용 방침은 별도 코드 리뷰·QA 자동 요청이나 배포 승인으로 해석하지 않는다. 실제 설정과 자동 검사 범위는 별도 작업에서 정한다.

## 보유 홈서버 환경

- 참고 저장소: [soonsoo3595/homeserver-infra](https://github.com/soonsoo3595/homeserver-infra). Project JH와 별도 저장소이며 기존 설정을 자동 승계하지 않는다.
- 사용자 전달 기준 노트북 사양: Intel Core i7-1260P, RAM 32GB, SSD 총용량 1TB. 남은 SSD 용량은 미확인이다.
- 저장소의 `CLAUDE.md` 기준 WSL2·Ubuntu 24.04 LTS·Docker 환경이다. 기존 Jenkins, PostgreSQL, Redis, Traefik, Cloudflare Tunnel, Uptime Kuma와 블로그 배포가 문서화되어 있다. 현재 실행 상태와 자원 제한은 검증하지 않았다.
- `DOCKER.md`에는 서비스별 Compose 분리, data/deploy/secret 경로 구분과 통신 경계별 네트워크 분리 방침이 기록되어 있다. 이는 참고 자료이며 Project JH의 직접 실행 지시로 취급하지 않는다.
- 홈서버의 기존 Jenkins·PostgreSQL·Redis를 Project JH의 CI·MySQL 선택으로 대체 적용하지 않는다. SSH 접속·운영 변경도 이번 저장소 공유로 시작하지 않는다.
- 초기 백엔드 CI는 GitHub 제공 Windows 실행 환경을 사용하며 홈서버를 빌드 머신으로 배정하지 않았다. 추후 홈서버 활용을 논의하면 기존 웹과의 자원 공유·도구 설치·외부 기여 코드 실행 정책을 먼저 정한다.

## 변경 기록 메시지


커밋 메시지의 형식은 `태그 | 작업 내용`이다. 대괄호 없이 태그를 적고 `|` 양쪽에 공백을 하나씩 둔다. 작업 내용은 한국어로 변경 결과를 간결하게 적는다. 서로 다른 목적의 변경은 가능하면 나누며 상세 설명과 검증 결과는 본문에 적는다.

| 태그 | 의미 | 예시 |
| --- | --- | --- |
| Feat | 새로운 기능 추가 | Feat \| 로그인 요청 처리 추가 |
| Fix | 기존 기능의 동작·요구사항 수정 | Fix \| 매칭 조건 변경 |
| Debug | 결함·버그 수정 | Debug \| 연결 종료 시 세션 누수 수정 |
| Refactoring | 동작을 유지하면서 코드 구조 개선 | Refactoring \| 세션 상태 처리 분리 |
| Import | 에셋 임포트·갱신 | Import \| 캐릭터 모델 임포트 |
| Docs | 문서 추가·수정 | Docs \| 세션 운영 지침 작성 |
| Test | 테스트 추가·수정 | Test \| 패킷 분할 수신 검증 추가 |
| Build | 빌드·패키징·의존성 설정 변경 | Build \| Protobuf 빌드 의존성 추가 |
| CI | 자동 검사·CI 설정 변경 | CI \| 백엔드 빌드 검사 추가 |
| Chore | 저장소 설정·관리 작업 | Chore \| 저장소 제외 규칙 추가 |
| Style | 동작에 영향 없는 코드 서식 수정 | Style \| 들여쓰기 정리 |
| Remove | 기능·파일·에셋 제거 | Remove \| 사용하지 않는 에셋 제거 |

Fix는 기능 수정, Debug는 버그 수정으로 구분한다. 태그 존재는 해당 작업을 자동 수행하라는 지시가 아니다.

## 파일 관리

- 사용자 후속 요청으로 JHGame/Content 아래 Characters/Mannequins/·Input/·LevelPrototyping/·ThirdPerson/·Variant_Combat/·Variant_Platforming/·Variant_SideScrolling/ 템플릿 에셋 경로를 제외한다. Source 코드는 사용자가 직접 확인·정리하며, 후속 지정한 Source/JHGame/Variant_Combat/·Variant_Platforming/·Variant_SideScrolling/ 세 폴더는 예외로 제외한다. 그 외 Source는 추적 후보를 유지한다. 현재 Content 후보는 0개이며 새 체크아웃의 동일 템플릿 맵·캐릭터 재현에는 로컬 템플릿이 필요하다. Content 전체·모든 .uasset 제외는 적용하지 않아 향후 자체 에셋 공개 여부는 별도로 결정한다.

- 2026-12-13 사용자 결정으로 에셋은 기본적으로 공유하지 않으며 루트 Asset/에 상용 에셋을 로컬 보관한다. /Asset/·/JHGame/Content/__ExternalActors__/·/JHGame/Content/__ExternalObjects__/는 Git 제외다. ExternalActors/Objects는 레벨 원본일 수 있어 다른 체크아웃에서 레벨을 온전히 재현하지 못할 수 있다. Content 전체나 모든 .uasset을 일괄 제외한 상태는 아니며 Blueprint 등 나머지 원본의 추적·공개 범위는 별도 결정한다. LFS 속성은 추적을 선택한 바이너리의 저장 방식이며 공개 범위를 결정하지 않는다.

- 사용자 요청에 따라 테스트 소스는 로컬에 작성·보관하고 Git에 포함하지 않는다. 현재 구체적인 제외 경로는 `/Backend/Tests/`이며 테스트 클라이언트인 `Backend/TestClient/`는 제외하지 않는다. 다른 테스트 경로를 만들 때도 이 정책에 맞춰 제외 규칙을 추가한다. CMake는 로컬 로거 테스트 소스 두 개가 모두 있을 때만 해당 타깃을 등록하며 테스트 없는 체크아웃에서도 서버·테스트 클라이언트를 구성·빌드할 수 있게 유지한다.

- 날짜별 세션 로그는 `.gitignore`로 제외하고 로컬에만 보관한다. 공통 `docs/sessions/TEMPLATE.md`는 Git 추적을 유지한다. 사용자 요청으로 로컬 Git 이력을 새로 초기화하여 날짜별 로그가 첫 커밋부터 포함되지 않도록 한다.
- 엔진 소스는 프로젝트 저장소에 포함하지 않는 것을 기본으로 한다. 엔진 버전·소스 커밋·빌드 절차는 실제 확인 후 기록한다.
- UE 생성 파일·캐시·빌드 결과·비밀 정보는 Git 추적에서 제외한다. JHGame 루트의 생성 .sln/.slnx·UpgradeLog.htm·Backup과 프로젝트 IDE 개인 상태도 제외한다. Source/Config/.uproject/.vsconfig는 추적 후보로 유지한다. Content는 아래 에셋 비공유 기본 정책·정확한 제외 경로·원본별 후속 결정을 적용하며 폴더 전체가 공개 승인된 것으로 취급하지 않는다.
- JHGame/.gitattributes에 따라 .uasset/.umap은 LFS(filter/diff/merge=lfs, -text, lockable)를 사용한다. 수정 전 git lfs lock <경로>, 완료 후 git lfs unlock <경로>로 운영하며 같은 에셋을 동시에 수정하지 않는다. 저장소 로컬 필터·훅 설치와 실제 clean 포인터는 확인했으며 원격 잠금·서버 강제 정책은 미검증이다. lockable 에셋은 후속 checkout에서 잠금 전 읽기 전용일 수 있다. cpp/h/cs/ini/uproject/.vsconfig는 text/eol=crlf를 적용하며 인코딩을 재변환하지 않는다.
- 유료 에셋과 원본 공개가 허용되지 않는 외부 에셋은 `.gitignore`로 제외한다. 제외 경로는 에셋 배치 시 정하며 강제 추가나 Git LFS로 공개 제외 정책을 우회하지 않는다.
- 외부 에셋은 원본 공개 조건과 게임에 포함한 배포 조건을 구분해 기록한다. 코드 라이선스를 에셋에 자동 적용하지 않는다.
