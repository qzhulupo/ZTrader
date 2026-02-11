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

    mutex oLTLock;
    vector<LTrader*> lLTrader;
    vector<Spread> lSpdRcd;
    unordered_map<string, int> hashLTrader;

    DBGClass DBG[1];
    DBSQLHandler cDBSQLHandler[1];
    APIHander cAPIHandler[1];

    APIENV eApienv = APIENV::Unknown; 


    public:  
    
    void Init();   
    void StartSpread(vector<Spread>& lSpd);

    // message dispacher
    void PriceUpdateHandler(const Product& cPd);
    void OdrReportHandler(const string& sSpdName, OdrRpt& cOdrRpt);
    void FillHandler(const string& sSpdName, FillObj& cFillObj);
    
    // command
    void OneSecondTimerToAll();
    void RemoveSpdForm(const string& sSpdName);
    void SaveAllPositions();  
    void SavePositionsForSelectedSpd( vector<string>& lSpdName);   
    void LoadAllPositions();  
    void LoadPositionsForSelectedSpd( vector<string>& lSpdName);   
    void LoadAutoSavePositionsForSelectedSpd( vector<string>& lSpdName);   
    void ClosedAllForms();   
    void ClosedAllFormsForSelectedSpd( vector<string>& lSpdName);  
    void SetMAAsIsForSelectedSpd( vector<string>& lSpdName);   
    void StartTradeForSelectedSpd( vector<string>& lSpdName);    
    void StopInitForSelectedSpd( vector<string>& lSpdName);   
    void PauseAll();  
    void PauseForSelectedSpd( vector<string>& lSpdName);   
    void ResumeForSelectedSpd( vector<string>& lSpdName);

    // misc
    int GetLTIdFromSpdName(const string& sSpdName);
    void GetLocalSpdList( vector<string>& lName);   
    bool IsSpdNameInList(const string& sSpdName,  vector<string>& lSpdNameList);  
    void GetSpdRcdList( vector<Spread>& lSR);  

};




#endif
