#pragma once

class ISageStatementPublishListener
{
public:
    virtual ~ISageStatementPublishListener() {}

    virtual void OnFileStarted(int nFileIndex, int nFileCount, const CString& strFileName) = 0;
};
