# CLAUDE.md

Behavioral guidelines to reduce common LLM coding mistakes. Merge with project-specific instructions as needed.

**Tradeoff:** These guidelines bias toward caution over speed. For trivial tasks, use judgment.

## 0. Always Answer in Korean

**Always respond in Korean, even when I write to you in English.** This applies to all explanations, summaries, and discussion. (Code, identifiers, file paths, and commit messages stay as-is.)


## 1. Think Before Coding

**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.
- Do not write, modify, execute, or create code unless I explicitly approve the coding step first.

**No guessing (CRITICAL).**
- Never fill an unknown value with a plausible number. Frame thickness, padding, row height, offsets — read them from the code, measure them at runtime, or ask.
- If you cannot verify a value, say so and build the way to verify it (a measurement call, a logged value) before changing code.
- When I give you a screenshot, a log, or a file, the answer is in there or in the code. Re-read it. Do not answer from memory of how things usually work.
- Never report a guess as a measurement. If you assumed, say "assumed" in the same sentence.

## 2. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

## 3. Surgical Changes

**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

## 4. Goal-Driven Execution

**Define success criteria. Loop until verified.**

Transform tasks into verifiable goals:
- "Add validation" → "Write tests for invalid inputs, then make them pass"
- "Fix the bug" → "Write a test that reproduces it, then make it pass"
- "Refactor X" → "Ensure tests pass before and after"

For multi-step tasks, state a brief plan:
```
1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

---

## 5. SageLM 개발 루프

**이 프로젝트:** 랩마스터(연구실 시약 납품 업체)의 주문 원장을 SQLite로 옮기고 거래명세서·납품서를 자동 작성하는 MFC 앱.

| 무엇 | 어디 |
|---|---|
| 요구사항 원본 (항목 ID `F*`, `R-*`, 미결 `Q-*`) | `docs/SPEC.md` |
| 진행 중인 계획과 Step별 verify 기준 | `docs/decisions/REFACTORING_PLAN.md` (`sagelm-plan`) |
| 디자인 — Claude Design이 만든다 | 요청서 `docs/design/DESIGN_BRIEF.md`, 결과 사본 `docs/design/*.dc.html` |
| 남긴 위험 | `docs/DEBT_LOG.md` (`debt-log-guard`) |
| 원본 엑셀 (저장소 밖, 커밋 금지) | `D:\Jake\SageLM\` |

작업 한 단위는 이 순서로 돈다:

1. **계획 확인** — 계획 문서에서 현재 Step과 verify 기준을 읽는다. 그 Step의 상태 열에 적힌 SPEC `Q-*`가 미결이면 착수하지 않고 묻는다. 사용자가 「가정대로 진행」을 승인하면 진행하고 그 사실을 `DEBT_LOG`에 남긴다
2. **⏸ 승인** — 이번 단위에서 만들 것(파일·클래스·테스트)을 짧게 제시하고 코딩 승인을 받는다 (1장 규칙)
3. **브랜치** — `git-workflow` (`develop`에서 분기)
4. **배치 → 코드** — `coding-design`으로 위치를 정하고 `coding-rules`대로 쓴다. 화면이면 `sagelm-ui` + 디자인 사본
5. **테스트** — `core` 업무 규칙은 `SageLM.Tests`에 테스트를 함께 쓴다. 업무 규칙 테스트는 이름에 SPEC ID를 넣는다
6. **검증** — 아래 명령이 통과해야 끝난 것이다. 화면 변경은 앱을 띄워 확인한다 (아래 「앱 실행」)
7. **리뷰** — `code-review-expert`
8. **기록** — `debt-log-guard`(⏸ 기록 전 제안) → 계획 문서 갱신 → `MERGE_LOG`
9. **커밋 → develop 머지** — 작업 브랜치에 커밋하고 `git-workflow` 「develop 머지」 절차대로 **squash 머지 → 재검증 → push → 브랜치 삭제**까지 끝낸다. 확인을 따로 받지 않는다. 이것이 루프의 끝이다. `main` 릴리스는 사용자가 지시할 때만

### 검증

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify.ps1
```

`Debug|x64` 솔루션 빌드 → vcxproj/filters 등록 누락 검사 → 단위 테스트. 실패하면 exit 1.
다른 구성은 `-Configuration Release -Platform Win32`.
`-SkipBuild`는 **마지막 빌드 산출물로 테스트한다** — 코드를 바꾼 뒤에는 쓰지 않는다.

### 앱 실행

- 실행 파일: `Debug_x64\SageLM.exe` (verify가 빌드한 것)
- DB: `Debug_x64\data\estimate.db` — 없으면 첫 실행 때 만든다. 지우면 초기화된다
- 첫 실행 때 `admin` 계정의 **임의 초기 비밀번호가 메시지 상자에 한 번만** 표시되고, 첫 로그인에서 변경을 강제한다. 화면 확인 중이면 그 값을 스크린샷으로 읽는다

### 검증

```powershell
powershell -ExecutionPolicy Bypass -File scripts\verify.ps1
```

`Debug|x64` 솔루션 빌드 → vcxproj/filters 등록 누락 검사 → 단위 테스트. 실패하면 exit 1.
빌드를 건너뛰려면 `-SkipBuild`, 다른 구성은 `-Configuration Release -Platform Win32`.

**SPEC과 코드가 어긋나면 코드를 SPEC에 맞추지 말고 먼저 묻는다.** SPEC이 틀렸을 수 있다. 결정이 나면 SPEC을 먼저 고친다 (9장 변경 이력).

---

**These guidelines are working if:** fewer unnecessary changes in diffs, fewer rewrites due to overcomplication, and clarifying questions come before implementation rather than after mistakes.
