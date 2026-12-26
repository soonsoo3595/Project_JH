# PM 02 인계 — 2026-12-26 (Asia/Seoul)

이 문서는 전환 시점의 요약이다. 이후 실제 상태는 담당 PM이 갱신한다. status.md는 최신 기록이 위에 있고 아래에는 철회·변경 전 이력이 섞여 있다.

## 현재 위치

- 게임 표시명 페이크 솔라리스(Fake Solaris), 내부 Project JH/JHGame. 1인 서버 프로그래머 포트폴리오. 기술/기획은 PROJECT_OVERVIEW.md, 세부 규약은 coding-standards.md 참조.
- 공유 경로 C:\Projects\ProjectJH, 브랜치 codex/issue-8-unreal-communication-validation.
- HEAD 및 통합 dev 기준 35408e2d3aa2c0ccd4f55ec7c3acd78ea3ec1e44. 서버 PR #9→UE PR #10 순서로 사용자 승인 병합 완료.
- 공통 Enum 공백 충돌은 기능 동일 확인 후 57ac1c0으로 정리했다. #3/#5/#6 브랜치와 별도 #3 worktree는 삭제하지 않았다.
- 미커밋: PROJECT_OVERVIEW.md 및 docs/project의 team/repository/status/coding-standards, 로컬 DefaultEngine.ini. 미추적 Backend/cpp.hint·docs/reviews/. 인덱스 비어 있음.
- DefaultEngine.ini의 로컬 토큰은 공개 커밋 사본에서 제거한 값 차이다. 전체 add로 재포함하지 말고 값 출력도 금지. PM 문서·리뷰·로컬 설정·에셋을 보존한다.
- 별도 #3 작업 트리 C:\Users\조재훈\.codex\worktrees\issue-3-packet-id\ProjectJH. 원본 체크아웃과 자동 동기화되지 않는다.

## 완료와 검증 경계

- #3~#7 closed/completed. #6은 접속 상태·한글 텍스트 입력/응답 UI, #7은 두 UE 화면 방송 연결이다. 실제 인증 기능이 아니다.
- #5의 12/22 PIE 결과: 보존 IOCP 서버에 2회 왕복·한글 방송·동일 연결 재사용·PIE 종료 후 세션 해제. 그 뒤 개선분의 검증과 혼동하지 않는다.
- #6/#7 완료 근거는 각 GitHub 이슈 본문/코멘트 참조. 병합 후 최신 통합 조합은 아직 빌드/실행 검증하지 않았다.
- 엔진 C:\UnrealEngine-5.8.2-release, Windows 우선 후 Android/크로스플레이. MSVC 폴더14.50.35717/실제14.50.35740 로컬 고정. 엔진 전체 복구 빌드는 성공했고 사용자가 정상 동작을 확인했다. 컴파일러 변경·Clean/Rebuild로 불필요한 전체 빌드를 유발하지 않는다.

## #8 준비

- https://github.com/soonsoo3595/Project_JH/issues/8 은 open, 브랜치 생성·전환만 완료. 이번 PM 인계는 검증 실행 승인이 아니다.
- 완료 기준: Windows UE 2개 접속/Protobuf 왕복, 한글 텍스트 두 화면 전달, TCP 분할/병합 프레이밍, 한쪽 종료 후 다른 쪽 통신 유지, 재접속 후 통신, 환경·실행 순서·재현 절차와 성공/실패/미실행 기록.
- 물리 IME 입력도 미검증 항목으로 남아 있다. 분할/병합 재현 방법은 검증 요청 시 결정한다.
- 사용자 명시 검증 요청 후 실행한다. UE 컴파일은 사용자가 직접 한다. 코드 수정·리뷰·QA·빌드·서버 실행을 인계만으로 시작하지 않는다.
- 로그인 인증·DB·캐릭터 이동·Android는 #8 제외. #2 전체 정상 종료와 이번 한쪽 종료/재접속 확인을 구분한다. 실제로 #8을 막는 문제만 차단 요소로 연결한다.

## 리뷰와 보류

- docs/reviews/full-code-review.md: 이전 #5 a8d68df와 #3 b9b620f+당시 변경을 검토한 정적 보고. 현재 통합본과 대조 없이 지적이 모두 남았거나 해결됐다고 단정하지 않는다.
- 높음 F1 오류 패킷 뒤 처리 지속, 중간 F2 UE 응답 만료 경계/F3 준비 전 세션 공개/F4 ConnectEx 컨텍스트, 낮음 F5 제어문자 표시.
- #2 Listener 재귀/종료 경합·ServiceStop/미완료I/O 회수·과거 MemoryPool 미반납 Assert 원인 미확정, 송신 적체/장기 안정성은 별도.
- docs/reviews/project-code-guide.md는 클래스 책임·스레드·수명·패킷 흐름 학습자료다. 사용자 목적은 직접 이해하고 면접에서 설명할 수 있는 포트폴리오다.

## 운영과 담당

이관 이후 담당이 변경됐다. 아래 식별자는 당시 기록이며 새 업무는 team.md에 등록된 각 직군 리드에게 전달한다.

- 사용자는 단독 개발자·최종 결정자. 직접 요청한 범위만 코드 작업. 세션 생성·계획·다른 세션 전달은 구현 승인 아님. 과거 잘못된 인계로 승인 없는 #5 구현을 원복한 이력이 있어 재발 방지 필요.
- 세션 간 메시지는 필수 인계/충돌 방지/결정 요청만 짧게 묶어 보낸다. 수신 확인·문서 반영 회신·전체 공유는 생략한다.
- 완료 근거가 확인된 이슈는 별도 질문 없이 근거 기록 후 닫을 수 있다. GitHub 담당자는 항상 soonsoo3595, 기한은 사용자 지정 전 미정. 최종 병합은 사용자 결정이다.
- Git 01a16d0d-e967-7fa3-b4cb-f7c57bd68c6c, 언리얼03 01a2a7c1-e9be-7dc2-bbac-7003296921ba, 백엔드 01a163b9-43b1-7c11-913a-f47d39ba8bac, 리뷰 01a2a39b-8525-7843-b373-e6358b1aa4be. 기타 역할은 team.md 참조. 언리얼02는 보관 상태다.
- 로그는 docs/sessions/YYYY-MM-DD/PM.md에 하루 한 파일, 로컬 전용. 같은 역할 일지는 새 PM이 인수하며 기존 PM은 동시 편집하지 않는다.
- 에셋 기본 비공유, Asset/ 로컬 보관. 제외된 맵/BP 등이 있어 새 worktree가 즉시 실행 가능하다고 가정하지 않는다.
- 기존 PM은 이력 보존, 이후 공통 상태 조정은 PM 02가 맡는다. 코드/브랜치/기존 채팅을 이번 인계로 변경·종료하지 않는다.
