#include "pch.h"
#include "app/core/statement/SageStatementPublisher.h"
#include "app/core/statement/SageStatementDocument.h"

namespace {

class SageSilentPublishListener : public ISageStatementPublishListener
{
public:
    virtual void OnFileStarted(int nFileIndex, int nFileCount, const CString& strFileName) {
        UNREFERENCED_PARAMETER(nFileIndex);
        UNREFERENCED_PARAMETER(nFileCount);
        UNREFERENCED_PARAMETER(strFileName);
    }
};

}

BOOL SageStatementPublisher::LoadTargets(ISageStatementStore& store, const CString& strCompany, const CString& strProfessor,
                                         SageStatementCustomerDto& outCustomer, SageStatementTargetsDto& outTargets,
                                         CString& strError) {
    outCustomer = SageStatementCustomerDto();
    outTargets = SageStatementTargetsDto();
    if (!store.LoadCustomer(strCompany, strProfessor, outCustomer, strError))
        return FALSE;
    std::vector<SageStatementSourceDto> arrSources;
    if (!store.LoadSources(strCompany, strProfessor, arrSources, strError))
        return FALSE;
    SageStatementDocument::BuildTargets(arrSources, outTargets);
    return TRUE;
}

void SageStatementPublisher::Publish(ISageStatementStore& store, ISageStatementWriter& writer,
                                     const SageStatementPublishRequestDto& request, SageStatementPublishResultDto& outResult) {
    SageSilentPublishListener listener;
    Publish(store, writer, request, listener, outResult);
}

void SageStatementPublisher::Publish(ISageStatementStore& store, ISageStatementWriter& writer,
                                     const SageStatementPublishRequestDto& request, ISageStatementPublishListener& listener,
                                     SageStatementPublishResultDto& outResult) {
    outResult = SageStatementPublishResultDto();
    if (!SageStatementDocument::HasCustomerNames(request.m_customer)) {
        outResult.m_strError = SAGE_UI_STATEMENT_NAMES_MISSING;
        return;
    }
    std::map<CString, int> mapNextFileNumbers;
    for (const SageStatementDocumentDto& document : request.m_arrDocuments) {
        SageStatementFileContentDto content = SageStatementDocument::BuildFileContent(request.m_customer, document);
        SageStatementFileResultDto file;
        file.m_strDate = document.m_strDate;
        PickFreeFileName(writer, request, document.m_strDate, mapNextFileNumbers, file);
        listener.OnFileStarted(static_cast<int>(outResult.m_arrFiles.size()), static_cast<int>(request.m_arrDocuments.size()),
                               file.m_strFileName);
        file.m_nTotal = content.m_nTotal;
        if (writer.WriteStatementFile(content, file.m_strFilePath, file.m_strError)) {
            file.m_bSaved = TRUE;
            CString strRecordError;
            if (!store.SaveIssuedStatement(request.m_customer, document, file.m_strFilePath, content.m_nTotal, strRecordError))
                file.m_strError.Format(SAGE_UI_STATEMENT_RECORD_FAILED_FORMAT, strRecordError.GetString());
        }
        outResult.m_arrFiles.push_back(file);
    }
}

void SageStatementPublisher::PickFreeFileName(ISageStatementWriter& writer, const SageStatementPublishRequestDto& request,
                                              const CString& strIsoDate, std::map<CString, int>& mapNextFileNumbers,
                                              SageStatementFileResultDto& outFile) {
    std::map<CString, int>::const_iterator it = mapNextFileNumbers.find(strIsoDate);
    int nFileNumber = (it == mapNextFileNumbers.end()) ? SAGE_STATEMENT_FIRST_FILE_NUMBER : it->second;
    for (;;) {
        outFile.m_strFileName = SageStatementDocument::BuildFileName(request.m_customer, strIsoDate, nFileNumber);
        outFile.m_strFilePath = BuildFilePath(request.m_strFolder, outFile.m_strFileName);
        if (!writer.HasFile(outFile.m_strFilePath))
            break;
        ++nFileNumber;
    }
    mapNextFileNumbers[strIsoDate] = nFileNumber + 1;
}

CString SageStatementPublisher::BuildFilePath(const CString& strFolder, const CString& strFileName) {
    CString strPath = strFolder;
    if (!strPath.IsEmpty() && strPath.Right(1) != SAGE_STATEMENT_PATH_SEPARATOR)
        strPath += SAGE_STATEMENT_PATH_SEPARATOR;
    return strPath + strFileName;
}
