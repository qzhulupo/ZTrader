#ifndef _STRUCTURE_H__
#define _STRUCTURE_H__     

#include "Cmm.h"


// enum class can avoid conflict (enum can't, different enum can't have same member)
enum class OdrHdlStat { Init, Loaded, WorkInit, StopInit, StopAll, Invalid};  // Init(control), Loaded(Lightblue), WorkInit(green), StopInit(yellowgreen), StopAll(red)
enum class OdrStat { NFill, DelayDel, DelCof }; // order status: NFill(No fill), PFill(partial fill), FFill(Fully filled), DelayDel(delayed Delete) 
enum class OdrTp { InitOdr, ExitOdr, Invalid };   // order type
enum class OdrSet { HedgeOdr, WorkOdr, AllOdr};
enum class ExitType { NormalExit, SlowCutLoss, BBOExit }; // exit type
enum class MaType { NormalMA, AutoExitMA, CutMA, Invalid }; // MA type
enum class WarnEvent { SystemFail, Hung, CutLossFail, LargeOpenLoss, DailyLimitReached, Invalid };  // sound event
enum class MessageTp { AutoStart, AutoStop, Config, ConfigAck,  CycleInfo, Close, DelAll,Exit, EventReport, Fill, LoadSpd, LoadPosition, LoadAutoSavePosition, ManualSlowCL,     
        ManualBBOExit, Pause, Registration, Resume, SavePosition, SetEntryShift, SetMA, SetMAAsIs, SetDftTradingTime, SetDftTradingTimeAck,
        SetTraderId, SpdFill, StartTrade, StopInit,  TimeOut, Focus, PCEvent, EntryNumUpdateEvent,Invalid };
enum class PrcTp { Bid, Ask };
enum class TimerTp { OneSecondTimer, Invalid };
enum class SIMLIVE { Live, Sim, LiveAndSim };
enum class STRATEGY { Day, Night, Week, All };
enum class RetrieveSpdParaReason { LiveUpdate, Setting };
enum class RoundPriceType { Up, Down, Nearest };
enum class OdrStatusTp { DelConfirm, ActionRej };
enum class SaveTp { Auto, Normal  };
enum class RoundPrcTp { Up, Down, Nearest };
enum class RTStatus { Unknown, Placed, Canceled, Rejected, Working };
enum class APIENV { Sim, Live, Unknown};
enum class PricingTp { UpdatePrc, PlaceOdr};
enum class ExchangeType { LIVE, SIM, UAT, INVALID };
enum class APIMsgTp{PrcUpdate, OnOrderDeleted, OnOrderAdded, OnOrderActionRejected, OnOrderFilled, OnExchangeStateUpdate, Invalid };

#define MAX_SPREAD_LEG 4                 // maximum number of legs for each spread                             
#define MAX_AUTO_TRADER_NUM 100         // maximum auto trader running on the same machine       
#define MAX_PAIR_NUM 100
#define MAX_TAKE_ORDER_TICKS 15
#define INVALID_STR "Invalid"      
#define INVALID_DECIMAL 9999999.99
#define INVALID_INT 999999999
#define HUNG_LEG_TIMER 60                 // seconds    
#define DEL_CONFIRM_TIMER 60      
#define RESCHEDUL_AFTERFILL_TIMER 5
#define CLIENT_START_PORT 49000
#define ROUND_CORRECT 0.00001
#define PRC_UPDATE_FAIL_MAX_COUNT 10       
#define ODR_DEL_MAX_COUNT 2
#define ZTM_PORT_DEFAULT 50605
#define HOST_NAME_MAX 256

class InitCfg
{
    public:
        bool bTrustConnection;
        std::string sServer;
        int iPort;
        std::string sUserId;
        std::string sPassword;
        std::string sLogPath = "C:";  // C: or D:
        std::string sHostIP = INVALID_STR;
};
 
class ExchangeCloseTime // the exchange close time
{
    public:
    int iValid;
    time_t cStartTime;
    time_t cEndTime;
};

class InitMACalculator
{
    private:
        double dPrcSum;
        int iPrcCounter;
    public:
        inline InitMACalculator() {dPrcSum = 0; iPrcCounter = 0;  }
        inline void Reset() { dPrcSum = 0; iPrcCounter = 0;}   //inline keyword helps to avoid multiple definition
        inline void AddOnePrc(double dSpdPrc)
        {
            if (dSpdPrc == INVALID_DECIMAL) return;
            dPrcSum += dSpdPrc;
            iPrcCounter++;
        }
        inline double GetMA()
        {
            if (iPrcCounter == 0) 
                return INVALID_DECIMAL;
            else            
                return dPrcSum / iPrcCounter;            
        }
        inline double GetPrcSum() {return dPrcSum; }
        inline int GetPrcCounter(){return iPrcCounter; }
};  

class SpreadLeg
{
    public:
        // paramters of the spreadLeg provided by user and exchange
        std::string sProduct;
        std::string sProductType;
        std::string sExchange;
        std::string sContract;        

        int iRatio;
        double dMlt;        
        int iPayUp;
        int iEntryQD;
        int iExitQD;
        int iEntryRange;
        std::string sTTAccount;         // TT ACOUNT
        double dVolMult;         // the volumn multiplier to check the hedge leg      
        double dCost;            // cost for trading a spread
        int iMMThr;              // Mid-Market Thr: if the Bid/Ask distance is larger than this Threshold, then use mid-market price instead of the weighted average to calculate the theoretical price.
        int iOMMThr;             // Out-Mid-Market Thr: if the Bid/Ask distance is larger than this Threshold, use the price closest to the previous price.
        int iIlliquidThr;        // unliquidity   
        double dDailyLimit;      // price Limit       

        // exchange time
        ExchangeCloseTime cExchangeCloseTime1;
        ExchangeCloseTime cExchangeCloseTime2;

        // MA
        double dMaP;                  // moving average price
        double dRealMaP;              // real ma price       
        InitMACalculator cInitMACalculator;

        // price of each tick
        double dTickSize;
        double dPointValue;
        bool bUnliquidFlag;
        double dSettleP;

        // P/L information
        double dPL;              // total P/L for the leg
        double dCyclePL;         // open P/L for the leg       
        double dTheoreticPrc;   // theoretical price

        int iTotalBuyQty;       // total
        int iTotalSellQty;
        double dAvBuyPrice;
        double dAvSellPrice;
        int iOpenBuyQ;          // in cycle 
        int iOpenSellQ;
        double dOpenAvBuyP;
        double dOpenAvSellP;

        // depth price
        double dBidP;
        int iBidQ;
        double dAskP;
        int iAskQ;

        // flags
        bool bPriceValid = false; // this flag is to show if the bid and ask price are valid for this spread leg 

        // statistics
        int iHedgeNum = 0;
        double dAvHedgeDuration = 0;
        int iDepthMsgNum;
        int iFillNum;
        int iOdrUpdateMsgNum;
        int iOdrSentMsgNum;
        int iOdrDelMsgNum;
        int iOdrUpdateFailNum;

        /// @brief 
        CMM cCmm[1];

        inline SpreadLeg()
        {
            dBidP = 0;
            iBidQ = 0;
            dAskP = 0;
            iAskQ = 0;
            Init();
        }

        inline void Init()
        {
            // configuratoin
            sProduct = ""; sExchange = ""; sContract = "";           
            sProductType = "";
            iRatio = 1; dMlt = 1; 
            iPayUp = 5; iEntryQD = 0; iExitQD = 0; iEntryRange = 5;
            sTTAccount = INVALID_STR;
            dVolMult = 1;          
            dCost = 1;            // cost for trading a spread
            iMMThr = 1;
            iOMMThr = 4;
            iIlliquidThr = 10;    // unliquidity threshold in ticks
            dDailyLimit = 0;

            cExchangeCloseTime1.iValid = 1;
            cExchangeCloseTime1.cStartTime = cCmm->stringToTimeT("16:30:00");
            cExchangeCloseTime1.cEndTime = cCmm->stringToTimeT("17:00:00");

            cExchangeCloseTime2.iValid = 0;
            cExchangeCloseTime2.cStartTime = cCmm->stringToTimeT("00:00:00");
            cExchangeCloseTime2.cEndTime = cCmm->stringToTimeT("00:00:00");

            dMaP = INVALID_DECIMAL;
            dRealMaP = INVALID_DECIMAL;              // real ma price

            // parameters
            dTickSize = 0;
            dPointValue = 0;
            bUnliquidFlag = false;

            dSettleP = 0;

            // P/L            
            dPL = 0;
            dCyclePL = 0;
            dTheoreticPrc = INVALID_DECIMAL;

            // Qty and price
            iTotalSellQty = 0;
            iTotalBuyQty = 0;
            dAvSellPrice = 0;
            dAvBuyPrice = 0;
            iOpenBuyQ = 0;
            iOpenSellQ = 0;
            dOpenAvBuyP = 0;
            dOpenAvSellP = 0;

            // depth price
            dBidP = 0; 
            iBidQ = 0; 
            dAskP = 0; 
            iAskQ = 0; 

            //flags
            bPriceValid = false;

            //statistics
            iHedgeNum = 0;
            dAvHedgeDuration = 0;
            iDepthMsgNum = 0;
            iFillNum = 0;
            iOdrUpdateMsgNum = 0;
            iOdrSentMsgNum = 0;
            iOdrDelMsgNum = 0;
            iOdrUpdateFailNum = 0;
        }

        inline bool IsExchangeOpen(double dPreExchangeCloseTime)
        {

            // take care of the special day 
            time_t cCurTime  = time(0);
            DayOfWeek cCurDayOfWeek = cCmm->getDayOfWeek(cCurTime);
            switch (cCurDayOfWeek)
            {
                case DayOfWeek::SUNDAY:{  // ICE starts from 17:00:00 for sunday, others will have the same schedule                    
                    time_t cSundayOpenTime = cCmm->stringToTimeT("17:00:00");
                    if (cCurTime < cSundayOpenTime)
                        return false;
                    if (cCmm->containsSubstring(sExchange, "ICE") && (cCurTime > cSundayOpenTime))  // ICE is special on Sunday night, always start from 17:00:00
                        return true;
                    break;
                }
                case DayOfWeek::FRIDAY:{
                    time_t cFridayClosTime = cCmm->stringToTimeT("17:00:00");                    
                    if (cCurTime > cFridayClosTime)
                        return false;
                    break;
                }
                case DayOfWeek::SATURDAY:
                    return false;
            }

            // cExchangeCloseTime1  
            if (cExchangeCloseTime1.iValid == 1)
            {                
                time_t cCloseTime = cExchangeCloseTime1.cStartTime;
                time_t cOpenTime = cExchangeCloseTime1.cEndTime;

                // check the time rang 
                if ((cCurTime > (cCloseTime-dPreExchangeCloseTime)) && (cCurTime < cOpenTime))
                    return false;
            }

            // cExchangeCloseTime1
            if (cExchangeCloseTime2.iValid == 1)
            {
                time_t cCloseTime = cExchangeCloseTime2.cStartTime;
                time_t cOpenTime = cExchangeCloseTime2.cEndTime;

                if ((cCurTime > (cCloseTime-dPreExchangeCloseTime)) && (cCurTime < cOpenTime))
                    return false;
            }
            return true;
        }

        inline std::string GetRoundPrice(RoundPrcTp eTp, double dPrice)
        {
            // check the round 
            if ((dTickSize <= 0) || (iBidQ == 0) || (iAskQ == 0)) return INVALID_STR;
            if (((dPrice - dBidP) / dTickSize) > 1000) return INVALID_STR;

            double dRoundedPrc = dPrice;
            switch (eTp)
            {
                case RoundPrcTp::Up:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)ceil((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)floor((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
                case RoundPrcTp::Down:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)floor((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)ceil((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
                case RoundPrcTp::Nearest:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)round((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)round((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
            }          
            return cCmm->roundToAndConvertToString(dRoundedPrc);
        }

        inline double GetDoublelRoundPrice(RoundPrcTp eTp, double dPrice)
        {
            // check the round 
            if ((dTickSize <= 0) || (iBidQ == 0) || (iAskQ == 0)) return INVALID_DECIMAL;
            if (((dPrice - dBidP) / dTickSize) > 1000) return INVALID_DECIMAL;

            double dRoundedPrc = dPrice;
            switch (eTp)
            {
                case RoundPrcTp::Up:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)ceil((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)floor((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
                case RoundPrcTp::Down:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)floor((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)ceil((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
                case RoundPrcTp::Nearest:{
                    if (dPrice > dBidP)
                        dRoundedPrc = dBidP + ((int)round((dPrice - dBidP) / dTickSize)) * dTickSize;
                    else
                        dRoundedPrc = dBidP - ((int)round((dBidP - dPrice) / dTickSize)) * dTickSize;
                    break;
                }
            }
            double decPrc = round(dRoundedPrc*100000000)/100000000;
            return decPrc;
        }
};

class Spread  // data structure for spread
{
    public:
        std::string sSpdName;
        int iSpdNo;        // Spread No, port will be assigned based on the spread No.
        std::string sDefaultTraderId = "";
        std::string sAccount = "";

        // parameters for the specific trade strategy, provided by user                               
        double dWinSize;           // Window size for moving average counted in minute    
        double dDeviation;            // Statisitics deviation of moving average 
        int iWLegId = 1;                // work leg ID    

        double dRiskLimitMult = 4;            // PL cut loss multiplier 
        double dLossLimitMult = 12;            // upper limit PL cut loss multipler                    
        double dOutRangeDelTimer = 10;

        // maximum entries
        int iMaxEntry;                  // Max Number of Orders can be placed for all level                 
        double dRiskLimit;              // Risk Limit to calculate the entry  

        // cut loss parameters
        double dCLWinSize;
        double dPreExchangeCloseTimer;     // right before the exchange close, the order will be pulled.   
        bool bExitBBO;     
       
        //live parameters 
        // current price and bid 
        std::string sTraderId;   // 
        double dAskP;       
        double dBidP;       
        double dSpdP;                 // current Spd Price                

        // cycle information 
        double iCycleNo = 0;
        time_t cCycleStartTime = 0;
        double dLastSpdQty = 0;

        double dCycleOpenPL = 0;
        double dCycleClosedPL = 0;
        double dCycleClosedCost = 0;
        double dCyclePotentialPL = 0;
        double dCycleSlippage = 0;

        double dOpenLossLimit = 0;
        double dTodayOutCyclePL = 0;    // not included the closed PL in cycle
        double dTodayMaxProfit = 0;     // maximum profit that has evern reached        

        // auto exit mult
        int iAutoExitStageId = 0;
        double dAutoExitWinSize = 0;    

        // cut loss parameters: including slow, fast and flatten
        double dLastCLWinSize = 10;
        double dCLWinSize_LIVE = 10; 

        // the shift for the entry
        double dPEntryShift = 0;
        double dNEntryShift = 0;

        bool bTradeEnabled = false;
        double dRealRatio;
        double dAvCorr;
        double dRatioDiff;
        double dAvPLScore;       

        // GUI ZTConsole parameters
        bool bLastSelectFlag = false;
        bool bPCEnabled = false;
        bool bSelected = false;        
        time_t cLastTradeingDay = 0;
        time_t cUpdateTime = 0; 
        std::string sSpdTbName = INVALID_STR;
        std::string sExchange = "SIM";       
        std::string sHostName = INVALID_STR;
        int iLegN = 2;
        int iLastMaxEntry = 0;        
        double dLegMA[MAX_SPREAD_LEG];

        // spread legs                    
        std::vector<SpreadLeg> cLegs;            // spreadLeg here is struct instead of the a class   

    inline Spread()
    {            
        Init();
    }
    inline bool operator<(const Spread& other) const { 
        return sSpdName < other.sSpdName;}  
    inline void Init()
    {
        // specifications
        sSpdName = INVALID_STR;
        sAccount = INVALID_STR;
        iMaxEntry = 4;
        dWinSize = 10;
        dDeviation = 0.5;

        dRiskLimitMult = 4;
        dLossLimitMult = 8;
        dRiskLimit = 1000;
        
        dOutRangeDelTimer = 10; 
        dPreExchangeCloseTimer = 2;

        dCLWinSize = 15;

        bExitBBO = true;

        // parameters
        dAskP = 0;          
        dBidP = 0;           
        dSpdP = 0;

        // PL
        iCycleNo = 0;
        cCycleStartTime = 0;
        dLastSpdQty = 0;

        dCycleOpenPL = 0;
        dCycleClosedPL = 0;
        dCycleClosedCost = 0;
        dCyclePotentialPL = 0;

        dCycleSlippage = 0;

        dOpenLossLimit = 0;
        dTodayOutCyclePL = 0;
        dTodayMaxProfit = 0;

        iAutoExitStageId = 0;
        dAutoExitWinSize = 500;

        // LIVE CUT LOSS PARA
        dCLWinSize_LIVE = 10; 

        // entry shift
        dPEntryShift = 0;
        dNEntryShift = 0;
    }
    inline void SetMaPToRealMaP()
    {
        for (int i = 0; i < cLegs.size(); i++)
            cLegs[i].dMaP = cLegs[i].dRealMaP;
    }
    inline double GetSpdMaP()
    {
        double dSpdMaP = 0;
        for (int i = 0; i < cLegs.size(); i++)
        {
            if (cLegs[i].dMaP == INVALID_DECIMAL)
                return 0;
            dSpdMaP += cLegs[i].dMaP * cLegs[i].dMlt;
        }
        return dSpdMaP;
    }
    inline double GetRealSpdMaP()
    {
        double dRealSpdMaP = 0;
        for (int i = 0; i < cLegs.size(); i++)
        {
            if (cLegs[i].dMaP == INVALID_DECIMAL)
                return 0;
            dRealSpdMaP += cLegs[i].dRealMaP * cLegs[i].dMlt;
        }
        return dRealSpdMaP;
    }
    inline bool IsPrcValid()
    {
        for (int i = 0; i < cLegs.size(); i++)
            if (cLegs[i].bPriceValid == false) return false;

        return true;
    }
};  

class PairDef 
{
    public: 
        int iPairId = 0;
        double dEntryLevel = 0;    // positive
        double dExitLevel = 0;     // positive 

        inline PairDef(){}   

        inline PairDef(int iP, double dEn, double dEx)
        { iPairId = iP; dEntryLevel = dEn; dExitLevel = dEx;}  

        inline void Clone( PairDef& pInfo)
        { 
            pInfo.iPairId = iPairId;
            pInfo.dEntryLevel = dEntryLevel;
            pInfo.dExitLevel = dExitLevel;         
        }

        // Overload the < operator for sorting  ==> std::sort(vec.begin(), vec.end());
        inline bool operator<(const PairDef& other) const { 
            return iPairId < other.iPairId;}// Sort by iPairId    
};

class MASchedule  // the schedule of MA
{
    public:
        double dTimeMin;
        double dWinSizeMlt;
        inline MASchedule() { dTimeMin = 0; dWinSizeMlt = 0; }
        inline MASchedule(double dT, double dW){ dTimeMin = dT; dWinSizeMlt = dW; }
        inline bool operator<(const MASchedule& other) const { 
            return dTimeMin < other.dTimeMin; }
};

class Setting
{
    public:
        // Timers:: Both online and database setting
        std::string sAutoStartWeekdayDft;
        std::string sAutoStartSundayDft;
        std::string sAutoStopWeekdayDft;
        std::string sAutoStopSundayDft;
        std::string sInitMACalWeedayDft;
        std::string sInitMACalSundayDft;

        // Timers:: only one line setting
        bool bAutoStartEnabled = false;
        bool bAutoEndEnabled = false;

        time_t cAutoStartTime;
        time_t cAutoEndTime;

        bool bInitMACalEnabled;
        time_t cInitMAStartTime;
        time_t cInitMAEndTime;

        // location
        int iLocationX;
        int iLocationY;

        // communication
        bool bCommEnabled;        
        std::string sZTMIpAddr;
        int iZTMPort;

        // safeguard::manual position check
        bool bSafeGuardEnabled;
        int iMaxSpdPosition;
        int iMaxSpdOdrSize;
        double dMaxTotalLoss;

        // settlement setting
        bool bSettleEnabled;
        time_t cSettleTime;        

        // MA schedule after stop init
        std::vector<MASchedule> lMASch_StopInit;

        CMM cCmm[1];    

        inline Setting() {Init();}

        inline void Init()
        {
            // Timers
            bAutoStartEnabled = false;
            bAutoEndEnabled = false;

            cAutoStartTime = cCmm->stringToTimeT("17:30:00");
            cAutoEndTime = cCmm->stringToTimeT("06:00:00") + 86400;

            sAutoStartWeekdayDft = "17:30:00|0";
            sAutoStartSundayDft = "21:00:00|0";
            sAutoStopWeekdayDft = "06:00:00|1";
            sAutoStopSundayDft = "06:00:00|1";

            sInitMACalWeedayDft = "false|17:00:00|17:15:00";
            sInitMACalSundayDft = "true|17:00:00|19:00:00";


            bInitMACalEnabled = false;
            cInitMAStartTime = cCmm->stringToTimeT("17:00:00");
            cInitMAEndTime = cCmm->stringToTimeT("19:00:00");

            // form location
            iLocationX = 300;
            iLocationY = 400;

            // communication
            bCommEnabled = true;          
            sZTMIpAddr = "127.0.0.1";
            iZTMPort = ZTM_PORT_DEFAULT;         

            // safeguard 
            bSafeGuardEnabled = true;
            iMaxSpdPosition = 2;
            iMaxSpdOdrSize = 2;
            dMaxTotalLoss = 3000;

            // settlement setting
            bSettleEnabled = true;
            cSettleTime = cCmm->stringToTimeT("16:45:00");
           
            // MA schedule
            lMASch_StopInit.clear();
            lMASch_StopInit.push_back(MASchedule(0, 1));
            lMASch_StopInit.push_back(MASchedule(15, 0.49));
            lMASch_StopInit.push_back(MASchedule(30, 0.2641));
            lMASch_StopInit.push_back(MASchedule(45, 0.1294));
            lMASch_StopInit.push_back(MASchedule(60, 0.0375));
            lMASch_StopInit.push_back(MASchedule(70, 0.0100));
            lMASch_StopInit.push_back(MASchedule(80, 0.0020));
        }       
};

class ZTCSetting // ZTCSetting
{
    // HostName
    public:
    std::string sHostName;
    double dRatioDiffThr, dCorrThr, dScoreThr;
    int iZTraderLocationX, iZTraderLocationY;
    std::string sAppKeyZTrader;
    ExchangeType eExchangeType;

    inline ZTCSetting()
    {            
        //char hostname[HOST_NAME_MAX];
        //sHostName = gethostname(hostname, HOST_NAME_MAX);         #include <Ws2tcpip.h> // For gethostname in windows but can't pass compile   
        dRatioDiffThr = 1;      dCorrThr = 0.3;      dScoreThr = 0.2;
        iZTraderLocationX = 700;  iZTraderLocationY = 800;
        sAppKeyZTrader = INVALID_STR;
    }
};

// ExitInfo
class ExitIndex 
{
    public:
        int iEntryValue; double dExitValue;
        inline bool operator<(const ExitIndex& other) const { 
           return iEntryValue < other.iEntryValue;}  
};

// orders 
class SpdOdr
{
    public:
        OdrTp eOdrTp;
        OdrStat eState;               // the state of the spread order  
        std::string sContract;             // contract
        int iEntry;                   // the working entry
        int iLegId;                   // the leg id for the order        

        // legs             
        std::string sPrice;
        int iOdrQ;                  // the target order number        
        int iFillQ;                 // the number of filled orders 
        int iDelQ;               // fillQty + reservedQty        
        std::string sSiteKey;         // the most recent site key received for the order             

        // price update 
        double dOdrPlaceTime;    
        double dLastUpdateTime;
        int iPrcUpdateFailCount;

        // delete
        int iOutRangeSec;             // how many seconds that the order price is out of order placement range
        double dDelayDelTime;         // the start time of the delay del         
        int iDelCounter;
        double dDelConfirmTime;       // the time that delete confirm is received.       

        inline SpdOdr(OdrTp eTp, std::string sC)
        {
            eOdrTp = eTp;
            sContract = sC;
            Init();
        }

        inline void Init()
        {
            eState = OdrStat::NFill;
            iEntry = 0;
            iLegId = 0;

            sPrice = INVALID_STR;
            iOdrQ = 0;
            iFillQ = 0;
            iDelQ = 0;
            sSiteKey = INVALID_STR;

            dOdrPlaceTime = 0;
            dLastUpdateTime = 0;
            iPrcUpdateFailCount = 0;           

            iOutRangeSec = 0;
            dDelayDelTime = 0;
            iDelCounter = 0;
            dDelConfirmTime = 0;           
        }            

        
};

class PCEvent // PC Event
{
    public:
        std::string sSpdName;
        time_t cRcdTime;
        double dNShift;
        double dPShift;
        int iNEntry;
        int iPEntry;
};

// information on entry
class EntryInfo
{
    public:
        // general info
        int iEntry;
        double dEntryMlt;
        double dExitMlt;
        int iSpdQty;

        // entry valid flag: 
        int iPairId;
        bool bEntryValid;

        // entry orders
        double dSpdPrc;
        int iOdrQ[MAX_SPREAD_LEG];                // targeted order quantity
        int iHold[MAX_SPREAD_LEG];
        double dInitLegPrc[MAX_SPREAD_LEG];
        bool bInQuoteRange[MAX_SPREAD_LEG];       // whether the work leg price is in trading range           

        // exit orders
        double dExSpdPrc;
        double dExitLegPrc[MAX_SPREAD_LEG];        // work leg price 
        bool bExInQuoteRange[MAX_SPREAD_LEG];

        // last fill time
        time_t cInitOdrLastFillTime, cExitOdrLastFillTime;

        // PC control
        int iPCControl;
        double dPShift, dNShift;

        // Init BBO
        bool bInitBBO;

        // for statistics purpose
        double dLastFillPrice[MAX_SPREAD_LEG];      // fill price of the latest fill   
        int iLastFillQty[MAX_SPREAD_LEG];  //  vector<int> iLastFillQty(MAX_SPREAD_LEG);
        double dExpectFillPrice[MAX_SPREAD_LEG];         

        CMM Cmm[1];     

        inline EntryInfo()
        {  Init();  }

        inline void Init()
        {
            iEntry = 0;       dEntryMlt = 0;        dExitMlt = 0;        iSpdQty = 0;
            iPairId = 0;      bEntryValid = true;

            // price and quantity          
            dSpdPrc = 0;      dExSpdPrc = 0;
            for (int i = 0; i < MAX_SPREAD_LEG; i++)
            {
                iHold[i] = 0;
                iOdrQ[i] = 0;
                dInitLegPrc[i] = INVALID_DECIMAL;
                bInQuoteRange[i] = false;
                dExitLegPrc[i] = INVALID_DECIMAL;
                bExInQuoteRange[i] = false;

                dLastFillPrice[i] = INVALID_DECIMAL;
                iLastFillQty[i] = 0;
                dExpectFillPrice[i] = INVALID_DECIMAL;               
            }

            cInitOdrLastFillTime = 0;
            cExitOdrLastFillTime = 0;

            iPCControl = 0;
            bInitBBO = false;
            dPShift = 0;
            dNShift = 0;
        }

        inline void ClearPosition()
        {
            for (int i = 0; i < MAX_SPREAD_LEG; i++)           
                iHold[i] = 0;            
        }

        inline bool IsEntryFullFilled(int iLegN)
        {
            for (int i = 0; i < iLegN; i++)
                if (abs(iHold[i]) < abs(iOdrQ[i]))
                    return false;
            return true;
        }

        inline bool IsEntryEmpty(int iLegN)
        {
            for (int i = 0; i < iLegN; i++)
                if (iHold[i] != 0)
                    return false;
            return true;
        }

        inline bool IsEntryValidForCancellation(int iLegN, Spread cSpd)
        {
            if ((iLegN == 1) && (abs(iHold[0]) > 0)) return true;

            double dSpdQ = ((double)iHold[0]) / cSpd.cLegs[0].iRatio;
            for (int i = 0; i < iLegN; i++)
            {
                double dLegSqQ = ((double)iHold[i]) / cSpd.cLegs[i].iRatio;
                if (abs(dLegSqQ) < 1) return false;
                if (Cmm->Sign(dSpdQ) != Cmm->Sign(dLegSqQ)) return false;
            }
            return true;
        }

        inline bool IsEntryInQuoteRange(int iLegN)
        {
            for (int i = 0; i < iLegN; i++)
                if (bInQuoteRange[i] == true)
                    return true;
            return false;
        }

        inline bool IsExitInQuoteRange(int iLegN)
        {
            for (int i = 0; i < iLegN; i++)
                if (bExInQuoteRange[i] == true)
                    return true;
            return false;
        }

        inline bool IsThereHoldingOnEntry(int iLegN)
        {
            for (int i = 0; i < iLegN; i++)
            {
                if (iHold[i] != 0) return true;
            }
            return false;
        }         

        inline void ClearLastFill()
        {
            for (int i = 0; i < MAX_SPREAD_LEG; i++)
            {
                dLastFillPrice[i] = INVALID_DECIMAL;
                iLastFillQty[i] = 0;
                dExpectFillPrice[i] = INVALID_DECIMAL;                
            }
        }
};

 // cut loss exit pool
class ExitPool
{
    public:
        int iEntrySign;
        int iExOdrQ[MAX_SPREAD_LEG];                // total order quantity 
        int iExFillQ[MAX_SPREAD_LEG];               // filled position

        inline ExitPool()
        { Init();  }

        inline void Init()
        {
            iEntrySign = 0;
            for (int i = 0; i < MAX_SPREAD_LEG; i++)
            {
                iExOdrQ[i] = 0;
                iExFillQ[i] = 0;
            }
        }
};

 // EntryNumUpdateEvent
class EntryNumUpdateEvent
{
    public:
    std::string sSpdName;
    std::string sExchange;
    time_t cRcdTime;

    int iEntryNum = INVALID_INT;
    int iMaxEntry;
    int iPerEntryQty;
    int iPotentialSize;
    std::string sResidualSize;

    std::string sHold;
    double dRiskLimit;
    double dLossFromPeak;
    double dPotentialPL;
};

class ExchangeStatus // excahgne status
{
    public:
    std::string sExchange;
    bool bPrcServerUp = false;
    bool bFillServerUp = false;
    bool bOdrServerUp = false;

    inline ExchangeStatus(std::string sExName){sExchange = sExName;}
    inline bool operator<(const ExchangeStatus& other) const { 
        return sExchange < other.sExchange;}// Sort by iPairId  
};

// normal fill object 
class FillObj
{   
    public:
    time_t cFillTime;
    std::string sSpreadName,sContract,sProduct,sAccount,sExchange, sOrderNo, sSiteKey, sSerialCode;
    double dPrice;
    int iFilledQty, iWLeg, iLegId, iEntry;
    OdrTp eOdrTp;          // Nature of order InitOdr/ExitOdr/SpecOdr   
      
    inline FillObj(){Init(); }
    inline void Init()
    {
        sContract = INVALID_STR; dPrice = 0; iFilledQty = 0;
        sOrderNo = INVALID_STR; sSiteKey = INVALID_STR;
        sSerialCode = INVALID_STR;
        iWLeg = 0; iLegId = 1000; eOdrTp = OdrTp::Invalid;
        iEntry = 0;

        // for database fill table usage
        cFillTime = 0;
        sSpreadName = INVALID_STR; sExchange = INVALID_STR;  sProduct = INVALID_STR;  sAccount = INVALID_STR;        
    }

    inline void Clone( FillObj& p)
    {       
        p.cFillTime = cFillTime;
        p.sSpreadName = sSpreadName;
        p.sContract = sContract;
        p.sProduct = sProduct;
        p.sAccount = sAccount;
        p.sExchange = sExchange;
        p.sOrderNo = sOrderNo;
        p.sSiteKey = sSiteKey;
        p.sSerialCode = sSerialCode;

        p.dPrice = dPrice;
        p.iFilledQty = iFilledQty;
        p.iWLeg = iWLeg;
        p.iLegId = iLegId;
        p.iEntry = iEntry;
        p.eOdrTp = eOdrTp;
        
    }
};

class OdrRpt
{
    public:
    OdrStatusTp eOdrStatusTp;
    std::string sSiteKey, sInfo, sAction;
    int iQty;

    inline void Clone(OdrRpt& pInfo)
    {           
        pInfo.eOdrStatusTp = eOdrStatusTp;
        pInfo.sSiteKey = sSiteKey;
        pInfo.sInfo = sInfo;
        pInfo.sAction = sAction;
        pInfo.iQty = iQty;        
    }
};

// spread fill object 
class SpdFillObj
{
    public:
        std::string sSerialCode;    // the serial number of the stratform
        time_t cTime;        // filled time
        std::string sSpdName;
        double dQty;
        double dAvSpdPrice;    // real price 
        double dExpectSpdPrc;  // expected Spd price
        std::string sExchange;      // exchange
        int iEntry;            // the entry of the order
        OdrTp eOdrTp;          // order type    

        int iCycleNo;

        inline SpdFillObj()
        {
            Init();
        }

        inline void Init()
        {
            sSerialCode = "";
            cTime = time(0);
            sSpdName = "";
            dQty = 0;
            dAvSpdPrice = 0;
            sExchange = "";
            iEntry = 0;
            eOdrTp = OdrTp::Invalid;

            iCycleNo = 0;
        }
};

 // cycle info
class CycleInfo
{
    public:
        // database parameters      
        std::string sSpdName;
        time_t cStartTime;
        time_t cEndTime;
        int iCycleNo;
        std::string sAccount;
        std::string sExchange;

        // PL and slippage       
        double dRealPL;
        double dTransCost;

        double dSlippage;
        double dWorstPL;

        // flags 
        bool bManualFlattenFlag;

        // other records that needs recording
        int iLegN;
        int iQty[MAX_SPREAD_LEG];

        inline CycleInfo()
        { }

        inline void Clone(CycleInfo& pInfo)
        {            
            pInfo.sSpdName = sSpdName;
            pInfo.cStartTime = cStartTime;
            pInfo.cEndTime = cEndTime;
            pInfo.iCycleNo = iCycleNo;

            pInfo.sAccount = sAccount;
            pInfo.sExchange = sExchange;

            pInfo.dRealPL = dRealPL;
            pInfo.dTransCost = dTransCost;

            pInfo.dSlippage = dSlippage;
            pInfo.dWorstPL = dWorstPL;

            pInfo.bManualFlattenFlag = bManualFlattenFlag;

            pInfo.iLegN = iLegN;
            for (int i = 0; i < iLegN; i++)
                pInfo.iQty[i] = iQty[i];
           
        }
};

class Msg
{
    public:
        std::string sSoftwareName;
        MessageTp eMsgTp;
        std::string sSpdName;
        std::string sHostName;
        std::string sIpAddr;
        int iPort;
        bool bResult;          

        // registration
        std::string sExchange, sVersion, sTraderId;
        time_t cRegTime; 
        int iLegN;
        int iMaxE;                    // configuration
        double dWinSize, dDev, dRiskLimit;            // configuration       
        int iTradeSize;
        int iHoldNum[MAX_SPREAD_LEG];
        std::string sProduct[MAX_SPREAD_LEG];
        int iRatio[MAX_SPREAD_LEG];
        double dLegMA[MAX_SPREAD_LEG];
        double dCycleOpenPL, dCycleClosedPL, dClosedPL, dTodayPL;
        OdrHdlStat eOdrHdlStat;
        double dMaP, dShortMaP, dSpdP, dSpdBidP, dSpdAskP;
        bool bILLiquidFlag, bPauseFlag;
        int iRegInterval;
        WarnEvent eWarnEvent;
        std::string sDesp;
        double dPEntryShift, dNEntryShift;
        double dCLWinSize;

        // timeout
        TimerTp eTimerTp;
        std::string sTimerMsg;

        // spread fill        
        time_t cSpdFillTime;
        double dSpdFillQty, dSpdFillPrc, dSpdFillExpectPrc;
        int iSpdFillEntry;
        OdrTp eSpdFillOdrNt;

        // fill
        time_t cFillTime;
        double dFillQty, dFillPrc;
        std::string sFillProduct, sFillContract, sFillSiteKey, sFillOdrNo;

        // cycle information      
        time_t cCycleStartTime, cCycleEndTime;
        bool bCycleManualFlattenFlag, bCycleCutLossFlag;
        double dCycleRealPL, dCycleTransCost, dCycleSlippage, dCycleWorstPL;
        int iCycleNo;
        int iCycleQty[MAX_SPREAD_LEG];

        // set default trading time ack message
        time_t cAutoStartTime;
        time_t cAutoEndTime;
        time_t cAutoExitTime;

        inline void Init()
        {
            iMaxE = INVALID_INT;
            dWinSize = INVALID_DECIMAL;
            dDev = INVALID_DECIMAL;
            dRiskLimit = INVALID_DECIMAL;           
            sTraderId = INVALID_STR;

            dPEntryShift = 0;
            dNEntryShift = 0;
        }
};

class APIMsg
{
    // PriceUpdate
    public:
    APIMsgTp eMsgTp;
    std::string sName;
    double dBidP, dAskP, dLastP;
    int iBidQ, iAskQ;

    // order
    std::string sLocalKey;   // simluar to sitekey
    double dOdrP;
    int iOdrQ;
    int iFilledQ;
    int iDelQ;
    std::string sOdrNo;

    void Init()
    {
        eMsgTp = APIMsgTp::Invalid;
        sName ="";
        dBidP=0;dAskP=0;dLastP=0;
        iBidQ=0;iAskQ=0;

        sLocalKey = "";
        dOdrP=0;
        iOdrQ=0;
        iFilledQ = 0;
        sOdrNo = "";
        iDelQ = 0;

    }  
};

// timer structure
class TimerDef 
{
    public:
        time_t cStartTime = time(0);
        time_t cEndTime = time(0);
        int iDestinationPort = 0;
        TimerTp eTimerTp = TimerTp::Invalid;
        std::string sMsg = "";
      
        inline TimerDef()
        {
            cStartTime = time(0);
            cEndTime = time(0);
            iDestinationPort = 0;
            eTimerTp = TimerTp::Invalid;  
        }

        inline bool operator<(const TimerDef& other) const { 
            return cEndTime < other.cEndTime;}  
};

class MsgPrc
{
    public:
        bool bLegPrcValid[MAX_SPREAD_LEG];
        double dSettlement[MAX_SPREAD_LEG];
        double dTickSize[MAX_SPREAD_LEG];
        double dPointValue[MAX_SPREAD_LEG];
        double dAPIBidP[MAX_SPREAD_LEG];
        int iAPIBidQ[MAX_SPREAD_LEG];
        double dAPIAskP[MAX_SPREAD_LEG];
        int iAPIAskQ[MAX_SPREAD_LEG];
};

// the product structure
class Product 
{
    public: // API reldated setting
    std::string sProduct, sProductType, sExchange, sContract, sName;
    bool bPrcValid, bServerUp = false;
    double dSettleP = 0, dTTTickSize = 0, dTTPointValue = 0, dTTPVMult = 1;
    int iPrcUpdateNum = 0; // Statistics  
    double dBidP, dAskP;
    int iBidQ, iAskQ;   

    inline void Clone(Product& p)
    {        
        p.sProduct = sProduct; p.sProductType = sProductType;  p.sExchange = sExchange;p.sContract = sContract; p.sName = sName;
        p.bPrcValid = bPrcValid;  p.bServerUp = bServerUp;
        p.dSettleP = dSettleP;  p.dTTTickSize = dTTTickSize; p.dTTPointValue = dTTPointValue;  p.dTTPVMult = dTTPVMult;
        p.iPrcUpdateNum = iPrcUpdateNum;
        p.dBidP = dBidP;  p.dAskP = dAskP;
        p.iBidQ = iBidQ;  p.iAskQ = iAskQ;        
    } 
    inline bool operator<(const Product& other) const { 
        return sProduct < other.sProduct;}  
};

// order
class OrderRcd
{
    public:
    std::string sSiteKey, sSpdName;
    OdrTp eOdrNt;
    int iWLeg, iLegId, iQty, iFillOrDelQty, iEntry;
    std::string sOdrP, sTTAccount, sContract, sExchange, sTag50;
    RTStatus eOdrStatus = RTStatus::Unknown;
 
    inline OrderRcd() { eOdrStatus = RTStatus::Unknown; }
    inline void Clone(OrderRcd& p)
    {        
        p.sSiteKey = sSiteKey;  p.sSpdName = sSpdName;  p.eOdrNt = eOdrNt;
        p.iWLeg = iWLeg; p.iLegId = iLegId; p.iQty = iQty;  p.iFillOrDelQty = iFillOrDelQty;
        p.sOdrP = sOdrP; p.iEntry = iEntry;
        p.sTTAccount = sTTAccount;  p.sContract = sContract;  p.sExchange = sExchange; p.eOdrStatus = eOdrStatus; p.sTag50 = sTag50;       
    }
};

// statistics
class Statistics
{
    public:
    std::string sSpdName, sProduct;
    time_t cRcdDate;
    int iWLeg, iHedgeNum = 0;
    double dAvHedgeDuration = 0;
    int iDepthMsgNum, iFillNum, iOdrUpdateMsgNum, iOdrSentMsgNum, iOdrDelMsgNum, iOdrUpdateFailNum;
    inline bool operator<(const Statistics& other) const { 
        return cRcdDate < other.cRcdDate;}
};

// Trader Info
class TraderInfo
{
    public:
    std::string sTraderId, sExcutionName, sPlatForm, sProject;
    time_t cStartTime, cEndTime;
};

// product price from api
class ProductPrice
{
    public:
    std::string sName;
    double dBidP, dAskP, dLastP;
    int iBidQ, iAskQ;        
};

class AutoResetEvent {
private:
    std::mutex mtxAutoReset;
    std::condition_variable cv;
    bool flag;

public:    
    AutoResetEvent(bool initial = false) : flag(initial) {}

    void WaitOne() {
        std::unique_lock<std::mutex> lock(mtxAutoReset);
        //while (!flag) { cv.wait(lock); }   // using while to avoid wrongfully wakeup.
        cv.wait(lock, [this] { return flag; });  // check the condition within the wait call
        flag = false;  // Auto-reset the event after a thread is released
    }

    void Set() {
        std::unique_lock<std::mutex> lock(mtxAutoReset);
        flag = true;
        cv.notify_one();  // Wake up one waiting thread
    }
};

class MsgBoxPrc
{    
    private:               
        std::mutex mtx;
        
        int iLegN;
        std::string sLegContract[MAX_SPREAD_LEG];
        double dSettlement[MAX_SPREAD_LEG];
        double dTickSize[MAX_SPREAD_LEG];
        double dPointValue[MAX_SPREAD_LEG];

        bool bLegPrcValid[MAX_SPREAD_LEG];
        double dBidP[MAX_SPREAD_LEG];
        int iBidQ[MAX_SPREAD_LEG];
        double dAskP[MAX_SPREAD_LEG];
        int iAskQ[MAX_SPREAD_LEG];
    
    public: 
        //AutoResetEvent * pEventPrc= new AutoResetEvent(true);   
        AutoResetEvent cEventPrc = AutoResetEvent(false);   // 2026
        inline void Init(Spread& cSpd)
        {
            std::lock_guard<std::mutex> lock(mtx);
            for (int i = 0; i < cSpd.cLegs.size(); i++)
                sLegContract[i] = cSpd.cLegs[i].sContract;

            iLegN = cSpd.cLegs.size();  
            for (int i = 0; i < MAX_SPREAD_LEG; i++)
            {
                bLegPrcValid[i] = false;
                dSettlement[i] = 0;
                dTickSize[i] = 0;
                dPointValue[i] = 0;
                dBidP[i] = 0;
                iBidQ[i] = 0;
                dAskP[i] = 0;
                iAskQ[i] = 0;
            }          
        }

        inline void SetPrcUpdate(const Product & cPd)
        {          
            std::lock_guard<std::mutex> lock(mtx);
            for (int i = 0; i < iLegN; i++)
            {
                if (0 == cPd.sContract.compare(sLegContract[i]))
                {
                    bLegPrcValid[i] = true;
                    dSettlement[i] = cPd.dSettleP;
                    dTickSize[i] = cPd.dTTTickSize;
                    dPointValue[i] = cPd.dTTPointValue;
                    
                    dBidP[i] = cPd.dBidP;
                    iBidQ[i] = cPd.iBidQ;
                    dAskP[i] = cPd.dAskP;
                    iAskQ[i] = cPd.iAskQ;                     
                    
                    cEventPrc.Set();  
                    return;
                }            
            }
        }

        inline void GetPrcUpdate(MsgPrc& cMsgPrc)
        {
            std::lock_guard<std::mutex> lock(mtx);
            for (int i = 0; i < iLegN; i++)
            {
                cMsgPrc.bLegPrcValid[i] = bLegPrcValid[i];
                if (bLegPrcValid[i] == true)
                {
                    cMsgPrc.dSettlement[i] = dSettlement[i];
                    cMsgPrc.dTickSize[i] = dTickSize[i];
                    cMsgPrc.dPointValue[i] = dPointValue[i];

                    cMsgPrc.dAPIBidP[i] = dBidP[i];
                    cMsgPrc.iAPIBidQ[i] = iBidQ[i];
                    cMsgPrc.dAPIAskP[i] = dAskP[i];
                    cMsgPrc.iAPIAskQ[i] = iAskQ[i];                    
                    bLegPrcValid[i] = false;                
                }                           
            }
        }
};

class MsgBoxOdrAndCmd
{   
    private:  
        std::mutex oMsgBoxLock;         
        std::string sSpdName = ""; 
        std::vector<FillObj> lFill;
        std::vector<OdrRpt> lOdrRpt;
        std::vector<MessageTp> lMsg;

        void transferVector(std::vector<FillObj>& from, std::vector<FillObj>& to) {   // move from one vector to the other, can clear the old one.
            to = std::move(from);  // Transfer the ownership
            from.clear();          // Clear the original vector
        }
        void transferVector(std::vector<OdrRpt>& from, std::vector<OdrRpt>& to) {
            to = std::move(from);  // Transfer the ownership
            from.clear();          // Clear the original vector
        }
        void transferVector(std::vector<MessageTp>& from, std::vector<MessageTp>& to) {
            to = std::move(from);  // Transfer the ownership
            from.clear();          // Clear the original vector
        }

    public:
        AutoResetEvent cEventOdr{false};

        inline MsgBoxOdrAndCmd()
        {}

        inline void Init(const std::string& sName)
        {           
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
               sSpdName = sName;
            }
        }

        inline std::string GetSpdName()
        {            
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                return sSpdName;
            }
        }

        inline bool SetFill(FillObj& cFill, const std::string& sName)
        {          
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                if (sName == sSpdName)
                {                             
                    lFill.push_back(cFill);   // a new copy is made to add cF into the vector
                    //cout<<"Set Fill Qty="<<cFill.iFilledQty<<", SpaName="<<cFill.sSpreadName<<", Contract="<<cFill.sContract<<endl;
                    cEventOdr.Set();
                    return true;
                }
                else
                    return false;
            }
        }

        inline void GetFill(std::vector<FillObj>& lF)
        {          
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                lF.clear();
                for(FillObj cO : lFill)
                {
                    lF.push_back(cO);
                }
                lFill.clear();
            }
        }

        inline bool SetRpt(OdrRpt & cOdrRpt, const std::string& sName)
        {            
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                if (sName == sSpdName)
                {                               
                    lOdrRpt.push_back(cOdrRpt);
                    cEventOdr.Set();
                    return true;
                }
                else
                    return false;
            }
        }

        inline void GetRpt(std::vector<OdrRpt>& lRpt)
        {          
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                lRpt.clear();
                for(OdrRpt cO : lOdrRpt)
                {
                    lRpt.push_back(cO);
                }
                lOdrRpt.clear();
            }
        }

        inline void SetMsg(MessageTp eMsgTp)
        {           
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                lMsg.push_back(eMsgTp);
                cEventOdr.Set();
            }
        }

        inline void GetMsgs(std::vector<MessageTp> & lM)
        {            
            {std::lock_guard<std::mutex> lock(oMsgBoxLock);
                lM.clear();
                for(MessageTp cMsg : lMsg)
                {
                    lM.push_back(cMsg);
                }
                lMsg.clear();             
            }
        }

};

class OdrHdlPara
{
    public:
        std::string sStratSerialCode = "";      // serial code
        int iOdrHdlPort = 0;
        int iLegN = 0;
        time_t cTodaySettleTime;       

        ExitType eExitTp = ExitType::NormalExit;

        OdrHdlStat eOdrHdlStat = OdrHdlStat::Init;
        WarnEvent eWarnEvent = WarnEvent::Invalid;
        MaType eMaType = MaType::NormalMA;

        // flags
        bool bMAValid = false;           // if MA is valid or not 
        bool bPauseFlag = false;
        bool bHungFlag = false;
        bool bLargeOpenLoss = false;

        bool bWaitForManualFlatten = false;
        bool bCutlossFailFlag = false;
        bool bILLiquidFlag = false;

        bool bExchangeOpenFlag = false;
        bool bInitMACalFlag = false;
        bool bPositionCancelFlag = false;

        // time 
        time_t cDelAllTime = 0;
        time_t cFinalCutTime =0;
        long long iSysSecondCounter = 0;
        int iIlliquidCounter = 0;
};


// CTraderGuiData
class CTraderGuiData
{
    public:
    APIENV eApiEnv = APIENV::Unknown;
    std::string sTag50 = INVALID_STR;
    bool bContractFlag = false;
    int iOdrNum = 0;
    std::vector<ExchangeStatus> lExchangeStatus;

    std::vector<std::string> lSpdName;
    std::vector<std::string> lPdName;
};


// the structure for gui update
class GuiUpdateData
{
    public:
    // spread parameters
    OdrHdlStat eOdrHdlStat = OdrHdlStat::Init;
    Spread cSpd;
    Setting cSetting;   
    int iLegN = 0;
    int iValidEntryNum = 0;

    // product holding   and P/L for each instrument         
    int iHold[MAX_SPREAD_LEG];
    int iEntryOdrSum[2][MAX_SPREAD_LEG];

    // PL(needs to be calculated)
    double dLossFromPeak = 0;
    double dTodayPL = 0;
    double dCycleClosedPL = 0;

    // entry and exit distance
    double dDistance = 0;
    double dSpdMaP = 0;

    // the window size and deviation currently used
    double dCurWinSize = 0;
    double dCurDeviation = 0;

    // order status   
    std::vector<SpdOdr> lSpdOdr;

    // Global parameters
    bool bExchangeOpen = false;
    bool bILLiquidFlag = false;
    bool bPauseFlag = false;
    bool bInitMACalFlag = false;
    bool bLargeOpenLoss = false;

    bool bFocus = false;
    bool bCloseFormFlag = false;

    WarnEvent eWarnEvent = WarnEvent::Invalid;  // sound event   
    MaType eMaType = MaType::NormalMA;

    // entry info
    std::vector<EntryInfo> lEntryInfo;
};

#endif
