#ifndef _ORDERHANDLER_H__
#define _ORDERHANDLER_H__


#include "Debug.h"
#include "DBSQLHandler.h"
#include "APIHandler.h"
#include <atomic>


class OrderHandler
{
    private:             
        
        int udpZTMReport;

        // global parameters
        //    Thread tOdrHandler;   // thread handling GUI update         
        //    UdpClient udpReporterClient = new UdpClient(); // UDP client (for report to console only)       
        //     UdpClient udpZTMReport = new UdpClient();
        std::string sHostName;
        std::string sHostIp;

        std::mutex oOdrHdlerLock;
        std::string sStratSerialCode;      // serial code 
        int iOdrHdlPort = 0;
        int cRevUDPSocket;     
        int iLegN = 0;
        int iPotentialSize = 0;
        int iResidualSize[MAX_SPREAD_LEG];  

        // exit all three threads: OrderHander, priceHandler, orderandCmdHandler
        std::atomic<bool> exitOrderHandler;      
    

        // spread parameters, settings and statistics
        Spread cSpread;
        Setting cSetting;

        // pair list
        std::vector<PairDef> lPairList;

        // orders
        std::vector<SpdOdr> lInitSpdOdr;
        std::vector<SpdOdr> lExitSpdOdr;

        // entry info and exit pool
        int iHoldNum[MAX_SPREAD_LEG];
        std::vector<EntryInfo> lEntryInfo;
        std::vector<ExitIndex> lExitIndex;
        ExitPool cExitPool;

        // trade status
        OdrHdlStat eOdrHdlStat = OdrHdlStat::Init;
        ExitType eExitTp;
        MaType eMaType;
        WarnEvent eWarnEvent = WarnEvent::Invalid;
        APIENV eApiEnv = APIENV::Unknown;
        
      
        // flags        
        bool bMAValid = false;           // if MA is valid or not        
        bool bPauseFlag = false;
        bool bHungFlag = false;

        bool bWaitForManualFlatten = false;
        bool bWaitForBBOExit = false;

        bool bCutlossFailFlag = false;
        bool bILLiquidFlag = false;          // if the market is UnLiquidity, the flag is true;
        bool bLargeOpenLoss = false;

        bool bExchangeOpenFlag = true;
        bool bInitMACalFlag = false;

        bool bPositionCancelFlag = false;
        bool bPositionLoadingFlag = false;
        bool bCloseFormFlag = false;

        bool bServerUpFlag = false;
        bool bAutoPositionSaveFlag = false;

        // time and second counters             
        time_t cTodaySettleTime = time(0);
        time_t cDelAllTime = 0;
        time_t cFinalCutTime = 0;

        long long iSysSecondCounter = 0;
        int iIlliquidCounter = 0;

        // tempory storage for background service       
        std::vector<FillObj> lFills;
        std::vector<SpdFillObj> lSpdFills;
        std::vector<CycleInfo> lCycleInfo;
        std::vector<Statistics> lStatistics;
        std::vector<PCEvent> lPCEvent;
        std::vector<EntryNumUpdateEvent> lEntryNumUpdateEvent;

        // Threads and classes
        CMM cCmm[1];
        SpreadAlgo cSpdAlgo[1];            
        DBSQLHandler * cDBSQLHandler;  
        APIHander * pAPIHander;    
        DBGClass * DBG;

    public:       

        // message box        
        bool bMsgBoxInited = false; // messagebox 
        MsgBoxPrc cMsgBoxPrc;        
        MsgBoxOdrAndCmd cMsgBoxOdrAndCmd;
        
        // public orderhandler
        bool LoadNewSpread(const std::string& sSpdName, APIENV eEnv, int, APIHander *, DBGClass *, DBSQLHandler *);    
        void Init();                    
        void StartThread(int iSpdNo);        
        void OrderHandlerTermination();
       
        // BGService with mutex
        inline void BGServiceMoveOutRcd(std::vector<FillObj>& lBFills, std::vector<SpdFillObj>& lBSpdFills, std::vector<CycleInfo>& lBCycleInfo, std::vector<Statistics>& lBStatistics, std::vector<PCEvent>& lBPCEvent, std::vector<EntryNumUpdateEvent>& lBEntryEvent)
        {
            if ((lFills.size() == 0) && (lSpdFills.size() == 0) && (lCycleInfo.size() == 0) && (lStatistics.size() == 0) && (lPCEvent.size() == 0) && (lEntryNumUpdateEvent.size() == 0))
            return;

            DBG->LogPrint(0, "INFO: Moveout records.");
            lBFills.clear();
            lBSpdFills.clear();
            lBCycleInfo.clear();
            lBStatistics.clear();
            lBPCEvent.clear();
            lBEntryEvent.clear();

            {std::lock_guard<std::mutex> lock(oOdrHdlerLock);
            if (lFills.size() > 0)
            {
            for (FillObj cFillObj : lFills)  // shallow copy of the class
                lBFills.push_back(cFillObj);
            lFills.clear();
            }

            if (lSpdFills.size() > 0)
            {
            for (SpdFillObj cSpdFillObj : lSpdFills)
                lBSpdFills.push_back(cSpdFillObj);
            lSpdFills.clear();
            }

            if (lCycleInfo.size() > 0)
            {
            for (CycleInfo cCycleInfo : lCycleInfo)
                lBCycleInfo.push_back(cCycleInfo);
            lCycleInfo.clear();
            }

            if (lStatistics.size() > 0)
            {
            for (Statistics cStatistics : lStatistics)
                lBStatistics.push_back(cStatistics);
            lStatistics.clear();
            }

            if (lPCEvent.size() > 0)
            {
            for (PCEvent cPCEvent : lPCEvent)
                lBPCEvent.push_back(cPCEvent);
            lPCEvent.clear();
            }

            if (lEntryNumUpdateEvent.size() > 0)
            {
            for (EntryNumUpdateEvent cEntryEvent : lEntryNumUpdateEvent)
                lBEntryEvent.push_back(cEntryEvent);
            lEntryNumUpdateEvent.clear();
            }
            }
        }
        inline bool BGServiceGetAndResetAutoPositionSaveFlag()
        {
            {std::lock_guard<std::mutex> lock(oOdrHdlerLock);

                if(eOdrHdlStat == OdrHdlStat::Init) return false;
                if (true == bAutoPositionSaveFlag)
                {
                    bAutoPositionSaveFlag = false;
                    return true;
                }
                else
                    return false;
            }
        }
        inline void BGServiceGetPositionInfo(Spread& cSpd, Setting& cSet, std::vector<EntryInfo>& lEInfo, OdrHdlPara& cOHPara)  
        {
            {std::lock_guard<std::mutex> lock(oOdrHdlerLock);
            GetPositionInfo(cSpd, cSet,  lEInfo, cOHPara);
            }
        }         

        // public interface interface : no longer public 
        void GetOdrHdlPara(OdrHdlPara& cOdrPara);        
        bool GetSpdPara(Spread& cSpdOut);          
        void SetSpdPara(Spread& srcSpd);      
        bool SetSpdParaOnline(Spread& cSpd);
        void SetTimersInfo(Setting& cInfo);
        void SetSafeGuardInfo(Setting& eInfo);
        void SetCommInfo(Setting& eInfo);
        void SetMASchedule(Setting eInfo);
        void SetPauseFlag(bool bFlag);
        void ClearAllOrders();
        void ChangeStatusFromStopAllToStopInit();
        void SetMA(double dLegMA[]);
        void SetMA();
        void ResetTodayClosedPL();
        void ResetLargeOpenLossFlag();
        void DisableInitMACal();
        void PublicSetWarnEvent(WarnEvent eEvent);
        void PrintOrderStatus();
        void PrintHoldingAndOrderQtyCheck();        
        void GetPositionInfo(Spread& cSpd, Setting& cSet, std::vector<EntryInfo>& lEInfo, OdrHdlPara& cOHPara);
        bool SavePosition(SaveTp eSaveTp);       
        void RetrievePosition(SaveTp eSaveTp);       
      
        // Check
        bool IsExchangeOpen(double dPreExChangeCloseTimer);
        bool IsTherePositionToCancel();

        // Misc
        int GetFirstPCNEntry();
        int GetFirstPCPEntry();
        int GetExchangeIndex(const std::string& sExchange, std::vector<ExchangeStatus>& lExStatus);

    private:
        void OdrHandleThreadRun(int);

        // orderHandler
        void OrderHandlerOneSecTimerMsgProc();  
        void OrderHandlerStartMsgProc(); 
        void OrderHandlerManualSlowCLMsgProc(double dClWinSize);
        void OrderHandlerBBOExitMsgProc();
        void OrderHandlerCfgMsgProc(Msg& cRcvMsg);
        void OrderHandlerSetEntryShiftMsgProc(Msg& cRcvMsg);
        void HandleFillEvent(FillObj& cFillObj);
        void HandleFillForInitOrder(FillObj& cFillObj);
        void HandleFillForExitOrder(FillObj& cFillObj);
        void HandlerPositionFlattenFill();
        void AdjustOrderPrice();
        void UpdateAnInitSpdOdrPrice(int iOId);
        void UpdateAnExitSpdOdrPrice(int iOId);
        void UpdateAnBBOExitOdrPrice(int iOId);
        bool DeleteAllInitOrdersInDelayMode();
        bool DeleteAllExitOrdersInDelayMode();
        bool DeleteAllOrdersInDelayMode();

        bool DeleteAllInitWorkLegOdrInDelayMode();
        void ClearTimeOutDelayDeleteOdrs();
        void AssignNormalSpdOrders();
        void AssignBBOExitOdr();
        void AssignHedgeSpdOrders();
        bool PlaceInitOdr(int iEntry, int iOdrQ);
        bool PlaceExitOdr(int iEntry, int iExitQty);
        void PlaceBBOExitOdr();
        bool PlaceInitHedgeLegOdr(int iEId, int iLegId);
        bool PlaceExitHedgeLegOdr(int iEId, int iLegId);
        void OdrValidCheck();
        void StartStopTradeTimeCheck();
        void TodaySettlementTimeCheck();
        bool OdrRollOverCheck(int iEntrySign);
        void InitMACal();
        void CancelPositions();


        // api        
        void APIReload();       
        void APIPrcThreadRun();
        void APIOdrThreadRun();
        void HandlerPrcUpdate(MsgPrc& cMsgPrc);
        void APIOnOrderFillData(FillObj& cFillObj);
        void APIOnOrderDeleted(const std::string& sSiteOrderKey, int delQty);
        void APIOnOrderActionRejected(const std::string& sSiteOrderKey, const std::string& sRejAction, const std::string& sRejectMessage);
        bool UpdateAnOrder_Price(const std::string& sSiteKey, const std::string& sOdrP, int iLeg);
        std::string SendAnOrder(SpdOdr& cSpdOdr);
        void DeleteAnOrder(const std::string& sSiteKey);
        void DeleteAllOrders();

     
        // communications
        void SndRegToConsoleAndMonitor();
        void SndMsgToMonitor(const std::string&);      
        std::string EncodeRegMsg();
        void SndSpdFillMsg(SpdFillObj&);
        void SndCloseMsg();
        bool DecodeMsg(Msg& cMsg, std::string& sRcv);

        // misc 
        void ResetEntryInfoList();
        void SetExitPool(); 
        void SetWarnEvent(WarnEvent);
        void AddNewFill(int iEId, int iLeg, int iQty, double dPrc);
        void SetSpdFill(SpdOdr& cSpdOdr);
        void UpdateOdrHandlerStateForEmpltyHolding();
        void UpdateSpreadPrice();
        void UpdatePCFlagForEntries();
        void UpdateEntryInfoPrice();
        void UpdateEntryInfoPrice(int iEId);
        //void UpdatePrcQtyLadder(int iLeg);
        void UpdateHoldingInfoOnFill(FillObj& cFillObj);
        void UpdatePL();
        void UpdatePLForRollOver(int iRQty[]);
        void UpdateCycleInfo(CycleInfo& cCycInfo);
        int GetWLegForFlatten();
        int GetEntryForExit(int iEntrySign);
        int GetEntryForExit_RollOver(int iEntrySign);
        int GetEntryForInit(int iEntrySign);
        int GetEntryForFastCut(int iEntrySign);
        int GetSumOfEntryPositionOnEntrySign(int iEntrySign, int iLegId);
        int GetEntrySignOnHolding();
        int GetEIdOnEntry(int iEntry);
        int GetIdOfOrder(const std::string& sSitekey, OdrTp eOdrTp);
        double GetDistance(double dDev);
        int GetValidEntryNum();
        double GetSpdQty(int iQty[]);
        double GetTotalAbsSpdQty();
        double GetCurrentWinSize();
        int GetFirstValidEntryForCancellation(int iEntrySign);
        void ShowOdrStatus(int iOId, SpdOdr& cSpdOdr, OdrTp eOdrTp);
        void ShowEntryInfo();
        void ShowOdrAndEntryStatus();
      
        // calculations
        double CalculateSpdPrice();
        double CalculateInstruPrice(int iLeg);
        double CalculateEntryInitSpdPrc(int iEntry);
        double CalculateEntryExitSpdPrc(int iEntry);
        double CalculateExitSpdOrderPrice(int iEntry);
        void CalculateAvHedgeDuration(double dHedgeStartTime, int iLegId);
        void CalculateExpectedFillPrice(int iEId, OdrTp eOdrTp);
        int CalculateWLegOdrQ(int iEId, OdrTp eOdrTp);
        int CalculateHLegOdrQ(int iEId, int iLegId, OdrTp eOdrTp);
        std::string CalculateLegPrcForBBOEixt(int iLegId, int iOdrQ);
        std::string CalculateHedgeLegOdrPrc(int iLegId, int iNewOrderQty, PricingTp eTp);
        std::string CalcualteInitWorkLegOdrPrc(int iLegId, int iEId, int iOdrQ, PricingTp eTp);
        std::string CalcualteExitWorkLegOdrPrc(int iLegId, int iEId, int iOdrQ, PricingTp eTp);
        double CalculateAvSpdFillPrice(double dPrc[]);
        void CalculateMAPrice();
        double CalculatePotentailPL();
        double CalculateTheoreticWLegPrcForEntry(int iWLeg, double dSpdPrc, int iSpdOrderQy, int iWLegQty);
    
       
        // Check
        bool IsItReadyToCalculateSpreadPrice();
        bool IsEveryOrderHedged();
        bool IsThereHedgeInitOrderOnEntry(int iEntry);
        bool IsThereHedgeExitOrderOnEntry(int iEntry);
        bool IsThereAnyWorkingInitOdr();
        bool IsThereOpenPosition();
        bool IsThereOdrOnSign(int iSign);
        bool IsEntryPriceInQuoteRange(double dLegP, int iLegQty);
        bool IsExitPriceInQuoteRange(double dLegP, int iLegQty);
        bool IsEntryInQuoteRangeForExit(int iEntry);
        bool IsThereInitOdrOnEntry(int iEntry);
        bool IsThereExitOdrOnEntry(int iEntry);
        bool IsSafeGuardCheckReasonable();
        bool IsPointValueValid();
        bool IsContractCorrect();

        // Risk Management
        void InCycleExitCheck();
        void InCycleLargeOpenLossCheck();
        void MacroRiskCheck();
        void MaxEntryCheck();
        void EntryNumAdjustOnRiskLimit();
        bool PositionCheck(bool bDbgEnabled);
        bool OrderSizeCheck(SpdOdr& cSpdOdr);
        void DailyPriceLimitCheck();
        void IlliquidCheck();
        bool FillSignCheck(FillObj& cFillObj);
        void StopAllTrading(const std::string& sDespString, bool bSetEvent);
        void StopInitOrder(const std::string& sDespString);


};


#endif