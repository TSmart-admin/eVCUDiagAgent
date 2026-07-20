#ifndef UIMODEL_H
#define UIMODEL_H

#pragma once

#include <memory>
#include <vector>
#include <list>

#include "CcpConfig.h"

using std::shared_ptr;
using std::vector;
using std::list;

class CModel
{
public:
    CModel();

    shared_ptr<CCcpConfig> GetCcpConfig() const;
    void SetCcpConfig(const shared_ptr<CCcpConfig>& value);

private:
    shared_ptr<CCcpConfig> m_xCcpConfig;
};

#endif // UIMODEL_H
