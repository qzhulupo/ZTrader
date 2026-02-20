#ifndef _SPREADALGO_H__
#define _SPREADALGO_H__  

#include "Structure.h"
extern std::map<MessageTp, std::string> MapMessageTpToString;
extern std::map<std::string, MessageTp> MapStringToMessageTp;
extern std::map<std::string, OdrHdlStat> MapOdrHdlStat;
extern std::map<std::string, std::string> MapMonth3T1;

class SpreadAlgo
{  
    CMM cCmm[1];   

    public:
        bool ReadCfgFile(InitCfg&);
        void SetTradingTimerAsDefault(Setting& cSetInfo, const std::string& sSpdName);
        void SetInitMACalTimerAsDefault(Setting& cSetInfo);

        inline static double GetEstimatedSafeGuardLimit(Spread& cSpd, int iMaxPosition)
        {
            double dSpdPV = abs(cSpd.cLegs[0].dPointValue * cSpd.cLegs[0].iRatio / cSpd.cLegs[0].dMlt);
            double dMaxInCycleLoss = 2 * iMaxPosition * cSpd.dLossLimitMult * cSpd.dDeviation * dSpdPV;
            return cSpd.dRiskLimit + dMaxInCycleLoss;
        }

        inline MessageTp stringToMessageTp(const std::string& str)
        {
            auto it = MapStringToMessageTp.find(str);
            if (it != MapStringToMessageTp.end()) 
                return it->second;
            else 
                return MessageTp::Invalid;  
        }
        inline std::string messageTpToString(MessageTp mTp)
        {
            auto it = MapMessageTpToString.find(mTp);
            if (it != MapMessageTpToString.end()) 
                return it->second;
            else 
                return INVALID_STR;  
        }    
        inline OdrHdlStat stringToOdrHdlStat(const std::string& str)
        {
            auto it = MapOdrHdlStat.find(str);
            if (it != MapOdrHdlStat.end()) 
                return it->second;  // the second member of the map
            else 
                return OdrHdlStat::Invalid;  
        }        
        inline std::string odrHdlStatToString(OdrHdlStat eState)
        {
            for (const auto& pair : MapOdrHdlStat) {
                if (pair.second == eState) {
                    return pair.first;
                }
            }
            return INVALID_STR;
        }
        inline TimerTp stringToTimerTp(std::string sTp)
        {            
            if("OneSecondTimer" == sTp)
                return TimerTp::OneSecondTimer;   
            else 
                return TimerTp::Invalid;            
        }
        inline std::string timerTpToString(TimerTp cTp)
        {
            if(TimerTp::OneSecondTimer == cTp)
                return "OneSecondTimer";   
            else 
                return INVALID_STR;  
        }
        inline std::string odrTpToString(OdrTp eTp)
        {
           // enum class OdrTp { InitOdr, ExitOdr, Invalid };   // order type
            if(eTp == OdrTp::InitOdr)
                return "InitOdr";
            else if(eTp == OdrTp::ExitOdr) 
                return "ExitOdr";
            else
                return "Invalid";
        }
        inline void ConvertToExchangeCloseTime(const std::string& sTime, ExchangeCloseTime& cExchangeCloseTime)
        {
            std::vector<std::string> sTmp = cCmm->splitString(sTime, "-");
            cExchangeCloseTime.cStartTime = cCmm->stringToTimeT(sTmp[0] + ":00");
            cExchangeCloseTime.cEndTime = cCmm->stringToTimeT(sTmp[1] + ":00");

            if (cExchangeCloseTime.cStartTime == cExchangeCloseTime.cEndTime)
                cExchangeCloseTime.iValid = 0;
            else
                cExchangeCloseTime.iValid = 1;
        }
        inline ExchangeType ConvertToExchangeType(const std::string& sType)
        {
            if("SIM" == sType)
                return ExchangeType::SIM;
            else if("LIVE" == sType) 
                return ExchangeType::LIVE;
            else if("UAT" == sType) 
                return ExchangeType::UAT;
            else 
                return ExchangeType::INVALID;            
           
        }
        inline int GetIndexOfProduct(std::vector<Product>& lPd, const std::string& sContract)
        {
            for (int i = 0; i < lPd.size(); i++)
            {
                if ( sContract == lPd[i].sContract)
                    return i;
            }
            return -1;
        }
        inline std::string ConvertToAPIName(const std::string& sContract, const std::string& sExchange)
        {
            if (sExchange=="CME")
            {
                std::vector<std::string> sTmp =  cCmm->splitString(sContract, " ");
                std::string sMonth = sTmp[1].substr(0, 3);
                std::string sYear = sTmp[1].substr(4, 1);

                auto it = MapMonth3T1.find(sMonth);
                if (it != MapMonth3T1.end()) 
                    return sTmp[0] + it->second + sYear; 
                else
                    return INVALID_STR;
            }   
            else
                return INVALID_STR;
        }
        inline double CalculateRealRatio(Spread cSpd)
        {
            if (cSpd.cLegs.size() != 2) return 0;
            if (cSpd.cLegs[1].iRatio == 0) return 0;

            return (double)cSpd.cLegs[0].iRatio / cSpd.cLegs[1].iRatio;
        }
        inline std::string ConvertSaveTpToString(SaveTp eSaveTp)
        {
            if(eSaveTp == SaveTp::Auto)
                return "Auto";
            else
                return "Normal";
        }
        inline std::string maTypeToString(MaType eMaType)
        {  //{ NormalMA, AutoExitMA, CutMA }
            if(eMaType == MaType::NormalMA)
                return "NormalMA";
            else if(eMaType == MaType::AutoExitMA)
                return "AutoExitMA";
            else if(eMaType == MaType::CutMA)
                return "CutMA";
            else
                return INVALID_STR;

        }
        inline MaType stringToMaType(const std::string& sType)
        {
            if(sType == "NormalMA")
                return MaType::NormalMA;
            else if(sType == "AutoExitMA")
                return MaType::AutoExitMA;
            else if(sType == "CutMA")
                return MaType::CutMA;
            else 
                return MaType::NormalMA;
        }
        inline std::string apienvTOString(APIENV eAp)
        {
            if(eAp == APIENV::Sim)
                return "Sim";
            else if(eAp == APIENV::Live )
                return "Live";
            else
                return "Unknown";
        }
        inline std::string odrStateToString(OdrStat eState) 
        {
            if(eState == OdrStat::NFill)
                return "NFill";
            else if(eState == OdrStat::DelayDel)
                return "DelayDel";
            else if(eState == OdrStat::DelCof)
                return "DelCof";
            else
                return INVALID_STR;
        }        
        inline std::string rtStatusToString(RTStatus eStatus)
        {
            if(eStatus == RTStatus::Placed)
                return "Placed";
            else if(eStatus == RTStatus::Canceled)
                return "Canceled";
            else if(eStatus == RTStatus::Rejected)
                return "Rejected";
            else if(eStatus == RTStatus::Working)
                return "Working";
            else
                return "Unknown";
        }        
        inline std::string exchangeTpToString(ExchangeType eTp)        
        {
            if(eTp == ExchangeType::LIVE)
                return "LIVE";
            else if(eTp == ExchangeType::SIM)
                return "SIM";
            else if(eTp == ExchangeType::UAT)
                return "UAT";
            else
                return "INVALID";
            
        }
        inline std::string warnEventToString(WarnEvent eW)        
        {           
            if(eW == WarnEvent::SystemFail)
                return "SystemFail";
            else if(eW == WarnEvent::Hung)
                return "Hung";
            else if(eW == WarnEvent::CutLossFail)
                return "CutLossFail";
            else if(eW == WarnEvent::LargeOpenLoss)
                return "LargeOpenLoss";
            else if(eW == WarnEvent::DailyLimitReached)
                return "DailyLimitReached";
            else 
                return "Invalid";

        }
        inline std::string exitTpToString(ExitType eT)
        {
            if(eT == ExitType::NormalExit)
                return "NormalExit";
            else if(eT == ExitType::SlowCutLoss)
                return "SlowCutLoss";
            else if(eT == ExitType::BBOExit)
                return "BBOExit";
            else
                return INVALID_STR;
        }
        inline double GetCurTime()
        {
            auto now = std::chrono::system_clock::now();

            // Convert it to microseconds since epoch
            auto duration = std::chrono::duration_cast<std::chrono::microseconds>(now.time_since_epoch());

            // Return the count of seconds
            return duration.count()/1e5;

        }
        inline APIMsgTp stringToAPIMsgTp(const std::string& sStr)
        {
            //enum class APIMsgTp{PrcUpdate, OnOrderDeleted, OnOrderAdded, OnOrderActionRejected, OnOrderFilled, OnExchangeStateUpdate, Invalid };
            if("PrcUpdate" == sStr)
                return APIMsgTp::PrcUpdate;
            else if("OnOrderDeleted" == sStr)
                return APIMsgTp::OnOrderDeleted;
            else if("OnOrderAdded" == sStr)
                return APIMsgTp::OnOrderAdded;
            else if("OnOrderActionRejected" == sStr)
                return APIMsgTp::OnOrderActionRejected;
            else if("OnOrderFilled" == sStr)
                return APIMsgTp::OnOrderFilled;
            else if("OnExchangeStateUpdate" == sStr) 
                return APIMsgTp::OnExchangeStateUpdate;
            else    
                return APIMsgTp::Invalid;

        }
          
          
};


#endif