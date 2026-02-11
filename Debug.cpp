
#include "Debug.h"

DBGClass::DBGClass()
{
}

DBGClass::~DBGClass()
{}

void DBGClass::Init(const string& sSpdName, InitCfg& cCfg)
{        
  cout<<"DBGClass init "<<sSpdName<<endl;

  // set the start time
  sSpreadName = sSpdName;  
  sStartTime = cCmm->getStratSerialCode();

  // find the path, if there is no one, create one 
  //sPath = "/home/qzhu/ZTrader/LTrader/log";
  sPath = cCmm->trim(cCfg.sLogPath) + "/ZTrader/LTrader/log";
  cout<<sSpdName<<"-->LogPath="<<sPath<<endl;
  if (!filesystem::exists(sPath)) 
    filesystem::create_directories(sPath);
  
  // create time stamp 
  string sTimeStamp =  cCmm->creatCurrentTimeStamp();
  
  // create the log file
  if (sSpdName != INVALID_STR)
  {
    string sName = cCmm->replaceSubstring(sSpdName, "+", "_");
    sName = cCmm->replaceSubstring(sSpdName,"-", "_");
    sName = cCmm->replaceSubstring(sSpdName,"LIVE_", "");
    sName = cCmm->replaceSubstring(sSpdName,"SIM_", "");
    sFileName = sPath + "/LT" + sTimeStamp  + "_" + sName + ".txt";
    sSpecialFileName = "/home/qzhu/ZTrader/LTrader/" + sSpreadName + "_" + sTimeStamp + ".txt";
  }
  else
    sFileName = sPath + "/LT" + sTimeStamp + ".txt";
            

  try
  {
    fWriter.open(sFileName);  
    cout<<"Log File for spread is opened with Name="<<sFileName<<endl;              
  }
  catch (const exception& cE)
  {
    cout<<"File " + sFileName + " can not be accessed! " << cE.what();
    return;
  }

  // Print the modification records and the initial configuration parameters            
  LogPrint(0, "ZTrader Version: " + sVersion);
}

void DBGClass::InitZTraderDBG(InitCfg &cCfg)
{ 
  // set the path for log
  cout<<"InitZTraderDBG:"<<cCfg.sLogPath<<endl;
  sPath = cCmm->trim(cCfg.sLogPath) + "/ZTrader/ZTrader/log";
  cout<<"Ztrader logPath="<<sPath<<endl;
  filesystem::path filePath = sPath;
  if (!filesystem::exists(sPath)) {
    if (filesystem::create_directories(sPath)) {
            cout << "Directory created successfully." << std::endl;
        } else {
            cerr << "Failed to create directory." << std::endl;
        }
  }
  else{
    cout << "Directory already exists." << std::endl;
  }

  // create time stamp
  auto now = chrono::system_clock::now();  // Convert to time_t to use with std::put_time
  auto duration = now.time_since_epoch();   // Get the duration since epoch in milliseconds
  auto milliseconds = chrono::duration_cast<chrono::milliseconds>(duration) % 1000;
  auto time_point = chrono::system_clock::to_time_t(now); // Convert to time_t to use with std::put_time
  tm time_info = *localtime(&time_point);  // Convert to tm struct
  ostringstream oss;
  oss << put_time(&time_info, "%Y.%m.%d_%H.%M.%S") << '_' << setfill('0') << setw(3) << milliseconds.count(); // Format the time including milliseconds
  
  // create logfile name
  string sLogFileName = sPath + "/ZTrader" + oss.str() + ".txt";
  cout<<"LofFileName=" << sLogFileName<<endl;

  try
  {   
    fWriter.open(sLogFileName);
    if (!fWriter.is_open()) {
        cerr << "Unable to open log file at " << sLogFileName << std::endl;
        return;
    }
    else
        cout<<sLogFileName<<" is created."<<endl;
  }
  catch(const exception& e) { cout<<"Runtime Err"<<e.what()<<endl; }
  catch(...) { cout << "Unknown error occurred" << endl; }

  // print the modification records and the initial configuration parameters  
  SetModRec();
  PrintLogHeader();
}

void DBGClass::LogPrint(int logLevel, const string& sStr)
{
  // generate time stamp with microsecond
  // Get the current time with high precision
  auto now = chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  auto microseconds = chrono::duration_cast<chrono::microseconds>(duration) % 1000000;

  // Convert to time_t to use with std::put_time
  auto time_point = chrono::system_clock::to_time_t(now);

  // Convert to tm struct
  tm time_info = *localtime(&time_point);

  // Format the time including microseconds
  ostringstream oss;
  oss << put_time(&time_info, "%Y-%m-%d %H:%M:%S")<< '.' << setfill('0') << setw(6) << microseconds.count();

  // Get the formatted string
  string sTimestamp = oss.str();

  {lock_guard<mutex> lock(oDBGLock);
    fWriter<<sTimestamp<<" "<<sStr<<endl;
    fWriter.flush();
  }
  cout<<sTimestamp<<" "<<sStr<<endl;
}

void DBGClass::DBERRLogPrint(const string& str)
{
  {lock_guard<mutex> lock(oDBGLock);           

    if (!fSpecialWriter.is_open())           
      fSpecialWriter.open(sSpecialFileName);                

      // add timer 
      dateTime = cCmm->timeToString(time(0));
      sOutTxt = dateTime + " " + str;               

     // write into the file
    try 
    { 
      fSpecialWriter<<sOutTxt<<endl; 
      fSpecialWriter.flush(); 
    }
    catch(const exception& e) 
    { cout<<dateTime<<" "<<str<<endl; }
  } 
}

void DBGClass::LogPrintErr(const string& sErr)
{
  LogPrint(0, "Error:" + sErr);
}



// print entry infor list
void DBGClass::LogPrintEntryInfoList(vector<EntryInfo>& lEList, int iLegN)
{
  LogPrint(0, "INFO: -------------- EntryInfoList -------------");
  for (int i = 0; i < lEList.size(); i++)
  {
    LogPrint(0, "EId=" + to_string(i) + 
      ", iEntry=" + to_string(lEList[i].iEntry) +
      ", dEntryMlt=" + to_string(lEList[i].dEntryMlt) +
      ", dExitLMlt=" + to_string(lEList[i].dExitMlt) +
      ", iSpdQty=" + to_string(lEList[i].iSpdQty) +
      ", bEntryValid=" + to_string(lEList[i].bEntryValid) +
      ", iHold=" + cCmm->arrayToString(lEList[i].iHold, iLegN));
  }
}

void DBGClass::LogPrintTimerList(vector<TimerDef>& lTList)
{
  LogPrint(0, "---------------Timer List-----------------");
  for (int i = 0; i < lTList.size(); i++)
  {
    LogPrint(0, "INFO: TimerTp=" + cSpdAlgo->timerTpToString(lTList[i].eTimerTp) +
      ",StartTime=" + cCmm->timeToString(lTList[i].cStartTime) +
      ",EndTime=" + cCmm->timeToString(lTList[i].cEndTime) +
      ",Msg=" + lTList[i].sMsg);
  }
}


void DBGClass::PrintLogHeader()
{
  LogPrint(0, "ZTraderCPP Version: " + sVersion);
  LogPrint(0, "Author: Qingyu Zhu");
  LogPrint(0, "Built Time: " + sBuiltTime);  
  LogPrint(0, "OS: Linux " ); 
  for (auto sS : lM) { LogPrint(0, sS);}
  LogPrint(0, "-------------------------------------------------------------------------------------------------------");
}


void DBGClass::SetModRec (void)
{
  lM.clear();
  lM.push_back("2024.10.07 Linux version first test.");
  lM.push_back("2024.10.17 BGServiceHandler: remove message report and udp client.");
}


void DBGClass::LogPrintSpreadSpec(Spread& cSpread)
{
  try
  {
    LogPrint(0, "INFO: SpreadSpec: sSpdName=" + cSpread.sSpdName +
      ", sDefaultTraderId=" + cSpread.sDefaultTraderId +
      ", sAccount=" + cSpread.sAccount +
      ", iMaxEntry=" + to_string(cSpread.iMaxEntry) +
      ", dWinSize=" + to_string(cSpread.dWinSize) +
      ", dDeviation=" + to_string(cSpread.dDeviation) +
      ", iWLegId=" + to_string(cSpread.iWLegId) +
      ", dOutRangeDelTimer=" + to_string(cSpread.dOutRangeDelTimer) +
      ", dRiskLimitMult=" + to_string(cSpread.dRiskLimitMult) +
      ", dLossLimitMult=" + to_string(cSpread.dLossLimitMult) +
      ", dRiskLimit=" + to_string(cSpread.dRiskLimit) +                        
      ", dPreExchangeCloseTimer=" + to_string(cSpread.dPreExchangeCloseTimer) +
      ", dCLWinSize=" + to_string(cSpread.dCLWinSize) +
      ", bExitBBO=" + (cSpread.bExitBBO ? "true" : "false"));
    for (int i = 0; i < cSpread.cLegs.size(); i++)
      LogPrintLegSpec(cSpread, i);
  }
  catch (const exception& e)
  { LogPrintErr("LogPrintSpreadSpec():" + string(e.what())); }
}

        // print specification of one leg spread
void DBGClass::LogPrintLegSpec(Spread& cSpread, int iLegId)
{
  LogPrint(0, "INFO: LegSpec: Leg[" + to_string(iLegId) + "]: " +
    "sProduct=" + cSpread.cLegs[iLegId].sProduct +
    ", sProductType=" + cSpread.cLegs[iLegId].sProductType +
    ", sExchange=" + cSpread.cLegs[iLegId].sExchange +
    ", sContract=" + cSpread.cLegs[iLegId].sContract +               
    ", iRatio=" + to_string(cSpread.cLegs[iLegId].iRatio) +
    ", dMlt=" +  to_string(cSpread.cLegs[iLegId].dMlt) +
    ", iPayUp=" + to_string(cSpread.cLegs[iLegId].iPayUp) +
    ", iEntryQD=" + to_string(cSpread.cLegs[iLegId].iEntryQD) +
    ", iExitQD=" + to_string(cSpread.cLegs[iLegId].iExitQD) +
    ", iEntryRange=" + to_string(cSpread.cLegs[iLegId].iEntryRange) +
    ", sAccount=" + cSpread.cLegs[iLegId].sTTAccount +
    ", dVolMult=" + to_string(cSpread.cLegs[iLegId].dVolMult) +               
    ", dCost=" + to_string(cSpread.cLegs[iLegId].dCost) +
    ", iMMThr=" + to_string(cSpread.cLegs[iLegId].iMMThr) +
    ", iOMMThr=" + to_string(cSpread.cLegs[iLegId].iOMMThr) +
    ", iUnliquidThr=" + to_string(cSpread.cLegs[iLegId].iIlliquidThr) +
    ", dDailyLimit=" + to_string(cSpread.cLegs[iLegId].dDailyLimit));
  LogPrint(0, "INFO: LegSpec: Leg[" + to_string(iLegId) + "]: " +
    ", cExchangeCloseTime1_Valid=" + to_string(cSpread.cLegs[iLegId].cExchangeCloseTime1.iValid) +
    ", cExchangeCloseTime1_Start=" + cCmm->timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime1.cStartTime) +
    ", cExchangeCloseTime1_End=" + cCmm->timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime1.cEndTime) +
    ", cExchangeCloseTime2_Valid=" + to_string(cSpread.cLegs[iLegId].cExchangeCloseTime2.iValid) +
    ", cExchangeCloseTime2_Start=" + cCmm->timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime2.cStartTime) +
    ", cExchangeCloseTime2_End=" + cCmm->timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime2.cEndTime));
}

void DBGClass::LogPrintPairList(vector<PairDef>& lPair)
{
  LogPrint(0, "INFO: -------------- PairList -------------");
  for (int i = 0; i < lPair.size(); i++)
  {
    LogPrint(0, "iPairId=" + to_string(lPair[i].iPairId) +
      ", dEntryLevel=" + to_string(lPair[i].dEntryLevel) +
      ", dExitLevel=" + to_string(lPair[i].dExitLevel));
  }
}


void DBGClass::LogPrintSetting(Setting& cSetting)
{
  try
  {
    LogPrint(0, "--------------- Setting ---------------------");
    LogPrint(0, "bAutoStartEnabled=" + cCmm->boolToString(cSetting.bAutoStartEnabled) + ", cAutoStartTime=" + cCmm->timeToString(cSetting.cAutoStartTime));
    LogPrint(0, "bAutoEndEnabled=" + cCmm->boolToString(cSetting.bAutoEndEnabled) + ", cAutoEndTime=" + cCmm->timeToString(cSetting.cAutoEndTime));
    LogPrint(0, "sAutoStartWeekdayDft=" + cSetting.sAutoStartWeekdayDft + ", sAutoStartSundayDft=" + cSetting.sAutoStartSundayDft);
    LogPrint(0, "sAutoStopWeekdayDft=" + cSetting.sAutoStopWeekdayDft + ", sAutoStopSundayDft=" + cSetting.sAutoStopSundayDft);
    LogPrint(0, "sInitMACalWeedayDft=" + cSetting.sInitMACalWeedayDft + ", sInitMACalSundayDft=" + cSetting.sInitMACalSundayDft);
    LogPrint(0, "bInitMACalEnabled=" + cCmm->boolToString(cSetting.bInitMACalEnabled));
    LogPrint(0, "cInitMAStartTime=" + cCmm->timeToString(cSetting.cInitMAStartTime));
    LogPrint(0, "cInitMAEndTime=" + cCmm->timeToString(cSetting.cInitMAEndTime));
    LogPrint(0, "iLocationX=" + to_string(cSetting.iLocationX) + ", iLocationY=" + to_string(cSetting.iLocationY));
    LogPrint(0, "ZTMIpAddr =" + cSetting.sZTMIpAddr + ", iZTMPort=" + to_string(cSetting.iZTMPort) + ", bCommEnabled=" + cCmm->boolToString(cSetting.bCommEnabled));              
    LogPrint(0, "bSettleEnabled=" + cCmm->boolToString(cSetting.bSettleEnabled) + ", cSettleTime=" + cCmm->timeToString(cSetting.cSettleTime));               
    LogPrint(0, "bSafeGuardEnabled=" + cCmm->boolToString(cSetting.bSafeGuardEnabled) +
      ", iMaxSpdPosition=" + to_string(cSetting.iMaxSpdPosition) +
      ", iMaxSpdOdrSize=" + to_string(cSetting.iMaxSpdOdrSize) +
      ", dMaxTotalLoss=" + to_string(cSetting.dMaxTotalLoss));

    for (int i = 0; i < cSetting.lMASch_StopInit.size(); i++)
      LogPrint(0, "MASchedule:StopInit----dTimeMin=" + to_string(cSetting.lMASch_StopInit[i].dTimeMin) + ", dWinSizeMlt=" + to_string(cSetting.lMASch_StopInit[i].dWinSizeMlt));

    LogPrint(0, "----------------------------------------------------");
  }
  catch (const exception& c)
  { LogPrintErr("LogPrintSetting():" + string(c.what())); }
}

void DBGClass::LogPrintDBRcd(vector<FillObj>& lFills, vector<SpdFillObj>& lSpdFills, vector<CycleInfo>& lCycleInfo, vector<Statistics>& lStatistics)
{
  // Fills
  LogPrint(0, "----------------  DBRCD BEGIN   -------------------");
  if (lFills.size() > 0)
  for(FillObj cFill : lFills)
  {
    LogPrint(0, "DBRCD:FILL,SpdName=" + cFill.sSpreadName 
      + ",Exchange=" + cFill.sExchange
      + ",FillTime=" + cCmm->timeToString(cFill.cFillTime)
      + ",Qty=" + to_string(cFill.iFilledQty)
      + ",Prc=" + to_string(cFill.dPrice)
      + ",Product=" + cFill.sProduct
      + ",Contract=" + cFill.sContract
      + ",SiteKey=" + cFill.sSiteKey
      + ",OdrNo=" + cFill.sOrderNo
      + ",Account=" + cFill.sAccount);
  }

  // SpdFills
  if (lSpdFills.size() > 0)
  for(SpdFillObj cSpdFill : lSpdFills)
  {
    LogPrint(0, "DBRCD:SPDFILL,SpdName=" + cSpdFill.sSpdName
      + ",FillTime=" + cCmm->timeToString(cSpdFill.cTime)
      + ",Qty=" + to_string(cSpdFill.dQty)
      + ",Price=" + to_string(cSpdFill.dAvSpdPrice)
      + ",Entry=" + to_string(cSpdFill.iEntry)
      + ",OdrNt=" + cSpdAlgo->odrTpToString(cSpdFill.eOdrTp)
      + ",ExpectPrc=" + to_string(cSpdFill.dExpectSpdPrc));
  }

  // CycleInfo
  if (lCycleInfo.size() > 0)
  for(CycleInfo cCycleInfo : lCycleInfo)
  {
    string sQty = cCmm->arrayToString(cCycleInfo.iQty, cCycleInfo.iLegN);
    LogPrint(0, "DBRCD:CYCLEINFO,SpdName=" + cCycleInfo.sSpdName
      + ",Exchange=" + cCycleInfo.sExchange
      + ",StartTime=" + cCmm->timeToString(cCycleInfo.cStartTime)
      + ",EndTime=" + cCmm->timeToString(cCycleInfo.cEndTime)
      + ",Account=" + cCycleInfo.sAccount
      + ",Qty=" + sQty
      + ",RealPL=" + to_string(cCycleInfo.dRealPL)
      + ",TransCost=" + to_string(cCycleInfo.dTransCost)
      + ",Slippage=" + to_string(cCycleInfo.dSlippage)
      + ",CycleNo=" + to_string(cCycleInfo.iCycleNo)
      + ",LegN=" + to_string(cCycleInfo.iLegN));
  }

  if (lStatistics.size() > 0)
  for(Statistics cSt : lStatistics)
  {
    LogPrint(0, "DBRCD:STATISTICS,SpdName=" + cSt.sSpdName
      + ",Product=" + cSt.sProduct
      + ",WLeg=" + to_string(cSt.iWLeg)
      + ",RcdDate=" +  cCmm->timeToString(cSt.cRcdDate)
      + ",iHedgeNum=" + to_string(cSt.iHedgeNum)
      + ",dAvHedgeDuration=" + to_string(cSt.dAvHedgeDuration)
      + ",DepthMsgNum=" + to_string(cSt.iDepthMsgNum)
      + ",FillNum=" + to_string(cSt.iFillNum)
      + ",OdrUpdateMsgNum=" + to_string(cSt.iOdrUpdateMsgNum)
      + ",OdrSentMsgNum=" + to_string(cSt.iOdrSentMsgNum)
      + ",OdrDelMsgNum=" + to_string(cSt.iOdrDelMsgNum)
      + ",OdrUpdateFailNum=" + to_string(cSt.iOdrUpdateFailNum));
  }
  LogPrint(0, "----------------  DBRCD END   -------------------");
}

void DBGClass::LogPrintDBError(vector<FillObj>& lFills, vector<SpdFillObj>& lSpdFills, vector<CycleInfo>& lCycleInfo, vector<Statistics>& lStatistics)
{
  try
  {
    // Fills            
    if (lFills.size() > 0)
      for(FillObj cFill : lFills)
      {
        string sCmd = "INSERT INTO ZTC_Fill (SpdName, Exchange, FillTime, Qty, Prc, Product, Contract, SiteKey, OdrNo, Account) "
          "VALUES('" + cFill.sSpreadName + "'" 
          ", '" + cFill.sExchange + "'" 
          ", '" + cCmm->timeToString(cFill.cFillTime) + "'" 
          ", " + to_string(cFill.iFilledQty) +
          ", " + to_string(cFill.dPrice) +
          ", '" + cFill.sProduct + "'" 
          ", '" + cFill.sContract + "'" 
          ", '" + cFill.sSiteKey + "'" 
          ", '" + cFill.sOrderNo + "'" 
          ", '" + cFill.sAccount + "')";
        DBERRLogPrint(sCmd);
      }

    // SpdFills
    if (lSpdFills.size() > 0)
      for(SpdFillObj cSpdFill : lSpdFills)
      {
        string sCmd = "INSERT INTO ZTC_SpdFill (SpdName, FillTime, Qty, Price, Entry, OdrNt, ExpectPrc) "
            "VALUES('" + cSpdFill.sSpdName + "'" 
            ", '" + cCmm->timeToString(cSpdFill.cTime) + "'" 
            ", " + to_string(cSpdFill.dQty) +
            ", " + to_string(cSpdFill.dAvSpdPrice) +
            ", " + to_string(cSpdFill.iEntry) +
            ", '" + cSpdAlgo->odrTpToString(cSpdFill.eOdrTp) + "'" 
            ", " + to_string(cSpdFill.dExpectSpdPrc) + ")";
        DBERRLogPrint(sCmd);
      }

      // CycleInfo
      if (lCycleInfo.size() > 0)
        for(CycleInfo cCycleInfo : lCycleInfo)
        {
          string sQty = cCmm->arrayToString(cCycleInfo.iQty, cCycleInfo.iLegN);          
          string sCmd = "DBERR: INSERT INTO ZTC_CycleInfo (SpdName, Exchange, StartTime, EndTime, Account, ManualFlattenFlag, Qty, RealPL, TransCost, Slippage, CycleNo, LegN) "
              "VALUES('" + cCycleInfo.sSpdName + "'" 
              ", '" + cCycleInfo.sExchange + "'" 
              ", '" + cCmm->timeToString(cCycleInfo.cStartTime) + "'" 
              ", '" + cCmm->timeToString(cCycleInfo.cEndTime) + "'" 
              ", '" + cCycleInfo.sAccount + "'" 
              ", '" + cCmm->boolToString(cCycleInfo.bManualFlattenFlag) + "'" 
              ", '" + sQty + "'" 
              ", " + to_string(cCycleInfo.dRealPL) +
              ", " + to_string(cCycleInfo.dTransCost) +
              ", " + to_string(cCycleInfo.dSlippage) +
              ", " + to_string(cCycleInfo.iCycleNo) +
              ", " + to_string(cCycleInfo.iLegN) + ")";
          DBERRLogPrint(sCmd);
        }

      if (lStatistics.size() > 0)
        for(Statistics cSt : lStatistics)
        {
          string sCmd = "DBERR: INSERT INTO ZTC_Statistics (SpdName, Product, RcdDate, WLeg, HedgeNum, AvHedgeDuration, DepthMsgNum, FillNum, OdrUpdateMsgNum, OdrSentMsgNum, OdrDelMsgNum, OdrUpdateFailNum) "
              "VALUES('" + cSt.sSpdName + "'" 
              ", '" + cSt.sProduct + "'" 
              ", '" + cCmm->timeToString(cSt.cRcdDate) + "'" 
              ", " + to_string(cSt.iWLeg) +
              ", " + to_string(cSt.iHedgeNum) +
              ", " + to_string(cSt.dAvHedgeDuration) +
              ", " + to_string(cSt.iDepthMsgNum) +
              ", " + to_string(cSt.iFillNum) +
              ", " + to_string(cSt.iOdrUpdateMsgNum) +
              ", " + to_string(cSt.iOdrSentMsgNum) +
              ", " + to_string(cSt.iOdrDelMsgNum) +
              ", " + to_string(cSt.iOdrUpdateFailNum) + ")";
          DBERRLogPrint(sCmd);
        }
        LogPrint(0, "----------------  DBERR END   -------------------");
    }
    catch (const exception& cE)
    { LogPrint(0, "LogPrintDBError():" + string(cE.what())); }
}




