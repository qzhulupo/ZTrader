#ifndef _DBSQLHANDLER_H_
#define _DBSQLHANDLER_H_

#include "Cmm.h"
#include "Debug.h"
#include "SpreadAlgo.h"

#define COL_DATA_BUFFER_SIZE 1024

class DBSQLHandler
{
    private:
    string sConn = "";
    DBGClass * DBG = nullptr;
    SpreadAlgo cSpdAlgo[1];
    CMM cCmm[1];
       
    public:
    void Init(DBGClass * cD, InitCfg&);
    void checkError(SQLRETURN ret, SQLHANDLE handle, SQLSMALLINT type, const std::string& msg); 
    SQLHDBC connectToDatabase(SQLHENV& hEnv);
    SQLHSTMT executeStatement(SQLHDBC& hDbc, string& sCmd);
    void disconnectDatabase(SQLHENV& hEnv, SQLHDBC& hDbc, SQLHSTMT& hStmt);     
   
    // retrieve 
    bool RetrieveHostNameList(vector<string>& lHostName);
    bool RetrieveSpread(const string& sSpdName, Spread& cSpread, vector<PairDef>& lPairList);
    bool RetrieveSpdPairList(vector<PairDef>& lPairList, const string& sSpdName);
    void RetrieveZTCSetting(ZTCSetting &cSetting);  
    bool RetrieveSetting(Setting& cSetInfo, const string& sSpdName);
    bool RetrieveLocalProduct(vector<Product>& lPd);   
    bool RetrieveAllLocalSpdPara(vector<Spread>& lSpd);
    bool RetrieveProductPara(Spread& cSpd);   
    bool RetrieveMASchedule(vector<MASchedule>& lMASchedule, const string& sSpdName);
    void RetrieveAllLocalSpdPara(vector<Spread>& lSpd, STRATEGY eStrategy);
    bool RetriveTraderInfo(const string& sProjectName, vector<TraderInfo>& lTraderInfo);
    
    // save
    // position
    bool SavePosition(Spread& cSpd, Setting& cSetting, vector<EntryInfo>& lEntryInfo, OdrHdlPara& cOdrHdlPara, SaveTp eSaveTp);    

     // Rcd: Fill, SpdFill, CycleInfo
    bool InsertRcds(vector<FillObj>& lFills, vector<SpdFillObj>& lSpdFills, vector<CycleInfo>& lCycleInfo, vector<Statistics>& lStatistics);     
        
    time_t RetrievePosition(const string& sSpdName, Spread& cSpd, Setting& cSetting, vector<EntryInfo>& lEntryInfo, OdrHdlPara cOdrHdlPara, SaveTp eSaveTp);

    
};

#endif 