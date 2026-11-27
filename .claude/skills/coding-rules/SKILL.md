---
name: coding-rules
description: >
  SageLM(C++/MFC/SQLite)에서 코드를 어떻게 쓸지 규정하는 코딩 규칙 skill.
  네이밍, 타입, 반환 규약, 상수, 소유권 관리, 하드코딩 금지, 주석 금지를 다룬다.
  IMPORTANT: Claude가 스스로 코드를 작성하거나 수정하는 모든 경우에 반드시 이 skill을 먼저 호출해야 한다. 사용자가 명시적으로 요청하지 않아도 자동으로 트리거된다.
  트리거 조건: 함수/클래스/변수 추가, 기존 코드 수정, 버그 수정, 상수 선언, 반환 타입 결정, new/delete 사용, 워커 스레드 결과 전달, PR 전 코드 검토.
  "코드 작성", "함수 추가", "변수 선언", "버그 수정", "수정해줘", "고쳐줘", "C++", "MFC", "다이얼로그", "워커 스레드", "PostMessage", "소유권", "메모리", "누수", "SQLite", "헝가리안", "네이밍", "변수명", "함수명", "주석", "상수", "매직넘버", "하드코딩", "반환", "빌드", "컴파일" 등이 언급되면 이 skill을 트리거한다.
  CRITICAL: 코드를 작성하기 전에 이 skill을 반드시 먼저 확인하고, 규칙을 위반하는 코드는 절대 작성하지 않는다.
  새 파일이나 새 클래스를 만들거나 구조를 바꾸는 작업이면 coding-design을 함께 확인한다.
---

# SageLM 코딩 규칙

이 skill은 **정해진 자리에 코드를 어떻게 쓸지**를 다룬다.
무엇을 어디에 만들지(폴더 배치, 계층 분리, 클래스 분할, vcxproj 등록)는 **`coding-design`**을 따른다.

## 프로젝트 전제

| 항목 | 사실 |
|------|------|
| UI 프레임워크 | MFC SDI (`CWinApp` / `CFrameWnd` / `CDocument` / `CView`) |
| 저장소 | SQLite |
| 문서 처리 | Excel COM, PDF, HWP |
| 비동기 | `AfxBeginThread` + `PostMessage` |
| 문자열 | `CString` |
| 공통 상수 | `SageDefine.h` |
| 웹 UI / 브릿지 / 플러그인 | **없음** |

이 프로젝트에 존재하지 않는 개념(WebView2, bridgeClient, i18n 키, 플러그인)을 전제로 한 판단은 하지 않는다.

## 목적

- 레거시 MFC 환경과의 충돌 최소화
- 스마트 포인터 없이도 소유권이 드러나는 코드
- 주석 없이도 이름만으로 의도가 드러나는 코드
- 실패 처리와 반환 규약의 일관성

신규 코드는 이 규칙을 기본으로 따른다.
기존 코드와 충돌할 경우, 변경 범위 안에서 점진적으로 맞춘다.

---

## 금지 사항

### 언어 / 메모리
- `auto` 키워드 사용 금지
- 스마트 포인터 사용 금지 (`unique_ptr` / `shared_ptr` / `make_unique`)
- `std::wstring` 사용 금지 (`CString`을 쓴다)
- 널 포인터는 `NULL`로 표기한다 (`nullptr` 사용 금지 — 기존 코드 관례)

객체 전달은 다음 방식 중 하나를 사용한다.
- 값 반환
- 참조 반환
- **포인터 반환** (아래 *포인터 반환 규약* 을 따른다)
- 출력 매개변수

실패 가능한 경우에는 `BOOL + CString& strError` 방식으로 실패를 전달한다.

### 함수
- 함수 길이 200줄 초과 금지
- 권장 함수 길이 60~100줄 이내 유지
- **매직 넘버 / 매직 스트링 / 하드코딩 값 금지** → `SageDefine.h` 상수 사용
- 비즈니스 로직 전역 변수 금지

### 스레드
- UI 스레드에서 DB 조회, 파일 처리, 문서 생성 등 무거운 작업 금지
- 워커 스레드에서 `CView` / `CFrameWnd` / `CDocument` / `CWnd` 직접 접근 금지
- 워커 스레드에서 `SendMessage` 사용 금지 (교착 위험) — `PostMessage`를 쓴다

무엇을 UI 스레드에 두고 무엇을 워커로 보낼지는 `coding-design`을 따른다.

### 주석
- **주석 작성 금지**
- 코드에 어떠한 주석도 작성하지 않는다
- 설명이 필요하다면 이름(클래스명, 함수명, 변수명)으로 의도를 드러낸다
- 기존 코드에 있는 주석도 수정 시 함께 제거한다

---

## 소유권 규약 (CRITICAL)

**스마트 포인터를 쓰지 않고 주석도 달지 않으므로, 소유권은 반드시 규약과 이름으로 드러나야 한다.**
이 프로젝트에서 `new`로 만든 객체가 다른 스레드나 메시지 큐로 넘어가는 지점은
누수와 이중 해제가 실제로 발생하는 유일한 구간이다.

### 규약 1 — 워커 스레드로 넘기는 파라미터

`AfxBeginThread`에 넘긴 객체의 해제 책임은 **워커 함수**에 있다.
워커 함수는 진입 즉시 소유권을 인수하고, 어떤 경로로 반환하든 반드시 해제한다.

```cpp
UINT RunWorkflowWorker(LPVOID pParam) {
    SageWorkflowTask* pTask = static_cast<SageWorkflowTask*>(pParam);
    ...
    delete pTask;
    return 0;
}
```

`AfxBeginThread` 자체가 실패하면 **호출자**가 해제한다.

### 규약 2 — PostMessage로 넘기는 결과 객체

`PostMessage`의 `LPARAM`으로 넘긴 객체의 해제 책임은 **메시지 핸들러**에 있다.

**`PostMessage`가 실패하면 보낸 쪽이 즉시 해제한다.** 이 경로를 빠뜨리면 누수가 된다.

```cpp
SageWorkflowResult* pResult = new SageWorkflowResult();
...
if (!::PostMessage(hWnd, WM_SAGE_WORKFLOW_COMPLETE, 0, reinterpret_cast<LPARAM>(pResult))) {
    delete pResult;
    return;
}
```

핸들러는 어떤 경로로 반환하든 해제한다.

```cpp
LRESULT CSageLMView::OnWorkflowComplete(WPARAM, LPARAM lParam) {
    SageWorkflowResult* pResult = reinterpret_cast<SageWorkflowResult*>(lParam);
    if (pResult == NULL)
        return 0;
    DisplayResponse(*pResult);
    delete pResult;
    return 0;
}
```

### 규약 3 — 수신 창 생존 검증

워커가 결과를 보내기 전에 대상 윈도우 핸들의 유효성을 확인한다.
창이 이미 파괴됐으면 `PostMessage`가 실패하므로 규약 2에 따라 보낸 쪽이 해제한다.

```cpp
if (!::IsWindow(hWnd)) {
    delete pResult;
    return;
}
```

### 규약 4 — 소유권 이전 네이밍

소유권이 넘어가는 함수는 이름에서 드러나게 한다.

| 의미 | 네이밍 | 예 |
|------|--------|-----|
| 소유권을 넘김 (호출자는 이후 접근 금지) | 넘김을 뜻하는 동사 | `PostWorkflowResult`, `SubmitWorkflowTask` |
| 참조만 빌려줌 (소유권 유지) | `Get` / `Find` | `GetSelectedCompany` |
| 호출자가 만든 객체를 채움 | 출력 매개변수 | `BOOL LoadRows(..., SageRowList& outRows, CString& strError)` |

### 소유권 체크리스트

코드 작성 후 반드시 확인한다.

- [ ] `new` 한 객체마다 `delete`하는 주체가 규약 1~3 중 하나로 특정되는가
- [ ] `PostMessage` 실패 경로에서 해제하는가
- [ ] `AfxBeginThread` 실패 경로에서 해제하는가
- [ ] 워커가 결과를 보내기 전 `::IsWindow`로 수신 창을 검증하는가
- [ ] 같은 객체를 두 경로에서 해제할 여지가 없는가

---

## 하드코딩 금지 (CRITICAL)

**코드 어디에도 값을 직접 박아 넣지 않는다. 이 규칙은 예외 없이 적용된다.**

### 숫자 리터럴 (매직 넘버)
```cpp
// 금지
if (nSelectedCount > 12) { ... }
buffer.resize(1024);

// 올바름 — SageDefine.h
constexpr int SAGE_RESULT_PAGE_MAX_ROWS = 12;
constexpr int SAGE_READ_BUFFER_SIZE = 1024;
```

### 문자열 리터럴 (매직 스트링)
```cpp
// 금지
CString strExt = L".xlsx";
AfxMessageBox(L"파일을 찾을 수 없습니다.");

// 올바름 — SageDefine.h
constexpr LPCWSTR SAGE_FILE_EXT_XLSX = L".xlsx";
constexpr LPCWSTR SAGE_UI_FILE_NOT_FOUND = L"파일을 찾을 수 없습니다.";
```

**UI 표시 문자열은 `SageDefine.h`에 `SAGE_UI_` 접두사 상수로 선언한다.**
이 프로젝트는 다국어를 지원하지 않으므로 i18n 키 / 리소스 문자열 테이블을 쓰지 않는다.
한국어 문자열을 상수로 두는 것이 이 프로젝트의 방식이다.

### 파일 경로 / 폴더명
```cpp
// 금지
strDataPath = L"C:\\SageLM\\data\\";

// 올바름 — 런타임 경로 API 또는 앱 설정 서비스를 통해 얻는다
```

### 워크플로 / 태스크 식별자
```cpp
// 금지
if (nWorkflowType == 1) { ... }

// 올바름 — SageDefine.h
constexpr int SAGE_WORKFLOW_SAMPLE = 1;
```

### 상수 위치 결정 규칙

| 성격 | 위치 |
|------|------|
| 앱 공통 상수, `WM_` 메시지, 컨트롤 ID, 버퍼 크기, 타임아웃 | `SageDefine.h` |
| UI 표시 문자열 | `SageDefine.h` (`SAGE_UI_` 접두사) |
| 워크플로 / 태스크 타입 | `SageDefine.h` |
| 도메인이 명확한 전용 상수 | 도메인 전용 `Sage*Define.h` |
| SQL 문자열 | 해당 Repository 내부 상수 |
| 경로 / 환경 정보 | 런타임 경로 API |

`SageDefine.h`가 과도하게 비대해지면 도메인 전용 `Sage*Define.h`로 분리한다.

### 하드코딩 의심 패턴 체크리스트

- [ ] 숫자 리터럴이 코드 안에 직접 있는가 → `SageDefine.h`로 이동
- [ ] 문자열 리터럴(`L"..."`)이 로직 안에 있는가 → `SageDefine.h`로 이동
- [ ] 경로 문자열이 코드 안에 있는가 → 런타임 경로 API로 대체
- [ ] 워크플로 / 태스크 타입을 정수 리터럴로 비교하는가 → 상수로 이동
- [ ] SQL 문자열이 코드 안에 흩어져 있는가 → Repository 내부 상수로 집약

---

## 네이밍 규칙

### 접두사는 `Sage` (CRITICAL)

**모든 코드의 접두사는 `Sage`를 쓴다.** 의뢰처 이름을 접두사로 쓰지 않는다.

업무별 코드도 `Sage` 접두사에 역할 이름을 붙인다. 의뢰처를 구분해야 하면
접두사가 아니라 **폴더**로 나눈다 (`coding-design` 참조).
프로젝트·앱 이름인 `SageLM`는 그대로 쓴다 (솔루션, `.vcxproj`,
`CSageLMApp` / `CSageLMView` / `CSageLMDoc`).

### 클래스명 (MFC 파생 여부로 갈린다)

**MFC 프레임워크 클래스와 MFC 컨트롤을 상속하면 `C` 접두사를 붙인다.**
이는 MFC 관례이며 이 프로젝트에서 지킨다.

```cpp
class CSageLMApp : public CWinApp
class CMainFrame : public CFrameWnd
class CSageTabCtrl : public CTabCtrl
class CSageHeaderCtrl : public CHeaderCtrl
```

**그 외 모든 클래스는 `C` 없이 `Sage` 접두사를 쓴다.**
`CDialog` 파생 클래스도 여기에 포함된다 (기존 코드 관례).

```cpp
class SageLoginDlg : public CDialog
class SageUserService
class SageUserRepository
```

| 대상 | 규칙 | 예 |
|------|------|-----|
| `CWinApp`/`CFrameWnd`/`CDocument`/`CView` 파생 | `C` + PascalCase | `CSageLMView` (기존 유지) |
| MFC 컨트롤 서브클래싱 | `CSage` + 역할 | `CSageTabCtrl` |
| **`CWnd` 파생 화면 영역(패널)** | **`Sage` + 역할 + `Panel`** | `SageWorkspacePanel` |
| `CDialog` 파생 | `Sage` + 역할 + `Dlg` | `SageCompanyDlg` |
| Service / Repository / Presenter | `Sage` + 역할 | `SageUserService` |
| DTO | `Sage` + 대상 + `Dto` | `SageUserDto` |

**패널과 다이얼로그에는 `C`를 붙이지 않는다.** `C` 접두사는 프레임워크 4종과 **컨트롤** 서브클래스에만 쓴다.
패널은 컨트롤이 아니라 화면이며, 화면 클래스는 `CDialog` 파생과 같은 취급이다.
`CSageWorkspacePanel`처럼 쓰지 않는다.

**파일명은 클래스명에서 `C` 접두사를 뺀 형태를 쓴다** (`CSageTabCtrl` → `SageTabCtrl.h/.cpp`).

약어는 PascalCase로 통일한다 (`Sql`, `Db`, `Pdf`, `Hwp`).
`SQLInitializer` 같은 전대문자 표기는 신규 코드에서 쓰지 않는다.

금지 예: `MyDoc`, `Manager1`, `TempClass`, `Helper`, `Utils`

### 멤버 변수
- `m_` 접두사 + 헝가리안 표기법

예: `m_strFilePath`, `m_nRetryCount`, `m_bRunning`

MFC 컨트롤 멤버는 `m_wnd` 접두사를 쓴다 (`m_wndResultList`, `m_wndLoginBtn`).

### 매개변수 / 지역 변수
- 헝가리안 표기법 유지 (`strInputPath`, `nWorkflowType`, `bRunning`)

### 상수
- 대문자 + `_` 구분, `SAGE_` 접두사

**공용 상수(`SageDefine.h`)와 모듈 전용 상수·enum 모두 `SAGE_`를 쓴다.**
접두사는 상수가 어디에 있느냐와 무관하게 하나뿐이다.
어디에 둘지는 아래 「상수 위치 결정 규칙」을 따른다.

```cpp
// app/ui/drawing/SageButton.h
enum SageButtonVariant { SAGE_BUTTON_SECONDARY, SAGE_BUTTON_PRIMARY };
enum SageButtonIcon    { SAGE_BUTTON_ICON_NONE, SAGE_BUTTON_ICON_SEARCH };
```

### Enum 위치

- **한 모듈에서만 쓰는 enum**은 그 모듈 헤더에 둔다 (위 예시)
- **여러 모듈이 공유하는 enum**은 `SageDefine.h`에 둔다
- enum 타입명은 PascalCase(`SageButtonVariant`), 값은 대문자 + `_`(`SAGE_BUTTON_PRIMARY`)
- 값에 타입명을 접두사로 반복하지 않는다 — `SAGE_BUTTON_PRIMARY`이지 `SAGE_BUTTON_VARIANT_PRIMARY`가 아니다

예: `SAGE_WORKFLOW_SAMPLE`, `SAGE_UI_WORKFLOW_LABEL`

### 함수명
- 동사 + 목적어 형태
- 함수명만 보고 목적이 드러나야 한다

예: `LoadWorkflowRows`, `ValidateInputPath`, `ExportResultExcel`

### 인터페이스명
- `I` 접두사 사용

예: `ISageWorkflowHandler`

---

## 타입 규칙

### BOOL / bool
- MFC/Win32 경계와 UI 계층에서는 `BOOL` 우선 사용
- 순수 계산 성격이 강한 내부 구현에서는 필요 시 `bool` 허용
- 프로젝트 전체 일관성을 해치지 않도록 신중히 사용한다

### 문자열
- `CString`을 기본으로 사용한다
- `std::wstring`은 이 프로젝트에서 쓰지 않는다

### BOOL 변수명
- 매개변수 / 지역변수: `isCompleted`, `bRunning`
- 멤버변수: `m_bIsCompleted`

---

## 상수 및 Enum 규칙

### 상수 선언
`constexpr`를 우선 사용한다.
MFC/Win32 메시지 상수 등 레거시 제약이 있는 경우에만 `#define`을 허용한다.

```cpp
constexpr UINT WM_SAGE_WORKFLOW_COMPLETE = WM_APP + 101;
constexpr int SAGE_WORKFLOW_SAMPLE = 1;
```

### 상수 위치
기본적으로 `SageDefine.h`에 선언한다.
도메인별 블록을 유지하되, **블록 구분에 주석을 쓰지 않는다.**
접두사(`SAGE_UI_`, `SAGE_WORKFLOW_`, `SAGE_TASK_`)로 그룹을 드러낸다.

---

## 함수 설계 규칙

### 반환 타입 원칙

#### 실패 가능한 함수
`BOOL`을 반환한다. 실패 이유가 필요하면 `CString& strError`를 출력 매개변수로 추가한다.

```cpp
BOOL LoadWorkflowRows(const CString& strInputPath, SageRowList& outRows, CString& strError);
```

#### 단순 상태 변경 / UI 갱신 함수
`void`를 사용한다.

```cpp
void UpdateExportButtonState();
void SetRunningState(BOOL bRunning);
```

### 예외 사용 원칙
복구 불가능한 초기화 실패, 내부 계약 위반 등 치명적 오류에만 제한적으로 사용한다.
복구 가능한 일반 실패는 `BOOL + strError` 방식을 우선한다.

### 포인터 반환 규약 (CRITICAL)

**raw pointer 반환은 허용한다.** 대신 아래 규약으로 계약을 고정한다.
이 프로젝트는 주석이 금지되므로 **반환 타입과 함수명이 계약의 전부**다.

#### 1. 반환 포인터는 기본적으로 비소유(borrowed)다

반환된 포인터의 소유권은 넘어가지 않는다. **호출자는 반환 포인터를 `delete`하지 않는다.**
소유자는 그 객체를 보관하는 클래스이며 해제도 그쪽에서 한다.

#### 2. null 가능성은 함수명이 결정한다

| 함수명 | 계약 | 호출부 |
|--------|------|--------|
| `Get*` | 반환값은 **항상 유효**하다 | NULL 검사하지 않는다 |
| `Find*` | 반환값이 **NULL일 수 있다** | 반드시 NULL을 검사한다 |

```cpp
SageUserService* GetUserService();
sageDBMgr.GetUserService()->ChangePassword(nUserId, strNewPassword, strError);

SageWorkflowHandler* FindHandler(int nWorkflowType);
SageWorkflowHandler* pHandler = FindHandler(nWorkflowType);
if (pHandler == NULL)
    return;
```

**함수명이 계약이고 호출부의 검사 여부는 그 결과다.**
이름과 호출부가 어긋나면 호출부가 아니라 **이름을 고친다.**
`Get*`인데 NULL이 될 수 있으면 `Find*`로 바꾸고, `Find*`인데 항상 유효하면 `Get*`으로 바꾼다.

#### 3. 소유권을 넘기는 함수는 이름에 드러낸다

소유권 이전이 필요하면 `Create` / `Detach` / `Release` / `Post` 등
이동 의미를 가진 동사를 함수명에 포함한다.
해제 책임은 위 **소유권 규약** 1~3을 따른다.

#### 4. 필수 내부 객체는 참조 반환을 우선 고려한다

앱 수명 동안 항상 존재하는 객체는 참조 반환이 계약을 더 강하게 표현한다.
다만 **기존 MFC / raw pointer 관리 패턴을 따르는 코드에서는 포인터 반환을 유지해도 된다.**
일관성을 깨면서까지 참조로 바꾸지 않는다.

#### 5. 출력 매개변수에 포인터를 넘기지 않는다

`SageUserService*& outService` 같은 형태는 계약을 흐린다.
조회 결과가 없을 수 있으면 **값 객체를 출력 매개변수로 채우고 `BOOL& bFound`로 존재 여부를 알린다.**

```cpp
BOOL SelectByLoginId(const CString& strLoginId, SageUserDto& dto, BOOL& bFound, CString& strError);
```

### 참조 반환의 전제

참조를 반환하려면 **반환 시점에 대상이 항상 유효해야 한다.**
초기화 실패로 무효해질 수 있으면 앱 시작 단계에서 실패를 차단하거나
(`InitInstance`에서 `AfxMessageBox` 후 `return FALSE`),
참조 대신 `Find*` 포인터 반환이나 출력 매개변수를 쓴다.

### MFC / 외부 라이브러리 시그니처

아래는 프레임워크 계약이므로 위 규약에 맞추려고 바꾸지 않는다.

- MFC 가상 함수 오버라이드
- 메시지 핸들러 및 콜백 시그니처
- MFC 마법사 생성 코드 (`CSageLMDoc* GetDocument() const;` 등)
- 외부 라이브러리가 요구하는 함수 시그니처
- 기존 ABI/API 호환성을 유지해야 하는 함수

---

## 메모리 및 객체 수명 규칙

- 스마트 포인터는 사용하지 않는다
- 객체 소유권은 위 **소유권 규약**과 멤버 구조를 통해 명확히 드러나야 한다

### raw pointer 멤버

스마트 포인터를 쓰지 않으므로 raw pointer 멤버는 허용한다 (지연 초기화, 헤더 의존 축소 목적).
**멤버 선언만으로는 소유 여부가 드러나지 않으므로, 클래스가 아래를 보장해야 한다.**

- 생성자에서 모든 포인터 멤버를 `NULL`로 초기화한다
- 소멸자에서 소유한 객체를 해제한다
- 복사 생성자와 대입 연산자를 `private`으로 막는다 (얕은 복사 후 이중 해제 방지)

```cpp
class SageDBMgr {
private:
    SageDBMgr();
    ~SageDBMgr();
    SageDBMgr(const SageDBMgr& rhs);
    SageDBMgr& operator=(const SageDBMgr& rhs);

private:
    SageUserService* m_pUserService;
};
```

외부 객체를 가리키기만 하는 비소유 포인터 멤버는 해제하지 않는다.
소유와 비소유가 한 클래스에 섞이면 멤버 이름으로 구분한다.
- 호출자가 생성하고 피호출자가 채우는 방식(출력 매개변수)을 우선 고려한다
- 레지스트리 성격 객체는 내부 보관 후 참조 또는 비소유 포인터(`Get*`)로 노출한다
- `new/delete`가 필요한 경우, 소유권 규약 1~3 중 어디에 해당하는지 명확해야 한다
- COM 객체와 파일 핸들은 초기화와 해제가 모든 경로에서 짝을 이루어야 한다

---

## 최종 판단 기준

문서에 없는 세부 판단이 필요할 때는 아래 기준을 따른다.

1. UI 응답성을 해치지 않는가
2. 소유권과 수명이 규약으로 특정되는가
3. 포인터를 반환한다면 함수명(`Get*` / `Find*`)이 null 계약과 일치하는가
4. 주석 없이 이름만으로 역할이 드러나는가
5. 실패 처리가 `BOOL + strError` 규약을 따르는가
6. 값이 코드에 직접 박혀 있지 않은가

새 파일·클래스를 만들거나 구조를 바꾸는 작업이면 **`coding-design`**을 함께 확인한다.
