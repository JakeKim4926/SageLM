# PR 작업 로그

PR을 생성하거나 머지할 때마다 아래 형식으로 기록한다. 형식은 `git-workflow` 스킬을 따른다.

```markdown
## [yyyy-mm-dd] 브랜치명
- **목적**: 무엇을 위한 작업인지
- **변경 내용**: 주요 작업 요약
- **PR 링크**: (있으면)
- **결과**: merged / closed / pending
```

---

## [2026-09-01] refactor/remove-taechang-business-code
- **목적**: SageTaechang 복사본을 재사용 가능한 베이스로 만들기 위해 의뢰처 전용 업무 코드를 제거
- **변경 내용**: 단가/미수금 도메인, 워크플로 핸들러 3종, Excel 서비스 3종, 전용 패널·다이얼로그, templates/tools 삭제. 워크플로 실행과 결과 행 변환을 `ISageWorkflowHandler`로 이전. 사이드바 로그인 게이트를 핸들러 속성으로 전환. `SageDefine.h` 미참조 상수 492개 제거
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] feat/sample-workflow
- **목적**: 워크플로 추가 경로가 실제로 동작하는지 확인할 최소 사례 확보
- **변경 내용**: `SageSampleWorkflowHandler` 추가, 레지스트리 등록 1곳 + 사이드바 항목 1개로 배선 확인
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] refactor/rename-project-to-sagelm
- **목적**: 프로젝트 정체성을 SageLM로 변경
- **변경 내용**: 폴더·솔루션·vcxproj·rc·아이콘 파일명, `CSageLMApp/Doc/View` 클래스명, 리소스 문자열, 창 제목, 앱 타이틀
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] chore/gitignore-cleanup
- **목적**: 스킬 공유와 잔재 제거
- **변경 내용**: `.claude/` 전체 무시 해제(로컬 설정만 무시), SageNexus 잔재 규칙 제거, keep 규칙 활성화
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] chore/rename-skills-to-sagelm
- **목적**: 프로젝트 스킬을 베이스 기준으로 정렬
- **변경 내용**: `sagetaechang-plan/ui` → `sagelm-plan/ui`, 삭제된 폴더·패널·상수를 가리키던 설명 수정, 의뢰처 업무 용어를 일반 용어로 교체
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] docs/reset-base-docs
- **목적**: 의뢰처 진행 기록을 걷어내고 베이스 문서 골격 마련
- **변경 내용**: DEBT_LOG·PR_LOG·RELEASE_NOTES·REFACTORING_PLAN 재작성, DESIGN_PLAN·UI_PROGRESS·디자인 목업 삭제, README 재작성
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] chore/neutralize-default-admin-password
- **목적**: 기본 관리자 비밀번호에서 의뢰처 이름 제거
- **변경 내용**: `SAGE_DEFAULT_ADMIN_PW`를 중립 문자열로 교체. 비밀번호가 소스에 박혀 있는 구조는 DEBT_LOG에 위험도 높음으로 기록
- **결과**: merged (develop, 2026-09-01)

## [2026-09-01] 릴리스 v1.0
- **목적**: 베이스 정비 결과를 main에 반영
- **변경 내용**: `develop -> main` 릴리스 머지, `v1.0` 태그
- **결과**: merged (main, 2026-09-01)
