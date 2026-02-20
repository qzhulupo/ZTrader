#ifndef _DBSQLHANDLER_H_
#define _DBSQLHANDLER_H_

#include "Cmm.h"
#include "Debug.h"
#include "SpreadAlgo.h"

#define COL_DATA_BUFFER_SIZE 1024

class DBSQLHandler
{
    private:
    std::string sConn = "";
    DBGClass * DBG = nullptr;
    SpreadAlgo cSpdAlgo[1];
    CMM cCmm[1];
       
    public:
    void Init(DBGClass * cD, InitCfg&);
    void checkError(SQLRETURN ret, SQLHANDLE handle, SQLSMALLINT type, const std::string& msg); 
    SQLHDBC connectToDatabase(SQLHENV& hEnv);
    SQLHSTMT executeStatement(SQLHDBC& hDbc, std::string& sCmd);
    void disconnectDatabase(SQLHENV& hEnv, SQLHDBC& hDbc, SQLHSTMT& hStmt);     
   
    // retrieve 
    bool RetrieveHostNameList(std::vector<std::string>& lHostName);
    bool RetrieveSpread(const std::string& sSpdName, Spread& cSpread, std::vector<PairDef>& lPairList);
    bool RetrieveSpdPairList(std::vector<PairDef>& lPairList, const std::string& sSpdName);
    void RetrieveZTCSetting(ZTCSetting &cSetting);  
    bool RetrieveSetting(Setting& cSetInfo, const std::string& sSpdName);
    bool RetrieveLocalProduct(std::vector<Product>& lPd);   
    bool RetrieveAllLocalSpdPara(std::vector<Spread>& lSpd);
    bool RetrieveProductPara(Spread& cSpd);   
    bool RetrieveMASchedule(std::vector<MASchedule>& lMASchedule, const std::string& sSpdName);
    void RetrieveAllLocalSpdPara(std::vector<Spread>& lSpd, STRATEGY eStrategy);
    bool RetriveTraderInfo(const std::string& sProjectName, std::vector<TraderInfo>& lTraderInfo);
    
    // save
    // position
    bool SavePosition(Spread& cSpd, Setting& cSetting, std::vector<EntryInfo>& lEntryInfo, OdrHdlPara& cOdrHdlPara, SaveTp eSaveTp);    

     // Rcd: Fill, SpdFill, CycleInfo
    bool InsertRcds(std::vector<FillObj>& lFills, std::vector<SpdFillObj>& lSpdFills, std::vector<CycleInfo>& lCycleInfo, std::vector<Statistics>& lStatistics);     
        
    time_t RetrievePosition(const std::string& sSpdName, Spread& cSpd, Setting& cSetting, std::vector<EntryInfo>& lEntryInfo, OdrHdlPara cOdrHdlPara, SaveTp eSaveTp);

    
};

#endif 