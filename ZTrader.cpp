#include "ZTrader.h"

void ZTrader::Init()
{
    
    SpreadAlgo cSpdAlgo;
    bool bFlag = cSpdAlgo.ReadCfgFile(cCfg);


    DBG->InitZTraderDBG(cCfg);
    cDBSQLHandler->Init(DBG, cCfg);
    cAPIHandler->Init(DBG,cDBSQLHandler);       

    // register function pointer
    cAPIHandler->RegisterPriceUpdateHandler([this](const Product& cP){
        this->PriceUpdateHandler(cP);
    });

    cAPIHandler->RegisterOrderReportHandler([this](const std::string& sSpdName, OdrRpt& cR){
        this->OdrReportHandler(sSpdName, cR);
    });

    cAPIHandler->RegisterFillHandler([this](const std::string& sSpdName, FillObj& cF){
        this->FillHandler(sSpdName, cF);
    });

    // get all of the spreads
    std::vector<Spread> lSpd;
    
    if(false == cDBSQLHandler->RetrieveAllLocalSpdPara(lSpd))
    {DBG->LogPrintErr("Fail to get local spread list."); return;}

    DBG->LogPrint(0, "INFO: Start Spread with Count=" + std::to_string(lSpd.size()));

    for(Spread cSpd : lSpd)
        DBG->LogPrintSpreadSpec(cSpd);

    StartSpread(lSpd);

}

void ZTrader::StartSpread(std::vector<Spread>& lSpd)
{
    // if (eApienv == APIENV::Unknown)
    //{ DBG->LogPrintErr("Api is not connnected."); return; }

    DBG->LogPrint(0, "INFO: Start Spread with Count=" + std::to_string(lSpd.size()));

    for (int i = 0; i < lSpd.size(); i++)
    {
        if (lSpd[i].iMaxEntry <= 0)
        {
            DBG->LogPrintErr("Fail to Start spread, iMaxEntry=" + std::to_string(lSpd[i].iMaxEntry) + ", SpreadName=" + lSpd[i].sSpdName);
            continue;
        }    
        else
            DBG->LogPrint(0, "Start Spread with name=" + lSpd[i].sSpdName);     

        std::cout<<"to generate LTrader "<<  lSpd[i].sSpdName <<std::endl;  
             
        LTrader * pLTrader = new LTrader(lSpd[i].sSpdName, i, eApienv, cAPIHandler, cCfg);    
        std::cout<<"new LTrader is generated "<<  lSpd[i].sSpdName <<std::endl;        
        
        {std::lock_guard<std::mutex> lock(oLTLock);
            lLTrader.push_back(pLTrader);
            lSpdRcd.push_back(lSpd[i]); // add it into Rcd    
            hashLTrader[lSpd[i].sSpdName] = lSpdRcd.size() - 1;
        }        

        DBG->LogPrint(0, "INFO: Spread started, SpdName=" + lSpd[i].sSpdName );    
    }
    cAPIHandler->UpdatePrcToAllSpd();
}

void ZTrader::PriceUpdateHandler(const Product& cPd)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
            lLTrader[i]->cOrderHandler.cMsgBoxPrc.SetPrcUpdate(cPd);
    }
}

void ZTrader::OdrReportHandler(const std::string& sSpdName, OdrRpt& cOdrRpt)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
            int iThisSpdId = (int)hashLTrader[sSpdName];
            if ((iThisSpdId < 0) || (iThisSpdId >= lLTrader.size()))
            { DBG->LogPrintErr("HashTable: can not find " + sSpdName); return; }

            // order status report
            if (cOdrRpt.iQty != 0)
            {
                if (false == lLTrader[iThisSpdId]->cOrderHandler.cMsgBoxOdrAndCmd.SetRpt(cOdrRpt, sSpdName))
                    DBG->LogPrintErr("SpdName is wrong, lLTrader[i]->cOrderHandler=" + lLTrader[iThisSpdId]->cOrderHandler.cMsgBoxOdrAndCmd.GetSpdName() + 
                    ", OdrSpdName=" + sSpdName);
            }
        }              
}

void ZTrader::FillHandler(const std::string& sSpdName, FillObj& cFillObj)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        int i = (int)hashLTrader[sSpdName];
        if ((i < 0) || (i >= lLTrader.size()))
        {
            DBG->LogPrintErr("HashTable: can not find " + sSpdName);
            return;
        }

        // set fill event
        if (false == lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetFill(cFillObj, sSpdName))
            DBG->LogPrintErr("Fail to set event");
    }
}


void ZTrader::OneSecondTimerToAll()
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::TimeOut);
        }
    }
}

void ZTrader::RemoveSpdForm(const std::string& sSpdName)
{
    try
    {
        int iId = -1;
        {std::lock_guard<std::mutex> lock(oLTLock);
        iId = GetLTIdFromSpdName(sSpdName);
        if ((iId >= 0) && (iId < lLTrader.size()))
        {
            lLTrader.erase(lLTrader.begin() + iId);
            lSpdRcd.erase(lSpdRcd.begin() + iId);

            // update hash table
            hashLTrader.erase(sSpdName);                    
        }
        }           
        DBG->LogPrint(0, "FormDeleted, sSpdName=" + sSpdName + ", lLTrader.size()=" + std::to_string(lLTrader.size()));
    }
    catch (std::exception& cE)
    {
        DBG->LogPrintErr("RemoveSpdForm():" + std::string(cE.what()));
    }
}


void ZTrader::SaveAllPositions()
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::SavePosition);
        }
    }
}
void ZTrader::SavePositionsForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::SavePosition);
        }
    }
}
void ZTrader::LoadAllPositions()
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::LoadPosition);
        }
    }
}
void ZTrader::LoadPositionsForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::LoadPosition);
        }
    }
}
void ZTrader::LoadAutoSavePositionsForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::LoadAutoSavePosition);
        }
    }
}
void ZTrader::ClosedAllForms()
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        cAPIHandler->DeleteAllOrders();
        for (int i = 0; i < lLTrader.size(); i++)
        {
            lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::Close);
        }
    }
}
void ZTrader::ClosedAllFormsForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::Close);
        }
    }
}
void ZTrader::SetMAAsIsForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::SetMAAsIs);
        }
    }
}
void ZTrader::StartTradeForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::StartTrade);
        }
    }
}
void ZTrader::StopInitForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::StopInit);
        }
    }
}
void ZTrader::PauseAll()
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
            lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::Pause);
    }
    cAPIHandler->DeleteAllOrders();
}
void ZTrader::PauseForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::Pause);
        }
    }
}
void ZTrader::ResumeForSelectedSpd( std::vector<std::string>& lSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lLTrader.size(); i++)
        {
            if (IsSpdNameInList(lSpdRcd[i].sSpdName, lSpdName))
                lLTrader[i]->cOrderHandler.cMsgBoxOdrAndCmd.SetMsg(MessageTp::Resume);
        }
    }
}   

int ZTrader::GetLTIdFromSpdName(const std::string& sSpdName)
{
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lSpdRcd.size(); i++)
        {
            if (lSpdRcd[i].sSpdName ==sSpdName)
                return i;
        }
    }
    return -1;
}  

void ZTrader::GetLocalSpdList( std::vector<std::string>& lName)
{
    lName.clear();
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (int i = 0; i < lSpdRcd.size(); i++)
            lName.push_back(lSpdRcd[i].sSpdName);
    }
}
bool ZTrader::IsSpdNameInList(const std::string& sSpdName,  std::vector<std::string>& lSpdNameList)
{
    for (int i = 0; i < lSpdNameList.size(); i++)
        if (lSpdNameList[i]==sSpdName)
            return true;
    return false;
}
void ZTrader::GetSpdRcdList( std::vector<Spread>& lSR)
{
    lSR.clear();
    {std::lock_guard<std::mutex> lock(oLTLock);
        for (Spread cRcd : lSpdRcd)
            lSR.push_back(cRcd);
    }
}