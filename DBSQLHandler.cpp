#include "DBSQLHandler.h"


void DBSQLHandler::Init(DBGClass * cD, InitCfg& cCfg)
{
    try
    {
        DBG = cD; 
        sConn = "DRIVER={ODBC Driver 18 for SQL Server};SERVER=" + cCmm->trim(cCfg.sServer) +";DATABASE=ZTData;UID="+  cCmm->trim(cCfg.sUserId) +
            ";PWD=" + cCmm->trim(cCfg.sPassword) + ";TrustServerCertificate=yes;";
        DBG->LogPrint(0, "INFO: SQL Database Conn=" + sConn);      
    }
    catch(const std::exception& e)
    {std::cerr <<"DBSQLHandler: " <<e.what() << '\n'; }
}   

void DBSQLHandler::checkError(SQLRETURN ret, SQLHANDLE handle, SQLSMALLINT type, const std::string& msg) 
{
    std::stringstream ss;
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) 
    {
        SQLCHAR sqlState[1024];
        SQLCHAR message[1024];
        if (SQLGetDiagRec(type, handle, 1, sqlState, nullptr, message, 1024, nullptr) == SQL_SUCCESS)
        {                
            ss<<"ERROR: " << msg << " - SQLState: " << sqlState << ", Message: " << message; 
            DBG->LogPrintErr(ss.str());            
        }               
    }      
}

SQLHDBC DBSQLHandler::connectToDatabase(SQLHENV& hEnv) 
{
    try
    {
        SQLHDBC hDbc = nullptr;
        SQLRETURN ret;
        // Allocate environment handle
        ret = SQLAllocHandle(SQL_HANDLE_ENV, SQL_NULL_HANDLE, &hEnv);
        checkError(ret, hEnv, SQL_HANDLE_ENV, "SQLAllocHandle - ENV");       

        // Set the ODBC version environment attribute
        ret = SQLSetEnvAttr(hEnv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, 0);
        checkError(ret, hEnv, SQL_HANDLE_ENV, "SQLSetEnvAttr");

        // Allocate connection handle
        ret = SQLAllocHandle(SQL_HANDLE_DBC, hEnv, &hDbc);
        checkError(ret, hDbc, SQL_HANDLE_DBC, "SQLAllocHandle - DBC");

        // Connect to the data source
        ret = SQLDriverConnect(hDbc, nullptr, (SQLCHAR*)sConn.c_str(), SQL_NTS, nullptr, 0, nullptr, SQL_DRIVER_COMPLETE);
        checkError(ret, hDbc, SQL_HANDLE_DBC, "SQLDriverConnect");

        if(!hDbc)
            DBG->LogPrintErr("Fail to connect with the database: sConn=" + sConn);
        else
            DBG->LogPrint(0, "Successfully connected with database; sConn=" + sConn);

        return hDbc;
    }
    catch(const std::exception& e)
    { std::cerr<<"connectToDatabase::"<<e.what()<<std::endl;}
    return nullptr;
}

SQLHSTMT DBSQLHandler::executeStatement(SQLHDBC& hDbc, std::string& sCmd)
{
    SQLHSTMT hStmt = nullptr;

    // Allocate statement handle
    SQLRETURN ret = SQLAllocHandle(SQL_HANDLE_STMT, hDbc, &hStmt);
    checkError(ret, hStmt, SQL_HANDLE_STMT, "SQLAllocHandle - STMT");
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) 
    { DBG->LogPrintErr("executeStatement(): Allocate statement handle ERROR");  return nullptr; }

    // Execute the SQL query
    ret = SQLExecDirect(hStmt, (SQLCHAR*)sCmd.c_str(), SQL_NTS);
    checkError(ret, hStmt, SQL_HANDLE_STMT, "SQLExecDirect");
    if (ret != SQL_SUCCESS && ret != SQL_SUCCESS_WITH_INFO) 
    { DBG->LogPrintErr("executeStatement()::SQLExecDirect ERROR"); return nullptr;}       
    return hStmt;
}

void DBSQLHandler::disconnectDatabase(SQLHENV& hEnv, SQLHDBC& hDbc, SQLHSTMT& hStmt) 
{
    try
    {   
        if (hStmt)
        {
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt); 
            DBG->LogPrint(0, "SQLFreeHandle(hStmt) successfully called");  
        }                  
        if (hDbc) 
        {
            SQLDisconnect(hDbc);
            SQLFreeHandle(SQL_HANDLE_DBC, hDbc);
            DBG->LogPrint(0, "SQLDisconnect() successfully called"); 
        }              
        if (hEnv) 
            SQLFreeHandle(SQL_HANDLE_ENV, hEnv);
        DBG->LogPrint(0, "Disconnected from Database");            
    }
    catch(const std::exception& e)
    { DBG->LogPrintErr("cleanupDatabase()::" + std::string(e.what())); }       
}
   
// retrieve 
bool DBSQLHandler::RetrieveHostNameList(std::vector<std::string>& lHostName)
{
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        std::string sCmd = "SELECT Distinct HostName FROM ZTC_SpdPara"; // select distinct HostName only
        DBG->LogPrint(0, sCmd);

        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);

        // execute statement 
        SQLHSTMT hStmt = executeStatement(hDbc, sCmd);
        
        // fetch the data           
        lHostName.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
                SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); 
                if (vL != SQL_NULL_DATA) lHostName.push_back(reinterpret_cast<char*>(sVal));                               
        }
        for(int i=0; i<lHostName.size(); i++)
            DBG->LogPrint(0, lHostName[i]);

                    
        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("RetrieveHostNameList():" + std::string(e.what())); }
    return false;
}

bool DBSQLHandler::RetrieveSpread(const std::string& sSpdName, Spread& cSpread, std::vector<PairDef>& lPairList)
{
    try
    {
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        SQLCHAR sVal[1024];
        SQLLEN vL;           

        //retrieve the spread spec
        std::string sCmd = "SELECT WinSize,MaxEntry,Deviation,WLegId,RiskLimitMult,LossLimitMult,RiskLimit,OutRangeDelTimer,PreExchangeCloseTimer,"
            "CLWinSize,ExitBBO,LegN,DefaultTraderId,Account FROM ZTC_SpdPara WHERE SpdName = '" + sSpdName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);

        // execute statement handle
        SQLHSTMT hStmt = executeStatement(hDbc, sCmd);
        
        if (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            cSpread.sSpdName = sSpdName; 
            SQLGetData(hStmt, 1, SQL_C_DOUBLE, &cSpread.dWinSize, 0, NULL); 
            SQLGetData(hStmt, 2, SQL_C_SLONG, &cSpread.iMaxEntry, 0, NULL); 
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSpread.dDeviation, 0, NULL); 
            SQLGetData(hStmt, 4, SQL_C_SLONG, &cSpread.iWLegId, 0, NULL); 
            SQLGetData(hStmt, 5, SQL_C_DOUBLE, &cSpread.dRiskLimitMult, 0, NULL); 
            SQLGetData(hStmt, 6, SQL_C_DOUBLE, &cSpread.dLossLimitMult, 0, NULL); 
            SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpread.dRiskLimit, 0, NULL); 
            SQLGetData(hStmt, 8, SQL_C_DOUBLE, &cSpread.dOutRangeDelTimer, 0, NULL); 
            SQLGetData(hStmt, 9, SQL_C_DOUBLE, &cSpread.dPreExchangeCloseTimer, 0, NULL);     
            SQLGetData(hStmt, 10, SQL_C_DOUBLE, &cSpread.dCLWinSize, 0, NULL);        
            SQLGetData(hStmt, 11, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.bExitBBO = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 12, SQL_C_SLONG, &cSpread.iLegN, 0, NULL);   
            SQLGetData(hStmt, 13, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.sDefaultTraderId = reinterpret_cast<char*>(sVal);           
            SQLGetData(hStmt, 14, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.sAccount = reinterpret_cast<char*>(sVal);      
            cSpread.sTraderId = cSpread.sDefaultTraderId;                    
        }

        //retrieve the spread legs               
        sCmd = "SELECT LegId,Product,ProductType,Exchange,Contract,Ratio,Mlt,PayUp,EntryQD,ExitQD,EntryRange,Account,VolMult,Cost,MMThr,OMMThr,IlliquidThr,DailyLimit,ExchangeCloseTime1,ExchangeCloseTime2 FROM ZTC_SpdLegPara WHERE SpdName = '" + sSpdName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);

            // execute statement handle
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        hStmt = executeStatement(hDbc, sCmd);         

        cSpread.cLegs.clear();
        for (int i = 0; i < 2; i++)
        {
            SpreadLeg cLeg;
            cSpread.cLegs.push_back(cLeg);
        }            
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            int iLegId;
            std::string sExchangeCloseTime1 = "";
            std::string sExchangeCloseTime2 = "";
            SQLGetData(hStmt, 1, SQL_C_SLONG, &iLegId, 0, NULL);   
            SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sProduct = reinterpret_cast<char*>(sVal);               
            SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sProductType = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 4, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sExchange = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 5, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sContract = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 6, SQL_C_SLONG, &cSpread.cLegs[iLegId].iRatio, 0, NULL);     
            SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpread.cLegs[iLegId].dMlt, 0, NULL);            
            SQLGetData(hStmt, 8, SQL_C_SLONG, &cSpread.cLegs[iLegId].iPayUp, 0, NULL);
            SQLGetData(hStmt, 9, SQL_C_SLONG, &cSpread.cLegs[iLegId].iEntryQD, 0, NULL);      
            SQLGetData(hStmt, 10, SQL_C_SLONG, &cSpread.cLegs[iLegId].iExitQD, 0, NULL);      
            SQLGetData(hStmt, 11, SQL_C_SLONG, &cSpread.cLegs[iLegId].iEntryRange, 0, NULL);  
            SQLGetData(hStmt, 12, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sTTAccount = reinterpret_cast<char*>(sVal);         
            SQLGetData(hStmt, 13, SQL_C_DOUBLE, &cSpread.cLegs[iLegId].dVolMult, 0, NULL);  
            SQLGetData(hStmt, 14, SQL_C_DOUBLE, &cSpread.cLegs[iLegId].dCost, 0, NULL);  
            SQLGetData(hStmt, 15, SQL_C_SLONG, &cSpread.cLegs[iLegId].iMMThr, 0, NULL); 
            SQLGetData(hStmt, 16, SQL_C_SLONG, &cSpread.cLegs[iLegId].iOMMThr, 0, NULL);  
            SQLGetData(hStmt, 17, SQL_C_SLONG, &cSpread.cLegs[iLegId].iIlliquidThr, 0, NULL);
            SQLGetData(hStmt, 18, SQL_C_DOUBLE, &cSpread.cLegs[iLegId].dDailyLimit, 0, NULL);  
            SQLGetData(hStmt, 19, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sExchangeCloseTime1 = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 20, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sExchangeCloseTime2 = reinterpret_cast<char*>(sVal); 
            if(sExchangeCloseTime1!="") cSpdAlgo->ConvertToExchangeCloseTime(sExchangeCloseTime1, cSpread.cLegs[iLegId].cExchangeCloseTime1);
            if(sExchangeCloseTime2!="") cSpdAlgo->ConvertToExchangeCloseTime(sExchangeCloseTime2, cSpread.cLegs[iLegId].cExchangeCloseTime2);
        }
        DBG->LogPrintSpreadSpec(cSpread);

        // retrieve the pair list
        sCmd = "SELECT PairId,EntryLevel,ExitLevel FROM ZTC_PairList WHERE SpdName = '" + sSpdName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);

        // Allocate statement handle
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        hStmt = executeStatement(hDbc, sCmd);   

        lPairList.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {  
            PairDef cPair;
            SQLGetData(hStmt, 1, SQL_C_SLONG, &cPair.iPairId, 0, NULL); 
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cPair.dEntryLevel, 0, NULL); 
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cPair.dExitLevel, 0, NULL);              
            lPairList.push_back(cPair);  // push_back is to add a copy into the vector              
        }
        sort(lPairList.begin(), lPairList.end());               
        DBG->LogPrintPairList(lPairList);

        // close the connection            
        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveSpread():" + std::string(e.what())); }
    catch(...)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveSpread():"); }
    return false;
}

bool DBSQLHandler::RetrieveSpdPairList(std::vector<PairDef>& lPairList, const std::string& sSpdName)
{
    try
    {
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        std::string sCmd = "SELECT PairId,EntryLevel,ExitLevel FROM ZTC_PairList WHERE SpdName='" + sSpdName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);
        SQLHSTMT hStmt = executeStatement(hDbc, sCmd);   

        lPairList.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            PairDef cPair;
            SQLGetData(hStmt, 1, SQL_C_SLONG, &cPair.iPairId, 0, NULL); 
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cPair.dEntryLevel, 0, NULL); 
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cPair.dExitLevel, 0, NULL);   
            lPairList.push_back(cPair);
        }

        // disconnect
        sort(lPairList.begin(), lPairList.end());
        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception &e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveSpdPairList(): " + std::string(e.what())); return false; }          
}

void DBSQLHandler::RetrieveZTCSetting(ZTCSetting &cSetting)
{
    try
    {
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        SQLCHAR sVal[1024];
        SQLLEN vL;              

        std::string sCmd = "SELECT RatioDiffThr,CorrThr,ScoreThr,ZTraderLocationX,ZTraderLocationY,AppKeyZTrader,"
            "ExchangeType FROM ZTC_Setting WHERE HostName='" + cSetting.sHostName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);

        // Allocate statement handle
        SQLHSTMT hStmt = executeStatement(hDbc, sCmd);   

        std::string sExchangeType = "UAT";
        if (SQLFetch(hStmt) == SQL_SUCCESS) 
        {     
            SQLGetData(hStmt, 1, SQL_C_DOUBLE, &cSetting.dRatioDiffThr, 0, NULL);  
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cSetting.dCorrThr, 0, NULL);      
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSetting.dScoreThr, 0, NULL);     
            SQLGetData(hStmt, 4, SQL_C_SLONG, &cSetting.iZTraderLocationX, 0, NULL);  
            SQLGetData(hStmt, 5, SQL_C_SLONG, &cSetting.iZTraderLocationY, 0, NULL); 
            SQLGetData(hStmt, 6, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetting.sAppKeyZTrader = reinterpret_cast<char*>(sVal);     
            SQLGetData(hStmt, 7, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sExchangeType = reinterpret_cast<char*>(sVal); 
            cSetting.eExchangeType = cSpdAlgo->ConvertToExchangeType(sExchangeType);
        }

        // close the connection            
        disconnectDatabase(hEnv, hDbc, hStmt);
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveZTCSetting():" + std::string(e.what())); }
    catch(...)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveZTCSetting():"); }       
}

bool DBSQLHandler::RetrieveSetting(Setting& cSetInfo, const std::string& sSpdName)
{           
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);            
        
        // commmand execution
        std::string sCmd = "SELECT AutoStartWeekdayDft,AutoStartSundayDft,AutoStopWeekdayDft,AutoStopSundayDft,InitMACalWeedayDft,InitMACalSundayDft,"
                "LocationX,LocationY,CommEnabled,ZTMIpAddr,ZTMPort,SettleEnabled,SettleTime,SafeGuardEnabled,"
                "MaxSpdPosition,MaxSpdOdrSize,MaxTotalLoss FROM ZTrader_Setting WHERE SpdName='" + sSpdName + "'";
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveSetting():execute error"); return false;}

        std::string sSettleTime = "";
        if (SQLFetch(hStmt) == SQL_SUCCESS) 
        { 
            SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sAutoStartWeekdayDft = reinterpret_cast<char*>(sVal);  
            SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sAutoStartSundayDft = reinterpret_cast<char*>(sVal);  
            SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sAutoStopWeekdayDft = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 4, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sAutoStopSundayDft = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 5, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sInitMACalWeedayDft = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 6, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sInitMACalSundayDft = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 7, SQL_C_SLONG, &cSetInfo.iLocationX, 0, NULL);  
            SQLGetData(hStmt, 8, SQL_C_SLONG, &cSetInfo.iLocationY, 0, NULL);  
            SQLGetData(hStmt, 9, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.bCommEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal));            
            SQLGetData(hStmt, 10, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.sZTMIpAddr = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 11, SQL_C_SLONG, &cSetInfo.iZTMPort, 0, NULL);  
            SQLGetData(hStmt, 12, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.bSettleEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 13, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sSettleTime = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 14, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetInfo.bSafeGuardEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 15, SQL_C_SLONG, &cSetInfo.iMaxSpdPosition, 0, NULL);  
            SQLGetData(hStmt, 16, SQL_C_SLONG, &cSetInfo.iMaxSpdOdrSize, 0, NULL);  
            SQLGetData(hStmt, 17, SQL_C_DOUBLE, &cSetInfo.dMaxTotalLoss, 0, NULL);   
            cSetInfo.cSettleTime = cCmm->stringToTimeT(sSettleTime);
        }

        // get the MS 
        sCmd = "SELECT TimeMin,WinSizeMlt FROM ZTrader_MASchedule WHERE SpdName='" + sSpdName + "'";
        DBG->LogPrint(0, sCmd);
        SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveSetting()::ZTrader_MASchedule:execute error"); return false;}

        cSetInfo.lMASch_StopInit.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {              
            MASchedule cSch;
            SQLGetData(hStmt, 1, SQL_C_DOUBLE, &cSch.dTimeMin, 0, NULL);  
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cSch.dWinSizeMlt, 0, NULL);               
            cSetInfo.lMASch_StopInit.push_back(cSch);
        }
        sort(cSetInfo.lMASch_StopInit.begin(), cSetInfo.lMASch_StopInit.end());

        // close the connection           
        disconnectDatabase(hEnv, hDbc, hStmt);

        DBG->LogPrintSetting(cSetInfo);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveSetting():" + std::string(e.what())); }
    catch(...)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveSetting():"); } 
    return false;
}

bool DBSQLHandler::RetrieveLocalProduct(std::vector<Product>& lPd)
{          
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);     

        std::string sCmd = "SELECT SpdName FROM ZTC_SpdPara WHERE HostName='" + cCmm->GetHostName() + "'"; // select distinct SpreadName only
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::SpdName:execute error"); return false;}

        std::vector<std::string> lSpdName;
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); 
            if (vL != SQL_NULL_DATA) lSpdName.push_back(reinterpret_cast<char*>(sVal));                
        }
            
            //retrieve the spread legs    
        lPd.clear();
        for (int i = 0; i < lSpdName.size(); i++)
        {
            sCmd = "SELECT Contract,Product,Exchange,ProductType FROM ZTC_SpdLegPara WHERE SpdName = '" + lSpdName[i] + "'";
            DBG->LogPrint(0, "INFO: " + sCmd);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::ZTC_SpdLegPara:execute error:" + lSpdName[i]); return false;}

            while (SQLFetch(hStmt) == SQL_SUCCESS) 
            {
                std::string sContract = "";
                SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); 
                if (vL != SQL_NULL_DATA) sContract = reinterpret_cast<char*>(sVal);

                if( (sContract.length()>0) && (cSpdAlgo->GetIndexOfProduct(lPd, sContract)<0) ) 
                {
                    Product cPd;
                    cPd.sContract = sContract;
                    SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cPd.sProduct =reinterpret_cast<char*>(sVal); 
                    SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cPd.sExchange =reinterpret_cast<char*>(sVal); 
                    SQLGetData(hStmt, 4, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cPd.sProductType =reinterpret_cast<char*>(sVal);  
                    cPd.sName = cSpdAlgo->ConvertToAPIName(cPd.sContract, cPd.sExchange);
                    lPd.push_back(cPd);
                }
            }
        }

        for (int i = 0; i < lPd.size(); i++)
        {
            double ticksize=0, pv=0;
            sCmd = "SELECT TTTickSize,TTPointValue,TTPVMult FROM ZTC_Product WHERE Product='" + lPd[i].sProduct + "'";
            DBG->LogPrint(0, "INFO: " + sCmd);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::ZTC_Product:execute error:" + lPd[i].sProduct); return false;}
            
            if(SQLFetch(hStmt)==SQL_SUCCESS)
            {
                SQLGetData(hStmt, 1, SQL_C_DOUBLE, &ticksize, 0, NULL);lPd[i].dTTTickSize = ticksize;
                SQLGetData(hStmt, 2, SQL_C_DOUBLE, &pv,  0, NULL);  lPd[i].dTTPointValue = pv;
                SQLGetData(hStmt, 3, SQL_C_DOUBLE, &lPd[i].dTTPVMult, 0, NULL); 
                DBG->LogPrint(0, "ProductName=" + lPd[i].sProduct + ", Contract=" + lPd[i].sContract + ", TTTickSize=" + std::to_string(lPd[i].dTTTickSize) +
                    ", TTPointValue=" + std::to_string(lPd[i].dTTPointValue) +  ", TTPVMult=" + std::to_string(lPd[i].dTTPVMult) );
            }
        }

        // close the connection
        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveLocalProduct():" + std::string(e.what())); }
    return false;
}

bool DBSQLHandler::RetrieveAllLocalSpdPara(std::vector<Spread>& lSpd)
{
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);   
       
        std::string sCmd = "SELECT WinSize,MaxEntry,Deviation,WLegId,RiskLimitMult,LossLimitMult,RiskLimit,OutRangeDelTimer,PreExchangeCloseTimer,"
            "CLWinSize,ExitBBO,LegN,DefaultTraderId,Account,SpdName FROM ZTC_SpdPara WHERE HostName = '" + cCmm->GetHostName() + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);

        // execute statement handle
        SQLHSTMT hStmt = executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveAllLocalSpdPara()::SpdName:execute error"); return false;}
        
        lSpd.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            Spread cSpread;            
            SQLGetData(hStmt, 1, SQL_C_DOUBLE, &cSpread.dWinSize, 0, NULL); 
            SQLGetData(hStmt, 2, SQL_C_SLONG, &cSpread.iMaxEntry, 0, NULL); 
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSpread.dDeviation, 0, NULL); 
            SQLGetData(hStmt, 4, SQL_C_SLONG, &cSpread.iWLegId, 0, NULL); 
            SQLGetData(hStmt, 5, SQL_C_DOUBLE, &cSpread.dRiskLimitMult, 0, NULL); 
            SQLGetData(hStmt, 6, SQL_C_DOUBLE, &cSpread.dLossLimitMult, 0, NULL); 
            SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpread.dRiskLimit, 0, NULL); 
            SQLGetData(hStmt, 8, SQL_C_DOUBLE, &cSpread.dOutRangeDelTimer, 0, NULL); 
            SQLGetData(hStmt, 9, SQL_C_DOUBLE, &cSpread.dPreExchangeCloseTimer, 0, NULL);     
            SQLGetData(hStmt, 10, SQL_C_DOUBLE, &cSpread.dCLWinSize, 0, NULL);        
            SQLGetData(hStmt, 11, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.bExitBBO = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 12, SQL_C_SLONG, &cSpread.iLegN, 0, NULL);   
            SQLGetData(hStmt, 13, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.sDefaultTraderId = reinterpret_cast<char*>(sVal);           
            SQLGetData(hStmt, 14, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.sAccount = reinterpret_cast<char*>(sVal);     
            SQLGetData(hStmt, 15, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.sSpdName = reinterpret_cast<char*>(sVal);       
            cSpread.sTraderId = cSpread.sDefaultTraderId;  
            lSpd.push_back(cSpread); // push_back is to add a copy                  
        }
        sort(lSpd.begin(), lSpd.end());

        
    

        for(Spread &cSpread : lSpd)
        {
                //retrieve the spread legs               
            sCmd = "SELECT LegId,Product,ProductType,Exchange,Contract,Ratio,Mlt FROM ZTC_SpdLegPara WHERE SpdName = '" + cSpread.sSpdName + "'";
            DBG->LogPrint(0, "INFO: " + sCmd);

                // execute statement handle
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            hStmt = executeStatement(hDbc, sCmd);         

            cSpread.cLegs.clear();
            for (int i = 0; i < 2; i++)
            {
                SpreadLeg cLeg;
                cSpread.cLegs.push_back(cLeg);
            }            
            while (SQLFetch(hStmt) == SQL_SUCCESS) 
            {
                int iLegId;
                std::string sExchangeCloseTime1 = "";
                std::string sExchangeCloseTime2 = "";
                SQLGetData(hStmt, 1, SQL_C_SLONG, &iLegId, 0, NULL);   
                SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sProduct = reinterpret_cast<char*>(sVal);               
                SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sProductType = reinterpret_cast<char*>(sVal); 
                SQLGetData(hStmt, 4, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sExchange = reinterpret_cast<char*>(sVal); 
                SQLGetData(hStmt, 5, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpread.cLegs[iLegId].sContract = reinterpret_cast<char*>(sVal); 
                SQLGetData(hStmt, 6, SQL_C_SLONG, &cSpread.cLegs[iLegId].iRatio, 0, NULL);     
                SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpread.cLegs[iLegId].dMlt, 0, NULL);              
            }
        }       

        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;     
        
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveAllLocalSpdPara(): " + std::string(e.what())); }
    return false;
}

bool DBSQLHandler::RetrieveProductPara(Spread& cSpd)
{
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);   
        SQLHSTMT hStmt = nullptr;
        std::string sCmd = "";
        std::string sTime = "";

            
        for (int i = 0; i < cSpd.cLegs.size(); i++)
        {
            sCmd = "SELECT TradeSchedule, TransCost, TTPointValue FROM ZTC_Product WHERE Product='" + cSpd.cLegs[i].sProduct + "'";
            DBG->LogPrint(0, sCmd);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::SpdName:execute error"); return false;}

            if(SQLFetch(hStmt)==SQL_SUCCESS)
            {
                SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sTime =reinterpret_cast<char*>(sVal); 
                SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cSpd.cLegs[i].dCost, 0, NULL);
                SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSpd.cLegs[i].dPointValue, 0, NULL);
            }

            if ( cCmm->containsSubstring(sTime, "/"))
            {
                std::vector<std::string> sTmp = cCmm->splitString(sTime, "/");
                cSpdAlgo->ConvertToExchangeCloseTime(sTmp[0], cSpd.cLegs[i].cExchangeCloseTime1);
                cSpdAlgo->ConvertToExchangeCloseTime(sTmp[1], cSpd.cLegs[i].cExchangeCloseTime2);
            }
            else
            {
                cSpdAlgo->ConvertToExchangeCloseTime(sTime, cSpd.cLegs[i].cExchangeCloseTime1);
                cSpdAlgo->ConvertToExchangeCloseTime("00:00-00:00", cSpd.cLegs[i].cExchangeCloseTime2);
            }
        }
        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveProductPara(): " + std::string(cE.what())); }
    return false;
}

bool DBSQLHandler::RetrieveMASchedule(std::vector<MASchedule>& lMASchedule, const std::string& sSpdName)
{
    DBG->LogPrint(0, "INFO: RetrieveMASchedule, sSpdName=" + sSpdName);         
    try
    {            
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        
        std::string sCmd = "SELECT TimeMin,WinSizeMlt FROM ZTrader_MASchedule WHERE SpdName='" + sSpdName + "'";
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::SpdName:execute error"); return false;}

        lMASchedule.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            MASchedule cSch;
            SQLGetData(hStmt, 1, SQL_C_DOUBLE, &cSch.dTimeMin, 0, NULL);
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cSch.dWinSizeMlt, 0, NULL); 
            lMASchedule.push_back(cSch);     
        }
        sort(lMASchedule.begin(), lMASchedule.end());

        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DatabseaHandler::RetrieveMASchedule():" + std::string(e.what())); }
    return false;
}
   
void DBSQLHandler::RetrieveAllLocalSpdPara(std::vector<Spread>& lSpd, STRATEGY eStrategy)
{  
    try
    { 
        SQLCHAR sVal[1024];
        SQLLEN vL;
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);

        std::string sCmd = "SELECT SpdName,SpdTbName,WinSize,Deviation,MaxEntry,RiskLimit,Exchange,UpdateTime,TradeEnabled,PCEnabled,LastTradingDay,HostName,"
            "LastSelectFlag,LegN,LegMA,LastMaxEntry,Account,AvCorr,RatioDiff,AvPLScore FROM ZTC_SpdPara WHERE HostName='" + cCmm->GetHostName() + "'";               
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrieveLocalProduct()::SpdName:execute error"); return;}

        lSpd.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            std::string sSpdName = "";
            std::string sLegMA = "";
            SQL_TIMESTAMP_STRUCT cTime;
            
            SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sSpdName = reinterpret_cast<char*>(sVal);  
            switch (eStrategy)
            {
                case STRATEGY::Day: if (sSpdName.find("DAY") == std::string::npos) continue; break;
                case STRATEGY::Night: if (sSpdName.find("NIGHT")== std::string::npos) continue; break;                   
                case STRATEGY::All: break;
            } 
            Spread cSpd;
            cSpd.sSpdName = sSpdName;
            SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.sSpdTbName = reinterpret_cast<char*>(sVal);  
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSpd.dWinSize, 0, NULL);
            SQLGetData(hStmt, 4, SQL_C_DOUBLE, &cSpd.dDeviation, 0, NULL);
            SQLGetData(hStmt, 5, SQL_C_SLONG, &cSpd.iMaxEntry, 0, NULL);
            SQLGetData(hStmt, 6, SQL_C_DOUBLE, &cSpd.dRiskLimit, 0, NULL);  
            SQLGetData(hStmt, 7, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.sExchange = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 8, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSpd.cUpdateTime = cCmm->SQLTimestampToTimeT(cTime);
            SQLGetData(hStmt, 9, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.bTradeEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 10, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.bPCEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 11, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSpd.cLastTradeingDay = cCmm->SQLTimestampToTimeT(cTime);
            SQLGetData(hStmt, 12, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.sHostName = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 13, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.bLastSelectFlag = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 14, SQL_C_SLONG, &cSpd.iLegN, 0, NULL);
            SQLGetData(hStmt, 15, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) sLegMA = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 16, SQL_C_SLONG, &cSpd.iLastMaxEntry, 0, NULL);
            SQLGetData(hStmt, 17, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.sAccount = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 18, SQL_C_DOUBLE, &cSpd.dAvCorr, 0, NULL);  
            SQLGetData(hStmt, 19, SQL_C_DOUBLE, &cSpd.dRatioDiff, 0, NULL);  
            SQLGetData(hStmt, 20, SQL_C_DOUBLE, &cSpd.dAvPLScore, 0, NULL); 
            if (sLegMA != "")
            {
                std::vector<std::string> sTmp = cCmm->splitString(sLegMA,"|");
                for (int i = 0; i < cSpd.iLegN; i++)
                    cSpd.dLegMA[i] = stod(sTmp[i]);
            }
            cSpd.dRealRatio = cSpdAlgo->CalculateRealRatio(cSpd);
            lSpd.push_back(cSpd);
        }
        sort(lSpd.begin(), lSpd.end());
        
        for(int i=0; i<lSpd.size(); i++)
        {
            sCmd = "SELECT LegId,Product,ProductType,Exchange,Contract,Ratio FROM ZTC_SpdLegPara WHERE SpdName = '" + lSpd[i].sSpdName + "'";
            DBG->LogPrint(0, sCmd);
            SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("RetrieveAllLocalSpdPara()::ZTC_SpdLegPara:execute error"); return;}

            lSpd[i].cLegs.clear();
            for (int i = 0; i < lSpd[i].iLegN; i++)
            {
                SpreadLeg cLeg;
                lSpd[i].cLegs.push_back(cLeg);
            }  
            while(SQLFetch(hStmt) == SQL_SUCCESS)
            {
                int iLegId;
                SQLGetData(hStmt, 1, SQL_C_SLONG, &iLegId, 0, NULL);
                SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) lSpd[i].cLegs[iLegId].sProduct = reinterpret_cast<char*>(sVal);
                SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) lSpd[i].cLegs[iLegId].sProductType = reinterpret_cast<char*>(sVal);
                SQLGetData(hStmt, 4, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) lSpd[i].cLegs[iLegId].sExchange = reinterpret_cast<char*>(sVal);
                SQLGetData(hStmt, 5, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) lSpd[i].cLegs[iLegId].sContract = reinterpret_cast<char*>(sVal); 
                SQLGetData(hStmt, 6, SQL_C_SLONG, &lSpd[i].cLegs[iLegId].iRatio, 0, NULL);

            }
        }

        // disconnect and free resourse
        disconnectDatabase(hEnv, hDbc, hStmt);                      
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DBSQLHandler::RetrieveAllLocalSpdPara(): " + std::string(e.what())); }
}

bool DBSQLHandler::RetriveTraderInfo(const std::string& sProjectName, std::vector<TraderInfo>& lTraderInfo)
{
    try
    {
        SQLCHAR sVal[1024];
        SQLLEN vL; 
        SQL_TIMESTAMP_STRUCT cTime;
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);

        std::string sCmd = "SELECT TraderId,ExcutionName,PlatForm,StartTime,EndTime FROM ZTC_TraderInfo WHERE ProjectName='" + sProjectName + "'";
        DBG->LogPrint(0, "INFO: " + sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetriveTraderInfo()::execute error"); return false;}
        
        lTraderInfo.clear();
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            TraderInfo cInfo;
            SQLGetData(hStmt, 1, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cInfo.sTraderId = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cInfo.sExcutionName = reinterpret_cast<char*>(sVal); 
            SQLGetData(hStmt, 3, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cInfo.sPlatForm = reinterpret_cast<char*>(sVal); 
            cInfo.sProject = sProjectName;
            SQLGetData(hStmt, 4, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cInfo.cStartTime = cCmm->SQLTimestampToTimeT(cTime);
            SQLGetData(hStmt, 5, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cInfo.cEndTime = cCmm->SQLTimestampToTimeT(cTime);


            lTraderInfo.push_back(cInfo);
        }
        disconnectDatabase(hEnv, hDbc, hStmt);      
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DatabseaHandler::RetriveTraderInfo():" + std::string(e.what())); }
    return false;
}

// save
// position
bool DBSQLHandler::SavePosition(Spread& cSpd, Setting& cSetting, std::vector<EntryInfo>& lEntryInfo, OdrHdlPara& cOdrHdlPara, SaveTp eSaveTp)
{
    try
    {
        if (cSpd.cLegs.size() <= 0)
        { DBG->LogPrintErr("SavePosition: LegCount is wrong."); return false; }   

        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        
        // Delete Position and Position Entry
        std::string sCmd = "delete from ZTrader_Position where SpdName='" + cSpd.sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::ZTrader_Position:execute error"); return false;}

        sCmd = "delete from ZTrader_PositionLeg where SpdName='" + cSpd.sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::ZTrader_PositionLeg:execute error"); return false;}

        sCmd = "delete from ZTrader_PositionEntry where SpdName='" + cSpd.sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::ZTrader_PositionEntry:execute error"); return false;}


        std::string sCycleStartTime = "1/1/2000 12:00:01 PM";
        if (cSpd.cCycleStartTime != 0)
            sCycleStartTime = cCmm->timeToString(cSpd.cCycleStartTime);

            // insert setting    
        sCmd = "insert into ZTrader_Position " 
            "(SpdName,SaveTime,LegN,MaxEntry," 
            "CycleNo,CycleStartTime,LastSpdQty,CycleOpenPL,CycleClosedPL,CycleClosedCost,CyclePotentialPL,CycleSlippage," 
            "OpenLossLimit,TodayOutCyclePL,TodayMaxProfit,AutoExitStageId,AutoExitWinSize," 
            "AutoStartEnabled,AutoEndEnabled,AutoStartTime,AutoEndTime,InitMACalEnabled,InitMAStartTime,InitMAEndTime," 
            "OdrHdlStat,MaType,MAValid,PauseFlag,HungFlag,LargeOpenLoss,SaveTp)" 
            " values( '" + cSpd.sSpdName + "'" 
            ", '" + cCmm->timeToString(time(0)) + "'" 
            ", " + std::to_string(cSpd.cLegs.size()) +
            ", " + std::to_string(cSpd.iMaxEntry) +                
            ", " + std::to_string(cSpd.iCycleNo) +
            ", '" + sCycleStartTime + "'" +
            ", " + std::to_string(cSpd.dLastSpdQty) +
            ", " + std::to_string(cSpd.dCycleOpenPL) +
            ", " + std::to_string(cSpd.dCycleClosedPL) +
            ", " + std::to_string(cSpd.dCycleClosedCost) +
            ", " + std::to_string(cSpd.dCyclePotentialPL) +
            ", " + std::to_string(cSpd.dCycleSlippage) +
            ", " + std::to_string(cSpd.dOpenLossLimit) +
            ", " + std::to_string(cSpd.dTodayOutCyclePL) +
            ", " + std::to_string(cSpd.dTodayMaxProfit) +
            ", " + std::to_string(cSpd.iAutoExitStageId) +
            ", " + std::to_string(cSpd.dAutoExitWinSize) +
            ", '" + cCmm->boolToString(cSetting.bAutoStartEnabled) + "'" +
            ", '" + cCmm->boolToString(cSetting.bAutoEndEnabled) + "'" +
            ", '" + cCmm->timeToString(cSetting.cAutoStartTime) + "'" +
            ", '" + cCmm->timeToString(cSetting.cAutoEndTime) + "'" +
            ", '" + cCmm->boolToString(cSetting.bInitMACalEnabled) + "'" +
            ", '" + cCmm->timeToString(cSetting.cInitMAStartTime) + "'" +
            ", '" + cCmm->timeToString(cSetting.cInitMAEndTime) + "'" +
            ", '" + cSpdAlgo->odrHdlStatToString(cOdrHdlPara.eOdrHdlStat) + "'" +
            ", '" + cSpdAlgo->maTypeToString(cOdrHdlPara.eMaType) + "'" +
            ", '" + cCmm->boolToString(cOdrHdlPara.bMAValid) + "'" +
            ", '" + cCmm->boolToString(cOdrHdlPara.bPauseFlag) + "'" +
            ", '" + cCmm->boolToString(cOdrHdlPara.bHungFlag) + "'" +
            ", '" + cCmm->boolToString(cOdrHdlPara.bLargeOpenLoss) + "'" +
            ", '" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'" +
            ")";
        DBG->LogPrint(0, sCmd);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::ZTrader_Position:execute error"); return false;}

        for (int i = 0; i < cSpd.cLegs.size(); i++)
        {
                // insert setting    
            sCmd = "insert into ZTrader_PositionLeg " 
                "(SpdName,LegId,MaP,RealMaP," 
                "TotalBuyQty,TotalSellQty,AvBuyPrice,AvSellPrice,OpenBuyQ,OpenSellQ,OpenAvBuyP,OpenAvSellP," 
                "TickPriceStep,PointValue,SettleP,BidP,AskP,BidQ,AskQ,SaveTp)" 
                " values( '" + cSpd.sSpdName + "'" +
                ", " + std::to_string(i) +
                ", " + std::to_string(cSpd.cLegs[i].dMaP) +
                ", " + std::to_string(cSpd.cLegs[i].dRealMaP) +
                ", " + std::to_string(cSpd.cLegs[i].iTotalBuyQty) +
                ", " + std::to_string(cSpd.cLegs[i].iTotalSellQty) +
                ", " + std::to_string(cSpd.cLegs[i].dAvBuyPrice) +
                ", " + std::to_string(cSpd.cLegs[i].dAvSellPrice) +
                ", " + std::to_string(cSpd.cLegs[i].iOpenBuyQ) +
                ", " + std::to_string( cSpd.cLegs[i].iOpenSellQ) +
                ", " + std::to_string(cSpd.cLegs[i].dOpenAvBuyP) +
                ", " + std::to_string(cSpd.cLegs[i].dOpenAvSellP) +
                ", " + std::to_string(cSpd.cLegs[i].dTickSize) +
                ", " + std::to_string(cSpd.cLegs[i].dPointValue) +
                ", " + std::to_string(cSpd.cLegs[i].dSettleP) +
                ", '" + std::to_string(cSpd.cLegs[i].dBidP) + "'" +
                ", '" + std::to_string(cSpd.cLegs[i].dAskP) + "'" +
                ", '" + std::to_string(cSpd.cLegs[i].iBidQ) + "'" +
                ", '" + std::to_string(cSpd.cLegs[i].iAskQ) + "'" +
                ", '" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'" +
                ")";
            DBG->LogPrint(0, sCmd);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::Leg:execute error"); return false;}
        }

        // insert the ma schedule
        for (int i = 0; i < lEntryInfo.size(); i++)
        {
            sCmd = "insert into ZTrader_PositionEntry "
                "(SpdName,Entry,Hold,SaveTp) values("
                "'" + cSpd.sSpdName + "'"
                ", " + std::to_string(lEntryInfo[i].iEntry) +
                ", '" + cCmm->arrayToString(lEntryInfo[i].iHold, cSpd.cLegs.size()) + "'" +
                ", '" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'"
                ")";
            DBG->LogPrint(0, sCmd);
            hStmt=executeStatement(hDbc, sCmd);
            if(hStmt == nullptr){DBG->LogPrintErr("SavePosition()::Leg:execute error"); return false;}
        }

        disconnectDatabase(hEnv, hDbc, hStmt);
        return true;
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("DatabseaHandler::SavePosition():" + std::string(e.what())); }
    return false;
}

    // Rcd: Fill, SpdFill, CycleInfo
bool DBSQLHandler::InsertRcds(std::vector<FillObj>& lFills, std::vector<SpdFillObj>& lSpdFills, std::vector<CycleInfo>& lCycleInfo, std::vector<Statistics>& lStatistics)
{ 
    try
    {
        std::string sCmd = "";
        SQLHENV hEnv = nullptr;
        SQLHDBC hDbc = connectToDatabase(hEnv);
        SQLHSTMT hStmt = nullptr;

        // Fills
        if (lFills.size() > 0)
            for(FillObj cFill : lFills)
            {
                sCmd = "INSERT INTO ZTC_Fill (SpdName, Exchange, FillTime, Qty, Prc, Product, Contract, SiteKey, OdrNo, Account) " 
                    "VALUES('" + cFill.sSpreadName + "'" +
                    ", '" + cFill.sExchange + "'" +
                    ", '" + cCmm->timeToString(cFill.cFillTime) + "'" +
                    ", " + std::to_string(cFill.iFilledQty) +
                    ", " +  std::to_string(cFill.dPrice) +
                    ", '" + cFill.sProduct + "'" +
                    ", '" + cFill.sContract + "'" +
                    ", '" + cFill.sSiteKey + "'" +
                    ", '" + cFill.sOrderNo + "'" +
                    ", '" + cFill.sAccount + "')";
                DBG->LogPrint(0, "INFO: " + sCmd);                    
                hStmt=executeStatement(hDbc, sCmd);
                if(hStmt == nullptr){DBG->LogPrintErr("InsertRcds()::Fail"); return false;}
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            }
        
        // SpdFills
        if (lSpdFills.size() > 0)
            for(SpdFillObj cSpdFill : lSpdFills)
            {
                std::string sCmd = "INSERT INTO ZTC_SpdFill (SpdName, FillTime, Qty, Price, Entry, OdrNt, ExpectPrc) "
                    "VALUES('" + cSpdFill.sSpdName + "'" 
                    ", '" + cCmm->timeToString(cSpdFill.cTime) + "'" 
                    ", " + std::to_string(cSpdFill.dQty) +
                    ", " + std::to_string(cSpdFill.dAvSpdPrice) +
                    ", " + std::to_string(cSpdFill.iEntry) +
                    ", '" + cSpdAlgo->odrTpToString(cSpdFill.eOdrTp) + "'" 
                    ", " + std::to_string(cSpdFill.dExpectSpdPrc) +
                    ")";
                DBG->LogPrint(0, "INFO: " + sCmd);
                hStmt=executeStatement(hDbc, sCmd);
                if(hStmt == nullptr){DBG->LogPrintErr("InsertRcds()::Fail"); return false;}
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            }            

        // CycleInfo
        if (lCycleInfo.size() > 0)
            for(CycleInfo cCycleInfo : lCycleInfo)
            {
                std::string sQty = cCmm->arrayToString(cCycleInfo.iQty, cCycleInfo.iLegN);    
                std::string sCmd = "INSERT INTO ZTC_CycleInfo (SpdName, Exchange, StartTime, EndTime, Account, ManualFlattenFlag, Qty, RealPL, TransCost, Slippage, CycleNo, LegN) "
                    "VALUES('" + cCycleInfo.sSpdName + "'" +
                    ", '" + cCycleInfo.sExchange + "'" +
                    ", '" + cCmm->timeToString(cCycleInfo.cStartTime) + "'" +
                        ", '" + cCmm->timeToString(cCycleInfo.cEndTime) + "'" +
                        ", '" + cCycleInfo.sAccount + "'" +
                        ", '" + cCmm->boolToString(cCycleInfo.bManualFlattenFlag) + "'" +
                        ", '" + sQty + "'" +
                        ", " + std::to_string(cCycleInfo.dRealPL) +
                        ", " + std::to_string(cCycleInfo.dTransCost) +
                        ", " + std::to_string(cCycleInfo.dSlippage) +
                        ", " + std::to_string(cCycleInfo.iCycleNo) +
                        ", " + std::to_string(cCycleInfo.iLegN) + ")";
                DBG->LogPrint(0, "INFO: " + sCmd);
                hStmt=executeStatement(hDbc, sCmd);
                if(hStmt == nullptr){DBG->LogPrintErr("InsertRcds()::Fail"); return false;}
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            }

            // Statistics
            for(Statistics cSt : lStatistics)
            {
                std::string sCmd = "INSERT INTO ZTC_Statistics (SpdName, Product, RcdDate, WLeg, HedgeNum, AvHedgeDuration, DepthMsgNum, FillNum, OdrUpdateMsgNum, OdrSentMsgNum, OdrDelMsgNum, OdrUpdateFailNum) ";
                sCmd += "VALUES('" + cSt.sSpdName + "'" +
                    ", '" + cSt.sProduct + "'" +
                    ", '" + cCmm->timeToString(cSt.cRcdDate) + "'" +
                    ", " + std::to_string(cSt.iWLeg) +
                    ", " + std::to_string(cSt.iHedgeNum) +
                    ", " + std::to_string(cSt.dAvHedgeDuration) +
                    ", " + std::to_string(cSt.iDepthMsgNum) +
                    ", " + std::to_string(cSt.iFillNum) +
                    ", " + std::to_string(cSt.iOdrUpdateMsgNum) +
                    ", " + std::to_string(cSt.iOdrSentMsgNum) +
                    ", " + std::to_string(cSt.iOdrDelMsgNum) +
                    ", " + std::to_string(cSt.iOdrUpdateFailNum) + ")";
                DBG->LogPrint(0, "INFO: " + sCmd);
                hStmt=executeStatement(hDbc, sCmd);
                if(hStmt == nullptr){DBG->LogPrintErr("InsertRcds()::Fail"); return false;}
                SQLFreeHandle(SQL_HANDLE_STMT, hStmt);
            }

            disconnectDatabase(hEnv, hDbc, hStmt);
            return true;
        }
        catch (const std::exception& e)
        { DBG->LogPrintErr("InsertRcds(): " + std::string(e.what())); }
        return false;
    }
    
    
time_t DBSQLHandler::RetrievePosition(const std::string& sSpdName, Spread& cSpd, Setting& cSetting, std::vector<EntryInfo>& lEntryInfo, OdrHdlPara cOdrHdlPara, SaveTp eSaveTp)
{
    std::string sCmd = "";
    time_t cSaveTime = 0;    
    SQLCHAR sVal[1024];
    SQLLEN vL; 
    SQL_TIMESTAMP_STRUCT cTime;
    SQLHENV hEnv = nullptr;              
    try
    {
        SQLHDBC hDbc = connectToDatabase(hEnv);  

        // Position 
        sCmd = "SELECT SaveTime,LegN,MaxEntry,CycleNo,CycleStartTime,LastSpdQty,CycleOpenPL,CycleClosedPL,CycleClosedCost,CyclePotentialPL,CycleSlippage,OpenLossLimit,TodayOutCyclePL,TodayMaxProfit,"
            "AutoExitStageId,AutoExitWinSize,AutoStartEnabled,AutoEndEnabled,AutoStartTime,AutoEndTime,InitMACalEnabled,InitMAStartTime,InitMAEndTime,"
            "OdrHdlStat,MaType,MAValid,PauseFlag,HungFlag,LargeOpenLoss FROM ZTrader_Position WHERE SpdName='" + sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        SQLHSTMT hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrievePosition()::execute error"); return 0;}

        int iLegN = 0;
        if (SQLFetch(hStmt) == SQL_SUCCESS) 
        {       
            SQLGetData(hStmt, 1, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSaveTime = cCmm->SQLTimestampToTimeT(cTime);  
            SQLGetData(hStmt, 2, SQL_C_SLONG, &iLegN, 0, NULL);
            SQLGetData(hStmt, 3, SQL_C_SLONG, &cSpd.iMaxEntry, 0, NULL);
            SQLGetData(hStmt, 4, SQL_C_SLONG, &cSpd.iCycleNo, 0, NULL);
            SQLGetData(hStmt, 5, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSpd.cCycleStartTime = cCmm->SQLTimestampToTimeT(cTime);  
            SQLGetData(hStmt, 6, SQL_C_DOUBLE, &cSpd.dLastSpdQty, 0, NULL);  
            SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpd.dCycleOpenPL, 0, NULL);  
            SQLGetData(hStmt, 8, SQL_C_DOUBLE, &cSpd.dCycleClosedPL, 0, NULL);  
            SQLGetData(hStmt, 9, SQL_C_DOUBLE, &cSpd.dCycleClosedCost, 0, NULL);  
            SQLGetData(hStmt, 10, SQL_C_DOUBLE, &cSpd.dCyclePotentialPL, 0, NULL);  
            SQLGetData(hStmt, 11, SQL_C_DOUBLE, &cSpd.dCycleSlippage, 0, NULL);  
            SQLGetData(hStmt, 12, SQL_C_DOUBLE, &cSpd.dOpenLossLimit, 0, NULL);  
            SQLGetData(hStmt, 13, SQL_C_DOUBLE, &cSpd.dTodayOutCyclePL, 0, NULL);  
            SQLGetData(hStmt, 14, SQL_C_DOUBLE, &cSpd.dTodayMaxProfit, 0, NULL);                
            SQLGetData(hStmt, 15, SQL_C_SLONG, &cSpd.iAutoExitStageId, 0, NULL);
            SQLGetData(hStmt, 16, SQL_C_DOUBLE, &cSpd.dAutoExitWinSize, 0, NULL);

            SQLGetData(hStmt, 17, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetting.bAutoStartEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 18, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetting.bAutoEndEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 19, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSetting.cAutoStartTime = cCmm->SQLTimestampToTimeT(cTime);  
            SQLGetData(hStmt, 20, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSetting.cAutoEndTime = cCmm->SQLTimestampToTimeT(cTime);  
            SQLGetData(hStmt, 21, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSetting.bInitMACalEnabled = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 22, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSetting.cInitMAStartTime = cCmm->SQLTimestampToTimeT(cTime);  
            SQLGetData(hStmt, 23, SQL_C_TYPE_TIMESTAMP, &cTime, 0, NULL);  cSetting.cInitMAEndTime = cCmm->SQLTimestampToTimeT(cTime);  
            
            SQLGetData(hStmt, 24, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.eOdrHdlStat = cSpdAlgo->stringToOdrHdlStat(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 25, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.eMaType = cSpdAlgo->stringToMaType(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 26, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.bMAValid = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 27, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.bPauseFlag = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 28, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.bHungFlag = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
            SQLGetData(hStmt, 29, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cOdrHdlPara.bLargeOpenLoss = cCmm->stringToBool(reinterpret_cast<char*>(sVal)); 
        }

        // position leg
        sCmd = "SELECT LegId,MaP,RealMaP,TotalBuyQty,TotalSellQty,AvSellPrice,OpenBuyQ,OpenSellQ,OpenAvBuyP,OpenAvSellP," 
            "TickPriceStep,PointValue,SettleP,BidP,AskP,BidQ,AskQ FROM ZTrader_PositionLeg WHERE SpdName='" + sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrievePosition()::No Position Info can be found for " + sSpdName); return 0;}

        
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            int iLegId = 0;
            SQLGetData(hStmt, 1, SQL_C_SLONG, &iLegId, 0, NULL);
            SQLGetData(hStmt, 2, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dMaP, 0, NULL);  
            SQLGetData(hStmt, 3, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dRealMaP, 0, NULL);  
            SQLGetData(hStmt, 4, SQL_C_SLONG, &cSpd.cLegs[iLegId].iTotalBuyQty, 0, NULL);
            SQLGetData(hStmt, 5, SQL_C_SLONG, &cSpd.cLegs[iLegId].iTotalSellQty, 0, NULL);
            SQLGetData(hStmt, 6, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dAvBuyPrice, 0, NULL);  
            SQLGetData(hStmt, 7, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dAvSellPrice, 0, NULL);
            SQLGetData(hStmt, 8, SQL_C_SLONG, &cSpd.cLegs[iLegId].iOpenBuyQ, 0, NULL);
            SQLGetData(hStmt, 9, SQL_C_SLONG, &cSpd.cLegs[iLegId].iOpenSellQ, 0, NULL);  
            SQLGetData(hStmt, 10, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dOpenAvBuyP, 0, NULL);  
            SQLGetData(hStmt, 11, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dOpenAvSellP, 0, NULL);               

            if (cSpd.cLegs[iLegId].bPriceValid == false)
            {
                DBG->LogPrint(0, "INFO: RetrievePosition, NO valid market price, use the saved one.");

                SQLGetData(hStmt, 12, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dTickSize, 0, NULL);  
                SQLGetData(hStmt, 13, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dPointValue, 0, NULL);  
                SQLGetData(hStmt, 14, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dSettleP, 0, NULL);                     
                SQLGetData(hStmt, 15, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dPointValue, 0, NULL);  
                SQLGetData(hStmt, 16, SQL_C_DOUBLE, &cSpd.cLegs[iLegId].dSettleP, 0, NULL);

                SQLGetData(hStmt, 17, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.cLegs[iLegId].dBidP = std::stod(reinterpret_cast<char*>(sVal)); 
                SQLGetData(hStmt, 18, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.cLegs[iLegId].dAskP = std::stod(reinterpret_cast<char*>(sVal)); 
                SQLGetData(hStmt, 19, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.cLegs[iLegId].iBidQ = std::stoi(reinterpret_cast<char*>(sVal)); 
                SQLGetData(hStmt, 20, SQL_C_CHAR, sVal, sizeof(sVal), &vL); if (vL != SQL_NULL_DATA) cSpd.cLegs[iLegId].iAskQ = std::stoi(reinterpret_cast<char*>(sVal)); 
            }
        }

        // position entry
        sCmd = "SELECT Entry,Hold FROM ZTrader_PositionEntry WHERE SpdName='" + sSpdName + "' AND SaveTp='" + cSpdAlgo->ConvertSaveTpToString(eSaveTp) + "'";
        DBG->LogPrint(0, sCmd);
        hStmt=executeStatement(hDbc, sCmd);
        if(hStmt == nullptr){DBG->LogPrintErr("RetrievePosition()::No Position entry Info can be found for " + sSpdName); return 0;}
        
        while (SQLFetch(hStmt) == SQL_SUCCESS) 
        {
            int iEntry;
            std::string sHold;
            SQLGetData(hStmt, 1, SQL_C_SLONG, &iEntry, 0, NULL);
            SQLGetData(hStmt, 2, SQL_C_CHAR, sVal, sizeof(sVal), &vL); 
            if (vL != SQL_NULL_DATA) sHold = reinterpret_cast<char*>(sVal); 
            std::vector<std::string> sH = cCmm->splitString(sHold, "|");              
            for (int i = 0; i < 2 * cSpd.iMaxEntry; i++)
            {
                if (lEntryInfo[i].iEntry == iEntry)
                {
                    for (int iLegId = 0; iLegId < iLegN; iLegId++)
                        lEntryInfo[i].iHold[iLegId] = std::stoi(sH[iLegId]);
                }
            }
        }
        disconnectDatabase(hEnv, hDbc, hStmt);             
        return cSaveTime;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("DatabseaHandler::RetrievePosition():" + std::string(cE.what())); }
    return 0;
}      


