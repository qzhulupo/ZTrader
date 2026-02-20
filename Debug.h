#ifndef _DEBUGLOG_H__
#define _DEBUGLOG_H__       


#include "Structure.h"
#include "SpreadAlgo.h"
#include "Cmm.h"



class DBGClass
{
  private:
  std::string sVersion = "1.0.0.0";
  std::string sBuiltTime = "2023.10.18 16:00:00";
  std::string sStartTime;
  std::string sSpreadName;

  // mask, writer and lock
  unsigned int logMask = 0xffff;   
  std::ofstream fWriter; 
  std::ofstream fSpecialWriter;   
  std::mutex oDBGLock;

  // parameters'
  std::string dateTime = "";
  std::string sOutTxt = "";
  std::string sPath = "";
  std::string sFileName = "";
  std::string sSpecialFileName = "";

  // modification records 
  std::vector<std::string> lM; 

  CMM cCmm;
  SpreadAlgo cSpdAlgo;

  public:
  DBGClass();
  ~DBGClass();
  void Init(const std::string& sSpdName, InitCfg&);
  void InitZTraderDBG(InitCfg&);
  void LogPrint(int, const std::string&);  
  void DBERRLogPrint(const std::string&);
  void LogPrintErr(const std::string&);
  void LogPrintEntryInfoList(std::vector<EntryInfo>&, int);
  void LogPrintTimerList(std::vector<TimerDef>&);
  void LogPrintSpreadSpec(Spread&);
  void LogPrintLegSpec(Spread&, int);
  void LogPrintPairList(std::vector<PairDef>&);
  void LogPrintSetting(Setting& cSetting);
  void LogPrintDBRcd(std::vector<FillObj>&, std::vector<SpdFillObj>&, std::vector<CycleInfo>&, std::vector<Statistics>&);
  void LogPrintDBError(std::vector<FillObj>&, std::vector<SpdFillObj>&, std::vector<CycleInfo>&, std::vector<Statistics>&);
  void PrintLogHeader();
  void SetModRec(void);
  inline void LogPrintQtyPrice(int iLevel, Spread& cSpread)
  {          
      for (int i = 0; i < cSpread.cLegs.size(); i++)
      {                             
          LogPrint(iLevel, "Leg" + std::to_string(i) + "," + cSpread.cLegs[i].sContract  + 
              ", Bid=" + std::to_string(cSpread.cLegs[i].dBidP) + "(" + std::to_string(cSpread.cLegs[i].iBidQ) + ")" +
              ", Ask=" + std::to_string(cSpread.cLegs[i].dAskP) + "(" + std::to_string(cSpread.cLegs[i].iAskQ) + ")");
      }
  }
  inline std::string GetStartTimeStr()
  {
    return sStartTime;
  }
  inline std::string GetVersion()
  { 
    {std::lock_guard<std::mutex> lock(oDBGLock);   
    return sVersion;
    }  
  }


};

/* DEBUGLOG_H */
#endif





