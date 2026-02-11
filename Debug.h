#ifndef _DEBUGLOG_H__
#define _DEBUGLOG_H__       


#include "Structure.h"
#include "SpreadAlgo.h"
#include "Cmm.h"



class DBGClass
{
  private:
  string sVersion = "1.0.0.0";
  string sBuiltTime = "2023.10.18 16:00:00";
  string sStartTime;
  string sSpreadName;

  // mask, writer and lock
  unsigned int logMask = 0xffff;   
  ofstream fWriter; 
  ofstream fSpecialWriter;   
  mutex oDBGLock;

  // parameters'
  string dateTime = "";
  string sOutTxt = "";
  string sPath = "";
  string sFileName = "";
  string sSpecialFileName = "";

  // modification records 
  vector<string> lM; 

  CMM cCmm[1];
  SpreadAlgo cSpdAlgo[1];

  public:
  DBGClass();
  ~DBGClass();
  void Init(const string& sSpdName, InitCfg&);
  void InitZTraderDBG(InitCfg&);
  void LogPrint(int, const string&);  
  void DBERRLogPrint(const string&);
  void LogPrintErr(const string&);
  void LogPrintEntryInfoList(vector<EntryInfo>&, int);
  void LogPrintTimerList(vector<TimerDef>&);
  void LogPrintSpreadSpec(Spread&);
  void LogPrintLegSpec(Spread&, int);
  void LogPrintPairList(vector<PairDef>&);
  void LogPrintSetting(Setting& cSetting);
  void LogPrintDBRcd(vector<FillObj>&, vector<SpdFillObj>&, vector<CycleInfo>&, vector<Statistics>&);
  void LogPrintDBError(vector<FillObj>&, vector<SpdFillObj>&, vector<CycleInfo>&, vector<Statistics>&);
  void PrintLogHeader();
  void SetModRec(void);
  inline void LogPrintQtyPrice(int iLevel, Spread& cSpread)
  {          
      for (int i = 0; i < cSpread.cLegs.size(); i++)
      {                             
          LogPrint(iLevel, "Leg" + to_string(i) + "," + cSpread.cLegs[i].sContract  + 
              ", Bid=" + to_string(cSpread.cLegs[i].dBidP) + "(" + to_string(cSpread.cLegs[i].iBidQ) + ")" +
              ", Ask=" + to_string(cSpread.cLegs[i].dAskP) + "(" + to_string(cSpread.cLegs[i].iAskQ) + ")");
      }
  }
  inline string GetStartTimeStr()
  {
    return sStartTime;
  }
  inline string GetVersion()
  { 
    {lock_guard<mutex> lock(oDBGLock);   
    return sVersion;
    }  
  }


};

/* DEBUGLOG_H */
#endif





