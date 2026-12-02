---
name: git-workflow
description: >
  SageLM 프로젝트의 Git 워크플로우 skill. 브랜치 생성, 커밋, develop 머지, 릴리스 등 모든 Git 작업 시 반드시 이 skill을 참조한다.
  트리거 조건: "브랜치", "커밋", "PR", "머지", "기능 추가", "버그 수정", "리팩토링", "git", "push", "작업 시작", "릴리스", "배포" 등이 언급되면 이 skill을 트리거한다.
  CRITICAL: 새 작업을 시작하기 전에 반드시 이 skill을 확인한다. 브랜치는 작업 단위별로 소규모로 생성하고, 커밋은 하나의 변경 목적당 하나만 생성한다. 이 규칙은 예외 없이 적용된다.
---

# Git Workflow 규칙

## 목적

이 규칙은 SageLM 프로젝트의 Git 운영 기준을 정의한다.
다음 목표를 가진다.

- 배포 브랜치 안정성 유지
- 통합 개발 흐름 명확화
- 커밋 히스토리 품질 유지
- 릴리스 단위 산출물 관리
- 변경 목적과 범위를 추적 가능하게 유지

---

## 기본 원칙

- `main`과 `develop`에는 직접 커밋하지 않는다
- 모든 작업은 작업 브랜치에서 수행한다
- **PR을 쓰지 않는다.** 작업이 끝나면 에이전트가 `develop`에 직접 squash 머지하고 push한다 (아래 「develop 머지」). 이것이 작업 루프의 마지막 단계다 — 사용자 확인을 따로 받지 않는다 (2026-11-27 사용자 결정)
- `develop → main`은 사용자가 릴리스를 지시할 때만 한다
- 머지 후에는 작업 브랜치를 삭제한다
- 머지 이력은 `docs/decisions/MERGE_LOG.md`에 기록한다

## 브랜치 단위 원칙 (엄격 적용)

**브랜치는 반드시 하나의 작업 단위만 담는다.**

- 하나의 브랜치 = 하나의 기능 / 하나의 버그 수정 / 하나의 리팩토링
- 여러 작업을 하나의 브랜치에 묶지 않는다
- 릴리스 전체를 하나의 브랜치로 처리하지 않는다
- 작업 범위가 커지면 더 작은 단위로 나눠 순차적으로 진행한다

잘못된 예:
- `feature/new-workflow` 에 조회, 엑셀 생성, 정렬 수정, UI 변경을 모두 포함

올바른 예:
- `feature/result-filter-criteria-select` → `fix/result-table-sort-order` → ...

## 커밋 단위 원칙 (엄격 적용)

**커밋은 반드시 하나의 변경 목적당 하나만 생성한다.**

- 하나의 커밋 = 하나의 목적 (기능 추가 / 버그 수정 / 설정 변경 중 하나)
- 여러 파일이 바뀌어도 같은 목적이면 하나의 커밋
- 다른 목적의 변경은 반드시 별도 커밋으로 분리
- 빌드 오류 수정, 인코딩 설정, include 경로 수정은 각각 별도 커밋

잘못된 예:
- 기능 구현 + 버그 수정 + 설정 변경을 하나의 커밋에 묶음

올바른 예:
- `feat: 결과 검색 기준 셀렉박스 추가`
- `fix: PCH 경로 불일치 수정`
- `chore: UTF-8 컴파일러 옵션 추가`

---

## 브랜치 전략

| 브랜치 | 용도 | 예시 |
|---|---|---|
| `main` | 배포 가능한 안정 버전 | — |
| `develop` | 통합 개발 브랜치 | — |
| `feature/*` | 기능 개발 | `feature/result-filter-criteria-select` |
| `fix/*` | 버그 수정 | `fix/enable-clipboard-shortcuts` |
| `refactor/*` | 구조 개선 | `refactor/view-panel-split` |
| `docs/*` | 문서 작업 | `docs/release-notes-v1.1` |
| `chore/*` | 빌드·하네스·설정 (코드 동작 변화 없음) | `chore/verify-script` |

---

## 브랜치 흐름

```text
feature/* │ fix/* │ refactor/* │ docs/* │ chore/*
          ↓
       develop
          ↓
        main
```

### 원칙
- 일반 작업 브랜치는 모두 `develop`으로 squash 머지한다
- `main`은 직접 수정하지 않는다
- `develop → main`은 버전 릴리스 시점에만 수행한다
- 현재 `release` 브랜치는 운영하지 않는다

---

## 작업 시작 절차

작업 시작 전 반드시 최신 `develop` 기준으로 브랜치를 생성한다.

```bash
git checkout develop
git pull origin develop
git checkout -b <타입>/<작업명>
```

### 예시
- 기능 추가: `feature/result-table-date-column`
- 버그 수정: `fix/result-table-sort-order`
- 구조 개선: `refactor/view-panel-split`
- 문서 작업: `docs/release-notes-v1.1`

---

## 커밋 규칙

### 커밋 단위
- 한 커밋은 하나의 변경 목적만 가진다
- 기능, 리팩토링, 문서 수정, 버그 수정을 한 커밋에 섞지 않는다
- 의미 없는 대량 커밋을 금지한다
- 리뷰 가능한 단위로 자주 커밋한다

### 커밋 타입
- `feat` : 새 기능
- `fix` : 버그 수정
- `style` : 화면 스타일 / 색상 / 정렬 등 표시 변경 (동작 변경 없음)
- `refactor` : 동작 변경 없는 구조 개선
- `docs` : 문서 작업
- `test` : 테스트 추가/수정
- `chore` : 빌드, 설정, 기타 유지보수

`style`과 `refactor` 구분: 화면에 보이는 결과가 바뀌면 `style`, 코드 구조만 바뀌고 결과가 같으면 `refactor`.

### 커밋 메시지 형식
```text
타입: 한 줄 요약
```

### 커밋 메시지 세부 규칙
- 기본은 제목 한 줄만 사용한다
- 제목은 `타입: 변경 요약` 형식을 유지한다
- 제목만으로 변경 목적이 충분하면 body를 붙이지 않는다
- 하나의 목적 아래 하위 변경이 2개 이상이면 빈 줄 뒤 body bullet을 허용한다
- body는 구현 세부사항 나열이 아니라 리뷰 관점의 변경 포인트만 적는다

### body 형식
```text
타입: 한 줄 요약

- 변경 1
- 변경 2
- 참고 사항
```

### 예시
```text
feat: 결과 검색 기준 셀렉박스 추가
fix: 결과 표 정렬 기준을 같은 담당자 내 등록일 순으로 변경
style: 검색 기준 콤보를 입력 콤보 스타일로 통일
refactor: 가격 패널을 View에서 분리
docs: RELEASE_NOTES v1.1 추가
```

```text
feat: 결과 표 미분류 항목 그룹핑 적용

- 미매칭 항목의 정렬용 원본 이름 보존
- 정렬키에 sortName을 담당자보다 앞에 복원
- 미등록 항목은 기타 섹션 맨 뒤로 배치
```

---

## develop 머지 (PR 없음)

작업 루프의 마지막 단계다. 아래 체크리스트를 채운 뒤 **에이전트가 순서대로 실행한다.**

### 머지 전 체크리스트

- [ ] 커밋 메시지가 컨벤션을 따르는가
- [ ] 작업 브랜치에서 `scripts/verify.ps1`이 통과했는가 (빌드 · 등록 검사 · 단위 테스트)
- [ ] `code-review-expert` 리뷰에서 Blocker가 없는가
- [ ] 기록(`DEBT_LOG` · 계획 문서 · `MERGE_LOG`)을 이 브랜치에 커밋했는가
- [ ] UI 변경이면 앱을 띄워 확인한 스크린샷을 사용자에게 보여줬는가

### 절차

```bash
git checkout develop
git pull origin develop
git merge --squash <브랜치>                     # 충돌하면 git reset --merge 후 멈추고 보고
powershell -ExecutionPolicy Bypass -File scriptserify.ps1   # 머지된 상태로 다시 검증
git commit                                       # 아래 「squash merge 메시지 형식」
git push origin develop
git branch -D <브랜치>                           # squash라 -d는 거부된다
```

- verify가 실패하면 `git reset --merge`로 develop을 되돌리고 **push하지 않는다.** 작업 브랜치에서 고친 뒤 다시 머지한다
- 작업 브랜치는 원격에 push하지 않는다. 로컬에서 만들고 머지 후 지운다
- `develop`에 force push하지 않는다

---

## 머지 전략

### 기본 전략
- 작업 브랜치에서 `develop`으로 머지할 때는 **squash merge**를 기본으로 사용한다
- 여러 개의 작업 커밋을 `develop`에 깔끔한 단위로 남긴다
- 불필요한 merge commit은 만들지 않는다
- squash 커밋 제목이 `develop`에 남는 그 작업의 이름이다
- 브랜치 안의 개별 커밋 제목은 squash 본문 bullet이 되므로 의미 있는 문장으로 유지한다

### squash merge 메시지 형식
기본적으로 아래 형식을 따른다.

```text
타입: 작업 한 줄 요약

* 타입: 하위 변경 요약 1
* 타입: 하위 변경 요약 2
```

예시:

```text
fix: 데이터 관리 탭 목록 UI 수정 4건

* fix: 목록 컬럼 폭 자동 조정
* style: CRUD 버튼 가운데 정렬
```

원칙:
- squash merge 본문은 브랜치의 핵심 작업 단위를 bullet로 요약한다
- bullet은 커밋 제목처럼 읽히도록 `타입: 요약` 형식을 유지한다
- 의미 없는 자동 생성 문구보다 변경 목적이 드러나는 bullet을 우선한다

### 예외
- 커밋 히스토리 자체가 의미 있는 경우에만 별도 판단한다

---

## 릴리스 머지 (`develop → main`)

버전 릴리스 시점의 `develop → main` 머지는 아래 형식을 사용한다.

```text
Release: develop -> main (주요 변경 요약)
```

예시:

```text
Release: develop -> main (결과 표 그룹핑/구분선, 클립보드 단축키, 검색 기준 셀렉박스)
```

- 요약에는 이번 릴리스에 포함된 주요 변경을 쉼표로 나열한다
- 릴리스 머지는 squash하지 않는다 (`develop` 히스토리를 보존한다)

---

## 머지 후 정리

머지 완료 후 작업 브랜치는 즉시 삭제한다.

```bash
git checkout develop
git branch -D <브랜치명>
git push origin --delete <브랜치명>   # 원격에 올린 적이 있을 때만
```

역할이 끝난 브랜치를 장기간 남겨두지 않는다.

---

## develop / main 보호 원칙

### develop
- 직접 커밋 금지 — 작업 브랜치의 squash 머지로만 반영한다
- force push 금지
- 통합 개발 기준 브랜치로 사용

### main
- 직접 커밋 금지
- 배포 가능한 안정 버전만 반영
- 사용자가 릴리스를 지시할 때 「릴리스 머지」로만 반영

---

## 문서 브랜치 운영 원칙

`docs/*` 브랜치도 같은 「develop 머지」 절차를 따른다.

- 구조 문서 변경 시 관련 문서와 함께 정리한다

---

## 머지 작업 로그

`develop`에 머지할 때마다 `docs/decisions/MERGE_LOG.md`에 아래 형식으로 기록한다.
기록은 **머지 직전 작업 브랜치 안에서** `docs:` 커밋으로 넣는다 — squash에 함께 들어간다.

```markdown
## [yyyy-mm-dd] 브랜치명
- **목적**: 무엇을 위한 작업인지
- **변경 내용**: 주요 작업 요약
- **검증**: verify 결과 (테스트 수 등)
```

이 기록은 변경 이력 추적과 의사결정 회고를 위한 공식 로그로 본다.

---

## 릴리스 태그

버전 릴리스 시점에 `main`에 태그를 남긴다.

### 형식
```text
v<major>.<minor>
```

### 예시
- `v0.9`
- `v1.0`
- `v1.1`

태그와 함께 `docs/RELEASE_NOTES.md`에 해당 버전 변경 내역을 기록한다.

---

## 최종 원칙

이 워크플로우의 핵심은 다음과 같다.

- 작업은 항상 목적이 분명한 브랜치에서 시작한다
- 통합은 `develop`에서 수행한다
- 배포 반영은 `main`에서 관리한다
- 머지 기록(`MERGE_LOG`)은 단순 병합 흔적이 아니라 변경 목적과 범위를 기록하는 문서다
- 모든 릴리스는 실행 가능한 상태와 기록(RELEASE_NOTES, MERGE_LOG)을 함께 남긴다
