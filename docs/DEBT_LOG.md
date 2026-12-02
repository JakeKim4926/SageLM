# 기술부채 로그 (DEBT_LOG)

이번 작업 범위 밖이라 남겨둔 위험 요소를 기록한다. 즉시 해결이 아니라 추적이 목적이다.
해결한 항목은 `## 해결됨` 섹션으로 옮긴다.

> `[2026-09-01]` 항목은 베이스 SageSDI에서 물려받은 부채다. 「확장점미비」·「계층위반위험」은 개발 계획 Step 1·3에서 처음 실제로 부딪힌다.

## 열린 항목

### [2026-12-02] 범위 — 선수금 입금·반제 수정의 남은 것
- 위치: `app/ui/panels/SagePrepaymentPanel.cpp` · `app/ui/dialogs/SagePrepaymentSettleDlg.cpp` · `app/infra/db/SagePrepaymentRepository.cpp`
- 설명: ① 행을 지워도 이관 때 그 행에 붙은 셀 메모(`SageCellMemo`)는 남는다 — 이 테이블은 앱 어디에서도 읽지 않고, 원장 행 삭제도 같다 ② 원장 수주번호 후보(33,025건)는 화면을 처음 열 때 한 번 읽는다 — 그 뒤 원장에 생긴 번호는 앱을 다시 켜야 나오고, 읽기에 실패하면 안내 없이 후보만 안 나온다 ③ 반제 창 금액 띠 숫자는 목록 반굵은 글꼴(9.8pt) — 디자인 12px과 실측 비교 안 함, 폭 488에 세 금액이 들어가는지는 7,180,000.3원 행으로만 확인 ④ 다른 곳에서 지운 행을 수정·삭제하면 「선택한 행을 찾지 못했습니다」 오류는 뜨지만 목록은 저절로 새로 읽지 않는다(앱 시험으로 확인)
- 위험도: 낮음
- 후속: ①은 셀 메모를 화면에 띄울 때 원장과 함께, ②④는 원장 갱신 연동·다중 사용자가 생기면, ③은 S2 디자인 점검 때

### [2026-12-02] 범위 — 거래처 설정 화면의 남은 것
- 위치: `app/ui/panels/SageCompanyNamesPanel.cpp` · `SageSplitRulePanel.cpp` · `SageCompanyAddDlg.cpp`
- 설명: ① 상호 추가 창의 정식명칭 칸 안내 글(cue banner)이 보이지 않는다(테마를 끈 에디트) ② 「상호 추가」 버튼 폭 112는 목업 실측 없이 정한 값 ③ 「정식명칭 없음 N」 배지는 개수만 보여 주고 누르면 거르지 않는다 ④ 원장 상호 표기는 고칠 수 없다(원장 행과 이어지는 열쇠) ⑤ 검색칸 안내 글이 비어 보인다(단가 화면과 같은 공통 컨트롤)
- 위험도: 낮음
- 후속: S7 디자인 점검 때

### [2026-12-01] 범위 — 단가 화면의 남은 것
- 위치: `app/ui/panels/SagePricePanel.cpp` · `SagePriceDetailPanel.cpp`
- 설명: ① 불러오는 중 카드(`S4-loading`) 없이 상태바 문구만 ② 재고 pill 칸 폭 280(`SAGE_PRICE_STOCK_PILLS_WIDTH`)은 목업 실측 없이 정한 값 — pill은 왼쪽부터 그려지므로 남는 칸은 빈다 ③ 재고 예상 날짜 칸의 달력 아이콘 없음 ④ 검색어와 재고 조건을 함께 걸어 0건이면 빈 상태 문구가 검색어만 말한다 ⑤ 엑셀 내보내기 버튼 없음(Step 9) ⑥ 선택 바 「N건 중」 숫자에 천 단위 쉼표가 없다(선납서와 같은 공통 컨트롤) ⑦ 새 품목을 저장했는데 지금 검색·재고 조건에 안 맞으면 목록에 안 보이고 품목 정보도 비워진다 ⑧ 숫자 오류 문구가 목업처럼 섞인 글자(「O」)를 짚어 주지 않는다 ⑨ 선택 바 「새 품목」「삭제」에 아이콘이 없다(선택 바 공통 컨트롤이 아이콘을 받지 않음) ⑩ 되돌리기 버튼 폭 112(`SAGE_PRICE_REVERT_BUTTON_WIDTH`)는 목업 실측 없이 정한 값
- 위험도: 낮음
- 후속: ⑤는 Step 9, 나머지는 S4 디자인 점검 때

### [2026-12-01] 패턴 불일치 — 「확정으로」만 주문 저장소 경로를 탄다
- 위치: `app/ui/ledger/SageLedgerLoader.cpp` (`RunLedgerUpdateWorker`) · `SageLedgerStatusUpdate::Apply`
- 설명: 확정은 수주번호를 함께 붙여야 해서 워커가 `SageOrderNumberAssigner::Confirm`(주문 저장소)으로 보낸다. 나머지 바꾸기는 `SageLedgerStatusUpdate::Apply`(원장 저장소). 그래서 `Apply`의 `CONFIRM` 분기는 앱에서 쓰이지 않고 테스트만 부른다. 확정 묶음 기준(주문일+상호+교수님)은 사용자 결정이지만 고객 실데이터로 확인하지 않았다
- 위험도: 낮음
- 후속: 바꾸기 종류가 더 늘면 「종류별 처리」를 core 한 곳(예: 원장·주문 저장소를 함께 받는 함수)으로 모은다

### [2026-12-01] 범위 — 주문 입력 화면의 남은 것
- 위치: `app/ui/panels/SageOrderPanel.cpp`
- 설명: ① ~~단가 DB 자동완성 없음~~ — 4-C2에서 해결 (2026-12-01). 남은 가정: 한 번에 8행(`SAGE_SUGGEST_MAX_VISIBLE_ROWS`)은 목업 실측 없이 정한 값, 맞는 후보를 모두 목록에 둔다(짧은 입력이면 수천 건 — 그리는 것은 보이는 행만) ② ~~떠날 때 확인 없음~~ — 4-C3에서 해결 (2026-12-01). 남은 것: Windows 종료·로그오프(`OnQueryEndSession`)는 묻지 않는다, 저장하는 동안 다른 화면을 누르면 아무 말 없이 머문다 ③ 지우기 칸은 아이콘 대신 글자 「지우기」 ④ 저장 중 카드(`S3-loading`) 없이 상태바 문구와 저장 버튼 끄기만 ⑤ 판매 단가·원가 칸은 손으로 입력한 글자 그대로 보인다(10000 → 10,000 표시 안 함). 자동완성으로 채운 값과 공급가 열은 형식을 맞춘다 ⑥ 상호·교수님 목록은 원장에서 읽는다(거래처 설정 S7 전) ⑦ 일련문자는 화면을 열 때·날짜를 바꿀 때·저장 뒤에 읽는다. 그 사이 다른 곳에서 같은 번호를 쓰면 저장 때 원장 중복 검사가 막는다
- 위험도: 낮음
- 후속: ③④⑤는 S3 디자인 점검 때, ⑥은 Step 8(거래처 설정)

### [2026-12-01] 범위 — 행 수정 창의 남은 것
- 위치: `app/ui/dialogs/SageLedgerRowDlg.cpp` · `SageLedgerPanel`
- 설명: ① 행 추가한 새 행이 지금 필터 밖이면(날짜·상호) 저장 뒤 선택이 비고 화면에 안 보인다 ② ~~수주번호 자동 부여 없음~~ — 4-C4에서 「확정으로」 할 때 견적 행에 붙인다 (2026-12-01). 행 추가 창에서 바로 `확정`으로 넣은 행은 번호가 빈 채로 남는다 ③ 여러 줄 칸 위아래 여백 6(`SAGE_EDIT_MULTILINE_PAD_Y`)은 목업 실측 없이 정한 값 ④ 날짜 칸 달력·삭제 휴지통 아이콘 없음 ⑤ 선택 바 버튼 8개 — 1920 폭에서 확인, 그보다 좁으면 요약과 겹칠 수 있다 ⑥ 선납서 필터 콤보는 여전히 테두리가 없다(이번에 고친 `SetFrameVisible`은 수정 창에만 켰다)
- 위험도: 낮음
- 후속: ①은 저장 뒤 「필터 밖이라 안 보입니다」 안내를 검토, ②는 4-C, ⑥은 필터 카드를 손볼 때 켠다

### [2026-12-01] 디자인 공백 — 콤보 드롭다운·엑셀 이관 목록 표는 시스템 스크롤바 · 트랙 누름 반복 간격은 가정값
- 위치: `CSageComboBox`·`CSageFilterComboBox` 드롭다운 목록 · `CSageListCtrl`(엑셀 이관 결과·실행 기록) · `CSageScrollBar`(`SAGE_SCROLLBAR_REPEAT_DELAY_MS` 400 · `_INTERVAL_MS` 50)
- 설명: 새 스크롤바는 직접 그리는 표(`CSageGridCtrl`)와 미리보기에만 붙였다. 시스템 컨트롤 안의 스크롤바는 시스템이 그려서 그대로다. 트랙을 누르고 있을 때 반복 시작·간격은 실측 없이 정한 값이다
- 위험도: 낮음
- 후속: 해당 화면을 손볼 때 바꾼다. 반복이 너무 빠르거나 느리다는 말이 나오면 시스템 값(`SPI_GETKEYBOARDDELAY`)을 읽도록 바꾼다

### [2026-12-01] 가정 — 납품서 쪽마다 「일금」은 교수님 블록 전체 합계
- 위치: `app/infra/office/SageDeliveryExcelWriter.cpp` (`WritePage`)
- 설명: R-DN-5는 물품대·세액·합계만 마지막 쪽에 두라고 정했다. 머리의 「일금 ○○원정」은 정하지 않아, 블록이 여러 쪽이면 쪽마다 같은 블록 전체 합계를 적었다
- 위험도: 낮음
- 후속: 고객이 앞 쪽 일금을 비우길 원하면 `WritePage`에서 마지막 쪽에만 쓴다

### [2026-12-01] 임시구현 — 납품서 저장 폴더를 기억하지 않는다 · 상호에 파일 이름 금지 글자가 있으면 저장 실패
- 위치: `app/ui/panels/SageDeliveryPanel.cpp` (`m_strFolder`) · `SageDeliveryPlanner::BuildFileName`
- 설명: 앱을 다시 켜면 저장 폴더를 다시 골라야 한다. 상호에 `\ / : * ? " < > |`가 있으면 Excel 저장이 실패로 표시된다(실DB 상호에는 없음 — 확인 안 함). 같은 이름 파일이 있으면 덮어쓰지 않고 실패로 표시한다
- 위험도: 낮음
- 후속: 설정 저장소가 생길 때(거래처 설정 Step 5) 폴더를 기억한다. 금지 글자가 실제로 나오면 이름을 고친다

### [2026-12-01] 미검증 — 납품서 쓰는 중 Excel이 멈추면 화면이 계속 「쓰는 중」
- 위치: `app/ui/delivery/SageDeliveryLoader.cpp` · `SageDeliveryExcelWriter`
- 설명: Excel COM 호출에 제한 시간이 없다. 열려 있는 Excel 창의 대화상자 등으로 응답이 없으면 워커가 끝나지 않고 앱 종료도 막힌다(처리 중 종료 방지). 이관 워커와 같은 구조다
- 위험도: 중간
- 후속: 실제로 겪으면 COM 호출 제한 시간 또는 취소를 넣는다

### [2026-12-01] 가정 — 납품서 묶는 순서와 단가 비교의 경계
- 위치: `app/core/delivery/SageDeliveryPlanner.cpp` · `SageDeliveryPriceCheck.cpp`
- 설명: SPEC에 없는 경계를 이렇게 정했다. ① 파일·블록·품목 순서는 선납서에서 체크한 순서(화면 정렬)에서 처음 나온 순 ② 이번 선택 안에서 같은 품목명이 단가 둘 이상이면 처음 나온 단가로만 단가 DB와 비교한다 (실DB에서 원장 단가가 둘 이상인 품목명 2,496개) ③ 원장 단가가 빈 품목(실DB 138행)은 단가 비교에서 뺀다 ④ 단가 DB에 있으나 판매 단가가 빈 품목(실DB 111개)은 「다름」으로 묻는다
- 위험도: 낮음 — 납품서 금액은 언제나 원장 단가이고, 영향은 단가 DB 갱신 여부뿐이다
- 후속: 고객 확인 때 ②를 함께 묻는다. 순서를 상호·교수님 가나다순으로 원하면 `BuildFiles`만 바꾼다

### [2026-12-01] 성능 — 실행부터 첫 행까지 약 0.77초, 남은 비용은 창 첫 그리기와 글자 첫 생성
- 위치: 앱 시작(컨트롤 생성 약 140ms) · 창 첫 그리기(약 210ms) · `CSageGridCtrl` 본문 `DrawText`
- 설명: 원인을 찾아 약 130ms 줄였다(계획 문서 「첫 화면 로딩 시간」). 남은 것은 GDI가 동봉 서체 글자를 처음 그리는 비용과 창 전체 첫 그리기다. N-1(1초)은 맞춘다
- 위험도: 낮음
- 후속: 더 필요하면 ① 업무 작업 영역 패널을 처음 쓸 때 만들기(시작 시 생성 줄이기) ② 표 글꼴 교체 검토(고정폭 숫자와 맞바꿈)

### [2026-11-27] 기존부채 — 윈도우 강제 종료 때는 워커가 해제된 객체를 쓸 수 있다
- 위치: MFC `CFrameWnd::OnEndSession` → `CSageLMApp::ExitInstance` · `SageLedgerPanel::OnDestroy`
- 설명: 처리 중에는 WM_QUERYENDSESSION에 FALSE를 돌려 종료를 막지만, 사용자가 윈도우의 「강제 종료」를 고르면 WM_ENDSESSION이 오고 MFC가 창을 파괴하지 않은 채 ExitInstance를 부른다. 업무 워커와 원장 조회 워커(OnDestroy 대기를 거치지 않음)가 해제된 저장소·닫힌 DB를 쓸 수 있다. 종료를 막는 이유(ShutdownBlockReasonCreate)도 표시하지 않는다
- 위험도: 낮음 — 로그오프·종료 중 강제 종료를 고른 경우만
- 후속: 종료 처리를 한 곳(CMainFrame)으로 모을 때 OnEndSession에서 워커 완료를 기다리고 종료 이유를 등록한다

### [2026-11-27] 동시성 — 원장 조회 워커와 엑셀 이관이 같은 SQLite 연결을 쓴다
- 위치: `app/infra/db/SageLedgerRepository.cpp` · `SageLedgerImportRepository` · `SqlContext`
- 설명: 연결 하나를 여러 워커가 쓴다(SQLite serialized 모드). 이관 중(트랜잭션)에 원장 화면을 조회하면 커밋 전 데이터가 보이거나 조회가 이관을 기다릴 수 있다. 지금은 두 화면을 동시에 쓰지 않는다는 전제다
- 위험도: 중간
- 후속: Step 4(쓰기 생김) 착수 시 읽기 전용 연결을 따로 열지 결정한다
- 결정 (2026-12-01, Step 4-A): 연결을 따로 열지 않는다. 쓰기(상태·입고 바꾸기, 납품서 기록)는 트랜잭션 하나로 짧게 끝나고 끝나면 다시 조회한다. 조회 중 쓰기가 겹쳐 커밋 전 값이 보이는 위험은 남는다 — 실제로 보이면 그때 읽기 전용 연결을 연다

### [2026-11-27] 임시구현 — 창을 닫을 때 원장 워커를 UI 스레드에서 최대 5초 기다린다
- 위치: `SageLedgerPanel::OnDestroy` → `SageLedgerLoader::WaitForIdle`
- 설명: 진행 중인 조회가 끝나야 저장소가 해제되므로 기다린다. 조회는 1초 미만이라 실제로는 바로 끝난다. 워커 종료 처리 세션(실행 중 닫기 막기)은 업무 워크플로만 다루며 이 대기와 별개다
- 위험도: 낮음
- 후속: 종료 처리를 한 곳으로 모을 때 함께 정리한다

### [2026-11-27] 범위 — 선택은 행 번호 기준이라 재조회하면 풀린다
- 위치: `common/SageGridSelection` · `SageLedgerPanel`
- 설명: 필터·정렬을 바꾸면 선택이 초기화된다. 조회만 하는 Step 3에는 문제없지만, Step 4의 입고 처리·확정은 선택한 **id**로 해야 한다
- 위험도: 중간 (Step 4에서 반드시 처리)
- 후속: Step 4에서 선택 행을 id 목록으로 바꿔 넘긴다
- 해결 (2026-12-01, Step 4-A): 동작은 선택한 행을 id로 바꿔 넘기고(`SageGridIdSelection`), 바꾼 뒤 다시 조회하면 같은 id 행을 다시 선택한다. 필터·정렬을 사용자가 바꿀 때는 지금처럼 선택이 풀린다

### [2026-11-27] 디자인공백 — 좁은 열 머리글이 잘리고 날짜 칸에 달력 아이콘이 없다
- 위치: `SageLedgerDefine.h` 열 폭(G 단위 48 · W 매입수량 72) · `SageLedgerPanel` 기간 입력칸
- 설명: 목업 폭 그대로 두었더니 「G 단위」「W 매입수량」 머리글이 말줄임된다(글자 폭은 GDI 실측이 목업보다 넓다). 기간 입력칸의 달력 아이콘 칸(목업 32px)은 만들지 않았다 — 날짜는 `YYYY-MM-DD`로 직접 입력, 틀리면 경고음
- 위험도: 낮음
- 후속: Step 4 전에 폭 조정과 날짜 선택 컨트롤을 정한다

### [2026-11-27] 디자인공백 — 그리드 정렬 화살표·가로 스크롤바 왼쪽 칸은 목업에 없다
- 위치: `app/ui/drawing/SageGridCtrl.cpp` (`DrawSortArrow`, `LayoutScrollBars`)
- 설명: 머리글 클릭 정렬(R-LV-4) 상태를 보여줄 표시가 목업에 없어 7×4 삼각형(`#6E655B`)을 임시로 그린다. 가로 스크롤바는 스크롤 영역 아래에만 두고 고정 열 아래 칸은 흰 면으로 둔다
- 위험도: 낮음
- 후속: 3-B 화면 캡처를 목업과 비교할 때 확인하고, 필요하면 Claude Design에 정렬 표시를 요청한다

### [2026-11-27] 임시구현 — 분할 켜진 거래처는 엔진이 28줄을 보장하지 않는다
- 위치: `app/core/statement/SageStatementSplitter.cpp` (`SplitByAmount`)
- 설명: 장을 금액 조건(300만 미만·합계 중복 없음)으로만 고른다. 남은 장이 28줄(R-TS-11)을 넘으면 검사기가 위반(`SAGE_STATEMENT_LINE_COUNT_OVER`)으로 표시할 뿐 엔진이 다시 나누지 않는다. 고대구로 실데이터는 장당 5~8줄이다.
- 위험도: 중
- 후속: 분할 대상 거래처에 28줄 넘는 사례가 생기면 「남은 줄 > 28이면 계속 나눈다」 조건과 탐색의 줄 수 제한을 더한다

### [2026-11-27] 임시구현 — 자동 분할 탐색 한도: 원 단위 미만 단가 거부, 시간은 장 수에 비례
- 위치: `app/core/statement/SageStatementSupplySearch.cpp` (`Build`) · `SageStatementDefine.h` (`SAGE_STATEMENT_SPLIT_MAX_SEARCH_STATES`, `SAGE_STATEMENT_SPLIT_MAX_INPUT_LINES`)
- 설명: 탐색 표 크기가 「장당 최대 물품대 ÷ 단가 최대공약수」라서, 단가에 0.01원 단위가 섞이면 300만 칸을 넘어 분할을 거부한다. 시간은 장 수에 비례한다 — 100줄·1원 단위 단가·60장이 Debug x64에서 5.8~6.0초(장당 약 100ms). 9월 33줄은 3ms 이하.
- 위험도: 중
- 후속: Step 7에서 분할을 워커 스레드로 돌린다(N-4). 원 단위 미만 단가가 실제로 나오면 탐색 단위를 다시 정한다

### [2026-11-27] 구조불일치 — 이관 재실행 확인을 UI 스레드에서 DB 조회로 한다
- 위치: `SageLedgerImportWorkflowHandler::BuildRunConfirmation` → `SageLedgerImportRepository::HasLedgerData`
- 설명: 「UI 스레드 DB 조회 금지」 규칙의 승인된 예외 (`SELECT EXISTS` 1건, Step 1 설계 승인 때 결정)
- 위험도: 낮음
- 후속: 같은 사전 확인이 또 생기면 워커가 「확인 필요」로 응답하는 2단계 실행으로 바꾼다

### [2026-11-27] 임시구현 — 이관 화면에 쓰지 않는 저장 위치 행이 보인다
- 위치: `app/ui/panels/SageWorkflowInputPanel` (저장 위치 행)
- 설명: 이관은 `RequiresOutputFolder()`=FALSE라 검사는 건너뛰지만, 화면에는 「저장 위치」 입력이 그대로 남는다
- 위험도: 낮음
- 후속: S8 디자인 적용(DESIGN_PLAN D4) 때 핸들러 정책으로 행을 숨긴다

### [2026-11-27] 검증누락 — 셀 메모 읽기가 이관 시간의 대부분이다 (Debug|x64만 측정)
- 위치: `SageExcelWorkbookReader::ReadSheetComments`
- 설명: 메모 18,592개를 COM으로 하나씩 읽는다 (메모당 호출 5회). 전체 읽기 35초 중 파일 열기 약 10초·값 읽기 약 1초를 빼면 나머지가 메모다 (추정 — 구간별로 따로 재지 않았다). Release 빌드는 측정하지 않았다
- 위험도: 낮음 — 한 번 하는 작업이고 워커에서 돈다
- 후속: 고객 PC에서 느리다는 말이 나오면 xlsx의 comments XML 직접 읽기를 검토한다

### [2026-11-27] 미결 — SPEC 미결 사항이 고객 확인 전이다
- 위치: `docs/SPEC.md` 8장
- 설명: Q-1·Q-2·Q-8은 확정됐다. **Q-6(세액 반올림)은 「소수 둘째 자리 반올림」 임시 규칙으로 진행하기로 했다** — 사용자가 나중에 확인한다고 했고, 「둘째 자리로」와 「둘째 자리에서」 중 어느 뜻인지도 확인이 필요하다. Q-5도 확정됐다. 2026-12-01에 Q-3·Q-4·Q-6·Q-9·Q-10도 확정됐다. 새로 생긴 Q-13(290만 경계)·Q-14(자동 반제 기준)가 남았다.
- 위험도: 높음 — 거래명세서는 고객이 그대로 발행한다. 세액 규칙이 바뀌면 Step 2 엔진과 이미 발행한 문서의 금액이 달라진다
- 후속: 세액 계산을 `core` 함수 한 곳에만 두고 테스트로 고정해, 규칙이 바뀌면 한 곳만 고치게 한다. Step 7 착수 전에 Q-6을 다시 묻는다
- 추가 (2026-11-27): Step 2에서 세액 계산을 `CalcStatementTax`(`app/core/statement/SageStatementAmount.cpp`) 한 곳에 두고 테스트(`CalcTax_R_CA_2_*`)로 고정했다

### [2026-09-01] 확장점미비 — 업무별 결과 컬럼을 추가하려면 공용 파일을 고쳐야 한다
- 위치: `app/core/workflow/SageWorkflowResultPresenter.h` (`SageResultRow`) · `app/core/workflow/SageWorkflowResultTable.h` (`SageResultField`) · `SageWorkflowResultTable.cpp` (`GetRowText`)
- 설명: 대창 업무를 걷어내면서 `SageResultRow`를 `m_strField / m_strValue / m_strStatus / m_strReason` 4개 제네릭 필드로 줄였다. 새 업무가 「법인명·수량·금액」 같은 고유 컬럼을 쓰려면 이 **공용 3파일**에 필드와 enum 값과 매핑을 각각 더해야 한다.
- 위험도: 중간 — `coding-design`의 「워크플로 1종 추가 = `handlers/`에 파일 1쌍 + 등록부 1곳」 기준을 만족하지 못한다
- 후속: 첫 실제 의뢰가 들어와 컬럼 요구가 구체화되면, 이름 붙은 필드 대신 **컬럼 인덱스 기반 값 벡터**(`std::vector<CString> m_arrValues`)로 바꾸는 것을 검토한다. 사례가 하나뿐일 때 추상화하지 않는다는 규칙에 따라 지금은 미룬다

### [2026-09-01] 기능제거 — 「한 페이지 작성」 옵션과 행 수 제한 메커니즘을 함께 걷어냈다
- 위치: `app/ui/panels/SageResultTablePanel.*` · `app/ui/panels/SageWorkflowInputPanel.*` · `ISageWorkflowHandler`
- 설명: 견적서 전용 기능이라 제거했다. 함께 사라진 것은 「선택 행 수를 N개로 제한하고 초과 선택을 되돌리는」 범용 메커니즘이다.
- 위험도: 낮음
- 후속: 비슷한 요구가 다시 나오면 핸들러 속성(예: `GetMaxSelectableRows()`)으로 되살린다. 이전 구현은 커밋 `a259f7e`에 있다

### [2026-09-01] 검증누락 — Debug|x64만 확인했다
- 위치: `SageLM.vcxproj` (Debug/Release × Win32/x64)
- 설명: 대창 코드 제거·리네임 후 `Debug|x64` 빌드와 앱 기동만 확인했다. `Release|x64`, `Debug|Win32`, `Release|Win32`은 빌드하지 않았다.
- 위험도: 낮음 — 제거 위주 변경이라 구성별 차이가 생길 요인은 적다
- 후속: 첫 배포 전에 `Release|x64`를 빌드한다
- 추가 (2026-11-27): 테스트 프로젝트 `SageLM.Tests`와 `scripts/verify.ps1`도 4개 구성 중 `Debug|x64`만 돌려봤다. 배포 Step(9)에서 `Release|x64`로 verify를 돌린다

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

### [2026-12-02] 기존부채 — 콤보 높이를 맞추면 목록의 비슷한 항목으로 글자가 바뀐다
- 위치: `app/ui/drawing/SageComboBox.cpp` (`ApplyFieldHeight`) · `app/ui/dialogs/SageLedgerRowDlg.cpp` · `app/ui/panels/SageOrderPanel.cpp`
- 설명: 드롭다운 콤보에 값을 넣은 뒤 배치(`ApplyFieldHeight`)하면 대소문자 무시로 맞는 목록 항목의 글자로 바뀐다. 선수금 반제 창에서 단위 「ea」→「EA」 저장을 앱 시험으로 확인했고, 두 선수금 창은 배치 뒤 글자를 다시 넣어 막았다. 행 수정 창·주문 입력 콤보는 확인하지 않았다
- 위험도: 중
- 후속: 8-B 머지 직후 별도 `fix/` 브랜치에서 `CSageComboBox::ApplyFieldHeight`가 편집 글자를 지키게 고치고 선수금 창의 우회 코드를 걷어낸다
- 해결 (2026-12-02, `fix/combo-keep-text`): 원인은 `ApplyFieldHeight`가 아니라 크기가 바뀔 때(`WM_SIZE`) 콤보 기본 처리가 목록 항목을 고르는 것이었다. `CSageComboBox::OnSize`가 편집 칸 글자를 기억했다가 바뀌었으면 되돌린다. 행 수정 창에서 「ea」 행 저장 → 고치기 전 「EA」로 저장됨, 고친 뒤 「ea」 그대로(앱 시험). 선수금 두 창의 우회 코드는 해가 없어 그대로 두었다. 주문 입력 화면은 앱 시험 안 함

### [2026-12-02] 데이터 — 앞뒤 공백만 다른 상호 4종(73행)
- 위치: 원장 `SageOrderItem.company` (이관 때 상호를 다듬지 않았다)
- 설명: 「 고대구로병원」(13행)·「 중앙대학교」(3행)·「 고려대」(7행)·「고려대 」(48행)이 공백 없는 상호와 따로 잡힌다. 거래처 설정·선납서 필터·거래명세서 대상에서 다른 거래처로 보인다. 예: 최은서 교수님은 「고대구로병원」 1,146행 + 「 고대구로병원」 1행
- 위험도: 중간 — 거래명세서 대상 품목이 두 거래처로 갈린다
- 후속: 사용자 결정 필요 — 이관 때 상호·교수님 앞뒤 공백을 지우고 기존 행도 한 번 고칠지
- 해결 (2026-12-02, `fix/trim-customer-names`): 이관 때 상호·교수님을 다듬고(`SAGE_FIELD_NAME`), 앱 시작 때 기존 행을 한 번 고친다(`SqlInitializer::TrimCustomerNames`). 상호 81→77곳, 거래처 343→322곳, 최은서 교수님 1,147행이 한 거래처로

### [2026-11-27] 가정 — R-TS-9 350만 경계를 「묻는 쪽」에 넣었다
- 위치: `app/core/statement/SageStatementSplitter.cpp` (`Split`)
- 설명: SPEC은 「3,000,000 ~ 3,500,000」이라고만 한다. 엔진은 300만 이상·350만 이하(양 끝 포함)를 확인 대상으로, 350만 초과를 바로 분할로 둔다
- 위험도: 낮음
- 후속: Step 7 화면 착수 시 사용자에게 확인하고 SPEC에 경계를 명시한다
- 해결 (2026-12-01): 규칙이 바뀌어 의미가 없어졌다 — 300만~350만 구간 대신 「분할 규칙 거래처만, 290만 초과면 고칠지·나눌지 묻기」(SPEC R-TS-9). 새 경계는 Q-13

### [2026-11-27] 기존부채 — 작업 중 앱을 닫으면 워커가 해제된 객체와 닫힌 DB를 쓴다
- 위치: `SageLM.cpp` (`ExitInstance` → `DisconnectLedgerImport` · `sageDBMgr.Finalize`) · `app/ui/workflow/SageWorkflowController`
- 설명: 종료 시 실행 중인 워커를 기다리거나 막지 않는다. 이관(약 37초) 도중 창을 닫으면 해제된 리더·저장소에 접근해 크래시할 수 있다. 커밋 전이라 데이터는 롤백된다
- 위험도: 높음
- 후속: 실행 중에는 창 닫기를 막고 안내하거나, 종료 시 워커 완료를 기다린다 (모든 업무 공통)
- 해결 (2026-11-27): 처리 중에는 `CMainFrame::OnClose`가 안내 후 닫기를 막고 `OnQueryEndSession`이 FALSE를 돌려준다 (모든 업무 공통). 원본 이관 중 X·Alt+F4·로그오프 질의가 막히고 완료 후 정상 종료되는 것을 앱에서 확인했다

### [2026-11-27] 잔재 — DB 파일 이름이 `estimate.db`다
- 위치: `app/infra/db/SqlContext.cpp` (`SQL_CONTEXT_DB_FILE_NAME`)
- 설명: SageTaechang 견적서 업무 시절 이름이 남았다. 동작에는 문제가 없다.
- 위험도: 낮음
- 후속: Step 1에서 스키마를 만들 때 이름을 정한다 (배포 전이라 이전 DB 호환은 필요 없다)
- 해결 (2026-11-27, Step 1): `sagelm.db`로 바꿨다 (`SqlContext.cpp`)

### [2026-09-01] 계층위반위험 — 핸들러의 RunTask가 core에 있는데 실제 업무는 infra가 필요하다
- 위치: `app/core/workflow/ISageWorkflowHandler.h` (`RunTask`) · `app/ui/workflow/SageWorkflowController.cpp`
- 설명: 워커 스레드가 `ISageWorkflowHandler::RunTask`를 호출하도록 바꿔 ui가 infra를 직접 부르던 문제는 없앴다. 그런데 핸들러는 `core`에 있고, 실제 업무 핸들러는 Excel COM·파일 입출력(`infra`)을 써야 한다. 지금은 샘플 핸들러가 infra를 쓰지 않아 위반이 드러나지 않는다.
- 위험도: 중간 — 첫 실제 업무 핸들러를 만들 때 `core → infra` 직접 include로 흘러가기 쉽다
- 후속: 실제 업무 핸들러를 만들 때 `core`가 인터페이스를 정의하고 `infra`가 구현해 주입하는 형태로 간다. `coding-design`의 의존 방향 규칙 참조
- 해결 (2026-11-27, Step 1): `core`가 `ISageWorkbookReader`·`ISageLedgerImportStore`를 정의하고 `infra`(`SageExcelWorkbookReader`·`SageLedgerImportRepository`)가 구현한다. `CSageLMApp`이 만들어 `SageWorkflowRegistry::ConnectLedgerImport`로 핸들러에 주입한다

### [2026-09-01] 미검증 — 샘플 워크플로는 입력 파일을 실제로 읽지 않는다
- 위치: `app/core/workflow/handlers/SageSampleWorkflowHandler.cpp` (`RunTask`)
- 설명: 샘플 핸들러는 입력 경로를 받아 파일명·폴더를 응답 JSON으로 되돌려줄 뿐 파일을 열지 않는다. 사이드바 → 입력 → 실행 → 결과 표 → 실행 기록 경로는 이것으로 확인되지만, **실제 파일 처리 경로(워커 스레드에서의 COM 초기화, 예외 처리, 대용량 처리)는 검증되지 않았다.**
- 위험도: 낮음 — 샘플의 목적이 배선 확인이다
- 후속: 첫 실제 업무 핸들러에서 확인한다
- 해결 (2026-11-27, Step 1): 이관 업무가 워커 스레드에서 COM 초기화·Excel 실행·12.6MB 실파일 처리를 실제 원본으로 확인했다 (36.9초, 남은 Excel 프로세스 없음)

### [2026-09-01] 보안 — 기존 DB의 관리자 계정은 강제 변경 대상이 아니다
- 해결 (2026-11-27): 로그인 기능 전체를 제거했다 (`refactor/remove-login`). 계정·비밀번호 자체가 없어졌다
- 남은 것: 이미 만들어진 개발용 DB에는 `SageUser` 테이블이 남아 있다. 코드가 읽지 않으므로 무해하고, DB를 지우면 사라진다

### [2026-09-01] 보안 — 기본 관리자 비밀번호가 코드에 박혀 있었다
- 위치: `SageDefine.h` · `app/infra/db/SqlInitializer.cpp` · `app/ui/dialogs/SageLoginDlg.cpp`
- 문제였던 것: DB 초기화 시 `admin` / 고정 문자열 계정을 만들어, 이 베이스를 복사하는 모든 프로젝트가 같은 기본 비밀번호를 갖게 됐다.
- 해결: ① `SAGE_DEFAULT_ADMIN_PW` 리터럴 제거, `BCryptGenRandom`으로 14자 임의 비밀번호를 생성해 해시만 저장한다. ② 생성 직후 1회만 화면에 표시한다. ③ `SageUser.must_change_pw` 컬럼을 두고 로그인 성공 직후 변경을 강제한다 — 변경을 취소하면 로그아웃되고 로그인이 성립하지 않는다. ④ 기존 DB에는 `ALTER TABLE ADD COLUMN` 마이그레이션이 적용된다
