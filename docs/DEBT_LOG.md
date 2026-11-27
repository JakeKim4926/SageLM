# 기술부채 로그 (DEBT_LOG)

이번 작업 범위 밖이라 남겨둔 위험 요소를 기록한다. 즉시 해결이 아니라 추적이 목적이다.
해결한 항목은 `## 해결됨` 섹션으로 옮긴다.

> `[2026-09-01]` 항목은 베이스 SageSDI에서 물려받은 부채다. 「확장점미비」·「계층위반위험」은 개발 계획 Step 1·3에서 처음 실제로 부딪힌다.

## 열린 항목

### [2026-11-27] 잔재 — DB 파일 이름이 `estimate.db`다
- 위치: `app/infra/db/SqlContext.cpp` (`SQL_CONTEXT_DB_FILE_NAME`)
- 설명: SageTaechang 견적서 업무 시절 이름이 남았다. 동작에는 문제가 없다.
- 위험도: 낮음
- 후속: Step 1에서 스키마를 만들 때 이름을 정한다 (배포 전이라 이전 DB 호환은 필요 없다)

### [2026-11-27] 미결 — SPEC 미결 사항이 고객 확인 전이다
- 위치: `docs/SPEC.md` 8장
- 설명: Q-1·Q-2·Q-8은 확정됐다. **Q-6(세액 반올림)은 「소수 둘째 자리 반올림」 임시 규칙으로 진행하기로 했다** — 사용자가 나중에 확인한다고 했고, 「둘째 자리로」와 「둘째 자리에서」 중 어느 뜻인지도 확인이 필요하다. 나머지 Q-3·Q-4·Q-5·Q-7·Q-9·Q-10은 해당 Step을 막고 있다.
- 위험도: 높음 — 거래명세서는 고객이 그대로 발행한다. 세액 규칙이 바뀌면 Step 2 엔진과 이미 발행한 문서의 금액이 달라진다
- 후속: 세액 계산을 `core` 함수 한 곳에만 두고 테스트로 고정해, 규칙이 바뀌면 한 곳만 고치게 한다. Step 7 착수 전에 Q-6을 다시 묻는다

### [2026-09-01] 확장점미비 — 업무별 결과 컬럼을 추가하려면 공용 파일을 고쳐야 한다
- 위치: `app/core/workflow/SageWorkflowResultPresenter.h` (`SageResultRow`) · `app/core/workflow/SageWorkflowResultTable.h` (`SageResultField`) · `SageWorkflowResultTable.cpp` (`GetRowText`)
- 설명: 대창 업무를 걷어내면서 `SageResultRow`를 `m_strField / m_strValue / m_strStatus / m_strReason` 4개 제네릭 필드로 줄였다. 새 업무가 「법인명·수량·금액」 같은 고유 컬럼을 쓰려면 이 **공용 3파일**에 필드와 enum 값과 매핑을 각각 더해야 한다.
- 위험도: 중간 — `coding-design`의 「워크플로 1종 추가 = `handlers/`에 파일 1쌍 + 등록부 1곳」 기준을 만족하지 못한다
- 후속: 첫 실제 의뢰가 들어와 컬럼 요구가 구체화되면, 이름 붙은 필드 대신 **컬럼 인덱스 기반 값 벡터**(`std::vector<CString> m_arrValues`)로 바꾸는 것을 검토한다. 사례가 하나뿐일 때 추상화하지 않는다는 규칙에 따라 지금은 미룬다

### [2026-09-01] 계층위반위험 — 핸들러의 RunTask가 core에 있는데 실제 업무는 infra가 필요하다
- 위치: `app/core/workflow/ISageWorkflowHandler.h` (`RunTask`) · `app/ui/workflow/SageWorkflowController.cpp`
- 설명: 워커 스레드가 `ISageWorkflowHandler::RunTask`를 호출하도록 바꿔 ui가 infra를 직접 부르던 문제는 없앴다. 그런데 핸들러는 `core`에 있고, 실제 업무 핸들러는 Excel COM·파일 입출력(`infra`)을 써야 한다. 지금은 샘플 핸들러가 infra를 쓰지 않아 위반이 드러나지 않는다.
- 위험도: 중간 — 첫 실제 업무 핸들러를 만들 때 `core → infra` 직접 include로 흘러가기 쉽다
- 후속: 실제 업무 핸들러를 만들 때 `core`가 인터페이스를 정의하고 `infra`가 구현해 주입하는 형태로 간다. `coding-design`의 의존 방향 규칙 참조

### [2026-09-01] 기능제거 — 「한 페이지 작성」 옵션과 행 수 제한 메커니즘을 함께 걷어냈다
- 위치: `app/ui/panels/SageResultTablePanel.*` · `app/ui/panels/SageWorkflowInputPanel.*` · `ISageWorkflowHandler`
- 설명: 견적서 전용 기능이라 제거했다. 함께 사라진 것은 「선택 행 수를 N개로 제한하고 초과 선택을 되돌리는」 범용 메커니즘이다.
- 위험도: 낮음
- 후속: 비슷한 요구가 다시 나오면 핸들러 속성(예: `GetMaxSelectableRows()`)으로 되살린다. 이전 구현은 커밋 `a259f7e`에 있다

### [2026-09-01] 보안 — 기존 DB의 관리자 계정은 강제 변경 대상이 아니다
- 위치: `app/infra/db/SqlInitializer.cpp` (`MigrateSageUserColumns`)
- 설명: `must_change_pw` 컬럼을 `DEFAULT 0`으로 추가하므로, **이미 만들어진 DB의 계정은 기존 비밀번호를 그대로 유지하고 변경을 요구받지 않는다.** 락아웃을 피하려는 의도적 선택이다. 새로 만드는 DB만 임의 비밀번호 + 강제 변경이 적용된다.
- 위험도: 낮음 — 이 베이스로 만든 배포본이 아직 없다
- 후속: 이전 배포본의 DB를 그대로 가져다 쓰는 경우가 생기면 그 계정의 비밀번호를 수동으로 교체한다

### [2026-09-01] 검증누락 — Debug|x64만 확인했다
- 위치: `SageLM.vcxproj` (Debug/Release × Win32/x64)
- 설명: 대창 코드 제거·리네임 후 `Debug|x64` 빌드와 앱 기동만 확인했다. `Release|x64`, `Debug|Win32`, `Release|Win32`은 빌드하지 않았다.
- 위험도: 낮음 — 제거 위주 변경이라 구성별 차이가 생길 요인은 적다
- 후속: 첫 배포 전에 `Release|x64`를 빌드한다
- 추가 (2026-11-27): 테스트 프로젝트 `SageLM.Tests`와 `scripts/verify.ps1`도 4개 구성 중 `Debug|x64`만 돌려봤다. 배포 Step(9)에서 `Release|x64`로 verify를 돌린다

### [2026-09-01] 미검증 — 샘플 워크플로는 입력 파일을 실제로 읽지 않는다
- 위치: `app/core/workflow/handlers/SageSampleWorkflowHandler.cpp` (`RunTask`)
- 설명: 샘플 핸들러는 입력 경로를 받아 파일명·폴더를 응답 JSON으로 되돌려줄 뿐 파일을 열지 않는다. 사이드바 → 입력 → 실행 → 결과 표 → 실행 기록 경로는 이것으로 확인되지만, **실제 파일 처리 경로(워커 스레드에서의 COM 초기화, 예외 처리, 대용량 처리)는 검증되지 않았다.**
- 위험도: 낮음 — 샘플의 목적이 배선 확인이다
- 후속: 첫 실제 업무 핸들러에서 확인한다

### [2026-09-01] 잔재 — post-build가 없는 templates/tools 폴더를 복사한다
- 위치: `SageLM.vcxproj` `<PostBuildEvent>` (4개 구성 전부)
- 설명: 대창 전용 `templates/`·`tools/`를 삭제했으나 복사 명령은 남겼다. `if exist` 가드가 있어 빌드는 깨지지 않는다. 새 업무가 같은 폴더 규약을 쓸 것으로 보고 의도적으로 남겼다.
- 위험도: 낮음
- 후속: 첫 실제 업무에서 폴더 규약을 확정하면 그때 정리한다

### [2026-09-01] 문서 — UI 스킬의 설계 근거 사례가 삭제된 화면을 가리킨다
- 위치: `.claude/skills/sagelm-ui/SKILL.md`
- 설명: 업무 용어는 일반 용어로 바꿨지만, 「D7-6」·「D7-12」처럼 **규칙이 생긴 이유를 설명하는 이력 문단**은 이제 존재하지 않는 화면에서 겪은 일을 근거로 삼는다. 근거를 지우면 규칙만 남아 왜 그런지 알 수 없게 되므로 유지했다.
- 위험도: 낮음
- 후속: 새 화면에서 같은 문제를 다시 겪으면 그 사례로 교체한다
- 추가 (2026-11-27): 본문이 「DEBT_LOG에 기록되어 있다」·「DESIGN_PLAN R1」처럼 이 저장소에 없는 SageTaechang 문서 항목을 가리킨다. 스킬 「참조」 절에 그 사실을 적어 두었다. 랩마스터 디자인(`DESIGN_PLAN`)이 생기면 해당 문단을 새 근거로 바꾼다

## 해결됨

### [2026-09-01] 보안 — 기본 관리자 비밀번호가 코드에 박혀 있었다
- 위치: `SageDefine.h` · `app/infra/db/SqlInitializer.cpp` · `app/ui/dialogs/SageLoginDlg.cpp`
- 문제였던 것: DB 초기화 시 `admin` / 고정 문자열 계정을 만들어, 이 베이스를 복사하는 모든 프로젝트가 같은 기본 비밀번호를 갖게 됐다.
- 해결: ① `SAGE_DEFAULT_ADMIN_PW` 리터럴 제거, `BCryptGenRandom`으로 14자 임의 비밀번호를 생성해 해시만 저장한다. ② 생성 직후 1회만 화면에 표시한다. ③ `SageUser.must_change_pw` 컬럼을 두고 로그인 성공 직후 변경을 강제한다 — 변경을 취소하면 로그아웃되고 로그인이 성립하지 않는다. ④ 기존 DB에는 `ALTER TABLE ADD COLUMN` 마이그레이션이 적용된다
