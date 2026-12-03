# SageLM

연구실 시약 납품 업체의 엑셀 주문 원장을 SQLite로 옮기고, 고객사 규칙에 맞는 거래명세서·납품서를 자동으로 작성하는 Windows 데스크톱 앱입니다.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C) ![MFC](https://img.shields.io/badge/MFC-SDI-5C2D91) ![SQLite](https://img.shields.io/badge/SQLite-embedded-003B57) ![Excel COM](https://img.shields.io/badge/Excel-COM-217346)

[요구사항](docs/SPEC.md) · [개발 계획과 측정 기록](docs/decisions/REFACTORING_PLAN.md) · [릴리스 노트](docs/RELEASE_NOTES.md)

## 개요

고객사는 4년치 주문 35,197행을 12.6MB 엑셀 파일 하나로 관리하면서, 금액 한도에 맞춰 명세서를 나누고 양식에 품목을 옮겨 적는 일을 손으로 했습니다.
SageLM은 이 데이터를 값 손실 없이 DB로 옮기고, 원장 조회·수정과 문서 발행을 한 화면 흐름으로 묶었습니다.
1인 개발로 v1.0·v1.1을 고객사에 릴리스했으며, 화면 골격과 DB 연결은 베이스 저장소 SageSDI에서 가져오고 업무 로직·원장 그리드·문서 작성을 새로 만들었습니다.

## 핵심 엔지니어링

**출력 문서 규칙을 코드로 강제**
명세서는 장마다 합계 300만 원 미만, 장끼리 합계 중복 금지 같은 고객사 규칙을 지켜야 하고 금액은 엑셀과 0.01원까지 같아야 합니다. 금액은 0.01원 단위 정수로 계산하고, 장을 편집할 때마다 규칙을 다시 검사해 위반 시 저장을 막습니다.
→ [`SageStatementRuleChecker.cpp`](SageLM/app/core/statement/SageStatementRuleChecker.cpp) · [`SageStatementAmount.cpp`](SageLM/app/core/statement/SageStatementAmount.cpp) · [테스트](SageLM.Tests/core/statement/)

**정리되지 않은 원본을 잃지 않고 이관**
원본에는 수식 잔재, 합계 행, 날짜 열의 `처리` 같은 글자가 섞여 있습니다. 데이터가 아닌 행은 걸러 세고 변환할 수 없는 값은 원문 그대로 보존했으며, 원본에서 따로 계산한 금액과 DB를 대조해 불일치 0건을 확인했습니다.
→ [`SageImportRowRule.cpp`](SageLM/app/core/import/SageImportRowRule.cpp) · [`SageCellConverter.cpp`](SageLM/app/core/import/SageCellConverter.cpp) · [테스트](SageLM.Tests/core/import/)

**10만 행 원장을 멈춤 없이 표시**
보이는 행만 그리는 가상 그리드를 직접 만들고, 워커 스레드가 100행 단위로 읽어 UI 스레드에 넘깁니다. 이미 지난 조회 결과는 세대 번호로 버리며, 10만 행 시험 DB에서 첫 표시 0.70초·필터 0.46초를 기록했습니다(Debug, 개발 PC).
→ [`SageGridCtrl.cpp`](SageLM/app/ui/drawing/SageGridCtrl.cpp) · [`SageLedgerLoader.cpp`](SageLM/app/ui/ledger/SageLedgerLoader.cpp)

## 구조

```mermaid
flowchart LR
    UI[MFC 화면] --> CORE[업무 규칙 core]
    UI --> WORKER[워커 스레드]
    WORKER --> CORE
    DB[(SQLite 저장소)] -. 인터페이스 구현 .-> CORE
    EXCEL[Excel COM 읽기·쓰기] -. 인터페이스 구현 .-> CORE
    TEST[단위 테스트] --> CORE
```

- **core는 인터페이스만 안다.** DB와 Excel 구현은 시작할 때 등록되므로 테스트는 가짜 객체로 이관·발행 흐름을 검사합니다. 이 방향은 프로젝트 규칙이며 컴파일러가 강제하지 않습니다.
- **Excel COM 일괄 처리.** 고객사 `.xls` 양식을 그대로 쓰려고 COM을 택했고, 칸 단위 호출 대신 범위 일괄 읽기와 1,000행 단위 배열 쓰기로 35,197행 내보내기를 15.68초(Debug)에 끝냈습니다.

## 에이전트 기반 개발

Claude Code로 개발했으며, [`CLAUDE.md`](CLAUDE.md)에 정한 루프를 따릅니다.

```mermaid
flowchart LR
    A("계획 Step 확인") --> B(["범위 승인<br/>미결 질문 결정"])
    B --> C("구현 · core 테스트")
    C --> D["verify.ps1<br/>빌드 · 등록 · 테스트"]
    D -- 통과 --> E("리뷰 · 부채 기록")
    E --> F("develop squash 머지<br/>재검증 → push")
    F --> G(["릴리스 지시<br/>main · 태그"])
    G --> H["package.ps1<br/>Release 검증 → zip"]

    D -. 실패 .-> C
    E -. 리뷰 지적 .-> C
    F -. 재검증 실패 · 되돌림 .-> C
    H -. 검증 실패 · 묶음 중단 .-> C

    classDef human stroke-width:3px
    classDef tool stroke-dasharray:5 5
    class B,G human
    class D,H tool
    linkStyle 7,8,9,10 stroke:#c0504d,stroke-dasharray:4 4
```

굵은 테두리는 사람, 점선 테두리는 스크립트, 나머지는 메인 에이전트가 맡습니다. 실패는 모두 구현 단계로 돌아갑니다.

- **요구사항 ID 추적 (지침 + 사람 승인):** 규칙 ID를 테스트 이름에 넣고, 미결 질문이 걸린 단계는 시작하지 않습니다. → [`SPEC.md`](docs/SPEC.md)
- **코딩 전 승인 (수동 통제):** 만들 파일과 테스트를 먼저 제시하고 승인을 받습니다.
- **검증 스크립트 (자동 검사):** 빌드, 프로젝트 파일 등록 누락, 단위 테스트를 검사하고 실패하면 exit 1을 반환합니다. → [`verify.ps1`](scripts/verify.ps1)
- **기술부채 기록 (지침):** 범위 밖으로 남긴 위험을 기록합니다. → [`DEBT_LOG.md`](docs/DEBT_LOG.md)

실제로 차단하는 게이트는 `package.ps1` 하나로, Release 검증이 실패하면 배포 묶음을 만들지 않습니다. hook과 CI가 없어 develop 머지는 에이전트가 절차를 지키는 데 의존합니다.

## 테스트와 검증

MSVC CppUnitTestFramework 단위 테스트가 core 계층을 검사합니다. 주요 대상은 다음 네 가지입니다.

- 명세서 규칙과 부가세 반올림 (실제 명세서 6장의 품목을 픽스처로 사용)
- 이관 행 분류와 원문 보존
- 수주번호 순서와 납품서 페이지 나누기
- 그리드 레이아웃과 선택 계산

DB 저장소, Excel 작성기, 화면은 단위 테스트 밖이며 실제 데이터로 앱을 실행해 확인했습니다([계획 문서](docs/decisions/REFACTORING_PLAN.md)에 기록).

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify.ps1
```

## 시작하기

Windows 10, Visual Studio(C++ 데스크톱 워크로드, MFC, 도구 집합 v145)가 필요하고, 이관·문서 작성에는 Microsoft Excel이 필요합니다.

1. 위 `verify.ps1`을 실행하거나 `SageLM.slnx`를 `Debug|x64`로 빌드합니다.
2. `Debug_x64\SageLM.exe`를 실행합니다. 첫 실행 때 빈 DB(`data\sagelm.db`)가 생깁니다.

고객사 원본 엑셀과 문서 양식(`SageLM/templates/*.xls`)은 고객 정보가 들어 있어 저장소에 없습니다. 이 파일 없이는 빌드·테스트·빈 원장 실행까지만 가능합니다.

## 한계

- 문서 발행 때 선수금을 자동으로 차감하는 기능은 고객 답변을 기다리며 보류했고, 지금은 손으로 입력합니다.
- 계층 규칙과 화면의 디자인 일치는 자동 검사가 없고 리뷰와 앱 실행으로만 확인합니다.
- 릴리스 묶음은 개발 도구가 없는 깨끗한 PC에서 시험하지 않았습니다.

## 문서와 라이선스

남은 위험은 [`DEBT_LOG.md`](docs/DEBT_LOG.md), 머지 기록은 [`MERGE_LOG.md`](docs/decisions/MERGE_LOG.md)에 있습니다.
LICENSE 파일이 없고 오픈소스 라이선스를 부여하지 않았습니다. Copyright (c) 2026 Jake_Kim. All rights reserved.
