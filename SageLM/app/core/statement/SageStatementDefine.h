#pragma once

#include "SageDefine.h"

constexpr SageMoney SAGE_PERCENT_BASE = 100;

constexpr SageMoney SAGE_STATEMENT_TAX_PERCENT = 10;
constexpr SageMoney SAGE_STATEMENT_TOTAL_LIMIT = WonToMoney(3000000);
constexpr SageMoney SAGE_STATEMENT_TARGET_MIN_TOTAL = WonToMoney(2900000);
constexpr SageMoney SAGE_STATEMENT_TARGET_MAX_TOTAL = WonToMoney(2980000);
constexpr SageMoney SAGE_STATEMENT_CONFIRM_MAX_TOTAL = WonToMoney(3500000);
constexpr SageMoney SAGE_STATEMENT_UNIT_PRICE_LIMIT = WonToMoney(900000);
constexpr SageMoney SAGE_STATEMENT_ONE_SHEET_MAX_TOTAL = WonToMoney(2900000);
constexpr int SAGE_STATEMENT_NO_INDEX = -1;
constexpr int SAGE_STATEMENT_MAX_LINES_PER_SHEET = 28;
constexpr int SAGE_STATEMENT_SPLIT_MAX_INPUT_LINES = 100;
constexpr LONGLONG SAGE_STATEMENT_SPLIT_MAX_SEARCH_STATES = 3000000;
constexpr LONGLONG SAGE_STATEMENT_SEARCH_WORD_BITS = 64;
constexpr int SAGE_STATEMENT_DATE_FIELD_COUNT = 3;
constexpr int SAGE_STATEMENT_FIRST_FILE_NUMBER = 1;
constexpr int SAGE_STATEMENT_FIRST_DUPLICATE_NUMBER = 2;
constexpr LPCWSTR SAGE_STATEMENT_ISO_DATE_PARSE_FORMAT = L"%d-%d-%d";
constexpr LPCWSTR SAGE_STATEMENT_DATE_TEXT_FORMAT = L"서 기   %d   년  %02d  월  %02d   일";
constexpr LPCWSTR SAGE_STATEMENT_RECIPIENT_FORMAT = L"%s      귀하";
constexpr LPCWSTR SAGE_STATEMENT_AMOUNT_FORMAT = L"일        금  :  \\ %s--      원정";
constexpr LPCWSTR SAGE_STATEMENT_FILE_NAME_FORMAT = L"%s %s 교수님 거래명세서 - (주) 랩마스터 (%02d월%02d일) - %s.xls";
constexpr LPCWSTR SAGE_STATEMENT_FILE_NAME_DUPLICATE_FORMAT = L"%s %s 교수님 거래명세서 - (주) 랩마스터 (%02d월%02d일) - %s (%d).xls";
constexpr LPCWSTR SAGE_STATEMENT_PATH_SEPARATOR = L"\\";
constexpr LPCWSTR SAGE_UI_STATEMENT_NAMES_MISSING = L"거래처 설정에서 이 상호의 정식명칭과 파일 이름 약칭을 먼저 넣으세요.";
constexpr LPCWSTR SAGE_UI_STATEMENT_RECORD_FAILED_FORMAT = L"파일은 저장했지만 발행 기록을 남기지 못했습니다 — %s";

constexpr LPCWSTR SAGE_UI_STATEMENT_INVALID_QUANTITY = L"수량이 1보다 작은 품목이 있습니다.";
constexpr LPCWSTR SAGE_UI_STATEMENT_INVALID_UNIT_PRICE = L"단가가 0원 이하인 품목이 있습니다.";
constexpr LPCWSTR SAGE_UI_STATEMENT_TOO_MANY_LINES = L"자동 분할할 수 있는 품목 수를 넘었습니다.";
constexpr LPCWSTR SAGE_UI_STATEMENT_SEARCH_TOO_LARGE = L"단가에 원 단위 미만 금액이 있어 자동 분할할 수 없습니다.";
constexpr LPCWSTR SAGE_UI_STATEMENT_NO_SPLIT_FOUND = L"규칙을 지키는 분할을 찾지 못했습니다.";

enum SageStatementIssueKind {
    SAGE_STATEMENT_TOTAL_OVER_LIMIT,
    SAGE_STATEMENT_DUPLICATE_TOTAL,
    SAGE_STATEMENT_UNIT_PRICE_OVER_LIMIT,
    SAGE_STATEMENT_LINE_COUNT_OVER,
    SAGE_STATEMENT_TOTAL_OUTSIDE_TARGET
};

enum SageStatementSplitStatus {
    SAGE_STATEMENT_SPLIT_DONE,
    SAGE_STATEMENT_SPLIT_NEEDS_CONFIRMATION
};
