#ifndef _BGSERVICEHANDLER_H__
#define _BGSERVICEHANDLER_H__


#include "Debug.h"
#include "DBSQLHandler.h"
#include "OrderHandler.h"


// this class handler all the backgroud service required by the main thread
class BGServiceHandler
{
    private:
    long long iSystemCounter = 0;

    // lock
    std::mutex oBGSLock;

     // thread para
    bool bThreadExit = false;    

    // storage for background service  
    std::vector<FillObj> lBFills;
    std::vector<SpdFillObj> lBSpdFills;
    std::vector<CycleInfo> lBCycleInfo;
    std::vector<Statistics> lBStatistics;
    std::vector<PCEvent> lBPCEvent;
    std::vector<EntryNumUpdateEvent> lBEntryNumUpdateEvent;
    bool bAutoPositionSaveFlag = false;

    OrderHandler * cOrderHandler = nullptr;
    DBSQLHandler * cDBSQLHandler = nullptr;
    DBGClass * DBG = nullptr;
    CMM cCmm[1];
    SpreadAlgo cSpdAlgo[1];

    // initiation
    public:
    void Init(OrderHandler * cO, DBGClass * cD, DBSQLHandler * cDSQL);
    void Exit();    
    void StartThread();

    // save db record
    void SaveDBRcd();    
    void AutoSavePosition();   

    // thread run
    void ThreadRun();    
};






#endif