#pragma once

#include "app/core/delivery/ISageDeliveryWriter.h"

class SageComObject;

class SageDeliveryExcelWriter : public ISageDeliveryWriter
{
public:
    virtual BOOL WriteDeliveryFile(const SageDeliveryFileDto& file, const CString& strOutputPath, CString& strError);

private:
    BOOL FindTemplatePath(CString& strTemplatePath, CString& strError) const;
    BOOL WriteWithExcel(SageComObject& excel, const SageDeliveryFileDto& file, const CString& strTemplatePath,
                        const CString& strOutputPath, CString& strError) const;
    BOOL WriteSheet(SageComObject& sheet, const SageDeliveryFileDto& file, CString& strError) const;
    BOOL KeepItemRowHeight(SageComObject& sheet, CString& strError) const;
    BOOL CopyPageLayout(SageComObject& sheet, int nPageIndex, CString& strError) const;
    BOOL AddPageBreak(SageComObject& sheet, int nPageIndex, CString& strError) const;
    BOOL WritePage(SageComObject& sheet, int nPageIndex, const CString& strCompany,
                   const SageDeliveryBlockDto& block, int nBlockPage, CString& strError) const;
    BOOL WriteItemRow(SageComObject& sheet, int nRow, int nNumber, const SageDeliveryItemDto& item,
                      CString& strError) const;
    BOOL WriteTotals(SageComObject& sheet, int nTopRow, const SageDeliveryBlockDto& block, CString& strError) const;
    BOOL SaveWorkbook(SageComObject& workbook, const CString& strOutputPath, CString& strError) const;
};
