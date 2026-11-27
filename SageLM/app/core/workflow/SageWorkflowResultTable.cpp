#include "pch.h"
#include "app/core/workflow/SageWorkflowResultTable.h"
#include "app/core/workflow/SageWorkflowResultPresenter.h"
#include "SageDefine.h"

namespace {

const SageWorkflowColumn g_genericColumns[] = {
	{ SAGE_UI_RESULT_FIELD, SAGE_COLUMN_ALIGN_CENTER, SAGE_RESULT_FIELD_WIDTH, FALSE, SAGE_RESULT_FIELD_FIELD },
	{ SAGE_UI_RESULT_VALUE, SAGE_COLUMN_ALIGN_CENTER, SAGE_RESULT_MIN_VALUE_WIDTH, TRUE, SAGE_RESULT_FIELD_VALUE },
	{ SAGE_UI_RESULT_STATUS, SAGE_COLUMN_ALIGN_CENTER, SAGE_RESULT_STATUS_WIDTH, FALSE, SAGE_RESULT_FIELD_STATUS },
	{ SAGE_UI_RESULT_REASON, SAGE_COLUMN_ALIGN_CENTER, SAGE_RESULT_REASON_WIDTH, FALSE, SAGE_RESULT_FIELD_REASON }
};

constexpr int SAGE_GENERIC_COLUMN_COUNT = sizeof(g_genericColumns) / sizeof(g_genericColumns[0]);

}

namespace SageWorkflowResultTable {

int GetGenericColumnCount() {
	return SAGE_GENERIC_COLUMN_COUNT;
}

const SageWorkflowColumn& GetGenericColumn(int nColumnIndex) {
	return g_genericColumns[nColumnIndex];
}

CString GetRowText(const SageResultRow& row, SageResultField nField) {
	switch (nField) {
	case SAGE_RESULT_FIELD_VALUE:               return row.m_strValue;
	case SAGE_RESULT_FIELD_STATUS:              return row.m_strStatus;
	case SAGE_RESULT_FIELD_REASON:              return row.m_strReason;
	default:                                    return row.m_strField;
	}
}

CString FormatAmountNumber(__int64 nAmount) {
	BOOL bNegative = (nAmount < 0) ? TRUE : FALSE;
	CString strDigits;
	strDigits.Format(SAGE_UI_SUMMARY_AMOUNT_FORMAT, bNegative ? -nAmount : nAmount);

	for (int i = strDigits.GetLength() - SAGE_AMOUNT_GROUP_DIGITS; i > 0; i -= SAGE_AMOUNT_GROUP_DIGITS)
		strDigits.Insert(i, SAGE_UI_AMOUNT_GROUP_SEPARATOR);

	return bNegative ? CString(SAGE_UI_AMOUNT_NEGATIVE_MARK) + strDigits : strDigits;
}

void DistributeColumnWidths(
	const std::vector<SageColumnWidthSpec>& arrSpecs,
	int nTotalWidth,
	std::vector<int>& outWidths) {
	outWidths.clear();
	int nColumnCount = static_cast<int>(arrSpecs.size());
	if (nColumnCount == 0 || nTotalWidth <= 0)
		return;

	int nFixedWidth = 0;
	int nStretchDefinedWidth = 0;
	int nDefinedWidth = 0;
	int nLastStretchIndex = SAGE_LIST_NO_ITEM;
	for (int i = 0; i < nColumnCount; ++i) {
		nDefinedWidth += arrSpecs[i].nWidth;
		if (arrSpecs[i].bStretch) {
			nStretchDefinedWidth += arrSpecs[i].nWidth;
			nLastStretchIndex = i;
			continue;
		}
		nFixedWidth += arrSpecs[i].nWidth;
	}

	outWidths.resize(nColumnCount);
	if (nStretchDefinedWidth > 0) {
		int nStretchWidth = nTotalWidth - nFixedWidth;
		if (nStretchWidth < nStretchDefinedWidth) {
			for (int i = 0; i < nColumnCount; ++i)
				outWidths[i] = arrSpecs[i].nWidth;
			return;
		}

		int nAssignedWidth = 0;
		for (int i = 0; i < nColumnCount; ++i) {
			if (!arrSpecs[i].bStretch) {
				outWidths[i] = arrSpecs[i].nWidth;
				continue;
			}
			outWidths[i] = (i == nLastStretchIndex)
				? nStretchWidth - nAssignedWidth
				: ::MulDiv(arrSpecs[i].nWidth, nStretchWidth, nStretchDefinedWidth);
			nAssignedWidth += outWidths[i];
		}
		return;
	}

	int nAssignedWidth = 0;
	for (int i = 0; i < nColumnCount; ++i) {
		outWidths[i] = arrSpecs[i].nWidth;
		if (nTotalWidth > nDefinedWidth) {
			outWidths[i] = (i == nColumnCount - 1)
				? nTotalWidth - nAssignedWidth
				: ::MulDiv(arrSpecs[i].nWidth, nTotalWidth, nDefinedWidth);
		}
		nAssignedWidth += outWidths[i];
	}
}

}
