#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/statement/SageStatementDocument.h"
#include "app/core/statement/SageStatementPublisher.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

SageStatementCustomerDto MakeCustomer() {
    SageStatementCustomerDto customer;
    customer.m_strCompany = L"고대구로병원";
    customer.m_strProfessor = L"최은서";
    customer.m_strFormalName = L"고려대학교구로병원";
    customer.m_strFileShortName = L"고대구로";
    return customer;
}

SageStatementItemDto MakeLine(__int64 nId, LPCWSTR pszOrderNo, int nQuantity, SageMoney nUnitPrice) {
    SageStatementItemDto item;
    item.m_nOrderItemId = nId;
    item.m_strOrderNo = pszOrderNo;
    item.m_strItemName = L"Falcon, 352052, 5ml FACS Tube, 1000/cs";
    item.m_strUnit = L"cs";
    item.m_nQuantity = nQuantity;
    item.m_nUnitPrice = nUnitPrice;
    return item;
}

SageStatementDocumentDto MakeDocument(LPCWSTR pszDate) {
    SageStatementDocumentDto document;
    document.m_strDate = pszDate;
    document.m_arrLines.push_back(MakeLine(1, L"LM260904A-01", 3, WonToMoney(160000)));
    return document;
}

SageStatementSourceDto MakeSource(__int64 nId, LPCWSTR pszOrderNo, int nQuantity, int nIssued, BOOL bHasPrice) {
    SageStatementSourceDto source;
    source.m_nOrderItemId = nId;
    source.m_strOrderNo = pszOrderNo;
    source.m_bHasQuantity = TRUE;
    source.m_nQuantity = nQuantity;
    source.m_nIssuedQuantity = nIssued;
    source.m_bHasUnitPrice = bHasPrice;
    source.m_nUnitPrice = WonToMoney(1000);
    return source;
}

class FakeStatementStore : public ISageStatementStore
{
public:
    std::vector<CString> arrRecordedPaths;

    virtual BOOL LoadCustomer(const CString& strCompany, const CString& strProfessor, SageStatementCustomerDto& outCustomer,
                              CString& strError) {
        UNREFERENCED_PARAMETER(strCompany);
        UNREFERENCED_PARAMETER(strProfessor);
        UNREFERENCED_PARAMETER(strError);
        outCustomer = MakeCustomer();
        return TRUE;
    }
    virtual BOOL LoadSources(const CString& strCompany, const CString& strProfessor, std::vector<SageStatementSourceDto>& arrSources,
                             CString& strError) {
        UNREFERENCED_PARAMETER(strCompany);
        UNREFERENCED_PARAMETER(strProfessor);
        UNREFERENCED_PARAMETER(strError);
        arrSources.clear();
        return TRUE;
    }
    virtual BOOL SaveIssuedStatement(const SageStatementCustomerDto& customer, const SageStatementDocumentDto& document,
                                     const CString& strFilePath, SageMoney nTotal, CString& strError) {
        UNREFERENCED_PARAMETER(customer);
        UNREFERENCED_PARAMETER(document);
        UNREFERENCED_PARAMETER(nTotal);
        UNREFERENCED_PARAMETER(strError);
        arrRecordedPaths.push_back(strFilePath);
        return TRUE;
    }
};

class FakeStatementWriter : public ISageStatementWriter
{
public:
    FakeStatementWriter() : nFailAt(-1), nCalls(0) {}

    int nFailAt;
    int nCalls;
    std::vector<SageStatementFileContentDto> arrContents;
    std::vector<CString> arrExistingPaths;

    virtual BOOL HasFile(const CString& strPath) {
        for (const CString& strExisting : arrExistingPaths) {
            if (strExisting == strPath)
                return TRUE;
        }
        return FALSE;
    }
    virtual BOOL WriteStatementFile(const SageStatementFileContentDto& content, const CString& strOutputPath, CString& strError) {
        UNREFERENCED_PARAMETER(strOutputPath);
        int nCall = nCalls++;
        if (nCall == nFailAt) {
            strError = L"write failed";
            return FALSE;
        }
        arrContents.push_back(content);
        return TRUE;
    }
};

}

TEST_CLASS(SageStatementDocumentTests) {
public:
    TEST_METHOD(BuildDateText_R_TS_11_MatchesTemplateSpacing) {
        Assert::AreEqual(L"서 기   2026   년  09  월  04   일",
                         static_cast<LPCWSTR>(SageStatementDocument::BuildDateText(L"2026-09-04")));
    }

    TEST_METHOD(BuildRecipientAndAmount_R_TS_2_R_TS_11_MatchSeptemberSheet) {
        Assert::AreEqual(L"고려대학교구로병원      귀하",
                         static_cast<LPCWSTR>(SageStatementDocument::BuildRecipientText(L"고려대학교구로병원")));
        Assert::AreEqual(L"일        금  :  \\ 2,951,300--      원정",
                         static_cast<LPCWSTR>(SageStatementDocument::BuildAmountText(WonToMoney(2951300))));
    }

    TEST_METHOD(Publish_R_TS_12_SameDateGetsNumber) {
        FakeStatementStore store;
        FakeStatementWriter writer;
        SageStatementPublishRequestDto request;
        request.m_customer = MakeCustomer();
        request.m_strFolder = L"D:\\out";
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-10"));
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        SageStatementPublishResultDto result;
        SageStatementPublisher::Publish(store, writer, request, result);
        Assert::AreEqual(L"고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원.xls",
                         static_cast<LPCWSTR>(result.m_arrFiles[0].m_strFileName));
        Assert::AreEqual(L"고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월10일) - 고대구로병원.xls",
                         static_cast<LPCWSTR>(result.m_arrFiles[1].m_strFileName));
        Assert::AreEqual(L"고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원 (2).xls",
                         static_cast<LPCWSTR>(result.m_arrFiles[2].m_strFileName));
    }

    TEST_METHOD(Publish_R_TS_12_SkipsNamesAlreadyInFolder) {
        FakeStatementStore store;
        FakeStatementWriter writer;
        writer.arrExistingPaths.push_back(L"D:\\out\\고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원.xls");
        writer.arrExistingPaths.push_back(L"D:\\out\\고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원 (2).xls");
        SageStatementPublishRequestDto request;
        request.m_customer = MakeCustomer();
        request.m_strFolder = L"D:\\out\\";
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        SageStatementPublishResultDto result;
        SageStatementPublisher::Publish(store, writer, request, result);
        Assert::AreEqual(L"고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원 (3).xls",
                         static_cast<LPCWSTR>(result.m_arrFiles[0].m_strFileName));
        Assert::AreEqual(L"고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원 (4).xls",
                         static_cast<LPCWSTR>(result.m_arrFiles[1].m_strFileName));
        Assert::AreEqual(L"D:\\out\\고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원 (3).xls",
                         static_cast<LPCWSTR>(store.arrRecordedPaths[0]));
    }

    TEST_METHOD(BuildTargets_R_TS_8_UsesRemainingQuantity) {
        std::vector<SageStatementSourceDto> arrSources;
        arrSources.push_back(MakeSource(3, L"LM260910A-01", 5, 2, TRUE));
        arrSources.push_back(MakeSource(1, L"LM260904A-01", 4, 4, TRUE));
        arrSources.push_back(MakeSource(2, L"LM260904A-02", 2, 0, TRUE));
        arrSources.push_back(MakeSource(4, L"LM260911A-01", 1, 0, FALSE));
        SageStatementTargetsDto targets;
        SageStatementDocument::BuildTargets(arrSources, targets);
        Assert::AreEqual(static_cast<size_t>(2), targets.m_arrItems.size());
        Assert::AreEqual(static_cast<__int64>(2), targets.m_arrItems[0].m_nOrderItemId);
        Assert::AreEqual(2, targets.m_arrItems[0].m_nQuantity);
        Assert::AreEqual(static_cast<__int64>(3), targets.m_arrItems[1].m_nOrderItemId);
        Assert::AreEqual(3, targets.m_arrItems[1].m_nQuantity);
        Assert::AreEqual(1, targets.m_nMissingValueCount);
    }

    TEST_METHOD(BuildFileContent_R_CA_2_TotalsPerSheet) {
        SageStatementDocumentDto document = MakeDocument(L"2026-09-04");
        document.m_arrLines.push_back(MakeLine(2, L"LM260904A-02", 3, 515445));
        SageStatementFileContentDto content = SageStatementDocument::BuildFileContent(MakeCustomer(), document);
        Assert::AreEqual(static_cast<size_t>(2), content.m_arrLines.size());
        Assert::AreEqual(WonToMoney(480000), content.m_arrLines[0].m_nSupply);
        Assert::AreEqual(static_cast<SageMoney>(49546335), content.m_nSupply);
        Assert::AreEqual(static_cast<SageMoney>(4954634), content.m_nTax);
        Assert::AreEqual(static_cast<SageMoney>(54500969), content.m_nTotal);
    }

    TEST_METHOD(Publish_R_TS_13_RecordsOnlyWrittenFiles) {
        FakeStatementStore store;
        FakeStatementWriter writer;
        writer.nFailAt = 1;
        SageStatementPublishRequestDto request;
        request.m_customer = MakeCustomer();
        request.m_strFolder = L"D:\\out";
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-10"));
        SageStatementPublishResultDto result;
        SageStatementPublisher::Publish(store, writer, request, result);
        Assert::AreEqual(static_cast<size_t>(2), result.m_arrFiles.size());
        Assert::IsTrue(result.m_arrFiles[0].m_bSaved == TRUE);
        Assert::IsTrue(result.m_arrFiles[1].m_bSaved == FALSE);
        Assert::AreEqual(static_cast<size_t>(1), store.arrRecordedPaths.size());
        Assert::AreEqual(L"D:\\out\\고대구로 최은서 교수님 거래명세서 - (주) 랩마스터 (09월04일) - 고대구로병원.xls",
                         static_cast<LPCWSTR>(store.arrRecordedPaths[0]));
    }

    TEST_METHOD(Publish_R_TS_2_NeedsCustomerNames) {
        FakeStatementStore store;
        FakeStatementWriter writer;
        SageStatementPublishRequestDto request;
        request.m_customer = MakeCustomer();
        request.m_customer.m_strFormalName = L" ";
        request.m_arrDocuments.push_back(MakeDocument(L"2026-09-04"));
        SageStatementPublishResultDto result;
        SageStatementPublisher::Publish(store, writer, request, result);
        Assert::IsTrue(result.m_arrFiles.empty());
        Assert::IsFalse(result.m_strError.IsEmpty() == TRUE);
        Assert::AreEqual(0, writer.nCalls);
    }
};

}
