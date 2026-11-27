---
name: coding-design
description: >
  SageLM(C++/MFC/SQLite)에서 무엇을 어디에 만들지 결정할 때 반드시 확인하는 구조 설계 skill.
  파일 배치, 계층 분리, 의존 방향, 클래스 분할, 확장점 설계, vcxproj/filters 등록을 다룬다.
  IMPORTANT: Claude가 새 파일이나 새 클래스를 만들거나 구조를 변경하는 모든 경우에 반드시 이 skill을 먼저 호출해야 한다. 사용자가 명시적으로 요청하지 않아도 자동으로 트리거된다.
  트리거 조건: 새 파일 생성, 새 클래스 생성, 파일 이동, 폴더 구조 변경, 계층 분리, 리팩토링, 워크플로 추가, 화면 추가, 클래스 분할, vcxproj/filters/slnx 수정.
  "폴더 구조", "파일 배치", "파일 위치", "어디에 만들", "어디에 추가", "어디에 두", "구조 변경", "구조 개선", "리팩토링", "계층", "의존", "분리", "분할", "새 클래스", "새 파일", "만들어줘", "추가해줘", "vcxproj", "필터", "filters", "slnx", "워크플로 추가", "화면 추가" 등이 언급되면 이 skill을 트리거한다.
  CRITICAL: 파일을 생성하기 전에 이 skill로 배치를 먼저 확정한다. 배치가 정해진 뒤 코드를 작성할 때는 coding-rules를 함께 따른다.
---

# SageLM 구조 설계 규칙

이 skill은 **무엇을 어디에 만들지**를 다룬다.
배치가 정해진 뒤 **그 자리에 코드를 어떻게 쓸지**는 `coding-rules`를 따른다.

## 프로젝트 전제

| 항목 | 사실 |
|------|------|
| UI 프레임워크 | MFC SDI (`CWinApp` / `CFrameWnd` / `CDocument` / `CView`) |
| 저장소 | SQLite (`external/sqlite`) |
| 문서 처리 | Excel COM, PDF, HWP |
| 비동기 | `AfxBeginThread` + `PostMessage` |
| 솔루션 | `SageLM.slnx` — 앱 `SageLM.vcxproj` + 단위 테스트 `SageLM.Tests.vcxproj` |
| 검증 | `scripts/verify.ps1` (빌드 → 등록 검사 → 테스트) |
| 웹 UI / 브릿지 / 플러그인 | **없음** |

이 프로젝트에 존재하지 않는 개념(WebView2, bridgeClient, 플러그인 매니페스트, Solution Profile)을
전제로 한 구조 판단은 하지 않는다.

---

## 폴더 구조 (엄격 적용)

**CRITICAL: 신규 파일은 반드시 아래 구조에 맞는 위치에 배치한다. 루트에 임의 생성하지 않는다.**

```
SageLM/
├── pch.h / pch.cpp                         ← PCH
├── framework.h / targetver.h / Resource.h
├── SageDefine.h                        ← 공통 상수
├── SageLM.h/.cpp                     ← CWinApp
│
├── app/
│   ├── core/                               ← MFC/Win32 비의존 (afxwin.h 금지)
│   │   ├── workflow/                       ← 워크플로 핸들러 / 레지스트리 / DTO
│   │   │   └── handlers/                   ← 업무별 핸들러 (업무 1종 = 파일 1쌍)
│   │   └── auth/
│   │
│   ├── infra/                              ← 외부 의존 격리
│   │   ├── db/                             ← SqlContext, SqlInitializer,
│   │   │                                      SageDBMgr, Sage*Repository
│   │   ├── office/                         ← Excel COM, PDF, HWP (업무 추가 시 생성)
│   │   └── file/
│   │
│   ├── ui/                                 ← MFC 전부
│   │   ├── frame/                          ← CMainFrame, CSageLMDoc
│   │   ├── view/                           ← CSageLMView (조립·배치만)
│   │   ├── panels/                         ← Sage*Panel (CWnd 파생 화면 영역)
│   │   ├── dialogs/                        ← Sage*Dlg
│   │   └── drawing/                        ← 커스텀 드로잉 / 컨트롤 서브클래스
│   │
│   └── common/                             ← 계층 비종속 유틸리티
│
├── external/
│   └── sqlite/
│
└── res/                                    ← 리소스
```

---

## 계층 의존 방향 (위반 금지)

```
ui  ──→  core  ←──  infra
```

- **`ui`는 `core`를 호출한다.** `infra`를 직접 호출하지 않는다.
- **`core`는 아무것도 호출하지 않는다.** `infra`가 필요하면 `core`가 정의한 인터페이스를 통해 주입받는다.
- **`infra`는 `core`의 인터페이스를 구현한다.**
- `common`은 어떤 계층에도 의존하지 않는다.

의존 방향을 어기는 `#include`가 생기면 그 자체가 배치 오류 신호다.

---

## 배치 원칙

1. **`app/core/`** — `#include <afxwin.h>` / `<afxext.h>` **금지**. `CString` 사용은 허용한다(프로젝트 문자열 타입). 업무 규칙, 워크플로 흐름, DTO만 배치.
2. **`app/infra/`** — SQLite, Excel COM, PDF/HWP, 파일 시스템. 외부 라이브러리 의존을 여기서 끝낸다.
3. **`app/ui/`** — MFC 클래스 전부. SQL 실행, 파일 파싱, 문서 생성 금지.
4. **`app/common/`** — 도메인 모델을 포함하지 않는 순수 유틸리티만.
5. **신규 파일 생성 시** — 위 구조에서 속할 폴더를 먼저 확정한 후 생성한다.

### 배치 결정 순서

새 코드를 어디에 둘지 판단할 때 아래 순서로 묻는다.

1. MFC 클래스를 상속하거나 `CWnd`를 다루는가 → `app/ui/`
2. SQLite / COM / 파일 API / 외부 라이브러리를 직접 부르는가 → `app/infra/`
3. 업무 규칙이나 워크플로 흐름인가 → `app/core/`
4. 위 어디에도 속하지 않고 도메인을 모르는 순수 유틸리티인가 → `app/common/`

2번과 3번이 동시에 해당하면 **둘로 쪼갠다.** 흐름은 `core`, 외부 호출은 `infra`로 나누고
`core`가 인터페이스를 정의한다.

---

## 계층별 책임

### View / Frame / Dialog (`app/ui/`)
역할: 사용자 입력 수집, 상태 표시, 컨트롤 배치, 메시지 전달

직접 해서는 안 되는 것: SQL 실행, 파일 파싱, 문서 생성, 장시간 동기 작업

### Service (`app/core/`)
역할: 업무 흐름 조합, 검증, 실행 단위 관리

### Repository (`app/infra/db/`)
역할: SQLite 접근, 쿼리 실행, 행 매핑. SQL 문자열은 Repository 밖으로 나가지 않는다.

### Exporter / Converter (`app/infra/office/`)
역할: Excel / PDF / HWP 포맷 세부 처리, 외부 라이브러리 의존 캡슐화

---

## View 비대화 방지 (CRITICAL)

`CSageLMView`는 이 프로젝트에서 가장 커지기 쉬운 파일이다.
기능이 워크플로 단위로 늘어나는데 그 분기가 전부 View로 모이면 View 하나가 프로젝트 전체를 삼킨다.

### 금지

**워크플로 타입을 조건으로 하는 `if` / `switch`를 View에 추가하지 않는다.**

```cpp
// 금지 — 워크플로가 늘어날 때마다 View를 수정하게 된다
if (nWorkflowType == SAGE_WORKFLOW_SAMPLE) {
    ...
}
```

같은 조건 분기가 이미 다른 함수에 있다면, 그것은 확장점이 없다는 신호다.

### 대신

워크플로 고유 동작은 **워크플로 핸들러**(`app/core/workflow/`)에 둔다.
View는 현재 워크플로 핸들러에게 물어보는 방식으로 동작한다.

핸들러가 답해야 하는 것:
- 탭 구성 / 표시 라벨
- 출력 폴더가 필요한지
- 행 선택이 필요한지
- 결과 컬럼 정의
- 응답을 결과 행으로 변환하는 방법

**판단 기준: 워크플로를 하나 추가할 때 `app/core/workflow/handlers/`에 새 파일을 만들고
중앙 등록부 1곳만 고치면 되는가.**
View나 결과 컬럼·응답 파싱·탭 구성을 함께 고쳐야 한다면 확장점 설계가 잘못된 것이다.

(등록부 수정까지 없애려면 자동 등록 구조가 필요한데, C++에서는 정적 초기화 순서와
링커의 미참조 오브젝트 제거 때문에 함정이 많다. 등록부 1곳은 허용한다.)

### 화면은 컨트롤을 그리는 방법을 몰라야 한다

MFC 메시지 리플렉션으로 **컨트롤이 자기를 그린다.** 화면 클래스에는 배치와 업무 흐름만 둔다.
목표는 화면이 그리기 코드를 한 줄도 갖지 않는 것이다 — 선언 · 생성 · 변형 지정으로 끝난다.

```
View / Panel        배치, 업무 흐름, 이벤트 위임
      ↓
CSage* 컨트롤        메시지 리플렉션, 상태(variant) 보유, 자기 그리기
      ↓
SageUiStyle          컨트롤끼리 공유하는 그리기 조각 (보조)
```

**아래가 화면 클래스에 있으면 컨트롤로 내려야 한다.**

- `OnDrawItem`에서 컨트롤 ID를 나열해 스타일을 가르는 조건식
- `OnCtlColor`의 컨트롤별 색상 분기
- 부모가 자식 컨트롤의 테두리를 그리는 코드 (`DrawEditBorder` 류)
- 커스텀드로우 핸들러에 특정 리스트/트리 ID를 하드코딩

승격이 끝나면 `OnDrawItem`은 **핸들러 자체가 사라진다.**
`OnCtlColor`는 MFC 특성상 부모가 처리해야 하는 부분이 남을 수 있으나,
그 안에서 **컨트롤 종류를 가르는 분기**는 없어야 한다.

**없던 종류의 UI 요소가 필요해지면 한 곳에서만 쓰이더라도 컨트롤로 만든다.**
"지금은 여기서만 쓰니까"가 반복되면 그리기 코드가 화면마다 복제된다.
지금 필요한 변형 하나만 지원해도 되고, 두 번째 표현이 필요할 때 variant를 추가한다.

**판단 기준: 컨트롤을 하나 추가할 때 부모의 그리기 핸들러를 함께 고쳐야 하는가.**
고쳐야 한다면 확장점이 없다는 신호다.

화면이 `SageUiStyle`을 직접 호출하는 구조도 잘못된 것이다. 그러면 화면이 다시 그리는 방법을 알게 된다.
`SageUiStyle`은 컨트롤만 호출한다.

컨트롤 규격과 목록은 `sagelm-ui`의 *MFC 공통 컨트롤 규격* 을 따른다.

## ui 계층 구성 (CRITICAL)

**금지 규칙만으로는 View가 커지는 것을 막지 못한다.** "워크플로 분기를 넣지 마라"를 지켜도
컨트롤 소유·메시지맵·레이아웃·실행 조정·상태 보관이 전부 합법적으로 View에 쌓인다.
그래서 **무엇이 독립 클래스여야 하는지**를 아래에 규정한다.

### 화면 클래스 구성

```
CSageLMView                     조립과 최상위 배치만
  ├ SageSidebarPanel                  업무 탐색
  ├ SageHeaderPanel                   제목 · 상태 · 인증 표시
  └ SageWorkspacePanel                탭 + 활성 탭 패널 교체
       ├ SageWorkflowInputPanel       입력 · 저장 위치 · 실행 · 전체선택
       │    └ SageResultTablePanel      입력 표 + 필터
       ├ SageWorkflowResultPanel
       │    └ SageResultTablePanel      결과 표 + 필터
       └ SageWorkflowHistoryPanel     실행 기록

  업무 전용 패널은 여기에 형제로 추가한다.

SageWorkflowController                실행 상태 전이 · 워커 수명
```

새 화면 영역이 필요하면 **View에 넣지 않고 패널을 추가한다.**

### 탭은 패널 단위로 나눈다 (CRITICAL)

**한 창이 여러 탭의 컨트롤을 함께 들고 `ShowWindow` 행렬로 켜고 끄지 않는다.**
탭 전환은 **패널 하나를 보이고 나머지를 숨기는 것**이어야 한다.

가시성과 배치가 서로 다른 조건으로 갈리면 "보이는데 배치되지 않은 컨트롤"이 만들어진다.
실제로 `bShowOutput`은 결과 탭에서도 TRUE인데 `LayoutInputSection`은 입력 탭에서만 호출되어,
저장 위치 컨트롤이 입력 탭 시절 좌표에 남아 결과 영역과 겹쳤다.
패널이 탭 단위이면 **패널이 숨을 때 자식 전부가 함께 숨고, 보일 때 자기 `Layout`이 반드시 돈다.**

**한 컨트롤이 두 탭에서 다른 역할을 겸하게 두지 않는다.** 겸하면 소유자를 정할 수 없고,
탭을 패널로 나눠도 그 컨트롤 때문에 다시 뭉친다. 역할이 둘이면 **인스턴스를 둘로 만든다**
(예: 입력 표와 결과 표는 같은 `SageResultTablePanel`의 **두 인스턴스**다).

**MFC 도킹 프레임워크(`CDockablePane` · `CMFCTabbedPane`)는 쓰지 않는다.**
필요한 것은 자유 배치가 아니라 반복 업무의 예측 가능한 화면이다. `CFrameWndEx` 전환과
`CMFCVisualManager`가 이 프로젝트의 커스텀 오너드로우 UI와 충돌하고,
도킹 상태 저장·플로팅은 요청된 적 없는 기능이다. `CWnd` 파생 패널로 충분하다.

### 소유 규칙 (위반 금지)

1. **업무 컨트롤은 그 영역 패널이 소유한다.** 버튼 · 에디트 · 리스트 · 트리 · 콤보 · 진행바가 대상이다.
   View는 최상위 패널만 든다 (MFC상 최상위 child window는 View가 만들 수밖에 없다)
2. **메시지맵은 각 패널이 갖는다.** View에 **위임 스텁을 만들지 않는다**
3. **레이아웃은 패널이 자기 영역 안에서 계산한다.** View는 rect만 준다
4. **실행 상태와 화면 상태는 컨트롤러 또는 패널이 보관한다.** View 멤버로 두지 않는다

### View의 역할은 네 가지뿐이다

- 패널 생성
- 최상위 rect 배분
- 활성 업무 패널 교체
- 앱 수준 이벤트 연결

워크플로 입력값 · 진행률 · 결과 테이블 · 인증 표시의 **세부 구현은 View 밖에 있어야 한다.**

### 완료 기준은 책임이다 (CRITICAL)

**목표는 줄 수를 줄이는 것이 아니라 한 클래스가 여러 책임을 지지 않게 하는 것이다.**
줄 수·멤버 수를 목표로 삼으면 짐을 패널 하나로 옮겨 View만 얇아지는 통과가 가능하다.
지표는 통과하고 과중화된 클래스는 이름만 바뀐 채 옆으로 옮겨간다.

아래 다섯을 **모든 화면 클래스에 적용한다.** View만의 기준이 아니다.
새로 만드는 패널도 만든 직후 같은 기준으로 점검한다.

**A. 이 파일이 열리는 이유가 하나인가**
클래스마다 "무엇이 바뀌면 이 파일을 고치는가"를 나열한다. 둘 이상이면 그 수만큼의 책임이 있다.
`CSageLMView`의 이유는 **화면 조립이 바뀔 때** 하나여야 한다.
워크플로가 늘어서 · 결과 표 컬럼이 바뀌어서 · 업무 계산식이 바뀌어서 열린다면 아직 남아 있다.

**B. 무엇을 알아야 하는가**
View는 **워크플로 종류 · SQL · 그리는 방법 · 픽셀 좌표를 몰라야 한다.**
측정: `#include` 목록과 그 파일이 쓰는 상수. `app/infra/...` include와
`SAGE_WORKFLOW_*` 사용이 남아 있으면 지식이 새어 있다.

**C. 컨트롤 · 메시지맵 · 레이아웃이 한 클래스에 함께 있는가**
셋 중 하나라도 다른 클래스에 있으면 분리가 덜 된 것이다. 위임 스텁이 그 증거다.

**D. 하나 추가할 때 고칠 지점이 몇 곳인가**
- 워크플로 1종 추가 = `handlers/`에 파일 1쌍 + 등록부 1곳
- 화면 영역 1개 추가 = 패널 1개 + View의 rect 배분 1줄

**E. 위임 스텁 0개**
View가 패널 대신 받아 넘기는 핸들러를 두지 않는다.

**`SageWorkflowController`**
- 실행 상태와 진행 상태 보관, 워커 시작 · 완료 · 오류 조정
- **컨트롤 API 호출 금지** (`SetWindowText` / `InsertItem` 류)
- 결과는 워커가 패널 HWND로 `PostMessage`하고 **패널이 자기 메시지맵에서 받는다**

### 증상 지표 (목표가 아니다)

아래 수치는 넘어야 할 선이 아니라 **A~E를 통과했는데도 값이 크면 아직 못 본 책임이 있다**는
역방향 점검 도구다. 수치를 맞추려고 코드를 옮기지 않는다.

| 지표 | 참고값 |
|---|---|
| 업무 컨트롤 멤버 | View 0개 |
| 메시지맵 항목 | View 10 이하 |
| 파일 줄 수 | View 600 내외 |
| 워크플로 타입 분기 | 0곳 |

`OnSize`가 최상위 패널 rect 배분만 수행하는지는 지표가 아니라 A의 확인 방법이다.

### 화면 패널 분리

패널은 **`CWnd` 파생 자식 윈도우로 만든다.** `app/ui/panels/`에 두고 클래스명은
`Sage` + 역할 + `Panel` (`coding-rules` 네이밍 참조. `C` 접두사를 붙이지 않는다).

```cpp
class SageSamplePanel : public CWnd {
public:
    BOOL Create(CWnd* pParent, UINT nId);
    void Layout(const CRect& rectPanel);

protected:
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnCalcClicked();
    DECLARE_MESSAGE_MAP()

private:
    CSageButton m_wndCalc;
};
```

**분리는 패널 단위 수직으로 한다.** 한 패널의 컨트롤 · 레이아웃 · 메시지맵을 **한 번에** 옮긴다.
축을 나눠 옮기면 "컨트롤은 패널이 갖는데 메시지맵은 View에" 같은 중간 상태가 생기고,
그때 만든 위임 스텁을 다음 단계에서 다시 지우게 된다.

**순서: 공통 컨트롤 승격 → 패널 분리.**
컨트롤 승격 전에는 오너드로우를 부모가 그리므로, 패널만 먼저 나누면 그리기 코드가 View에 그대로 남는다.

> **이력** — 2026-08-04까지는 "패널을 비윈도우 헬퍼로 만들고 메시지맵은 View에 남긴다"였다.
> `CWnd` 파생이 컨트롤 부모와 notification 라우팅을 바꾸는 것이 위험했기 때문이고,
> 그 위험은 **공통 컨트롤 승격(3-A) 완료로 사라졌다** — 컨트롤이 스스로 그리므로 부모가 누구든 무관하다.
> 잠정 방식을 유지한 결과 View가 3,800줄(컨트롤 멤버 104개, 메시지맵 50항목)에서 줄지 않았고,
> 그래서 `CWnd` 파생을 기본으로 전환했다. 남은 위험은 **레이아웃 좌표계가 패널 기준으로 바뀌는 것**이며,
> 워크플로와 무관한 패널 하나로 먼저 검증한 뒤 나머지에 적용한다.

---

## 스레드 구조

### UI Thread가 담당하는 것
- MFC 메시지 루프
- 사용자 입력 처리
- 컨트롤 생성 / 배치 / 그리기
- 화면 갱신

### Worker Thread가 담당하는 것
- SQLite 조회
- 파일 읽기/쓰기
- Excel / PDF / HWP 처리
- 데이터 파싱 및 변환
- 문서 생성

### 결과 전달 구조

```
UI Thread
   │  AfxBeginThread
   ▼
Worker Thread
   │  DB / 파일 / 문서 처리
   ▼
결과 객체 (new)
   │  PostMessage
   ▼
UI Thread 메시지 핸들러에서 화면 갱신 후 delete
```

- 워커에서 `CWnd` / `CView` / `CDocument`에 직접 접근하지 않는다
- 워커에서 `SendMessage`를 사용하지 않는다 (교착 위험)
- 결과 객체의 생성·해제 책임은 `coding-rules`의 **소유권 규약**을 따른다

### 전역 상태

비즈니스 로직 전역 상태는 두지 않는다.
세션 등 앱 공통 상태만 제한적으로 전역 인스턴스를 허용한다 (예: `sageAuth`).
새 전역 인스턴스를 추가하기 전에 반드시 다른 방법을 먼저 검토한다.

---

## 파일 / 모듈 작성 원칙

- 하나의 클래스는 하나의 주된 책임만 가진다
- 파일 하나에 과도하게 많은 클래스를 넣지 않는다
- `Helper`, `Utils`, `Manager` 같은 모호한 이름은 지양한다
- 계층이 서로의 세부 구현을 직접 물지 않도록 한다
- 구현체가 하나뿐인 인터페이스는 만들지 않는다. 두 번째 구현이 실제로 필요해질 때 추출한다

---

## 신규 파일 추가 절차 (CRITICAL — 3단계 모두 수행)

**하나라도 빠지면 VS에서 파일이 보이지 않거나 빌드에서 누락된다.**

1. **디스크에 파일 생성** — 위 폴더 구조에 맞는 경로에 생성한다.

2. **`SageLM.vcxproj`에 추가**
   ```xml
   <ClCompile Include="app\core\workflow\SageWorkflowRegistry.cpp" />
   <ClInclude Include="app\core\workflow\SageWorkflowRegistry.h" />
   ```

3. **`SageLM.vcxproj.filters`에 추가**
   ```xml
   <ClCompile Include="app\core\workflow\SageWorkflowRegistry.cpp">
     <Filter>소스 파일\app\core\workflow</Filter>
   </ClCompile>
   <ClInclude Include="app\core\workflow\SageWorkflowRegistry.h">
     <Filter>헤더 파일\app\core\workflow</Filter>
   </ClInclude>
   ```
   신규 하위 폴더가 생기면 필터 계층의 **모든 부모 필터**도 함께 선언해야 한다.

### VS Solution Explorer 필터 구조 원칙

**CRITICAL: `소스 파일\app\ui\view`, `헤더 파일\app\ui\view` 방식으로 구성한다.**
루트 `소스 파일` / `헤더 파일` 아래에 app 계층이 들어온다. `app\ui\소스 파일` 방식은 틀린 구조다.

### 파일 이동 시

기존 파일을 다른 폴더로 옮길 때도 위 3단계를 동일하게 적용한다.
추가로 확인할 것:

- [ ] 이동한 파일을 참조하는 모든 `#include` 경로를 수정했는가
- [ ] `vcxproj`의 기존 경로 항목을 새 경로로 갱신했는가 (중복 추가 금지)
- [ ] `filters`의 `<Filter>` 값도 새 폴더에 맞게 갱신했는가
- [ ] 이동으로 계층 의존 방향이 깨지지 않는가

### 솔루션 파일
- 솔루션 파일은 **`.slnx`** 포맷을 사용한다 (`SageLM.slnx`)
- `.sln` 파일은 git에 추가하지 않는다

등록 누락은 `scripts/verify.ps1`이 잡는다 — `app/` 아래 `.cpp`/`.h`가 vcxproj나 filters에 없으면 실패한다.

---

## 단위 테스트 (`SageLM.Tests/`)

VS 내장 CppUnitTestFramework DLL 프로젝트다. 앱 소스를 복사하지 않고 **경로로 끌어와 컴파일한다.**

```
SageLM.Tests/
├── SageLM.Tests.vcxproj         ← <ItemGroup Label="UnderTest">에 ..\SageLM\app\...\X.cpp
│                                   <ItemGroup Label="Tests">에 테스트 .cpp
├── SageLM.Tests.vcxproj.filters ← 필터 「테스트 대상」 / 「테스트\<영역>」
├── core/                        ← app/ 폴더 구조를 그대로 따른다
│   └── <영역>/Sage<대상>Tests.cpp
└── common/
```

- **테스트 대상은 `core`와 `common`이다.** 업무 규칙(SPEC의 `R-*`)은 반드시 테스트를 동반한다
- `ui`·`infra`는 테스트 프로젝트에 넣지 않는다. 테스트하고 싶은 판단 로직이 거기 있으면 **배치가 잘못된 신호다** — `core`로 옮긴다
- 테스트 대상 `.cpp`를 쓰려면 그 파일과 **그 파일이 링크에 필요로 하는 `.cpp`**를 `UnderTest` 그룹에 함께 등록한다 (vcxproj + filters `테스트 대상`)
- 테스트 파일은 `Sage<대상>Tests.cpp`, 클래스는 `TEST_CLASS(Sage<대상>Tests)`, 메서드는 `<기능>_<조건>_<기대>`. **업무 규칙(SPEC `R-*`) 테스트는 SPEC ID를 반드시 넣는다** (`Split_R_TS_6_NoDuplicateTotals`)
- 원본 엑셀(거래처·계좌 포함)을 픽스처로 넣지 않는다. 필요한 금액·수량만 코드에 옮겨 적는다
- PCH를 쓰지 않는다 (`NotUsing`). 앱의 `pch.h`를 include 경로로 그대로 쓴다

---

## 구조 판단 기준

문서에 없는 세부 판단이 필요할 때는 아래 기준을 따른다.

1. `core`에 MFC 의존이 새어 들어가지 않는가
2. `ui`가 `infra`를 건너뛰고 직접 부르지 않는가
3. 워크플로를 하나 추가할 때 새 파일 + 등록부 1곳으로 끝나는가
4. `CSageLMView`를 수정하지 않고 기능을 추가할 수 있는가
5. 지금 만드는 추상화에 실제 사례가 둘 이상 있는가
6. 클래스 하나가 하나의 책임만 갖는가
7. **컨트롤·메시지맵·레이아웃이 같은 클래스에 함께 있는가** (셋이 갈라져 있으면 분리가 덜 된 것이다)
8. **화면 영역을 하나 추가할 때 View를 고쳐야 하는가** (rect 배분 외에 고칠 것이 있으면 배치가 잘못된 것이다)

배치를 확정한 뒤 코드를 작성할 때는 **`coding-rules`**(네이밍, 타입, 반환 규약, 소유권 규약, 하드코딩 금지)를 함께 따른다.
