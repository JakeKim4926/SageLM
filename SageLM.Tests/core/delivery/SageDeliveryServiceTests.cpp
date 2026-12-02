#include "pch.h"
#include "CppUnitTest.h"
#include "app/core/delivery/SageDeliveryService.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace SageLMTests {

namespace {

const LPCWSTR TEST_TODAY = L"2026-12-01";
const LPCWSTR TEST_FOLDER = L"D:\\납품서";
const LPCWSTR TEST_FAILING_COMPANY = L"고려대";
const LPCWSTR TEST_WRITE_ERROR = L"쓰기 실패";

SageDeliveryItemDto MakeItem(__int64 nId, LPCWSTR pszCompany, LPCWSTR pszProfessor, LPCWSTR pszItemName,
                             LONGLONG nUnitPriceWon) {
    SageDeliveryItemDto item;
    item.m_nOrderItemId = nId;
    item.m_strCompany = pszCompany;
    item.m_strProfessor = pszProfessor;
    item.m_strItemName = pszItemName;
    item.m_nUnitPrice = WonToMoney(nUnitPriceWon);
    item.m_bHasUnitPrice = TRUE;
    item.m_nQuantity = 1;
    return item;
}

class FakeDeliveryStore : public ISageDeliveryStore
{
public:
    virtual BOOL LoadDeliveryItems(const std::vector<__int64>& arrOrderItemIds,
                                   std::vector<SageDeliveryItemDto>& arrItems, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        m_arrRequestedIds = arrOrderItemIds;
        arrItems = m_arrItems;
        return TRUE;
    }

    virtual BOOL LoadStoredPrices(const std::vector<CString>& arrItemNames,
                                  std::map<CString, SageStoredPriceDto>& mapPrices, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        m_arrRequestedNames = arrItemNames;
        mapPrices = m_mapPrices;
        return TRUE;
    }

    virtual BOOL SaveIssuedFile(const SageDeliveryFileDto& file, const CString& strFilePath, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        m_arrSavedCompanies.push_back(file.m_strCompany);
        m_arrSavedPaths.push_back(strFilePath);
        return TRUE;
    }

    virtual BOOL SaveSalePrices(const std::vector<SageDeliveryPriceCheckDto>& arrPrices, CString& strError) {
        UNREFERENCED_PARAMETER(strError);
        m_arrSavedPrices = arrPrices;
        return TRUE;
    }

    std::vector<SageDeliveryItemDto> m_arrItems;
    std::map<CString, SageStoredPriceDto> m_mapPrices;
    std::vector<__int64> m_arrRequestedIds;
    std::vector<CString> m_arrRequestedNames;
    std::vector<CString> m_arrSavedCompanies;
    std::vector<CString> m_arrSavedPaths;
    std::vector<SageDeliveryPriceCheckDto> m_arrSavedPrices;
};

class FakeDeliveryWriter : public ISageDeliveryWriter
{
public:
    virtual BOOL WriteDeliveryFile(const SageDeliveryFileDto& file, const CString& strOutputPath, CString& strError) {
        UNREFERENCED_PARAMETER(strOutputPath);
        if (file.m_strCompany == m_strFailingCompany) {
            strError = TEST_WRITE_ERROR;
            return FALSE;
        }
        return TRUE;
    }

    CString m_strFailingCompany;
};

SageDeliveryFileDto MakeFile(LPCWSTR pszCompany) {
    SageDeliveryFileDto file;
    file.m_strCompany = pszCompany;
    file.m_arrBlocks.push_back(SageDeliveryBlockDto());
    return file;
}

SageDeliveryPriceCheckDto MakeCheck(LPCWSTR pszItemName, BOOL bApply) {
    SageDeliveryPriceCheckDto check;
    check.m_strItemName = pszItemName;
    check.m_nChange = SAGE_DELIVERY_PRICE_DIFFERENT;
    check.m_bApply = bApply;
    return check;
}

}

TEST_CLASS(SageDeliveryServiceTests) {
public:
    TEST_METHOD(Prepare_R_DN_1_BuildsFilesNoticesAndPriceChecks) {
        FakeDeliveryStore store;
        store.m_arrItems.push_back(MakeItem(11, L"고대구로병원", L"박지훈", L"DMEM", 21000));
        SageDeliveryItemDto issued = MakeItem(12, L"고려대", L"이수연", L"DMSO", 98000);
        issued.m_bIssued = TRUE;
        store.m_arrItems.push_back(issued);
        SageStoredPriceDto stored;
        stored.m_bHasSalePrice = TRUE;
        stored.m_nSalePrice = WonToMoney(21000);
        store.m_mapPrices[L"DMEM"] = stored;

        std::vector<__int64> arrIds;
        arrIds.push_back(11);
        arrIds.push_back(12);
        SageDeliveryPreparedDto prepared;
        CString strError;
        Assert::IsTrue(SageDeliveryService::Prepare(store, arrIds, TEST_TODAY, prepared, strError) == TRUE);

        Assert::AreEqual(static_cast<size_t>(2), store.m_arrRequestedIds.size());
        Assert::AreEqual(static_cast<size_t>(2), store.m_arrRequestedNames.size());
        Assert::AreEqual(static_cast<size_t>(2), prepared.m_arrFiles.size());
        Assert::AreEqual(TEST_TODAY, static_cast<LPCWSTR>(prepared.m_arrFiles[0].m_arrBlocks[0].m_strDate));
        Assert::AreEqual(1, prepared.m_notice.m_nIssuedCount);
        Assert::AreEqual(static_cast<size_t>(1), prepared.m_arrPriceChecks.size());
        Assert::AreEqual(L"DMSO", static_cast<LPCWSTR>(prepared.m_arrPriceChecks[0].m_strItemName));
    }

    TEST_METHOD(Issue_R_DN_6_RecordsOnlyWrittenFiles) {
        FakeDeliveryStore store;
        FakeDeliveryWriter writer;
        writer.m_strFailingCompany = TEST_FAILING_COMPANY;
        SageDeliveryIssueRequestDto request;
        request.m_arrFiles.push_back(MakeFile(L"고대구로병원"));
        request.m_arrFiles.push_back(MakeFile(TEST_FAILING_COMPANY));
        request.m_strFolder = TEST_FOLDER;
        request.m_strCreatedDate = TEST_TODAY;

        SageDeliveryIssueResultDto result;
        SageDeliveryService::Issue(store, writer, request, result);

        Assert::AreEqual(static_cast<size_t>(2), result.m_arrFiles.size());
        Assert::IsTrue(result.m_arrFiles[0].m_bSaved == TRUE);
        Assert::IsFalse(result.m_arrFiles[1].m_bSaved == TRUE);
        Assert::AreEqual(TEST_WRITE_ERROR, static_cast<LPCWSTR>(result.m_arrFiles[1].m_strError));
        Assert::AreEqual(static_cast<size_t>(1), store.m_arrSavedCompanies.size());
        Assert::AreEqual(L"D:\\납품서\\고대구로병원 납품서 (2026-12-01).xls", static_cast<LPCWSTR>(store.m_arrSavedPaths[0]));
    }

    TEST_METHOD(Issue_R_PR_4_SavesOnlyApprovedPrices) {
        FakeDeliveryStore store;
        FakeDeliveryWriter writer;
        SageDeliveryIssueRequestDto request;
        request.m_arrFiles.push_back(MakeFile(L"고대구로병원"));
        request.m_arrPriceChecks.push_back(MakeCheck(L"DMEM", TRUE));
        request.m_arrPriceChecks.push_back(MakeCheck(L"DMSO", FALSE));
        request.m_strFolder = TEST_FOLDER;
        request.m_strCreatedDate = TEST_TODAY;

        SageDeliveryIssueResultDto result;
        SageDeliveryService::Issue(store, writer, request, result);

        Assert::AreEqual(1, result.m_nSavedPriceCount);
        Assert::AreEqual(static_cast<size_t>(1), store.m_arrSavedPrices.size());
        Assert::AreEqual(L"DMEM", static_cast<LPCWSTR>(store.m_arrSavedPrices[0].m_strItemName));
    }

    TEST_METHOD(Issue_NoFileWritten_KeepsPriceDb) {
        FakeDeliveryStore store;
        FakeDeliveryWriter writer;
        writer.m_strFailingCompany = TEST_FAILING_COMPANY;
        SageDeliveryIssueRequestDto request;
        request.m_arrFiles.push_back(MakeFile(TEST_FAILING_COMPANY));
        request.m_arrPriceChecks.push_back(MakeCheck(L"DMEM", TRUE));
        request.m_strFolder = TEST_FOLDER;
        request.m_strCreatedDate = TEST_TODAY;

        SageDeliveryIssueResultDto result;
        SageDeliveryService::Issue(store, writer, request, result);

        Assert::AreEqual(0, result.m_nSavedPriceCount);
        Assert::IsTrue(store.m_arrSavedPrices.empty());
    }

    TEST_METHOD(BuildFilePath_FolderWithOrWithoutSeparator) {
        Assert::AreEqual(L"D:\\a\\b.xls", static_cast<LPCWSTR>(SageDeliveryService::BuildFilePath(L"D:\\a", L"b.xls")));
        Assert::AreEqual(L"D:\\a\\b.xls", static_cast<LPCWSTR>(SageDeliveryService::BuildFilePath(L"D:\\a\\", L"b.xls")));
    }
};

}
