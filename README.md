# SageLM

SageLM는 반복되는 사무 업무(엑셀 데이터 확인, 문서 생성, 파일 검수 등)를 한 화면에서 처리하는 Windows MFC 기반 업무 자동화 프로그램의 **베이스 코드**입니다.

의뢰가 들어오면 이 베이스에 **업무 모듈을 하나씩 추가**하는 방식으로 씁니다. 화면 골격(사이드바 · 헤더 · 탭 · 결과 표 · 실행 기록), 커스텀 컨트롤 세트, 로그인/권한, SQLite 연결, 워커 스레드 실행 구조는 이미 들어 있습니다.

현재 등록된 업무는 배선 확인용 **샘플 업무** 하나뿐입니다.

## 업무 추가 방법

업무 1종을 추가할 때 손대는 곳은 다음 세 군데입니다.

1. `app/core/workflow/handlers/`에 핸들러 파일 1쌍을 만든다 (`ISageWorkflowHandler` 구현)
2. `app/core/workflow/SageWorkflowRegistry.cpp`의 핸들러 배열에 등록한다
3. `app/ui/panels/SageSidebarPanel.cpp`의 `BuildTree()`에 트리 항목을 더한다

`SageSampleWorkflowHandler`가 최소 구현 예시입니다. 핸들러가 답하는 것은 화면 라벨, 탭 구성, 결과 컬럼, 입력 정책, 로그인 필요 여부, 실제 작업 실행(`RunTask`)입니다. 화면 코드에 업무 타입 분기를 넣지 않습니다.

신규 파일은 디스크 생성 · `SageLM.vcxproj` 등록 · `SageLM.vcxproj.filters` 등록 **3단계를 모두** 수행해야 합니다.

## 기술 스택

- C++20
- MFC (SDI)
- Win32
- SQLite
- Visual Studio C++ toolset

## 프로젝트 구조

```text
SageLM/
  SageDefine.h                     공통 상수 (UI 문자열 포함)
  SageLM.h/.cpp                   CWinApp

  app/
    core/                          MFC 비의존 — 업무 규칙과 흐름
      workflow/                    핸들러 인터페이스 · 레지스트리 · 결과 변환
        handlers/                  업무별 핸들러 (업무 1종 = 파일 1쌍)
      auth/                        로그인 세션 · 사용자 서비스
    infra/                         외부 의존 격리
      db/                          SqlContext · SqlInitializer · SageDBMgr · Repository
      file/                        파일 유틸 · 앱 설정
    ui/                            MFC 전부
      frame/                       CMainFrame · CSageLMDoc
      view/                        CSageLMView (조립과 배치만)
      panels/                      Sage*Panel (화면 영역)
      dialogs/                     Sage*Dlg
      drawing/                     커스텀 컨트롤 · 스타일 · 리소스
    common/                        계층 비종속 유틸리티

  external/sqlite/                 SQLite 소스
  res/ · resources/                아이콘 · 폰트 등 리소스
```

의존 방향은 `ui → core ← infra` 입니다. `ui`는 `infra`를 직접 부르지 않습니다.

## 빌드 환경

- Visual Studio (Desktop development with C++, MFC)
- Windows 10 SDK

지원 구성: `Debug|Win32` · `Release|Win32` · `Debug|x64` · `Release|x64`

> 베이스 정비 시점에 확인한 구성은 `Debug|x64` 하나입니다 (`docs/DEBT_LOG.md` 참조).

## 빌드 방법

Visual Studio에서 `SageLM.slnx`를 열고 구성을 선택해 빌드합니다.

명령줄:

```bash
MSBuild.exe SageLM.slnx /p:Configuration=Debug /p:Platform=x64 /m
```

빌드 산출물은 `Debug_x64/` 등 구성별 폴더에 생성되며 git에서 제외됩니다.

## 개발 규칙

프로젝트 규칙은 `.claude/skills/`에 스킬 문서로 들어 있습니다.

| 스킬 | 다루는 것 |
|---|---|
| `coding-design` | 무엇을 어디에 만들지 — 폴더 배치, 계층 의존, 클래스 분할, vcxproj 등록 |
| `coding-rules` | 정해진 자리에 어떻게 쓸지 — 네이밍, 타입, 반환 규약, 소유권, 하드코딩 금지 |
| `sagelm-ui` | 화면 설계 — 레이아웃, 색상 팔레트, 커스텀 컨트롤 규격 |
| `git-workflow` | 브랜치, 커밋, PR, 릴리스 |
| `sagelm-plan` | 다단계 작업 계획 (`docs/decisions/REFACTORING_PLAN.md`) |
| `debt-log-guard` | 범위 밖으로 남긴 위험 기록 (`docs/DEBT_LOG.md`) |
| `code-review-expert` | 변경사항 리뷰 |

요약하면:

- `main`과 `develop`에는 직접 커밋하지 않습니다.
- 작업은 목적 하나짜리 브랜치에서 진행하고 `develop`으로 PR을 보냅니다.
- PR 이력은 `docs/decisions/PR_LOG.md`에 기록합니다.

## 이력

이 저장소는 SageTaechang 프로젝트에서 복사해 의뢰처 전용 코드를 걷어낸 것입니다.
제거된 업무 코드와 문서는 커밋 `a259f7e`에서 확인할 수 있습니다.

## License

Copyright (c) 2026 Jake_Kim. All rights reserved.
