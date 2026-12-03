# 머지 작업 로그

작업 브랜치를 `develop`에 머지할 때마다 기록한다. 형식과 기록 시점은 `git-workflow` 스킬 「머지 작업 로그」를 따른다.
2026-11-27부터 PR 없이 에이전트가 직접 squash 머지한다.

---

> 2026-11-27 이전 기록은 베이스 저장소 **SageSDI**의 이력이다 (SageSDI `docs/decisions/PR_LOG.md`, 커밋 `2a6c179` 기준).
> SageLM은 그 시점의 SageSDI를 복사해 시작했다 (SageLM 커밋 `2d745c1`).

## [2026-11-27] main 직접 커밋 — init
- **목적**: SageSDI 베이스로 SageLM 저장소 초기화
- **변경 내용**: SageSDI 소스·문서·프로젝트 스킬 복사, `SageSDI` → `SageLM` 일괄 명칭 변경. 저장소 초기화라 `develop`이 없어 `main`에 직접 커밋했다 (사용자 지시)
- **결과**: pushed (main, `2d745c1`)

## [2026-11-27] docs/labmaster-spec
- **목적**: 랩마스터 업무 요구사항·디자인 의뢰·개발 계획 확정
- **변경 내용**: `docs/SPEC.md` 기능 명세(F1~F10, 미결 Q-1~Q-12), `docs/design/DESIGN_BRIEF.md` Claude Design 의뢰 프롬프트, 개발 계획 Step 0~9, README·DEBT_LOG·PR_LOG·RELEASE_NOTES를 SageLM 기준으로 재작성
- **결과**: merged (develop, `eec4650`)

## [2026-11-27] chore/dev-harness
- **목적**: 명세 → 계획 → 코드 → 테스트 → 검증 → 리뷰 → 기록 개발 루프를 실행 가능하게
- **변경 내용**: `SageLM.Tests` 단위 테스트 프로젝트(CppUnitTestFramework), `scripts/verify.ps1`(빌드·등록 검사·테스트), CLAUDE.md 개발 루프·앱 실행 절, 스킬 6종 보완, 공유 `.claude/settings.json`
- **결과**: merged (develop, `fe22cd7`)
- **비고**: 두 브랜치가 PR_LOG 같은 자리에 항목을 더하면 머지 충돌이 나므로 이 항목은 `docs/labmaster-spec`에 함께 넣었다

## [2026-11-27] chore/merge-loop
- **목적**: 작업 루프를 PR 없이 `develop` 머지까지 에이전트가 끝내도록 확정 (사용자 결정)
- **변경 내용**: `git-workflow`에 「develop 머지」 절차(squash → 재검증 → push → 브랜치 삭제), CLAUDE.md 루프 9단계 교체, `PR_LOG.md` → `MERGE_LOG.md`
- **검증**: verify 통과 (단위 테스트 4)

## [2026-11-27] chore/allow-merge-git
- **목적**: develop 머지 절차가 권한 확인 없이 돌도록 (사용자 승인)
- **변경 내용**: `.claude/settings.json`에 머지 절차의 git 명령 8종 허용 — checkout · add · commit · merge --squash · reset --merge · pull/push origin develop · branch -D
- **검증**: verify 통과 (단위 테스트 4)

## [2026-11-27] refactor/remove-login
- **목적**: 로그인 기능 제거 (사용자 결정 — 사용 PC 1대)
- **변경 내용**: 로그인·비밀번호 변경 다이얼로그, `core/auth`, `SageUserRepository`, 사용자 테이블·admin 생성·첫 실행 비밀번호 팝업, `RequiresLogin`, 헤더 로그인 버튼, 사이드바 「기타 > 비밀번호 변경」 삭제. 관련 문서 정리
- **검증**: verify 통과 (단위 테스트 4). DB를 지운 첫 실행에서 팝업 없이 업무 화면이 뜨는 것을 캡처로 확인

## [2026-11-27] docs/design-s1-s6
- **목적**: Claude Design S1·S6 결과 수령과 채택 결정 기록
- **변경 내용**: 목업 사본 16개 + `canvas.json`, `DESIGN_PLAN.md` 신설(제안 4건 채택, 어긋나는 지점 6곳, 적용 Step D1~D4), SPEC Q-5 확정(R-TS-9 수정), 계획 상태 갱신
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-11-27] docs/design-s2-s8
- **목적**: Claude Design S2~S8 수령과 목업 가정 결정
- **변경 내용**: 목업 사본 48개로 갱신(S1-align-proposal 제거), SPEC R-IM-6·R-PP-4·R-DN-7·R-DN-8·4.5 추가/수정과 Q-7 확정, DESIGN_PLAN 결정 7~11, 계획의 디자인 대기 표시 정리
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-11-27] docs/design-s5-block-date
- **목적**: S5 납품서 목업을 교수님 블록마다 날짜(R-DN-7)로 고친 수정본 반영 — 디자인 요청 마무리
- **변경 내용**: S5 아트보드 5개, 결정 기록(`Spec-proposals`), `canvas.json` 갱신. DESIGN_PLAN·계획의 S5 대기 표시 해제
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-11-27] feature/ledger-excel-import
- **목적**: 개발 계획 Step 1 — DB 스키마 + 엑셀 이관 (SPEC F1)
- **변경 내용**: 스키마 7테이블과 `sagelm.db`, `core/import` 이관 규칙(R-IM-2~5·7, 0.01원 정수), Excel COM 일괄 읽기, 이관 업무 핸들러와 핸들러 확장점 2개, SPEC 실측 반영(고유 품목 17,765 등), DEBT_LOG 4건 추가·3건 해결
- **검증**: verify 통과 (단위 테스트 42). 실제 원본 이관 — 선납서 35,197행 · 고유 품목 17,765 · 단가 DB 17,764, 원본 대조 불일치 0

## [2026-11-27] feature/statement-split-engine
- **목적**: 개발 계획 Step 2 — 거래명세서 분할 엔진을 `core`에서 먼저 만들고 테스트로 고정 (R-TS-4~9·14, R-CA-1~3)
- **변경 내용**: `app/core/statement/` 신설 — 규칙 검사기(엔진·화면 편집 공용), 비트셋 조합 탐색 분할 엔진, 세액 계산 유일 지점. 9월 거래명세서 6장 33줄 픽스처와 경계값·최악 시간 테스트 22개. 계획 Step 2 완료, DEBT_LOG 3건 추가
- **검증**: verify 통과 (단위 테스트 26, Step 1 머지 후 develop에서 64). 9월 33줄 → 6장 전부 300만 미만·중복 0, Debug 3ms 이하. 최악 100줄·60장 5.8초(장당 약 100ms)

## [2026-11-27] refactor/money-unit-constant
- **목적**: Step 1·2가 따로 정의한 0.01원 금액 단위 상수(100)를 하나로
- **변경 내용**: `SageMoney`·`SAGE_MONEY_UNITS_PER_WON`·`SAGE_MONEY_FRACTION_DIGITS`·`WonToMoney`를 `SageDefine.h`로 이동, `SAGE_MONEY_SCALE` 폐기. Step 1 DTO의 `__int64` 금액 필드는 그대로 둠 (같은 타입, 범위 밖)
- **검증**: verify 통과 (단위 테스트 64, 동작 변화 없음)

## [2026-11-27] feature/design-spec-d1
- **목적**: Claude Design 규격 변경 제안 4건을 앱 공통 규격으로 반영 (DESIGN_PLAN D1)
- **변경 내용**: 머리글·0번 열이 열 정렬을 따르게, 결과·실행 기록 표 열 정렬을 열 종류별로, 탭 1개면 탭 줄 숨김, 고정폭 숫자 서체 `SageLM Numeric` 3종 동봉과 표·요약 글꼴 교체, 생성 스크립트, `sagelm-ui` 규칙(정렬·고정 열 경계·탭·서체) 갱신
- **검증**: verify 통과 (테스트 64). 샘플 업무를 실행해 결과·실행 기록 표를 캡처 실측 — 머리글/셀 시작 1px 이내, 숫자 간격 동일

## [2026-11-27] feature/ledger-grid-control
- **목적**: 원장 표용 자체 그리드 컨트롤 (Step 3-A)
- **변경 내용**: `common/SageGridLayout`(열 위치·고정/스크롤·그룹 접기·적중 판정·보이는 행) · `common/SageGridSelection`(클릭·Ctrl·Shift·체크) + 테스트 15개, `ui/drawing/CSageGridCtrl`(가상 표, 고정 열 경계, 그룹 머리글, 엑셀 열 문자, 교대·선택 행, 배지·체크 표시, 정렬 요청·선택·보이는 행 알림), 캡션 굵은 글꼴 역할, `scripts/make-test-ledger-db.py`
- **검증**: verify 통과 (테스트 79). 화면 확인은 3-B

## [2026-11-27] feature/ledger-view
- **목적**: 선납서 조회 화면 (Step 3-B, SPEC F2 조회·N-1~3·N-6)
- **변경 내용**: `core/ledger`(조회 조건·요약·화면 열·표시 형식·저장소 인터페이스) + 테스트 9개, `infra/db/SageLedgerRepository`, `ui/ledger/SageLedgerLoader`(워커 3종), `SageLedgerPanel`(필터 카드·요약·선택 바·그리드·상세 줄·빈/로딩/오류), `CSageDetailLine`, 사이드바 원장·설정 재구성, 샘플 업무 제거, 전체 화면 고정
- **검증**: verify 통과 (테스트 88). 10만 행 시험 DB로 첫 표시 0.70초 · 필터 0.46초, 행 선택·필터·맨 아래 이동·그룹 접기·가로 스크롤을 앱에서 실행해 캡처 확인

## [2026-11-27] fix/close-while-workflow-running
- **목적**: 업무 처리 중 앱을 닫으면 워커가 해제된 객체·닫힌 DB를 쓰는 부채(DEBT_LOG, 위험도 높음) 해결
- **변경 내용**: `CMainFrame`이 처리 중이면 닫기(`OnClose`)를 안내 후 막고 로그오프 질의(`OnQueryEndSession`)에 FALSE를 돌려준다 (모든 업무 공통), `CSageLMView::IsWorkflowRunning`, 안내 문구 상수. 원장 조회 워커는 기존 OnDestroy 대기 유지 (사용자 결정)
- **검증**: verify 통과 (테스트 88). 원본 이관(37.2초) 중 WM_CLOSE·Alt+F4가 안내 창으로 막히고 WM_QUERYENDSESSION이 0, 완료 후 1을 돌려주고 정상 종료, 이관용 Excel 잔존 없음

## [2026-12-01] docs/spec-answers-1201
- **목적**: 미결 질문 답변 반영 (사용자 2026-12-01)
- **변경 내용**: Q-3·Q-4·Q-6·Q-9·Q-10 확정, 거래명세서는 자동 분할 없이 사용자가 나눔(R-TS-5·7·8·9·10), R-CA-2 확정, 새 미결 Q-13·Q-14, 계획의 Step 4·6·7·8 대기 조건 갱신, Step 2 자동 분할 엔진 처리 보류 기록
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-12-01] docs/q13-and-load-time
- **목적**: Q-13 확정과 첫 화면 로딩 시간 조사 예약
- **변경 내용**: SPEC Q-13 확정(290만 원까지 한 장, 넘으면 묻기)·Q-14 보류, 계획에 로딩 시간 실측표와 「다음 개발 때 구간별 측정」 할 일, DEBT_LOG 성능 항목
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-12-01] perf/ledger-first-paint
- **목적**: 선납서 첫 화면 로딩 단축 (사용자 「1초 넘게 보인다」)
- **변경 내용**: 조회 워커가 첫 묶음(100행)을 함께 읽고, 첫 화면 40행의 글자를 메모리 DC에 미리 그려 글리프 캐시를 데운다. 패널은 조회 결과로 첫 묶음을 바로 저장(`StorePage`·`ReportFirstPaint`로 정리)
- **검증**: verify 통과 (테스트 88). 임시 측정 코드로 첫 행 그려짐 886~928ms → 767~784ms (5회), 측정 코드는 머지 전에 제거

## [2026-12-01] docs/delivery-decisions
- **목적**: 납품서 결정 반영과 Step 6 계획
- **변경 내용**: SPEC R-DN-1(체크한 행·섞인 행 포함)·R-DN-5(마지막 쪽 전체 합계)·R-DN-9(앱 계산값), 계획에 Step 6(6-A 내용·파일 / 6-B 화면)
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-12-01] feature/delivery-note-engine
- **목적**: Step 6-A 납품서 내용 계산
- **변경 내용**: `app/core/delivery/` 신규 — `SageDeliveryPlanner`(상호별 파일·교수님별 블록·31줄 쪽·마지막 쪽 전체 합계·파일 이름·섞인 행 집계), `SageDeliveryPriceCheck`(단가 DB와 없음/다름 분류). 세액은 R-CA-2 계산(`CalcStatementTax`)을 그대로 쓴다. 엑셀 쓰기·저장은 6-B로 옮겼다
- **검증**: verify 통과 (테스트 106, 신규 18)

## [2026-12-01] feature/delivery-note-view
- **목적**: Step 6-B 납품서 파일·저장·화면 — 선납서에서 체크한 행으로 납품서를 만든다
- **변경 내용**: core 저장소·문서 쓰기 인터페이스와 `SageDeliveryService`(준비·발행), infra `SageDeliveryRepository`(대상 읽기·이미 발행 여부, 단가 DB 추가·갱신, 블록마다 발행 기록) · `SageDeliveryExcelWriter`(양식 51행 블록 복사·수동 쪽 나눔·.xls 저장, 같은 이름 파일은 덮어쓰지 않음) · `SageExcelApp`(이관 읽기와 공용 Excel 헬퍼). 화면: 선택 바 「납품서 만들기」, 사이드바 「문서 > 납품서」, 납품서 패널(대상 상호·미리보기 블록 카드·블록 날짜·저장 폴더·완료 표), 단가 확인 다이얼로그. 그리드에 그룹 머리글 숨김·스크롤바 숨김·클릭 토글 옵션. 엑셀 파일은 git에서 뺐다(`.gitignore`, 양식은 로컬 `SageLM/templates/`)
- **검증**: verify 통과(테스트 112). 앱 실행 — 보라매병원 2026-03 51행(교수님 2명, 49행 블록 → 2쪽): 미리보기 합계 18,739,600원, 단가 확인 8건 중 1건만 갱신 → DB 반영 확인, 발행 기록 2건(블록별 합계·품목 수), 엑셀을 Excel로 다시 열어 쪽 나눔 52·103행·번호 이어짐·마지막 쪽에만 합계·블록 날짜 수정 반영 확인. 오류 경로: 이미 발행 품목 알림, 같은 이름 파일 실패, 잘못된 날짜 인라인 오류, 양식 없음 실패. 시험 후 개발 DB는 백업으로 되돌림

## [2026-12-01] docs/step4-decisions
- **목적**: Step 4 결정 반영과 나누기
- **변경 내용**: SPEC R-QT-4(확정↔견적 선택 바)·R-QT-5(수주번호는 입력할 때)·R-RC-3(미입고로 되돌리기), 계획에 Step 4 절(4-A 상태·입고 / 4-B 행 수정 / 4-C 주문 입력)
- **검증**: verify 통과 (코드 변경 없음 — `-SkipBuild`)

## [2026-12-01] feature/ledger-status
- **목적**: Step 4-A 선납서 상태·입고 바꾸기 (R-QT-4, R-RC-1~3)
- **변경 내용**: 원장 저장소에 `UpdateStatus`·`UpdateReceived`(트랜잭션·500개씩), core `SageLedgerStatusUpdate`(동작 → 쓰기, 확정만 확인), common `SageGridIdSelection`(행↔id), 로더 갱신 워커. 선택 바 액션을 여러 개로(입고 처리·미입고로·확정으로·견적으로·납품서 만들기), 그리드 `SelectRows`, 확인 창에 확인/취소 형태(주요 버튼). 재조회 뒤 같은 id 선택 복원
- **검증**: verify 통과(테스트 120, 신규 8). 앱 실행 — 보라매병원 2026-03 51행 전체 선택으로 미입고로·견적으로·확정으로(확인 창)·입고 처리를 차례로 눌러 매번 DB 51건 반영·선택 유지·상태 칩 갱신 확인, 1920×1080 창에서 선택 바가 요약과 겹치지 않음 확인. 시험 후 개발 DB 되돌림

## [2026-12-01] fix/table-outline
- **목적**: 카드·창 안 표의 테두리를 한 가지로 (사용자 지적 — 감싼 표와 안 감싼 표가 섞여 있다)
- **변경 내용**: `CSageGridCtrl::SetOutlineVisible` — 비클라이언트 1px `#EDE8E0`. 납품서 대상 상호 표·만든 파일 표·단가 확인 창 표에 적용. sagelm-ui 표 규격에 「외곽선」 행 추가
- **검증**: verify 통과(테스트 120). 앱 실행으로 대상 상호 표·단가 확인 창 표 테두리 확인(DB 쓰기 없음)

## [2026-12-01] feature/sage-scrollbar
- **목적**: 시스템 스크롤바를 디자인 스크롤바로 (사용자 지적 「기본 스크롤이다」 → Claude Design 「Scrollbar」 아트보드)
- **변경 내용**: 공통 컨트롤 `CSageScrollBar`(두께 12·막대 3상태·트랙 반복·끌기, 위치는 `GetTrackPos`). `CSageGridCtrl`의 시스템 스크롤바 교체 — 머리글 옆 칸(그룹 줄 흰 면·열 머리글 색·아래 1px), 모서리 흰 면, 고정 열 경계선을 가로 스크롤바 줄까지. 납품서 미리보기의 `WS_VSCROLL`을 자식 스크롤바로
- **검증**: verify 통과(테스트 120). 앱 실행 — 선납서 35,197행에서 막대 끌기(2025-01-17 근처로 이동)·트랙 클릭 한 쪽 이동, 머리글 옆 칸·모서리·고정 열 경계선 픽셀 확인, 납품서 미리보기 막대·스크롤할 것 없는 표의 빈 12px 확인

## [2026-12-01] feature/ledger-row-edit
- **목적**: Step 4-B 선납서 행 추가·수정·삭제 (R-LV-5·6·9·10)
- **변경 내용**: core `SageLedgerRowEditor`(칸별 입력 규칙·원문 보존·계산 열·새 행 기본값), 날짜 검사를 common `SageIsoDate`로 옮김(납품서도 사용). 저장소 `LoadEditOptions`·`SaveRecord`(값+원문 열)·`DeleteRecords`, 삭제는 상태 바꾸기 경로(`SAGE_LEDGER_UPDATE_DELETE`). 수정 창 `SageLedgerRowDlg`, 선택 바 버튼별 켜짐 조건(늘·한 행·선택), 그리드 더블클릭 알림, 선택 바 액션 ID를 41600번대로. `CSageEdit` 안쪽 여백·세로 가운데·읽기 전용 면, `CSageComboBox` 테두리·선택 글자 그리기·글자 시작 맞춤, 경고 글자색 역할
- **검증**: verify 통과(테스트 130, 신규 11). 앱 실행 — 수정 창 「2박스」 오류(칸 테두리·인라인), 수량 3·단가 500,000 저장 → DB 공급가 1,500,000·부가세 150,000·계산서 년 원문 「처리」 보존, 저장 뒤 선택 유지·요약 갱신, 행 추가(원본 행 0·오늘·확정·미입고, 2 × 1,234.5 계산), 삭제 확인(예/아니오) 후 DB 삭제, 글자 시작 위치 실측(에디트·콤보 128~130), 1920 폭 선택 바. 시험 후 개발 DB 되돌림

## [2026-12-01] feature/order-entry
- **목적**: Step 4-C1 주문 입력 화면과 저장 (R-OR-1·3·4·5·6·7, Q-4)
- **변경 내용**: core `SageOrderNumber`(날짜 코드·일련문자 A~Z → a~z → 1, 2, …·품목 번호) · `SageOrderEntry`(줄 번호 다시 매기기·검사·레코드·합계) · `ISageOrderStore`/`SageOrderAccess`. infra `SageOrderRepository`(그날 번호·원장 중복·한 트랜잭션 저장, 레코드 쓰기는 원장 저장소 재사용). ui `SageOrderLoader`(워커) · `SageOrderPanel`(S3) · 사이드바 「원장 > 주문 입력」. 공통: `CSageGridCtrl` 칸 클릭 알림·칸 위치·행 보이기, `CSageEdit` 편집 중 상태, 선납서 `MarkDataChanged`(저장 뒤 다음에 열 때 재조회)
- **검증**: verify 통과(테스트 144, 신규 14). 앱 실행 — 첫 번호 LM261201A, 2줄 Tab 입력·합계 25,500/2,550/28,050, 저장 → DB 확정·미입고·메모 2줄 모두·원가 있는 줄만 매입수량 2, 저장 뒤 다음 번호 B, 숫자 아닌 단가·원장에 있는 수주번호는 저장 안 하고 오류 줄 표시, 선납서 재조회 35,199행. 시험 행 2건 지워 개발 DB 되돌림

## [2026-12-01] feature/order-price-suggest
- **목적**: Step 4-C2 주문 입력 품목명 자동완성 (R-OR-2)
- **변경 내용**: core `SageOrderPriceSuggest`(조각 나누기·모든 조각 포함 맞추기·굵게 표시 구간). 저장소 `ISageOrderStore::LoadPriceItems`(단가 DB 전체, 주문 화면에 들어올 때마다 워커로). 공통 컨트롤 `CSageSuggestList`(S3-main 실측, 보이는 행만 그림, 스크롤바). 주문 패널: 품목명 칸 글자 바뀜 → 목록, ↑↓·PgUp/PgDn·Enter·클릭으로 고르면 품목명·판매 단가·원가를 채우고 수량 칸으로, Esc는 목록만 닫음
- **검증**: verify 통과(테스트 149, 신규 5). 앱 실행 — 「Gibco, 2520」 → 단가 DB 17,764개 중 14건·맞는 조각 굵게·스크롤바, ↓↓ Enter → 33,000/27,400 채우고 수량 칸, 수량 3 → 공급가 99,000, Esc는 목록만 닫음, 「corning 43064」 클릭 선택 → 183,000/141,100. 저장 안 함(개발 DB 35,197행 그대로)

## [2026-12-01] feature/order-leave-confirm
- **목적**: Step 4-C3 주문 입력을 떠날 때 확인 (`S3-dialog-leave`)
- **변경 내용**: `SageMessageBoxDlg`에 세 버튼 선택(`MB_YESNOCANCEL` + 버튼 이름, `ShowSageChoiceBox`). 사이드바 `TVN_SELCHANGING` → 뷰가 주문 패널에 묻고 막는다(`WM_SAGE_SIDEBAR_SCREEN_CHANGING`). 창 닫기(`CMainFrame::OnClose`)도 같은 확인. 「저장」은 저장이 끝나면 패널이 `WM_SAGE_ORDER_LEAVE_READY`로 이동·닫기를 다시 요청. 주문 워커는 결과를 보내기 전에 바쁨 표시를 내린다(저장 직후 닫기가 「작업 중」으로 막히지 않게)
- **검증**: verify 통과(테스트 149). 앱 실행 — 품목 1건 입력 뒤 선납서 클릭 → 확인 창(목업 문구·버튼 3개), 취소 = 주문 입력에 머묾, 저장하지 않고 이동 = 선납서로·입력 비움, 저장 = 저장(LM261201A-01) 뒤 납품서로, 창 닫기 → 「창을 닫으면」 문구·「저장하지 않고 닫기」, 취소 = 안 닫힘, 버리기 = 닫힘, 저장 = 저장(LM261201B-01) 뒤 닫힘. 시험 뒤 개발 DB 백업으로 되돌림(35,197행)

## [2026-12-01] feature/confirm-order-number
- **목적**: Step 4-C4 확정할 때 빈 수주번호 붙이기 (R-QT-5)
- **변경 내용**: core `SageOrderNumberAssigner`(대상 고르기·묶기·일련문자·`Confirm` 흐름). 저장소 `LoadConfirmRows`·`ConfirmOrders`(상태 + 번호 한 트랜잭션, 500건씩). 선납서 「확정으로」 워커가 이 경로를 쓰고 결과에 붙인 건수·주문일 없는 건수, 상태바 문구. `SageOrderDefine.h` 자동완성 구분자에 들어가 있던 탭 글자를 `\t`로 고침(동작 같음)
- **검증**: verify 통과(테스트 153, 신규 4). 앱 실행 — 시험용 견적 4행(같은 날 홍교수 2·김교수 1·주문일 없음 1) + 이미 있는 LM261201A-01 → 견적 필터·전체 선택·확정으로·확인 → 홍교수 B-01·B-02(id 순), 김교수 C-01, 주문일 없는 행은 번호 없이 확정, 상태바 「4건을 확정으로 바꿨습니다 · 수주번호 3건을 붙였습니다 · 1건은 주문일이 없어…」. 시험 뒤 개발 DB 백업으로 되돌림(35,197행)

## [2026-12-01] feature/price-view
- **목적**: Step 5-A 단가 목록 보기 (R-PR-1·2)
- **변경 내용**: core `app/core/price`(`SagePriceDto` · `ISagePriceStore` · `SagePriceAccess` · `SagePriceCatalog` 검색·재고 거르기·정렬). infra `SagePriceRepository`. ui `SagePriceLoader`(워커) · `SagePricePanel`(S4 목록) · `SagePriceDetailPanel`(품목 정보, 읽기 전용) · 사이드바 「원장 > 단가」. 공통: `CSageSummaryBar::GetContentWidth`(오른쪽 붙이기)
- **검증**: verify 통과(테스트 158, 신규 5). 앱 실행 — 단가 DB 17,764개 목록, 「gibco 2520」 → 14개, 행 고르면 품목 정보(1행 · 71,000/64,600 · 재고 미입력), 판매 단가 머리글 두 번 → 내림차순 ▼, 재고 「있음」 → 0건 빈 상태. DB 쓰기 없음

## [2026-12-01] feature/price-edit
- **목적**: Step 5-B 단가 고치기·추가·삭제 (R-PR-2)
- **변경 내용**: core `SagePriceItemEditor`(입력 검사·이름 중복·되돌리기 비교). 저장소 `SavePriceItem`(추가/수정)·`DeletePriceItems`(500건씩 한 트랜잭션). 워커 저장·삭제. `SagePriceDetailPanel` 편집 폼(수정 중 표시·되돌리기·저장·오류 두 줄), `SagePricePanel` 새 품목·삭제·저장 뒤 다시 읽기·저장 안 한 수정 확인(다른 품목·새 품목·화면 이동·창 닫기). 화면 떠남 메시지를 `WM_SAGE_LEAVE_READY`로 일반화(주문 입력과 함께 씀). 공통 `CSageEmptyState`: 부모가 숨어 있을 때 액션 버튼이 배치되지 않던 문제(주문 입력 빈 상태의 「행 추가」도 안 보였다) — 자기 `WS_VISIBLE`로 판단
- **검증**: verify 통과(테스트 162, 신규 4). 앱 실행 — 단가 고침 → 「1행 · 수정 중」, 다른 행 클릭 → 확인 창 → 취소면 그대로, 저장 → DB 72,500·「2~3주」 반영·같은 행 유지, 새 품목에 이미 있는 이름(뒤 공백)·「18,4OO」 → 「…12행과 같습니다」「원가에 숫자만 입력하세요」, 고쳐 저장 → 17,765개, 그 품목 삭제 확인(예/아니오) → 17,764개, 고친 채 선납서 클릭 → 「다른 화면으로 가면」 확인 창, 빈 상태 「새 품목 추가」·주문 입력 빈 상태 「행 추가」 버튼 보임. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] feature/customer-settings
- **목적**: Step 7-A 거래처 설정 (SPEC 4.5 · R-TS-2·3·12 준비)
- **변경 내용**: core `app/core/customer`(DTO · `ISageCustomerStore` · `SageCustomerAccess` · `SageCustomerSettings` 거르기·정렬·상호 추가 검사). infra `SageCustomerRepository`(원장 상호·교수님과 `SageCompany`·`SageCustomer`를 합쳐 읽고, 이름·분할 규칙 UPSERT, 최근 거래명세서 날짜). ui `SageCustomerLoader` · `SageCustomerPanel`(`SageCompanyNamesPanel` + `SageSplitRulePanel`) · `SageCompanyAddDlg` · 사이드바 「설정 > 거래처 설정」 · 떠날 때 확인. 공통 표에 토글·메모 셀. `SAGE_ISSUED_DOC_STATEMENT` 추가
- **검증**: verify 통과(테스트 167, 신규 5). 앱 실행 — 상호 81곳 · 거래처 343곳, 가나다 순(처음엔 UTF-16LE 바이트 순이라 뒤섞였다 → core 정렬로 고침), 「고대구로」 검색, 정식명칭·약칭 칸 편집 → 「고친 칸 2」·배지 81→80, 최은서 토글 → 「켜짐 1」·「바뀜 — 저장 전」, 이름 저장 뒤에도 규칙 수정 유지 → 규칙 저장, DB `SageCompany`·`SageCustomer` 반영, 상호 추가 창 중복·정식명칭 빈 칸 오류·추가 저장. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] fix/trim-customer-names
- **목적**: 앞뒤 공백만 다른 상호·교수님이 다른 거래처로 갈리는 문제 (R-IM-8)
- **변경 내용**: 이관 열 종류 `SAGE_FIELD_NAME`(다듬은 글자) — 선납서·선수금현황의 상호·교수님. `SqlInitializer::TrimCustomerNames` — 앱 시작 때 선납서·선수금현황·발행 기록의 상호·교수님 앞뒤 공백·탭·개행을 지운다(이미 정리됐으면 바뀌는 행 없음). 주문 입력·행 수정 창은 이미 다듬고 있었다
- **검증**: verify 통과(테스트 168, 신규 1). 앱 실행 뒤 개발 DB — 공백 붙은 상호·교수님 0행(선납서·선수금현황), 행 수 그대로(35,197 · 27,253 · 단가 17,764 · 메모 18,592), 거래처 설정 상호 81→77 · 거래처 343→322, 「고대구로병원」 한 곳 125명, 최은서 1,147행. 이 정리는 의도한 결과라 개발 DB를 되돌리지 않았다

## [2026-12-02] feature/statement-writer
- **목적**: Step 7-B 거래명세서 내용·파일 (SPEC R-TS-1·2·11·12·13, R-CA-1~3)
- **변경 내용**: core `app/core/statement`에 `SageStatementDocument`(대상 품목·장 내용·문구·파일 이름) · `SageStatementPublisher`(이름 확인, 폴더에 이미 있는 이름은 다음 번호, 저장한 파일만 발행 기록) · 저장소/작성기 인터페이스와 `SageStatementAccess`. infra `SageStatementRepository` · `SageStatementExcelWriter`(양식 채우기, 긴 품목명 줄 높이, 저장 폴더 확인). 엑셀 셀 쓰기·SaveAs 도우미를 `SageExcelApp`으로 옮기고 납품서 작성기도 그것을 쓰게 했다. SPEC R-TS-12에 「폴더에 같은 이름이 있으면 다음 번호」 추가
- **검증**: verify 통과(테스트 176, 신규 8). 임시 시험 코드(커밋 안 함)로 고대구로병원 최은서 실데이터 — 대상 1,144건 → 28줄 장·` (2)` 장 저장, 같은 폴더에 다시 발행 → ` (3)`, 없는 폴더 → 「저장할 폴더가 없습니다」·발행 기록 없음·대상 그대로, 발행 뒤 대상 1,114건. 파일: 시트 1개, 사용 범위 A1:G44, 일자·귀하·일금 문구, 합계, 계좌 행 그대로. 품목명 40~175자 28행 → 16 / 22.5 / 33.75pt로 늘고 Excel 그림으로 그려 잘린 글자 없음 확인. 납품서 35품목 → 2쪽(31줄+4줄), 2쪽 머리·합계 위치 그대로. 끝난 뒤 Excel 프로세스 0. Excel이 없는 PC와 워커 스레드 경로는 확인하지 못했다(7-C). 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] feature/statement-view
- **목적**: Step 7-C1 거래명세서 화면 기본 흐름 (SPEC R-TS-1~18 중 장 나누기 조작 제외)
- **변경 내용**: SPEC R-TS-7(규칙 켜진 거래처만)·R-TS-14(꺼짐도 옮기기, 28줄만 검사)·R-TS-18(떠날 때 확인) 추가. 디자인 사본 S6 8개·규격 제안 교체. core `SageStatementBoard` + 발행 진행 알림. ui 사이드바 「문서 > 거래명세서」, `SageStatementPanel`·`SageStatementBoardPanel`·`SageStatementSheetCardPanel`·`SageStatementLoader`. 공통 `CSageRuleCheckBar`·`CSageAmountBox`, 표 체크 상자 칸·선택 표시 끄기, 요약 바 바탕색(납품서 요약 바의 아이보리 상자도 고침), `ShowSageConfirmBox`
- **검증**: verify 통과(테스트 187, 신규 11). 앱 실행(개발 DB에 고대구로병원 이름·최은서 분할 규칙을 넣고 시험) — 최은서 1,079건: 290만 초과 확인 창(나누기 → 1장, 취소 → 빈 화면), 규칙 체크 「300만 이상·28줄 초과 위반 1장」, 카드 표 28줄에서 멈춤·끝까지 스크롤. 김윤재 34건(규칙 꺼짐): 28줄+6줄 2장, 규칙 칸 「규칙 꺼짐」, 날짜 2026-13-01 → 빨간 테두리·저장 꺼짐, 체크 끄기 → 27줄·합계 61,370,100원, 다른 화면 → 「떠나기 · 취소」 확인·취소면 머묾, 폴더 고르고 「2장 저장」 → 저장 중 「1 / 2장」 → 파일 2개·발행 기록 2건(27·6품목)·결과 표·왼쪽 대상 1건으로 다시 읽음, Excel 프로세스 0. 이름 없는 거래처 → 저장 버튼 옆 이름 넣으라는 문구·저장 꺼짐. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] feature/statement-split
- **목적**: Step 7-C2 거래명세서 장 나누기 (SPEC R-TS-8·10·16·17)
- **변경 내용**: SPEC R-TS-8(조각 합치기·분모)·R-TS-16(빈 장 지우기·번호 당기기). core `SageStatementBoard`에 옮기기·나누기·장 추가/지우기·전체 켜기·미리 계산. ui 「옮기기 ▾」 메뉴·수량 나누기 창·「나눔」 표시·「장 추가」·빈 장 카드·머리 전체 체크. 공통 `CSagePopupMenu`, 표 칸 스타일 3종과 머리 체크 상자, 버튼 휴지통 아이콘, 인라인 문구 성공 종류
- **검증**: verify 통과(테스트 193, 신규 6). 앱 실행(개발 DB에 고대구로병원 이름·김윤재 분할 규칙을 넣고 시험) — 김윤재(규칙 켜짐): 90만 초과 26건 빠짐·8건 1장, 「장 추가」 → 2장, 「옮기기 ▾」 메뉴(제목·「2장으로 0」·새 장, 수량 1이라 나누기 없음) → 1장 7줄 「범위 밖」·2장 「남은 장」·권장 밖 1장. 거래처를 바꾸면 「떠나기 · 취소」 확인. 강진미(규칙 꺼짐): Sample box 10 ea 「수량 나누기…」 → 창(새 장 (2장)·옮긴 뒤 2,750·「금지 규칙 위반 없음」), 15 → 빨간 테두리·안내·나누기 꺼짐, 4 → 1장 「나눔 6/10」·2장 「나눔 4/10」, 되돌려 옮기면 10 ea 한 줄로 합쳐지고 2장은 빈 장 카드(「빈 장」·「장 지우기」·안내), 장 지우기 → 1장, 다시 4 나누고 저장 → 파일 2개(` (2)`)·발행 기록 6개/4개. 김지영: 머리 체크로 전부 끄기·켜기. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] feature/prepayment-view
- **목적**: Step 8-A 선수금현황 보기 (SPEC R-PP-1·2·5·7)
- **변경 내용**: SPEC R-PP-1(반제 메모)·R-PP-5(반제날짜)·R-PP-6(수주번호 자동완성)·R-PP-7(입금 연도 두 자리) 추가. core `app/core/prepayment`(DTO · `ISagePrepaymentStore` · `SagePrepaymentAccess` · `SagePrepaymentLedger`). infra `SagePrepaymentRepository`. ui 사이드바 「원장 > 선수금현황」(선납서 다음), `SagePrepaymentPanel` · `SagePrepaymentLoader`. 공통 `CSageFilterPillBar::SetSurfaceColor`(흰 카드 위 회색 띠 제거)
- **검증**: verify 통과(테스트 199, 신규 6). 앱 실행 — 거래처 266곳·잔액 있음 190·마이너스 41·잔액 합 2,640,077,212.6원, 고대구로 강상희 입금 27건 73,286,900원 · 반제 113건 34,392,000원 · 잔액 38,894,900원(DB 합계와 일치), 입금 날짜가 「0020-02-21」로 보여 사용자 결정으로 2000을 더해 「2020-02-21」, 「고대구로」 검색 + 「잔액 마이너스」 → 18곳 · 합 -3,865,404.3원, 밀린 행 45280 · 고대구로병원은 반제 1건 원문 그대로. 읽기만 해서 개발 DB 해시 그대로. 검색칸 안내 문구가 안 보이는 것은 선납서 품목명 칸도 같아 이번 범위 밖

## [2026-12-02] feature/prepayment-edit
- **목적**: Step 8-B 선수금 입금·반제 추가·수정·삭제 (SPEC R-PP-3·4·5·6·7)
- **변경 내용**: core `SagePrepaymentEditor`(입금 합계 ×1.1, 반제 금액 계산, 입력 검사, 원장 수주번호 후보 찾기·채우기, 단위 모으기). infra `SagePrepaymentRepository` 입금·반제 저장·삭제·수주번호 후보 읽기 — 다른 곳에서 지운 행을 수정·삭제하면 「선택한 행을 찾지 못했습니다」 오류. ui `SagePrepaymentDepositDlg`·`SagePrepaymentSettleDlg`, 표마다 수정·삭제·추가 버튼과 삭제 확인창. 공통 `CSageButton`·`CSageSummaryBar` 보강. 함께 고침: `CalcStatementTax`가 음수 공급가액에서 0.01원 틀리던 반올림(−3,000,005 → −300,000.49)을 대칭 반올림으로
- **검증**: verify 통과(테스트 210, 신규 11). 앱 실행(아주대 · 김소희) — 입금 추가(합계 ×1.1 자동)·수정, 반제 추가(수주번호 후보 ↓·Enter로 채움, 금액 계산, 잘못된 날짜 오류), 이관 반제 수정(날짜 원문·단위 소문자 유지), 입금·반제 삭제(확인창) — 화면 합계·DB 반영 확인. 앱 밖에서 지운 입금 행을 삭제·수정 → 두 경우 모두 오류창. 시험 중 고친 것: 단위 「ea」→「EA」 말없이 저장(콤보 배치 뒤 글자 다시 넣음 — 공통 원인은 DEBT_LOG), 후보 목록 겹쳐 그림, 금액 띠 「합계」 잘림, 저장 뒤 요약 라벨 잘림. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] fix/combo-keep-text
- **목적**: 드롭다운 콤보가 크기를 맞출 때 글자를 목록의 비슷한 항목으로 바꾸는 문제 (단위 「ea」가 「EA」로 저장됨)
- **변경 내용**: `CSageComboBox::OnSize`가 편집 칸 글자와 선택 범위를 기억했다가, 크기 처리 뒤 글자가 바뀌었으면 되돌린다. 원인은 `ApplyFieldHeight`가 아니라 `WM_SIZE` 기본 처리였다(첫 시도로 확인)
- **검증**: verify 통과(테스트 210). 앱 실행 — 선납서 LM2610072-01(단위 ea) 행 수정 창: 고치기 전 「EA」로 보이고 저장하면 DB가 「EA」, 고친 뒤 「ea」로 보이고 저장해도 「ea」. 선수금 반제 수정 창 단위 「ea」 그대로. 주문 입력 화면은 확인 안 함. 시험 뒤 개발 DB 백업으로 되돌림

## [2026-12-02] docs/step9-plan
- **목적**: Step 9(엑셀 내보내기 · Release 빌드 · 배포) 세부 계획과 내보내기 규칙 확정
- **변경 내용**: SPEC R-EX-1(필터 결과 전체, 체크 무관)·R-EX-2(선납서 32열·원문)·R-EX-3(선수금현황은 잔액 목록만) — 사용자 결정. 계획 문서에 Step 9 절(9-A 선납서 → 9-B 단가·선수금현황 → 9-C 배포 zip), 완료 기준, 조사 사실, 리스크 6·7(칸 단위 COM 쓰기 속도, MFC DLL 배포)
- **검증**: 문서만 바꿈 — verify 대상 아님

## [2026-12-02] feature/ledger-export
- **목적**: Step 9-A 선납서 엑셀 내보내기 (F10 · R-EX-1 · R-EX-2)
- **변경 내용**: core `SageLedgerExport`(필터 결과 id를 500개씩 읽어 32열 표로 — 원문 우선, 금액·수량 숫자, 날짜 열은 날짜, 이익률은 `(공급가-원가)/원가`, 그 사이 지운 행은 건너뜀)·`ISageTableWriter`·`SageExportAccess`. infra `SageExcelTableWriter`(새 통합 문서, 1,000행씩 2차원 배열 쓰기, 글자 칸 `'` 접두, 이익률 `0%` 서식, 열 너비 맞춤, `.xlsx` 저장) — 열 문자·형식 지정 저장을 `SageExcelApp`으로 옮겨 이관 읽기와 같이 씀. ui 선납서 선택 바 「엑셀 내보내기」 → 저장 창(기본 `선납서 (YYYY-MM-DD).xlsx`) → 워커 → 상태 표시줄 「N행을 내보냈습니다 · 초」. 내보내는 동안 창 닫기 막음
- **검증**: verify 통과(테스트 218, 신규 8). 앱 실행(실데이터) — 필터 없음 35,197행 · A~AF 32열 15.68초, 품목명 `Corning` 화면 972건 = 파일 972행 1.67초, 내보내는 동안 화면 응답 최대 8ms, 끝난 뒤 Excel 0, 내보내는 중 창 닫기 → 「처리 중에는 닫을 수 없습니다」 뒤 앱 유지. 원본 시트와 칸 비교(수주번호로 짝지은 32,338행 × 32열): 다른 칸은 원본 `#VALUE!` 1칸(글자로 나감)과 원본 Z가 손 입력 값인 6행뿐. 시험 중 고친 것: 날짜 칸 `#######`(열 너비 맞춤), 이익률 글자 → 숫자·`0%`, 내보내는 중 앱 종료 위험(닫기 막음). 시험 파일이 두 번 원본 폴더에 저장돼 저장소 밖 스크래치로 옮김. 개발 DB 해시 시험 전과 같음

## [2026-12-02] feature/price-prepayment-export
- **목적**: Step 9-B 단가·선수금현황 엑셀 내보내기 (F10 · R-EX-1 · R-EX-3)
- **변경 내용**: core `SagePriceExport`(품목명·판매 단가·원가·재고 유무·납기·재고 예상 날짜)·`SagePrepaymentExport`(상호·교수님·입금 합·반제 합·잔액)·공용 `SageExportCells`(선납서 내보내기도 옮김). ui 공용 `SageExportRunner`(워커 쓰기, 작업 수로 창 닫기 막기)·`SageExportFileDialog`(저장 창·상태 문구, 선납서도 이걸 씀). 단가 선택 바 끝, 선수금현황 잔액 목록 검색 줄 끝에 「엑셀 내보내기」. 9-A의 선납서 전용 문구 상수를 공용 이름(`SAGE_UI_EXPORT_*`)으로 바꿈
- **검증**: verify 통과(테스트 222, 신규 4). 앱 실행(실데이터) — 단가 전체 17,764행 3.51초, `corning` 화면 249 = 파일 249. 선수금현황 전체 266곳 · 잔액 합 2,640,077,212.6원, `고려대` 화면 66곳 · 526,645,465.2원 = 파일. 머리 행·시트 이름 확인, 상호 `45279`는 글자로 남음. 선납서 `Corning` 972행 다시 확인(저장 창 공용화 뒤). 끝난 뒤 앱이 띄운 Excel 0. 개발 DB 해시 시험 전과 같음. 내보내는 중 창 닫기는 이번에 따로 시험하지 않음(9-A에서 시험한 같은 장치에 연결)

## [2026-12-02] feature/release-package
- **목적**: Step 9-C 배포 묶음 (Release|x64 · 런타임 DLL · zip)
- **변경 내용**: `scripts/package.ps1` — Release verify → `deploy\SageLM\`에 `SageLM.exe`·`templates\*.xls`·`mfc140u.dll`·`msvcp140.dll`·`vcruntime140.dll`·`vcruntime140_1.dll`(VS 재배포 폴더 VC145) → `deploy\SageLM-YYYYMMDD.zip`. DB는 넣지 않음
- **검증**: Release verify 통과(테스트 222). zip을 저장소 밖에 풀어 실행 — DLL 4개 묶음 폴더에서 불러옴, 빈 DB 생성, 「엑셀 이관」 35,197행 32.9초, 납품서 1개·거래명세서 1장 생성(풀어 둔 폴더 안), 기동 → 첫 행 1.54~1.60초. 깨끗한 PC 시험은 못 함. 개발 DB·원본 폴더 손대지 않음

## [2026-12-02] docs/release-notes-v1.0
- **목적**: 첫 `main` 릴리스 v1.0의 변경 내역 기록 (사용자 지시, 버전은 사용자 결정)
- **변경 내용**: `RELEASE_NOTES.md`에 v1.0 — 기능 10개 묶음(F1·F2·F3·F8·F9·F10·주문 입력·단가·거래처 설정·배포 묶음), 개선·버그, 알려진 한계(깨끗한 PC 미시험·Q-14 자동 반제·Q-11 재고 칸·검색칸 안내 글)
- **검증**: 문서만 바꿈 — verify 대상 아님. 릴리스 머지 뒤 `main`에서 verify

## [2026-12-02] feature/default-split-rule
- **목적**: 고대구로병원 최은서 교수님 거래명세서 분할 규칙을 기본으로 켠다 (SPEC R-TS-3, 사용자 지시)
- **변경 내용**: SPEC R-TS-3에 기본 켜짐 추가. `SqlInitializer::SeedDefaultSplitRules` — 앱을 켤 때 `SageCompany`에 `고대구로병원`, `SageCustomer`에 `최은서 · 켜짐`을 **없을 때만** 넣는다(`ON CONFLICT DO NOTHING`). 사용자가 끈 규칙은 다시 켜지 않는다. 정식명칭·약칭은 넣지 않음(사용자 결정)
- **검증**: verify 통과(테스트 222 — infra DB 초기화는 단위 테스트 대상 밖이라 앱으로 확인). 실행 파일 사본으로 — 빈 DB: 규칙 1건 켜짐, 개발 DB 사본: 켜짐, 끈 뒤 다시 실행: 꺼짐 그대로. 거래처 설정 「켜짐 1」, 거래명세서 고대구로병원 · 최은서 선택 → 290만 원 초과 질문 창. 개발 DB 해시 그대로

## [2026-12-03] fix/ledger-filter-controls
- **목적**: 선납서 화면 컨트롤 결함 수정 (사용자 지적: combo 깨짐·글자 치우침, pill 계단 현상, 요약 줄과 「전체 선택」 겹침)
- **변경 내용**: `CSageComboBox` — 기본 combo가 WM_PAINT 밖에서 다시 그린 뒤 바로 앱이 다시 그린다(`WindowProc`·CBN 반사). 펼침 목록 높이를 항목 높이 × 최대 12개로 잡는다(`CBN_DROPDOWN`) — 공용 컨트롤 v6 manifest가 없어 목록 높이가 2px이던 기존 결함(v1.0 포함, 앱 전체 combo). 선납서 상호·교수님 combo 테두리 켬. pill은 GDI+ 안티앨리어싱(`SageUiResources`가 GDI+ 시작·종료). 선택 막대 「전체 선택」은 `CSageOptionCheck`(단가 등 공통). 선납서는 「전체 선택」을 표 그룹 줄의 상태·입고 열 위로 옮기고(`CSageGridCtrl::SetGroupRowCheckLabel`, 모두 선택된 상태에서 누르면 해제, 선택 상태와 체크 동기화), 건수 글자를 버튼과 분리해 좁은 창에서는 건수를 요약 줄 끝에·버튼을 다음 줄에 둔다
- **검증**: verify 통과(테스트 222). 실제 화면 캡처(CopyFromScreen·CAPTUREBLT, 자기 프로세스만): combo 처음·오버·펼침·닫힘·선택·포커스 해제에서 글자 가운데, 실제 클릭으로 목록 12개 표시, 전체 선택 두 번 클릭 → 갈색 체크/해제, 창 최대화·1600·1280에서 겹침 없음. 헤더 윗부분 잘림은 재현 못 함(사용자에게 상태 문의). 개발 DB 손대지 않음(사본 사용)

## [2026-12-03] feature/import-refresh
- **목적**: 엑셀 이관 뒤 다른 화면이 옛 데이터를 보여 주던 문제 해결, 메뉴 이름을 「엑셀 불러오기」로 (사용자 지시, SPEC F1 변경 이력)
- **변경 내용**: `ISageWorkflowHandler::ChangesStoredData` 추가(이관 핸들러 TRUE). 작업이 끝나면 작업 영역이 `WM_SAGE_LEDGER_DATA_CHANGED`를 올리고, 뷰가 선납서·거래명세서(상호 목록)·선수금(수주번호 후보)을 「다음에 열 때 다시 읽기」로 표시. 주문 저장 때도 같은 메시지라 거래명세서·선수금이 함께 새로 읽는다. 화면 문구 6개(`엑셀 불러오기`·`불러오기 실행`·완료·재실행 확인·오류 2) + 선수금 빈 화면 안내
- **검증**: verify 통과(테스트 222). 빈 DB 사본으로 — 선납서 0건·거래명세서 상호 0개를 먼저 연 뒤 불러오기(36.7~39.2초, 「엑셀 불러오기가 완료되었습니다.」) → 선납서 35,197건, 거래명세서 상호 77개. 선수금 후보 갱신은 코드로만 확인. 개발 DB는 이번 시험에서 쓰지 않음 (앞선 UI 시험 스크립트가 도우미의 `$exe` 변수에 덮여 개발 DB로 실행됐던 것을 발견 — 표 내용은 백업과 해시 동일, 기본 분할 규칙 2행만 추가됨)

## [2026-12-03] fix/statement-single-professor
- **목적**: 거래명세서에서 상호만 고르면 교수님 칸이 빈 채로 남아 데이터가 안 나오는 것처럼 보이던 문제 (사용자 QA, SPEC R-TS-19 추가)
- **변경 내용**: `SageStatementPanel::OnCompanyChanged` — 교수님이 한 명뿐이면 그 교수님을 고르고 `OnProfessorChanged`로 대상 품목을 바로 불러온다. 둘 이상이면 그대로 빈 칸
- **검증**: verify 통과(테스트 222). 개발 DB 사본으로 상호 77곳을 차례로 고름 → 교수님 1명인 62곳은 자동 선택(BGF에코바이오 대상 11건·1장), 2명 이상 15곳은 빈 칸 유지(고대구로병원 확인). 앞선 거래처의 상태 표시줄 글자가 상호를 바꿔도 남는 것을 봄 — 이번 변경 전부터 있던 동작이라 손대지 않음

## [2026-12-03] fix/statement-status-reset
- **목적**: 거래명세서에서 상호를 바꿔도 상태 표시줄에 앞 거래처의 「대상 품목 N건」이 남던 문제 (사용자 지시)
- **변경 내용**: `SageStatementPanel::OnCompanyChanged`가 화면을 비울 때 상태 표시줄을 「대기 중」으로 되돌린다 — 분할 질문에서 취소할 때(`AskSplit`)와 같은 방식. 교수님 자동 선택으로 불러오면 불러온 결과 글자로 바뀐다
- **검증**: verify 통과(테스트 222). 개발 DB 사본: 계명대동산병원 다음 고대구로병원(교수님 여럿)을 고르면 상태 표시줄 「대기 중」

## [2026-12-03] fix/gdiplus-round-shapes
- **목적**: pill 말고도 남아 있던 GDI 둥근 도형(배지·태그·아이콘 원·빈 화면 아이콘 상자·상태 점·라디오)의 계단 가장자리 정리 (사용자 지시)
- **변경 내용**: `SageUiStyle::DrawRoundRect`·`DrawEllipse` 추가 — GDI+ 안티앨리어싱, `PixelOffsetModeHalf`, 테두리는 선 두께의 절반만큼 안쪽에 그려 GDI와 같은 칸을 차지. `RoundRect`/`Ellipse` 14곳(배지·빈 화면·표 배지/태그/라디오·안내 상자/아이콘·목록 배지·메시지 상자 아이콘·규칙 막대 배지/아이콘·상태 카드 점/아이콘·검색 돋보기)과 pill을 이 함수로 바꿈. pill 전용 `DrawPillShape`와 `SAGE_PILL_ARC_*` 삭제, `SAGE_ARC_*` 추가. **앞서 넣은 pill의 결함도 고침**: 픽셀 중심을 0.5 어긋나게 잡아 1px 테두리가 연한 색으로 2px에 번져 있었다(실측 위 테두리 (237,234,230) 두 줄 → 고친 뒤 (220,214,205) 한 줄)
- **검증**: verify 통과(테스트 222). 같은 순서의 화면 순회를 바꾸기 전·후 빌드로 찍어 비교(개발 DB 사본·빈 DB 각 11~12화면): 다른 픽셀은 도형 둘레에만 있고 글자·배치는 그대로. 화면 전환 왕복(선납서→…→선납서, 선수금→…→선수금)은 상태 표시줄 글자 말고 0px 차이. 분할 질문 상자의 아이콘 확인. 상태 카드와 분할 대화상자의 라디오는 v1.0 실행 파일(두 곳 그리기 코드 동일)과 비교해 뒤에 확인함: 빈 DB 사본 불러오기 중 점(8px)·완료 아이콘(14px)·「수량 나누기」 라디오(16px)·「새로 만듦」 배지 — 크기·위치 같고 둘레만 안티앨리어싱. 원 아이콘은 GDI+ 특성상 0.1~0.3px 오른쪽·아래로 치우침(실측)

## [2026-12-03] docs/release-notes-v1.1
- **목적**: `main` 릴리스 v1.1의 변경 내역 기록 (사용자 지시)
- **변경 내용**: `RELEASE_NOTES.md`에 v1.1 — v1.0 뒤 develop 7개 커밋(기본 분할 규칙·교수님 자동 선택·불러오기 뒤 새로 읽기·메뉴 이름·둥근 도형 GDI+·선납서 전체 선택 위치·combo 목록 높이와 글자·상태 표시줄 초기화), 알려진 한계는 v1.0과 같음
- **검증**: 문서만 바꿈 — verify 대상 아님. 릴리스 머지 뒤 `main`에서 verify

## [2026-12-03] fix/ledger-header-and-selection-row
- **목적**: 선납서 헤더 그룹 밑줄이 경계(입고|날짜·품목명|수량·합계|선납년)에서 끊겨 깨져 보이던 문제, 행을 선택하면 버튼 줄이 아래로 내려가며 표가 밀리던 문제 (사용자 지적, 고치는 방식은 사용자 결정)
- **변경 내용**: `CSageGridCtrl::DrawGroupRow` — 그룹 라벨이 있으면 그룹 줄 하단 1px `#C9BFB1`을 표 전체 폭에 한 줄로 긋고, 그룹별 안쪽 밑줄은 없앰(`DESIGN_PLAN` 규격 갱신). `CSageSelectionBar::GetAllSelectedContentWidth` 추가 — 선납서는 버튼 줄을 둘째 줄로 내릴지를 「모두 선택했을 때」 폭으로 정해, 선택 건수 글자가 늘어도 배치가 바뀌지 않는다
- **검증**: verify 통과(테스트 222). 개발 DB 사본, 창 1920×1080: 처음부터 버튼이 둘째 줄, 「전체 선택」 클릭 전·후 버튼 줄·머리글 위치 그대로(바뀐 픽셀은 건수 글자·버튼 사용 가능 색·체크·행 색뿐), 다시 눌러 해제하면 처음 화면과 0px 차이. 그룹 밑줄은 입고|날짜·품목명|수량(고정 열 세로선과 맞닿음)·합계|선납년에서 끊김 없음

## [2026-12-03] docs/release-notes-v1.1-update
- **목적**: v1.1 릴리스에 선납서 머리글 밑줄·버튼 줄 수정을 포함 (사용자 지시 — 사소한 수정이라 v1.1 태그를 옮겨 덮어씀)
- **변경 내용**: `RELEASE_NOTES.md` v1.1 버그 항목에 2건 추가
- **검증**: 문서만 바꿈 — 릴리스 머지 뒤 `main`에서 verify

## [2026-12-03] fix/remove-default-split-rule-seed
- **목적**: 저장소 공개 전 실제 거래처 실명 제거 (사용자 결정). 앞서 커밋 이력 전체에서 실명을 예시 이름 `최은서`로 바꿔 develop·main·v1.0·v1.1을 강제 push했고, 이대로면 앱이 예시 이름 거래처·규칙을 고객 DB에 넣으므로 기본값을 없앤다
- **변경 내용**: SPEC R-TS-3에서 기본 켜짐 삭제(9장 이력 추가). `SqlInitializer::SeedDefaultSplitRules`와 SQL 삭제 — 앱이 넣는 기본 분할 규칙 없음. v1.1로 이미 켜진 고객 DB의 규칙은 건드리지 않는다
- **검증**: verify 통과(테스트 222). 실행 파일 사본을 빈 DB로 실행 — `SageCompany` 0행, `SageCustomer` 0행

## [2026-12-03] docs/release-notes-v1.1-seed-removal
- **목적**: v1.1 릴리스에 기본 분할 규칙 삭제를 포함 (사용자 지시 — v1.1 태그를 옮겨 덮어씀)
- **변경 내용**: `RELEASE_NOTES.md` v1.1 기능에서 「기본 분할 규칙 켜기」 항목 삭제
- **검증**: 문서만 바꿈 — 릴리스 머지 뒤 `main`에서 verify

## [2026-12-03] docs/readme-korean
- **목적**: 채용 검토자가 기술 역량과 검증 근거를 확인할 수 있게 README를 한국어로 새로 작성 (사용자 지시)
- **변경 내용**: `README.md` 전면 개정 — 개요, 핵심 엔지니어링 4건(근거 링크), 기능, 구조(Mermaid), 에이전트 하네스 통제 수준과 한계, 테스트·실행 방법, 남은 일. 고객사·거래처 실명은 넣지 않음
- **검증**: 문서만 바꿈 — 작성 중 verify 통과(테스트 222), README 상대 링크 27개 존재 확인

## [2026-12-03] docs/readme-concise
- **목적**: README를 채용 포트폴리오용으로 간결하게 재구성 (사용자 지시)
- **변경 내용**: 핵심 엔지니어링 3개·하네스 통제 4개·한계 3개로 압축, Features 섹션과 긴 표 제거, 구조도 단순화. 저장소 비공개 상태에 맞게 공개 관련 문구 수정
- **검증**: 문서만 바꿈 — README 상대 링크 존재 확인

## [2026-12-03] docs/readme-loop-diagram
- **목적**: README의 개발 루프를 실패 복귀가 보이는 다이어그램으로 교체 (사용자 지시)
- **변경 내용**: 에이전트 기반 개발 섹션의 한 줄 흐름을 Mermaid 루프(사람·에이전트·스크립트 구분, 실패 복귀 4개)로 교체. 강제 게이트가 `package.ps1` 하나임을 명시
- **검증**: 문서만 바꿈

## [2026-12-03] docs/readme-loop-image
- **목적**: README 개발 루프를 참조 Loop Design 스타일 이미지로 교체 (사용자 지시)
- **변경 내용**: `docs/images/loop-design.svg` 추가 — 사람·Main·스크립트 구분, 착수·구현·테스트·기록·통합·릴리스 그룹, 실패 복귀 경로. README의 Mermaid 루프를 이 이미지로 교체
- **검증**: 문서만 바꿈 — 브라우저에서 SVG 렌더링 확인

## [2026-12-03] docs/readme-screenshots
- **목적**: README에 앱 화면 캡처 추가 (사용자 지시)
- **변경 내용**: `docs/images/screen-ledger.png`(원장), `screen-statement.png`(거래명세서 장 나누기·규칙 위반) 추가, 개요 아래에 배치. 고객 데이터 노출을 막으려고 같은 스키마의 가상 데이터 DB로 띄워 캡처
- **검증**: 문서만 바꿈 — 캡처 이미지에 실제 거래처·품목이 없는지 육안 확인
