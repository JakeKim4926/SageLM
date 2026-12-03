# SageLM

연구실 시약 납품 업체의 엑셀 주문 원장을 SQLite로 옮기고, 고객사 규칙에 맞는 거래명세서·납품서를 만들어 주는 Windows 데스크톱 앱입니다.

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C) ![MFC](https://img.shields.io/badge/MFC-SDI-5C2D91) ![SQLite](https://img.shields.io/badge/SQLite-embedded-003B57) ![Excel COM](https://img.shields.io/badge/Excel-COM-217346) ![CppUnitTest](https://img.shields.io/badge/tests-CppUnitTestFramework-6E6E6E)

## 개요

고객사(연구실 시약 B2B 납품 업체)는 2022~2026년 주문 이력 전체를 엑셀 파일 하나(12.6MB, 주문 35,197행)로 관리했습니다. 파일을 여는 데 오래 걸렸고, 금액 한도에 맞춰 거래명세서를 나누는 일과 납품서 양식에 품목을 옮겨 적는 일은 손으로 했습니다.
SageLM은 이 엑셀을 형식이 깨진 값까지 잃지 않고 SQLite로 옮기고, 원장 조회·수정 화면을 제공하며, 고객사가 쓰던 `.xls` 양식에 Excel COM으로 문서를 씁니다.
1인 개발 프로젝트이며 요구사항은 [`docs/SPEC.md`](docs/SPEC.md)에 ID(`R-*`, 미결 `Q-*`)로 정리했고, v1.0·v1.1을 고객사에 릴리스했습니다([`RELEASE_NOTES.md`](docs/RELEASE_NOTES.md)). 화면 골격·SQLite 연결·워커 스레드 실행 구조는 베이스 저장소 SageSDI에서 가져왔고([`MERGE_LOG.md`](docs/decisions/MERGE_LOG.md)), 업무 로직·원장 그리드·문서 작성은 이 저장소에서 만들었습니다.

## 핵심 엔지니어링

| 문제 | 해결 | 근거 |
|---|---|---|
| **금액이 엑셀과 0.01원까지 같아야 한다.** 부가세 10%를 소수 둘째 자리로 반올림하므로 `double`은 오차가 쌓인다. | 금액은 0.01원 단위 정수 `SageMoney`(`LONGLONG`)로 다룬다. 부가세는 한 함수에서만 계산하고, 음수(반품 행)는 부호를 떼고 반올림해 대칭으로 맞춘다. 문서에는 엑셀 수식이 아니라 앱이 계산한 값을 쓴다. | [`SageDefine.h`](SageLM/SageDefine.h), [`SageStatementAmount.cpp`](SageLM/app/core/statement/SageStatementAmount.cpp), [`SageStatementAmountTests.cpp`](SageLM.Tests/core/statement/SageStatementAmountTests.cpp) |
| **고객사가 그대로 출력하는 거래명세서 규칙.** 규칙이 켜진 거래처는 장마다 합계 300만 원 미만, 장끼리 합계 중복 금지, 단가 90만 원 이하. 모든 장은 양식상 28줄 이하. | UI와 분리된 `SageStatementBoard`가 사용자의 장 구성(줄 이동, 수량 쪼개기, 장 추가·삭제)을 들고 있고, 편집할 때마다 `SageStatementRuleChecker`가 전 규칙을 다시 검사해 위반이 있으면 저장을 막는다. 사람이 나눈 실제 명세서 6장의 품목을 테스트 픽스처로 쓴다. | [`SageStatementBoard.cpp`](SageLM/app/core/statement/SageStatementBoard.cpp), [`SageStatementRuleChecker.cpp`](SageLM/app/core/statement/SageStatementRuleChecker.cpp), [`SageStatementBoardTests.cpp`](SageLM.Tests/core/statement/SageStatementBoardTests.cpp), [`SageSeptemberStatementFixture.h`](SageLM.Tests/core/statement/SageSeptemberStatementFixture.h) |
| **정리되지 않은 원본 엑셀.** 수식 잔재·합계 행, 날짜 열의 `처리` 같은 글자, 품목명 끝 개행이 섞여 있다. | 행 분류 규칙으로 데이터가 아닌 행을 건너뛰고 개수를 센다. 변환에 실패한 값은 `*_raw` 열에 원문 그대로 보존해 버리는 값이 없고, 내보내기 때 원문을 다시 쓴다. 시트당 `Range.Value2` 한 번으로 읽는다. 단가표는 공백을 정리한 품목명별 최고 판매가·원가를 남긴다. | [`SageImportRowRule.cpp`](SageLM/app/core/import/SageImportRowRule.cpp), [`SageCellConverter.cpp`](SageLM/app/core/import/SageCellConverter.cpp), [`SagePriceBookBuilder.cpp`](SageLM/app/core/import/SagePriceBookBuilder.cpp), [`SqlInitializer.cpp`](SageLM/app/infra/db/SqlInitializer.cpp) |
| **10만 행 원장을 네이티브 UI에서.** | 보이는 행만 그리는 가상 그리드를 직접 만들었다. 워커 스레드가 정렬된 ID 목록을 먼저, 그다음 100행 단위 페이지를 읽어 `PostMessage`로 넘기고, 세대(generation) 번호로 이미 지난 조회 결과는 버린다. | [`SageGridCtrl.cpp`](SageLM/app/ui/drawing/SageGridCtrl.cpp), [`SageLedgerLoader.cpp`](SageLM/app/ui/ledger/SageLedgerLoader.cpp) |

개발자가 [`REFACTORING_PLAN.md`](docs/decisions/REFACTORING_PLAN.md)에 기록한 측정값입니다 (개발 PC 1대, 이 README 작성 때 다시 측정하지 않음).

- **이관:** 원장 57,914행을 읽어 35,197행 저장, 3,581칸 원문 보존. 36.9초이며 대부분 Excel이 파일을 여는 시간. 원본에서 따로 계산한 금액·단가와 DB 대조 불일치 0
- **원장 조회 (Debug x64, 10만 행 시험 DB):** 첫 표시 0.70초, 필터 0.46초 (목표 1초, 0.5초)
- **내보내기:** 칸 단위 COM 호출 대신 1,000행씩 2차원 배열로 써서 35,197행 × 32열을 15.68초에 내보냄 (Debug)

## 주요 기능

- **엑셀 이관:** 원장·선수금 현황·셀 메모·단가표를 옮기고 시트별로 읽은/저장한/건너뛴/원문 보존 건수를 보여 준다
- **주문 원장:** 필터·정렬·추가·수정·삭제, 여러 행 *견적 → 확정*·*입고* 일괄 변경. 수주번호는 확정 때 매긴다
- **주문 입력:** 단가표 자동 완성으로 여러 품목을 입력하고, 수주번호 중복을 검사해 한 트랜잭션으로 저장한다
- **납품서:** 거래처별 파일 1개, 교수님별 블록, 31줄 단위 페이지. 단가가 바뀐 품목은 단가표 반영 여부를 묻는다
- **거래명세서:** 사용자가 품목을 장에 나누는 동안 규칙을 실시간 검사한다. 실제로 저장된 파일만 발행 기록을 남긴다
- **선수금 잔액·단가표 관리,** 현재 필터 결과 `.xlsx` 내보내기

## 구조

```mermaid
flowchart LR
    UI["ui/ — MFC 화면·대화상자·커스텀 컨트롤<br/>Loader가 워커 스레드 실행"] --> CORE
    INFRA["infra/ — SQLite 저장소<br/>Excel COM 읽기/쓰기"] -- ISage*Store / *Writer 구현 --> CORE
    CORE["core/ — 업무 규칙·DTO·인터페이스<br/>(MFC 창 코드 없음)"]
    APP["SageLM.cpp — 구성 루트"] -. infra를 core 접근점에 등록 .-> CORE
    TESTS["SageLM.Tests — core·common을 컴파일<br/>가짜 저장소·작성기로 검사"] --> CORE
```

`ui`는 `core`에만 의존하고 `infra` 헤더를 포함하지 않습니다. 시작할 때 `SageLM.cpp`가 저장소 객체를 만들어 [`SageLedgerAccess`](SageLM/app/core/ledger/SageLedgerAccess.cpp) 같은 core 접근점에 등록합니다. 그래서 테스트 프로젝트는 Excel이나 DB 없이 이관·발행·내보내기 흐름을 가짜 객체로 검사합니다(예: [`SageLedgerImporterTests.cpp`](SageLM.Tests/core/import/SageLedgerImporterTests.cpp)).
이 의존 방향은 프로젝트 규칙이며 컴파일러가 강제하지 않습니다. 앱 전체가 `.vcxproj` 하나입니다.

## 에이전트 기반 개발

코드 대부분은 Claude Code로 작성했고, [`CLAUDE.md`](CLAUDE.md)의 루프를 따릅니다: **계획 Step 확인 → 사람 승인 → 브랜치 → 코드 → 테스트 → `verify.ps1` → 리뷰 → 부채 기록 → `develop` squash 머지**.
가장 큰 위험은 에이전트가 업무 규칙(반올림, 한도, 번호 매기기)을 지어내고, 고객사가 그 결과를 공식 문서로 출력하는 것이었습니다. 그래서 요구사항에 ID를 붙이고, 업무 규칙 테스트 이름에 그 ID를 넣고(예: `ValidateNewCompany_R_TS_2`), 미결 질문(`Q-*`)이 걸린 Step은 착수하지 않게 했습니다.

| 위험 | 통제 | 수준 | 근거 |
|---|---|---|---|
| 에이전트가 업무 규칙을 추측 | SPEC이 유일한 기준. 미결 `Q-*`는 해당 Step을 막고, SPEC과 코드가 어긋나면 먼저 묻는다 | 지침 + 사람 승인 | [`SPEC.md` 8장](docs/SPEC.md), [`CLAUDE.md`](CLAUDE.md) |
| 범위 합의 전에 코드 작성 | 에이전트가 만들 파일·테스트를 제시하고 개발자가 승인한 뒤 코딩 | 수동 통제 | [`CLAUDE.md`](CLAUDE.md) 1장·5장 |
| 빌드·규칙 회귀 | `verify.ps1`: 빌드 → 단위 테스트, 실패하면 exit 1 | 자동 검사 (에이전트가 실행) | [`scripts/verify.ps1`](scripts/verify.ps1) |
| 새 `.cpp`/`.h`의 `.vcxproj`/`.filters` 등록 누락 | 같은 스크립트가 디스크 파일과 두 프로젝트 파일을 대조 | 자동 검사 | [`scripts/verify.ps1`](scripts/verify.ps1) |
| 계층·네이밍·소유권 규칙 이탈 | 배치·코딩 규칙·UI·리뷰용 프로젝트 skill | 지침 | [`.claude/skills/`](.claude/skills/) |
| 남긴 위험을 잊음 | 범위 밖 문제는 개발자에게 제안한 뒤 기록 | 지침 + 사람 승인 | [`docs/DEBT_LOG.md`](docs/DEBT_LOG.md) |
| 고객 엑셀이 저장소에 들어감 | 원본은 저장소 밖에 두고 `*.xls*`·`*.db`를 git에서 제외 | ignore 규칙 | [`.gitignore`](.gitignore) |

**한계:** hook과 CI가 없습니다. [`git-workflow`](.claude/skills/git-workflow/SKILL.md)의 머지 절차는 squash 결과에서 `verify.ps1`을 다시 돌리고 실패하면 되돌리라고 지시하지만, push를 기술적으로 막는 장치는 없습니다. 계층 규칙과 화면이 디자인과 맞는지는 자동 검사가 아니라 리뷰와 앱 실행으로 확인합니다.

## 테스트와 검증

- **단위 테스트** ([`SageLM.Tests/`](SageLM.Tests/), MSVC CppUnitTestFramework, 222개)는 `core`·`common` 계층을 다룹니다: 명세서 규칙과 장 편집, 부가세 반올림, 이관 행 규칙과 원문 보존, 단가표 병합, 수주번호 순서(`A–Z → a–z → 1, 2, …`), 납품서 페이지 나누기, 내보내기 칸 배치, 그리드 레이아웃·선택 계산.
- **단위 테스트 밖:** SQLite 저장소, Excel COM 작성기, MFC 화면. 이들은 실제 이관 데이터로 앱을 실행해 확인했고, Step별 확인 내용은 계획 문서에 있습니다.

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify.ps1                                   # Debug|x64
powershell -ExecutionPolicy Bypass -File scripts\verify.ps1 -Configuration Release -Platform x64
```

## 시작하기

**필요 환경:** Windows 10, Visual Studio(*C++를 사용한 데스크톱 개발* 워크로드, MFC, 플랫폼 도구 집합 v145). 이관·문서 작성·내보내기에는 Microsoft Excel이 필요합니다.

1. `SageLM.slnx`를 열어 `Debug|x64`로 빌드합니다 (또는 위 `verify.ps1` 실행).
2. `Debug_x64\SageLM.exe`를 실행합니다. 첫 실행 때 빈 `data\sagelm.db`가 생기며, 로그인은 없습니다.

**공개 저장소의 한계:** 고객사 엑셀과 `.xls` 문서 양식(`SageLM/templates/`)에는 고객·계좌 정보가 있어 커밋하지 않습니다. 새로 clone하면 빌드·테스트·빈 원장 실행까지는 되지만, 이관과 문서 작성에는 이 비공개 파일이 필요합니다. [`scripts/package.ps1`](scripts/package.ps1)은 릴리스 zip(실행 파일, 양식, MFC/CRT DLL)을 만듭니다.

## 한계와 남은 일

- **문서 발행 때 선수금 자동 반제**는 고객 답변(`Q-14`)을 기다리며 보류 중이고, 지금은 손으로 입력합니다.
- **릴리스 묶음**은 개발 도구가 없는 깨끗한 PC에서 시험하지 않았습니다.
- **자동 분할 엔진**(`SageStatementSplitter`, 도달 가능한 합계를 비트셋 DP로 탐색)은 테스트와 함께 남아 있지만, 고객사가 수동 분할을 택해(`R-TS-9`) 화면에서 쓰지 않습니다. 삭제 여부는 미정입니다.
- **남은 화면 차이와 가정**은 [`docs/DEBT_LOG.md`](docs/DEBT_LOG.md)에서 추적합니다.

## 라이선스

Copyright (c) 2026 Jake_Kim. All rights reserved. 소스는 공개되어 있지만 재사용은 허가하지 않습니다.
