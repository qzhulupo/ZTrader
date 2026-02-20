#ifndef _ZTRADER_H__
#define _ZTRADER_H__  

#include <functional>
#include "Structure.h"
#include "SpreadAlgo.h"
#include "Cmm.h"
#include "Debug.h"
#include "APIHandler.h"
#include "DBSQLHandler.h"
#include "LTrader.h"

class ZTrader
{
    private:
    InitCfg cCfg;

    std::mutex oLTLock;
    std::vector<LTrader*> lLTrader;
    std::vector<Spread> lSpdRcd;
    std::unordered_map<std::string, int> hashLTrader;

    DBGClass DBG[1];
    DBSQLHandler cDBSQLHandler[1];
    APIHander cAPIHandler[1];

    APIENV eApienv = APIENV::Unknown; 


    public:  
    
    void Init();   
    void StartSpread(std::vector<Spread>& lSpd);

    // message dispacher
    void PriceUpdateHandler(const Product& cPd);
    void OdrReportHandler(const std::string& sSpdName, OdrRpt& cOdrRpt);
    void FillHandler(const std::string& sSpdName, FillObj& cFillObj);
    
    // command
    void OneSecondTimerToAll();
    void RemoveSpdForm(const std::string& sSpdName);
    void SaveAllPositions();  
    void SavePositionsForSelectedSpd( std::vector<std::string>& lSpdName);   
    void LoadAllPositions();  
    void LoadPositionsForSelectedSpd( std::vector<std::string>& lSpdName);   
    void LoadAutoSavePositionsForSelectedSpd( std::vector<std::string>& lSpdName);   
    void ClosedAllForms();   
    void ClosedAllFormsForSelectedSpd( std::vector<std::string>& lSpdName);  
    void SetMAAsIsForSelectedSpd( std::vector<std::string>& lSpdName);   
    void StartTradeForSelectedSpd( std::vector<std::string>& lSpdName);    
    void StopInitForSelectedSpd( std::vector<std::string>& lSpdName);   
    void PauseAll();  
    void PauseForSelectedSpd( std::vector<std::string>& lSpdName);   
    void ResumeForSelectedSpd( std::vector<std::string>& lSpdName);

    // misc
    int GetLTIdFromSpdName(const std::string& sSpdName);
    void GetLocalSpdList( std::vector<std::string>& lName);   
    bool IsSpdNameInList(const std::string& sSpdName,  std::vector<std::string>& lSpdNameList);  
    void GetSpdRcdList( std::vector<Spread>& lSR);  

};




#endif
