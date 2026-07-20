#include "pch.h"
#include "Model.h"

CModel::CModel()
//blee@260629 1V04
    : m_xCcpConfig(std::make_shared<CCcpConfig>(5000))
//    : m_xCcpConfig(std::make_shared<CCcpConfig>(1000))
{
}

shared_ptr<CCcpConfig> CModel::GetCcpConfig() const 
{
    return m_xCcpConfig;
}

void CModel::SetCcpConfig(const shared_ptr<CCcpConfig>& value) 
{
    m_xCcpConfig = value;
}