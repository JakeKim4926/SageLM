#pragma once

#include "pch.h"
#include "SageDefine.h"

enum UserRole {
    USER_ROLE_USER = 0,
    USER_ROLE_ADMIN = 1
};

struct SageUserDto {
    int nUserId;
    CString strLoginId;
    CString strPwHash;
    int nRole;
    int nMustChangePw;

    SageUserDto() {
        nUserId = 0;
        nRole = USER_ROLE_USER;
        nMustChangePw = SAGE_MUST_CHANGE_PW_NONE;
    }
};
