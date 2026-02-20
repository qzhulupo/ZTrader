
#include "Debug.h"

DBGClass::DBGClass()
{
}

DBGClass::~DBGClass()
{}

void DBGClass::Init(const std::string& sSpdName, InitCfg& cCfg)
{        
  std::cout<<"DBGClass init "<<sSpdName<<std::endl;

  // set the start time
  sSpreadName = sSpdName;  
  sStartTime = cCmm.getStratSerialCode();

  // find the path, if there is no one, create one 
  //sPath = "/home/qzhu/ZTrader/LTrader/log";
  sPath = cCmm.trim(cCfg.sLogPath) + "/ZTrader/LTrader/log";
  std::cout<<sSpdName<<"-->LogPath="<<sPath<<std::endl;
  if (!std::filesystem::exists(sPath)) 
    std::filesystem::create_directories(sPath);
  
  // create time stamp 
  std::string sTimeStamp =  cCmm.creatCurrentTimeStamp();
  
  // create the log file
  if (sSpdName != INVALID_STR)
  {
    std::string sName = cCmm.replaceSubstring(sSpdName, "+", "_");
    sName = cCmm.replaceSubstring(sName,"-", "_");
    sName = cCmm.replaceSubstring(sName,"LIVE_", "");
    sName = cCmm.replaceSubstring(sName,"SIM_", "");
    sFileName = sPath + "/LT" + sTimeStamp  + "_" + sName + ".txt";
    sSpecialFileName = sPath + "/DBERR_" + sName + "_" + sTimeStamp + ".txt";
  }
  else
  {
    sFileName = sPath + "/LT" + sTimeStamp + ".txt";
    sSpecialFileName = sPath + "/DBERR_" + sTimeStamp + ".txt";
  }         

  
  fWriter.open(sFileName);  
  if (!fWriter.is_open())
  {
    std::cout << "Unable to open " << sFileName << std::endl;
    return;
  }
  std::cout<<"Log File for spread is opened with Name="<<sFileName<<std::endl;               

  // Print the modification records and the initial configuration parameters            
  LogPrint(0, "ZTrader Version: " + sVersion);
}

void DBGClass::InitZTraderDBG(InitCfg &cCfg)
{ 
  // set the path for log
  std::cout<<"InitZTraderDBG:"<<cCfg.sLogPath<<std::endl;
  sPath = cCmm.trim(cCfg.sLogPath) + "/ZTrader/ZTrader/log";
  std::cout<<"Ztrader logPath="<<sPath<<std::endl;  
  if (!std::filesystem::exists(sPath)) {
    if (std::filesystem::create_directories(sPath)) {
            std::cout << "Directory created successfully." << std::endl;
        } else {
            std::cerr << "Failed to create directory." << std::endl;
        }
  }
  else{
    std::cout << "Directory already exists." << std::endl;
  }

  // create time stamp
  auto now = std::chrono::system_clock::now();  // Convert to time_t to use with std::put_time
  auto duration = now.time_since_epoch();   // Get the duration since epoch in milliseconds
  auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(duration) % 1000;
  auto time_point = std::chrono::system_clock::to_time_t(now); // Convert to time_t to use with std::put_time
  tm time_info;
  localtime_r(&time_point, &time_info); // Convert to tm struct, localtime_r can avoid the thread safety issue of localtime

  std::ostringstream oss;
  oss << std::put_time(&time_info, "%Y.%m.%d_%H.%M.%S") << '_' << std::setfill('0') << std::setw(3) << milliseconds.count(); // Format the time including milliseconds
  
  // create logfile name
  std::string sLogFileName = sPath + "/ZTrader" + oss.str() + ".txt";
  std::cout<<"LofFileName=" << sLogFileName<<std::endl;

  try
  {   
    fWriter.open(sLogFileName);
    if (!fWriter.is_open()) {
        std::cerr << "Unable to open log file at " << sLogFileName << std::endl;
        return;
    }
    else
        std::cout<<sLogFileName<<" is created."<<std::endl;
  }
  catch(const std::exception& e) { std::cout<<"Runtime Err"<<e.what()<<std::endl; }
  catch(...) { std::cout << "Unknown error occurred" << std::endl; }

  // print the modification records and the initial configuration parameters  
  SetModRec();
  PrintLogHeader();
}

void DBGClass::LogPrint(int logLevel, const std::string& sStr)
{
  // generate time stamp with microsecond
  // Get the current time with high precision
  auto now = std::chrono::system_clock::now();
  auto duration = now.time_since_epoch();
  auto microseconds = std::chrono::duration_cast<std::chrono::microseconds>(duration) % 1000000;

  // Convert to time_t to use with std::put_time
  auto time_point = std::chrono::system_clock::to_time_t(now);

  // Convert to tm struct
  tm time_info;
  localtime_r(&time_point, &time_info);   

  // Format the time including microseconds
  std::ostringstream oss;
  oss << std::put_time(&time_info, "%Y-%m-%d %H:%M:%S")<< '.' << std::setfill('0') << std::setw(6) << microseconds.count();

  // Get the formatted string
  std::string sTimestamp = oss.str();

  {std::lock_guard<std::mutex> lock(oDBGLock);
    if (fWriter.is_open())
    {
      fWriter<<sTimestamp<<" "<<sStr<<std::endl;
      fWriter.flush();
    }
    std::cout<<sTimestamp<<" "<<sStr<<std::endl;
  }  
}

void DBGClass::DBERRLogPrint(const std::string& str)
{  
  std::lock_guard<std::mutex> lock(oDBGLock);           

 if (!fSpecialWriter.is_open())
  {
    fSpecialWriter.open(sSpecialFileName, std::ios::app);
    if (!fSpecialWriter.is_open())
    {
        std::cout << "DBERR: cannot open " << sSpecialFileName << std::endl;
        std::cout << dateTime << " " << str << std::endl;
        return;
    }
  }          

      // add timer 
  dateTime = cCmm.timeToString(time(0));
  sOutTxt = dateTime + " " + str;               

// write into the file
  fSpecialWriter << sOutTxt << '\n';
  if (!fSpecialWriter) {
    std::cout << "DBERR write failed: " << sSpecialFileName << std::endl;
  }
  fSpecialWriter.flush(); 
  
  
}

void DBGClass::LogPrintErr(const std::string& sErr)
{
  LogPrint(0, "Error:" + sErr);
}



// print entry infor list
void DBGClass::LogPrintEntryInfoList(std::vector<EntryInfo>& lEList, int iLegN)
{
  LogPrint(0, "INFO: -------------- EntryInfoList -------------");
  for (int i = 0; i < lEList.size(); i++)
  {
    LogPrint(0, "EId=" + std::to_string(i) + 
      ", iEntry=" + std::to_string(lEList[i].iEntry) +
      ", dEntryMlt=" + std::to_string(lEList[i].dEntryMlt) +
      ", dExitMlt=" + std::to_string(lEList[i].dExitMlt) +
      ", iSpdQty=" + std::to_string(lEList[i].iSpdQty) +
      ", bEntryValid=" + std::to_string(lEList[i].bEntryValid) +
      ", iHold=" + cCmm.arrayToString(lEList[i].iHold, iLegN));
  }
}

void DBGClass::LogPrintTimerList(std::vector<TimerDef>& lTList)
{
  LogPrint(0, "---------------Timer List-----------------");
  for (int i = 0; i < lTList.size(); i++)
  {
    LogPrint(0, "INFO: TimerTp=" + cSpdAlgo.timerTpToString(lTList[i].eTimerTp) +
      ",StartTime=" + cCmm.timeToString(lTList[i].cStartTime) +
      ",EndTime=" + cCmm.timeToString(lTList[i].cEndTime) +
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
      ", iMaxEntry=" + std::to_string(cSpread.iMaxEntry) +
      ", dWinSize=" + std::to_string(cSpread.dWinSize) +
      ", dDeviation=" + std::to_string(cSpread.dDeviation) +
      ", iWLegId=" + std::to_string(cSpread.iWLegId) +
      ", dOutRangeDelTimer=" + std::to_string(cSpread.dOutRangeDelTimer) +
      ", dRiskLimitMult=" + std::to_string(cSpread.dRiskLimitMult) +
      ", dLossLimitMult=" + std::to_string(cSpread.dLossLimitMult) +
      ", dRiskLimit=" + std::to_string(cSpread.dRiskLimit) +                        
      ", dPreExchangeCloseTimer=" + std::to_string(cSpread.dPreExchangeCloseTimer) +
      ", dCLWinSize=" + std::to_string(cSpread.dCLWinSize) +
      ", bExitBBO=" + (cSpread.bExitBBO ? "true" : "false"));
    for (int i = 0; i < cSpread.cLegs.size(); i++)
      LogPrintLegSpec(cSpread, i);
  }
  catch (const std::exception& e)
  { LogPrintErr("LogPrintSpreadSpec():" + std::string(e.what())); }
}

        // print specification of one leg spread
void DBGClass::LogPrintLegSpec(Spread& cSpread, int iLegId)
{
  LogPrint(0, "INFO: LegSpec: Leg[" + std::to_string(iLegId) + "]: " +
    "sProduct=" + cSpread.cLegs[iLegId].sProduct +
    ", sProductType=" + cSpread.cLegs[iLegId].sProductType +
    ", sExchange=" + cSpread.cLegs[iLegId].sExchange +
    ", sContract=" + cSpread.cLegs[iLegId].sContract +               
    ", iRatio=" + std::to_string(cSpread.cLegs[iLegId].iRatio) +
    ", dMlt=" +  std::to_string(cSpread.cLegs[iLegId].dMlt) +
    ", iPayUp=" + std::to_string(cSpread.cLegs[iLegId].iPayUp) +
    ", iEntryQD=" + std::to_string(cSpread.cLegs[iLegId].iEntryQD) +
    ", iExitQD=" + std::to_string(cSpread.cLegs[iLegId].iExitQD) +
    ", iEntryRange=" + std::to_string(cSpread.cLegs[iLegId].iEntryRange) +
    ", sAccount=" + cSpread.cLegs[iLegId].sTTAccount +
    ", dVolMult=" + std::to_string(cSpread.cLegs[iLegId].dVolMult) +               
    ", dCost=" + std::to_string(cSpread.cLegs[iLegId].dCost) +
    ", iMMThr=" + std::to_string(cSpread.cLegs[iLegId].iMMThr) +
    ", iOMMThr=" + std::to_string(cSpread.cLegs[iLegId].iOMMThr) +
    ", iUnliquidThr=" + std::to_string(cSpread.cLegs[iLegId].iIlliquidThr) +
    ", dDailyLimit=" + std::to_string(cSpread.cLegs[iLegId].dDailyLimit));
  LogPrint(0, "INFO: LegSpec: Leg[" + std::to_string(iLegId) + "]: " +
    ", cExchangeCloseTime1_Valid=" + std::to_string(cSpread.cLegs[iLegId].cExchangeCloseTime1.iValid) +
    ", cExchangeCloseTime1_Start=" + cCmm.timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime1.cStartTime) +
    ", cExchangeCloseTime1_End=" + cCmm.timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime1.cEndTime) +
    ", cExchangeCloseTime2_Valid=" + std::to_string(cSpread.cLegs[iLegId].cExchangeCloseTime2.iValid) +
    ", cExchangeCloseTime2_Start=" + cCmm.timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime2.cStartTime) +
    ", cExchangeCloseTime2_End=" + cCmm.timeToString(cSpread.cLegs[iLegId].cExchangeCloseTime2.cEndTime));
}

void DBGClass::LogPrintPairList(std::vector<PairDef>& lPair)
{
  LogPrint(0, "INFO: -------------- PairList -------------");
  for (int i = 0; i < lPair.size(); i++)
  {
    LogPrint(0, "iPairId=" + std::to_string(lPair[i].iPairId) +
      ", dEntryLevel=" + std::to_string(lPair[i].dEntryLevel) +
      ", dExitLevel=" + std::to_string(lPair[i].dExitLevel));
  }
}


void DBGClass::LogPrintSetting(Setting& cSetting)
{
  try
  {
    LogPrint(0, "--------------- Setting ---------------------");
    LogPrint(0, "bAutoStartEnabled=" + cCmm.boolToString(cSetting.bAutoStartEnabled) + ", cAutoStartTime=" + cCmm.timeToString(cSetting.cAutoStartTime));
    LogPrint(0, "bAutoEndEnabled=" + cCmm.boolToString(cSetting.bAutoEndEnabled) + ", cAutoEndTime=" + cCmm.timeToString(cSetting.cAutoEndTime));
    LogPrint(0, "sAutoStartWeekdayDft=" + cSetting.sAutoStartWeekdayDft + ", sAutoStartSundayDft=" + cSetting.sAutoStartSundayDft);
    LogPrint(0, "sAutoStopWeekdayDft=" + cSetting.sAutoStopWeekdayDft + ", sAutoStopSundayDft=" + cSetting.sAutoStopSundayDft);
    LogPrint(0, "sInitMACalWeedayDft=" + cSetting.sInitMACalWeedayDft + ", sInitMACalSundayDft=" + cSetting.sInitMACalSundayDft);
    LogPrint(0, "bInitMACalEnabled=" + cCmm.boolToString(cSetting.bInitMACalEnabled));
    LogPrint(0, "cInitMAStartTime=" + cCmm.timeToString(cSetting.cInitMAStartTime));
    LogPrint(0, "cInitMAEndTime=" + cCmm.timeToString(cSetting.cInitMAEndTime));
    LogPrint(0, "iLocationX=" + std::to_string(cSetting.iLocationX) + ", iLocationY=" + std::to_string(cSetting.iLocationY));
    LogPrint(0, "ZTMIpAddr =" + cSetting.sZTMIpAddr + ", iZTMPort=" + std::to_string(cSetting.iZTMPort) + ", bCommEnabled=" + cCmm.boolToString(cSetting.bCommEnabled));              
    LogPrint(0, "bSettleEnabled=" + cCmm.boolToString(cSetting.bSettleEnabled) + ", cSettleTime=" + cCmm.timeToString(cSetting.cSettleTime));               
    LogPrint(0, "bSafeGuardEnabled=" + cCmm.boolToString(cSetting.bSafeGuardEnabled) +
      ", iMaxSpdPosition=" + std::to_string(cSetting.iMaxSpdPosition) +
      ", iMaxSpdOdrSize=" + std::to_string(cSetting.iMaxSpdOdrSize) +
      ", dMaxTotalLoss=" + std::to_string(cSetting.dMaxTotalLoss));

    for (int i = 0; i < cSetting.lMASch_StopInit.size(); i++)
      LogPrint(0, "MASchedule:StopInit----dTimeMin=" + std::to_string(cSetting.lMASch_StopInit[i].dTimeMin) + ", dWinSizeMlt=" + std::to_string(cSetting.lMASch_StopInit[i].dWinSizeMlt));

    LogPrint(0, "----------------------------------------------------");
  }
  catch (const std::exception& c)
  { LogPrintErr("LogPrintSetting():" + std::string(c.what())); }
}

void DBGClass::LogPrintDBRcd(std::vector<FillObj>& lFills, std::vector<SpdFillObj>& lSpdFills, std::vector<CycleInfo>& lCycleInfo, std::vector<Statistics>& lStatistics)
{
  // Fills
  LogPrint(0, "----------------  DBRCD BEGIN   -------------------");
  if (lFills.size() > 0)
  for(FillObj cFill : lFills)
  {
    LogPrint(0, "DBRCD:FILL,SpdName=" + cFill.sSpreadName 
      + ",Exchange=" + cFill.sExchange
      + ",FillTime=" + cCmm.timeToString(cFill.cFillTime)
      + ",Qty=" + std::to_string(cFill.iFilledQty)
      + ",Prc=" + std::to_string(cFill.dPrice)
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
      + ",FillTime=" + cCmm.timeToString(cSpdFill.cTime)
      + ",Qty=" + std::to_string(cSpdFill.dQty)
      + ",Price=" + std::to_string(cSpdFill.dAvSpdPrice)
      + ",Entry=" + std::to_string(cSpdFill.iEntry)
      + ",OdrNt=" + cSpdAlgo.odrTpToString(cSpdFill.eOdrTp)
      + ",ExpectPrc=" + std::to_string(cSpdFill.dExpectSpdPrc));
  }

  // CycleInfo
  if (lCycleInfo.size() > 0)
  for(CycleInfo cCycleInfo : lCycleInfo)
  {
    std::string sQty = cCmm.arrayToString(cCycleInfo.iQty, cCycleInfo.iLegN);
    LogPrint(0, "DBRCD:CYCLEINFO,SpdName=" + cCycleInfo.sSpdName
      + ",Exchange=" + cCycleInfo.sExchange
      + ",StartTime=" + cCmm.timeToString(cCycleInfo.cStartTime)
      + ",EndTime=" + cCmm.timeToString(cCycleInfo.cEndTime)
      + ",Account=" + cCycleInfo.sAccount
      + ",Qty=" + sQty
      + ",RealPL=" + std::to_string(cCycleInfo.dRealPL)
      + ",TransCost=" + std::to_string(cCycleInfo.dTransCost)
      + ",Slippage=" + std::to_string(cCycleInfo.dSlippage)
      + ",CycleNo=" + std::to_string(cCycleInfo.iCycleNo)
      + ",LegN=" + std::to_string(cCycleInfo.iLegN));
  }

  if (lStatistics.size() > 0)
  for(Statistics cSt : lStatistics)
  {
    LogPrint(0, "DBRCD:STATISTICS,SpdName=" + cSt.sSpdName
      + ",Product=" + cSt.sProduct
      + ",WLeg=" + std::to_string(cSt.iWLeg)
      + ",RcdDate=" +  cCmm.timeToString(cSt.cRcdDate)
      + ",iHedgeNum=" + std::to_string(cSt.iHedgeNum)
      + ",dAvHedgeDuration=" + std::to_string(cSt.dAvHedgeDuration)
      + ",DepthMsgNum=" + std::to_string(cSt.iDepthMsgNum)
      + ",FillNum=" + std::to_string(cSt.iFillNum)
      + ",OdrUpdateMsgNum=" + std::to_string(cSt.iOdrUpdateMsgNum)
      + ",OdrSentMsgNum=" + std::to_string(cSt.iOdrSentMsgNum)
      + ",OdrDelMsgNum=" + std::to_string(cSt.iOdrDelMsgNum)
      + ",OdrUpdateFailNum=" + std::to_string(cSt.iOdrUpdateFailNum));
  }
  LogPrint(0, "----------------  DBRCD END   -------------------");
}

void DBGClass::LogPrintDBError(std::vector<FillObj>& lFills, std::vector<SpdFillObj>& lSpdFills, std::vector<CycleInfo>& lCycleInfo, std::vector<Statistics>& lStatistics)
{
  try
  {
    // Fills            
    if (lFills.size() > 0)
      for(FillObj cFill : lFills)
      {
        std::string sCmd = "INSERT INTO ZTC_Fill (SpdName, Exchange, FillTime, Qty, Prc, Product, Contract, SiteKey, OdrNo, Account) "
          "VALUES('" + cFill.sSpreadName + "'" 
          ", '" + cFill.sExchange + "'" 
          ", '" + cCmm.timeToString(cFill.cFillTime) + "'" 
          ", " + std::to_string(cFill.iFilledQty) +
          ", " + std::to_string(cFill.dPrice) +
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
        std::string sCmd = "INSERT INTO ZTC_SpdFill (SpdName, FillTime, Qty, Price, Entry, OdrNt, ExpectPrc) "
            "VALUES('" + cSpdFill.sSpdName + "'" 
            ", '" + cCmm.timeToString(cSpdFill.cTime) + "'" 
            ", " + std::to_string(cSpdFill.dQty) +
            ", " + std::to_string(cSpdFill.dAvSpdPrice) +
            ", " + std::to_string(cSpdFill.iEntry) +
            ", '" + cSpdAlgo.odrTpToString(cSpdFill.eOdrTp) + "'" 
            ", " + std::to_string(cSpdFill.dExpectSpdPrc) + ")";
        DBERRLogPrint(sCmd);
      }

      // CycleInfo
      if (lCycleInfo.size() > 0)
        for(CycleInfo cCycleInfo : lCycleInfo)
        {
          std::string sQty = cCmm.arrayToString(cCycleInfo.iQty, cCycleInfo.iLegN);          
          std::string sCmd = "DBERR: INSERT INTO ZTC_CycleInfo (SpdName, Exchange, StartTime, EndTime, Account, ManualFlattenFlag, Qty, RealPL, TransCost, Slippage, CycleNo, LegN) "
              "VALUES('" + cCycleInfo.sSpdName + "'" 
              ", '" + cCycleInfo.sExchange + "'" 
              ", '" + cCmm.timeToString(cCycleInfo.cStartTime) + "'" 
              ", '" + cCmm.timeToString(cCycleInfo.cEndTime) + "'" 
              ", '" + cCycleInfo.sAccount + "'" 
              ", '" + cCmm.boolToString(cCycleInfo.bManualFlattenFlag) + "'" 
              ", '" + sQty + "'" 
              ", " + std::to_string(cCycleInfo.dRealPL) +
              ", " + std::to_string(cCycleInfo.dTransCost) +
              ", " + std::to_string(cCycleInfo.dSlippage) +
              ", " + std::to_string(cCycleInfo.iCycleNo) +
              ", " + std::to_string(cCycleInfo.iLegN) + ")";
          DBERRLogPrint(sCmd);
        }

      if (lStatistics.size() > 0)
        for(Statistics cSt : lStatistics)
        {
          std::string sCmd = "DBERR: INSERT INTO ZTC_Statistics (SpdName, Product, RcdDate, WLeg, HedgeNum, AvHedgeDuration, DepthMsgNum, FillNum, OdrUpdateMsgNum, OdrSentMsgNum, OdrDelMsgNum, OdrUpdateFailNum) "
              "VALUES('" + cSt.sSpdName + "'" 
              ", '" + cSt.sProduct + "'" 
              ", '" + cCmm.timeToString(cSt.cRcdDate) + "'" 
              ", " + std::to_string(cSt.iWLeg) +
              ", " + std::to_string(cSt.iHedgeNum) +
              ", " + std::to_string(cSt.dAvHedgeDuration) +
              ", " + std::to_string(cSt.iDepthMsgNum) +
              ", " + std::to_string(cSt.iFillNum) +
              ", " + std::to_string(cSt.iOdrUpdateMsgNum) +
              ", " + std::to_string(cSt.iOdrSentMsgNum) +
              ", " + std::to_string(cSt.iOdrDelMsgNum) +
              ", " + std::to_string(cSt.iOdrUpdateFailNum) + ")";
          DBERRLogPrint(sCmd);
        }
        LogPrint(0, "----------------  DBERR END   -------------------");
    }
    catch (const std::exception& cE)
    { LogPrint(0, "LogPrintDBError():" + std::string(cE.what())); }
}




