#include "BGServiceHandler.h"

void BGServiceHandler::Init(OrderHandler * cO, DBGClass * cD, DBSQLHandler * cDSQL)
{
    try
    {        
        DBG = cD;
        cOrderHandler = cO;
        cDBSQLHandler = cDSQL;                  

        lBFills.clear();
        lBSpdFills.clear();
        lBCycleInfo.clear();
        lBPCEvent.clear();
        lBEntryNumUpdateEvent.clear();

        if (DBG) DBG->LogPrint(0, "BGServiceHandler::Init() completed successfully.");  
        std::cout<<"BGServiceHandler::Initilized"<<std::endl;      
        
    }
    catch (const std::exception& cE)
    { std::cout<<"BGServiceHandler::Init() Failed: " << cE.what() << std::endl; }
}

void BGServiceHandler::Exit()
{
    {std::lock_guard<std::mutex> lock(oBGSLock);            
        bThreadExit = true;            
    }
}
    
void BGServiceHandler::StartThread()
{
    // start FillbookUpdate Thread
    std::thread tBGS([this](){ThreadRun();});   
    tBGS.detach();   // wait for end
    if (DBG) DBG->LogPrint(0, "BGServiceHandler thread is started");   
}        

// save db record
void BGServiceHandler::SaveDBRcd()
{            
    if ((lBFills.size() == 0) && (lBSpdFills.size() == 0) && (lBCycleInfo.size() == 0) && (lBStatistics.size() == 0) && (lBPCEvent.size() == 0) && (lBEntryNumUpdateEvent.size() == 0))
    {
        cOrderHandler->BGServiceMoveOutRcd(lBFills, lBSpdFills, lBCycleInfo, lBStatistics, lBPCEvent, lBEntryNumUpdateEvent);        
    }
    if ((lBFills.size() > 0) || (lBSpdFills.size() > 0) || (lBCycleInfo.size() > 0) || (lBStatistics.size() > 0))
    {
        if (true == cDBSQLHandler->InsertRcds(lBFills, lBSpdFills, lBCycleInfo, lBStatistics))
            DBG->LogPrintDBRcd(lBFills, lBSpdFills, lBCycleInfo, lBStatistics);                    
        else
            DBG->LogPrintDBError(lBFills, lBSpdFills, lBCycleInfo, lBStatistics);

        lBFills.clear();
        lBSpdFills.clear();
        lBCycleInfo.clear();
        lBStatistics.clear();
    }
}

void BGServiceHandler::AutoSavePosition()
{
    try
    {
        bAutoPositionSaveFlag = cOrderHandler->BGServiceGetAndResetAutoPositionSaveFlag();
        if (bAutoPositionSaveFlag == true)
        {
            Spread cSpd;
            Setting cSet;
            std::vector<EntryInfo> lEInfo;
            OdrHdlPara cOHPara;

            // Get Parameters
            DBG->LogPrint(0, "INFO: bAutoPositionSaveFlag=true, Obtain parameters to save position.");
            cOrderHandler->BGServiceGetPositionInfo(cSpd, cSet, lEInfo, cOHPara);

            DBG->LogPrint(0, "INFO: Start to save position into DB.");
            cDBSQLHandler->SavePosition(cSpd, cSet, lEInfo, cOHPara, SaveTp::Auto);            
            bAutoPositionSaveFlag = false;
        }
    }
    catch (const std::exception& cE)
    {
        DBG->LogPrintErr("SavePosition():" + std::string(cE.what()));
    }
}


// thread run
void BGServiceHandler::ThreadRun()
{
    OdrHdlPara cOdrHdlPara;
    DBG->LogPrint(0, "ACT: BGServiceHandler thread is initiated.");    
    while (true)
    {
        try
        {
            // exit condition
            {std::lock_guard<std::mutex> lock(oBGSLock);
                if (true == bThreadExit)
                {
                    SaveDBRcd();
                    DBG->LogPrint(0, "ACT: BGServiceHandler::Thread is exited.");
                    return;
                }
            }

            // every 5 seonds, it will 
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            iSystemCounter++;
            if ((iSystemCounter % 10) != 1) continue;

            // save records
            SaveDBRcd();

            // auto save position
            AutoSavePosition();
        }
        catch (const std::exception& cE)
        { DBG->LogPrintErr("BGServiceHandler::Run:" + std::string(cE.what())); }
    }
}




