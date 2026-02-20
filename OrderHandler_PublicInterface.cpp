#include "OrderHandler.h"
       


// GET: order handler para
void OrderHandler::GetOdrHdlPara(OdrHdlPara& cOdrPara)
{ 
       // general parameters
    cOdrPara.sStratSerialCode = sStratSerialCode;
    cOdrPara.iOdrHdlPort = iOdrHdlPort;
    cOdrPara.cTodaySettleTime = cTodaySettleTime;              
    cOdrPara.iLegN = iLegN;
    cOdrPara.bLargeOpenLoss = bLargeOpenLoss;
    cOdrPara.eExitTp = eExitTp;
    cOdrPara.eOdrHdlStat = eOdrHdlStat;
    cOdrPara.eWarnEvent = eWarnEvent;

    // flags
    cOdrPara.bMAValid = bMAValid;
    cOdrPara.bPauseFlag = bPauseFlag;
    cOdrPara.bWaitForManualFlatten = bWaitForManualFlatten;
    cOdrPara.bHungFlag = bHungFlag;
    cOdrPara.bCutlossFailFlag = bCutlossFailFlag;
    cOdrPara.bILLiquidFlag = bILLiquidFlag;             
    cOdrPara.bExchangeOpenFlag = bExchangeOpenFlag;
    cOdrPara.bInitMACalFlag = bInitMACalFlag;
    cOdrPara.bPositionCancelFlag = bPositionCancelFlag;
    cOdrPara.eExitTp = eExitTp;

    // time                
    cOdrPara.cDelAllTime = cDelAllTime;
    cOdrPara.cFinalCutTime = cFinalCutTime;
    cOdrPara.iSysSecondCounter = iSysSecondCounter;
    cOdrPara.iIlliquidCounter = iIlliquidCounter;
    
}


// GET: spread parameters
bool OrderHandler::GetSpdPara(Spread& cSpdOut)
{   
    if (eOdrHdlStat == OdrHdlStat::Init) return false;

    // parameters for the specific trade strategy, provided by user
    cSpdOut.sSpdName = cSpread.sSpdName;
    cSpdOut.sDefaultTraderId = cSpread.sDefaultTraderId;
    cSpdOut.sAccount = cSpread.sAccount;
    cSpdOut.sTraderId = cSpread.sTraderId;
    cSpdOut.dWinSize = cSpread.dWinSize;          // Moving Aerverage period, in minute   
    cSpdOut.dDeviation = cSpread.dDeviation;            // Statisitics deviation of moving average   

    cSpdOut.iWLegId = cSpread.iWLegId;            // Statisitics deviation of moving average   
    cSpdOut.dRiskLimitMult = cSpread.dRiskLimitMult;
    cSpdOut.dLossLimitMult = cSpread.dLossLimitMult;
    cSpdOut.dOutRangeDelTimer = cSpread.dOutRangeDelTimer;

    cSpdOut.iMaxEntry = cSpread.iMaxEntry;             
    cSpdOut.dRiskLimit = cSpread.dRiskLimit;

    cSpdOut.dCLWinSize = cSpread.dCLWinSize;
    cSpdOut.bExitBBO = cSpread.bExitBBO;  
    cSpdOut.dPreExchangeCloseTimer = cSpread.dPreExchangeCloseTimer;                             

    // live para
    cSpdOut.dAskP = cSpread.dAskP;             
    cSpdOut.dBidP = cSpread.dBidP;              
    cSpdOut.dSpdP = cSpread.dSpdP;

    // spread PL       
    cSpdOut.iCycleNo = cSpread.iCycleNo;
    cSpdOut.cCycleStartTime = cSpread.cCycleStartTime;
    cSpdOut.dLastSpdQty = cSpread.dLastSpdQty;

    cSpdOut.dCycleOpenPL = cSpread.dCycleOpenPL;
    cSpdOut.dCycleClosedPL = cSpread.dCycleClosedPL;
    cSpdOut.dCycleClosedCost = cSpread.dCycleClosedCost;
    cSpdOut.dCyclePotentialPL = cSpread.dCyclePotentialPL;
    cSpdOut.dCycleSlippage = cSpread.dCycleSlippage;

    cSpdOut.dOpenLossLimit = cSpread.dOpenLossLimit;
    cSpdOut.dTodayOutCyclePL = cSpread.dTodayOutCyclePL;
    cSpdOut.dTodayMaxProfit = cSpread.dTodayMaxProfit;

    cSpdOut.iAutoExitStageId = cSpread.iAutoExitStageId;
    cSpdOut.dAutoExitWinSize = cSpread.dAutoExitWinSize;
    
    cSpdOut.dLastCLWinSize = cSpread.dLastCLWinSize;
    cSpdOut.dCLWinSize_LIVE = cSpread.dCLWinSize_LIVE;

    cSpdOut.dPEntryShift = cSpread.dPEntryShift;
    cSpdOut.dNEntryShift = cSpread.dNEntryShift;

    // get legs
    cSpdOut.cLegs.clear();
    for(SpreadLeg cLeg : cSpread.cLegs)
        cSpdOut.cLegs.push_back(cLeg);
    return true;
   
}


// SET: spread parameters
void OrderHandler::SetSpdPara(Spread& srcSpd)
{
   
    // parameters for the specific trade strategy, provided by user
    cSpread.sSpdName = srcSpd.sSpdName;
    cSpread.sDefaultTraderId = srcSpd.sDefaultTraderId;
    cSpread.sAccount = srcSpd.sAccount;
    cSpread.sTraderId = srcSpd.sTraderId;
    cSpread.iMaxEntry = srcSpd.iMaxEntry;
    cSpread.dWinSize = srcSpd.dWinSize;          // Moving Aerverage period, in minute                      
    cSpread.dDeviation = srcSpd.dDeviation;      // Statisitics deviation of moving average  
    cSpread.iWLegId = srcSpd.iWLegId;          
    cSpread.dRiskLimitMult = srcSpd.dRiskLimitMult;
    cSpread.dLossLimitMult = srcSpd.dLossLimitMult;
    cSpread.dRiskLimit = srcSpd.dRiskLimit;               

    cSpread.dOutRangeDelTimer = srcSpd.dOutRangeDelTimer; 
    cSpread.dPreExchangeCloseTimer = srcSpd.dPreExchangeCloseTimer;

    cSpread.dCLWinSize = srcSpd.dCLWinSize;
    cSpread.bExitBBO = srcSpd.bExitBBO; 

    // spread legs
    cSpread.cLegs.clear();
    for (SpreadLeg cLeg : srcSpd.cLegs)
    {
        cSpread.cLegs.push_back(cLeg);
    }
   
}

// SET: live set spread parameters
bool OrderHandler::SetSpdParaOnline(Spread& cSpd)
{
    
        // if there is position
        if ((true == IsThereOpenPosition()) && (cSpd.iMaxEntry != cSpread.iMaxEntry))
        { DBG->LogPrint(0, "INFO: Can not update MaxEntry since there is still positions for exiting."); return false; }

        // set partial spread parameters
        cSpread.sDefaultTraderId = cSpd.sDefaultTraderId;
        cSpread.sAccount = cSpd.sAccount;
        cSpread.sTraderId = cSpd.sTraderId;
        cSpread.dWinSize = cSpd.dWinSize;
        cSpread.dDeviation = cSpd.dDeviation;
        cSpread.iWLegId = cSpd.iWLegId;

        cSpread.dOutRangeDelTimer = cSpd.dOutRangeDelTimer;
        cSpread.dRiskLimitMult = cSpd.dRiskLimitMult;
        cSpread.dLossLimitMult = cSpd.dLossLimitMult;
        
        cSpread.dRiskLimit = cSpd.dRiskLimit;               
        cSpread.dPreExchangeCloseTimer = cSpd.dPreExchangeCloseTimer;

        cSpread.dCLWinSize = cSpd.dCLWinSize;
        cSpread.bExitBBO = cSpd.bExitBBO;

        for (int i = 0; i < iLegN; i++)
        {                    
            cSpread.cLegs[i].iPayUp = cSpd.cLegs[i].iPayUp;
            cSpread.cLegs[i].iEntryQD = cSpd.cLegs[i].iEntryQD;
            cSpread.cLegs[i].iExitQD = cSpd.cLegs[i].iExitQD;
            cSpread.cLegs[i].iEntryRange = cSpd.cLegs[i].iEntryRange;
            cSpread.cLegs[i].dVolMult = cSpd.cLegs[i].dVolMult;                   
            cSpread.cLegs[i].dCost = cSpd.cLegs[i].dCost;
            cSpread.cLegs[i].iMMThr = cSpd.cLegs[i].iMMThr;
            cSpread.cLegs[i].iOMMThr = cSpd.cLegs[i].iOMMThr;
            cSpread.cLegs[i].iIlliquidThr = cSpd.cLegs[i].iIlliquidThr;
            cSpread.cLegs[i].dDailyLimit = cSpd.cLegs[i].dDailyLimit;

            cSpread.cLegs[i].cExchangeCloseTime1.iValid = cSpd.cLegs[i].cExchangeCloseTime1.iValid;
            cSpread.cLegs[i].cExchangeCloseTime1.cStartTime = cSpd.cLegs[i].cExchangeCloseTime1.cStartTime;
            cSpread.cLegs[i].cExchangeCloseTime1.cEndTime = cSpd.cLegs[i].cExchangeCloseTime1.cEndTime;

            cSpread.cLegs[i].cExchangeCloseTime2.iValid = cSpd.cLegs[i].cExchangeCloseTime2.iValid;
            cSpread.cLegs[i].cExchangeCloseTime2.cStartTime = cSpd.cLegs[i].cExchangeCloseTime2.cStartTime;
            cSpread.cLegs[i].cExchangeCloseTime2.cEndTime = cSpd.cLegs[i].cExchangeCloseTime2.cEndTime;
        }

        // update the entry info
        for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
        {
            for (int iLeg = 0; iLeg < iLegN; iLeg++)
            {
                lEntryInfo[iEId].iOdrQ[iLeg] = cSpread.cLegs[iLeg].iRatio * lEntryInfo[iEId].iSpdQty;
            }
        }

        if (cSpd.iMaxEntry != cSpread.iMaxEntry) 
        {
            DBG->LogPrint(0, "INFO: OldMaxEntry=" + std::to_string(cSpread.iMaxEntry)
                        + ", NewMaxEntry=" +  std::to_string(cSpd.iMaxEntry));
            cSpread.iMaxEntry = cSpd.iMaxEntry;                 
            ResetEntryInfoList();
        }

        // log
        DBG->LogPrint(0, "INFO: Set the Spread Para on line.");
        DBG->LogPrintSpreadSpec(cSpread);
        return true;   
}

// SET:
void OrderHandler::SetTimersInfo(Setting& cInfo)
{
      
        cSetting.bAutoStartEnabled = cInfo.bAutoStartEnabled;
        cSetting.bAutoEndEnabled = cInfo.bAutoEndEnabled;

        cSetting.cAutoStartTime = cInfo.cAutoStartTime;
        cSetting.cAutoEndTime = cInfo.cAutoEndTime;

        cSetting.sAutoStartWeekdayDft = cInfo.sAutoStartWeekdayDft;
        cSetting.sAutoStartSundayDft = cInfo.sAutoStartSundayDft;
        cSetting.sAutoStopWeekdayDft = cInfo.sAutoStopWeekdayDft;
        cSetting.sAutoStopSundayDft = cInfo.sAutoStopSundayDft;

        cSetting.sInitMACalWeedayDft = cInfo.sInitMACalWeedayDft;
        cSetting.sInitMACalSundayDft = cInfo.sInitMACalSundayDft;

        cSetting.bInitMACalEnabled = cInfo.bInitMACalEnabled;
        cSetting.cInitMAStartTime = cInfo.cInitMAStartTime;
        cSetting.cInitMAEndTime = cInfo.cInitMAEndTime;

        if ((cSetting.bInitMACalEnabled != cInfo.bInitMACalEnabled))
        {
            for (int iLegId = 0; iLegId < iLegN; iLegId++)
                cSpread.cLegs[iLegId].cInitMACalculator.Reset();
            DBG->LogPrint(0, "SetTimersInfo::cInitMACalculator is Reset.");
        }

        // settlement time              
        std::string sOldSettleTime = cCmm->timeToHHMMSS(cSetting.cSettleTime);
        std::string sNewSettleTime = cCmm->timeToHHMMSS(cInfo.cSettleTime);
        if (sOldSettleTime!=sNewSettleTime)
        {
            cTodaySettleTime = cCmm->GetTodaySettlementTime(cInfo.cSettleTime);
            DBG->LogPrint(0, "INFO: Settlement time changed, today settlement time changed to " + cCmm->timeToString(cTodaySettleTime));
        }
        cSetting.bSettleEnabled = cInfo.bSettleEnabled;
        cSetting.cSettleTime = cInfo.cSettleTime;
   
}

// SET: manual safeguard parameters
void OrderHandler::SetSafeGuardInfo(Setting& eInfo)
{
     
        cSetting.bSafeGuardEnabled = eInfo.bSafeGuardEnabled;
        cSetting.iMaxSpdPosition = eInfo.iMaxSpdPosition;
        cSetting.iMaxSpdOdrSize = eInfo.iMaxSpdOdrSize;
        cSetting.dMaxTotalLoss = eInfo.dMaxTotalLoss;
    
}

// SET: communication
void OrderHandler::SetCommInfo(Setting& eInfo)
{
     
        cSetting.bCommEnabled = eInfo.bCommEnabled;        
        cSetting.sZTMIpAddr = eInfo.sZTMIpAddr;
        cSetting.iZTMPort = eInfo.iZTMPort;            
    
}

// SET: communication
void OrderHandler::SetMASchedule(Setting eInfo)
{
   
        cSetting.lMASch_StopInit.clear();
        for (int i = 0; i < eInfo.lMASch_StopInit.size(); i++)
        {
            MASchedule cS;
            cS.dTimeMin = eInfo.lMASch_StopInit[i].dTimeMin;
            cS.dWinSizeMlt = eInfo.lMASch_StopInit[i].dWinSizeMlt;
            cSetting.lMASch_StopInit.push_back(cS);
        }
}

// SET: Pause
void OrderHandler::SetPauseFlag(bool bFlag)
{
        DBG->LogPrint(0, "SetPauseFlag=" + cCmm->boolToString(bFlag));
        if (true == bFlag)
        {
            bPauseFlag = true;
            DBG->LogPrint(0, "Order Placement is disabled.");
            DeleteAllOrdersInDelayMode();
        }
        else
        {
            bPauseFlag = false;          
            DBG->LogPrint(0, "INFO: Order Placement is resumed. State" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));                    
        }
    
}

// SET: Clear Orders
void OrderHandler::ClearAllOrders()
{
   
        DeleteAllOrders();

        DBG->LogPrint(0, "INFO: DeleteAllOrders(): All orders are deleted for Process=" + sStratSerialCode);
        cDelAllTime = time(0);

        lInitSpdOdr.clear();
        lExitSpdOdr.clear();
   
}

// SET: Clear Orders
void OrderHandler::ChangeStatusFromStopAllToStopInit()
{
   
        if (eOdrHdlStat == OdrHdlStat::StopAll)
            eOdrHdlStat = OdrHdlStat::StopInit;
    
}

// SET: moving average price
void OrderHandler::SetMA(double dLegMA[])
{
    try
    {
         
            // check the validity of price
            for (int i = 0; i < iLegN; i++)
            {
                if (dLegMA[i] == INVALID_DECIMAL)
                { DBG->LogPrintErr("SetMA::Invalid price for legId=" + i); return; }
            }


            for (int i = 0; i < iLegN; i++)
            {
                cSpread.cLegs[i].dMaP = dLegMA[i];
                cSpread.cLegs[i].dRealMaP = dLegMA[i];
            }
            bMAValid = true;

            // update the status 
            UpdateEntryInfoPrice();

            DBG->LogPrint(0, "INFO: SetMAWinPara() MaP=" + std::to_string(cSpread.GetSpdMaP()) + ", LegMA=" + cCmm->arrayToString(dLegMA, iLegN));
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("SetMA():" + std::string(cE.what())); }
}
void OrderHandler::SetMA()
{
    try
    {
         
        for (int i = 0; i < iLegN; i++)
        {
            cSpread.cLegs[i].dMaP = cSpread.cLegs[i].dTheoreticPrc;
            cSpread.cLegs[i].dRealMaP = cSpread.cLegs[i].dTheoreticPrc;
        }
        bMAValid = true;

        // update the status 
        UpdateEntryInfoPrice();

        DBG->LogPrint(0, "INFO: SetMAWinPara() as its theoretical price, MaP=" + std::to_string(cSpread.GetSpdMaP()) + ", SpdP=" + std::to_string(cSpread.dSpdP));
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("SetMA():" + std::string(cE.what())); }
}

// RESET: today PL
void OrderHandler::ResetTodayClosedPL()
{
    
        cSpread.dTodayOutCyclePL = 0;
        cSpread.dTodayMaxProfit = 0;
        DBG->LogPrint(0, "Today's PL is reset");
  
}

// RESET cutloss status
void OrderHandler::ResetLargeOpenLossFlag()
{
   
        bLargeOpenLoss = false;
        DBG->LogPrint(0, "INFO: iCutLossEntrySign is reset.");
    
}

// RESET: DisableInitMACal
void OrderHandler::DisableInitMACal()
{
    
        cSetting.bInitMACalEnabled = false;
        bInitMACalFlag = false;
        DBG->LogPrint(0, "INFO: InitMACal is disabled.");
    
}

// RESET: sound event
void OrderHandler::PublicSetWarnEvent(WarnEvent eEvent)
{
     
        if ((eWarnEvent == WarnEvent::CutLossFail) && (eEvent == WarnEvent::Invalid))
        {
            bCutlossFailFlag = false;  // clear cutloss fail flag
            DBG->LogPrint(0, "INFO: PublicSetWarnEvent: bCutlossFailFlag is reset to false.");
        }
        eWarnEvent = eEvent;
    
}

// DBG: print order status
void OrderHandler::PrintOrderStatus()
{
     
        ShowOdrAndEntryStatus();
        ShowEntryInfo();
   
}

// DBG: Check Holdings
void OrderHandler::PrintHoldingAndOrderQtyCheck()
{
   
        DBG->LogPrint(0, "------------------ Order and Holding Check ---------------------");
        PositionCheck(true);
    
}

// Position: Get Position Info
void OrderHandler::GetPositionInfo(Spread& cSpd, Setting& cSet, std::vector<EntryInfo>& lEInfo, OdrHdlPara& cOHPara)
{   
    
    // spread parameters
    cSpd.sSpdName = cSpread.sSpdName;
    cSpd.iMaxEntry = cSpread.iMaxEntry;               
    cSpd.iCycleNo = cSpread.iCycleNo;
    cSpd.cCycleStartTime = cSpread.cCycleStartTime;
    cSpd.dLastSpdQty = cSpread.dLastSpdQty;
    cSpd.dCycleOpenPL = cSpread.dCycleOpenPL;
    cSpd.dCycleClosedPL = cSpread.dCycleClosedPL;
    cSpd.dCycleClosedCost = cSpread.dCycleClosedCost;
    cSpd.dCyclePotentialPL = cSpread.dCyclePotentialPL;
    cSpd.dCycleSlippage = cSpread.dCycleSlippage;
    cSpd.dOpenLossLimit = cSpread.dOpenLossLimit;
    cSpd.dTodayOutCyclePL = cSpread.dTodayOutCyclePL;
    cSpd.dTodayMaxProfit = cSpread.dTodayMaxProfit;
    cSpd.iAutoExitStageId = cSpread.iAutoExitStageId;
    cSpd.dAutoExitWinSize = cSpread.dAutoExitWinSize;

    // setting parameters
    cSet.bAutoStartEnabled = cSetting.bAutoStartEnabled;
    cSet.bAutoEndEnabled = cSetting.bAutoEndEnabled;
    cSet.cAutoStartTime = cSetting.cAutoStartTime;
    cSet.cAutoEndTime = cSetting.cAutoEndTime;
    cSet.bInitMACalEnabled = cSetting.bInitMACalEnabled;
    cSet.cInitMAStartTime = cSetting.cInitMAStartTime;
    cSet.cInitMAEndTime = cSetting.cInitMAEndTime;

    // OrderHandlerPara
    cOHPara.eOdrHdlStat = eOdrHdlStat;
    cOHPara.eMaType = eMaType;
    cOHPara.bMAValid = bMAValid;
    cOHPara.bPauseFlag = bPauseFlag;
    cOHPara.bHungFlag = bHungFlag;
    cOHPara.bLargeOpenLoss = bLargeOpenLoss;

    // spread legs
    cSpd.cLegs.clear();
    for (int i = 0; i < cSpread.cLegs.size(); i++)
    {
        SpreadLeg cLeg;
        cLeg.dMaP = cSpread.cLegs[i].dMaP;
        cLeg.dRealMaP = cSpread.cLegs[i].dRealMaP;

        cLeg.iTotalBuyQty = cSpread.cLegs[i].iTotalBuyQty;
        cLeg.iTotalSellQty = cSpread.cLegs[i].iTotalSellQty;
        cLeg.dAvBuyPrice = cSpread.cLegs[i].dAvBuyPrice;
        cLeg.dAvSellPrice = cSpread.cLegs[i].dAvSellPrice;

        cLeg.iOpenBuyQ = cSpread.cLegs[i].iOpenBuyQ;
        cLeg.iOpenSellQ = cSpread.cLegs[i].iOpenSellQ;
        cLeg.dOpenAvBuyP = cSpread.cLegs[i].dOpenAvBuyP;
        cLeg.dOpenAvSellP = cSpread.cLegs[i].dOpenAvSellP;

        cLeg.dTickSize = cSpread.cLegs[i].dTickSize;
        cLeg.dPointValue = cSpread.cLegs[i].dPointValue;
        cLeg.dSettleP = cSpread.cLegs[i].dSettleP;

        cLeg.dBidP = cSpread.cLegs[i].dBidP;
        cLeg.dAskP = cSpread.cLegs[i].dAskP;
        cLeg.iBidQ = cSpread.cLegs[i].iBidQ;
        cLeg.iAskQ = cSpread.cLegs[i].iAskQ;
        
        cSpd.cLegs.push_back(cLeg);
    }

    // entryinfo
    lEInfo.clear();
    for (int i = 0; i < lEntryInfo.size(); i++)
    {
        EntryInfo cEI;
        cEI.iEntry = lEntryInfo[i].iEntry;
        for (int iLegId = 0; iLegId < cSpread.cLegs.size(); iLegId++)
        {
            cEI.iHold[iLegId] = lEntryInfo[i].iHold[iLegId];
        }
        lEInfo.push_back(cEI);
    }
   
}
        

// Position: Save
bool OrderHandler::SavePosition(SaveTp eSaveTp)
{
   
    if ((eOdrHdlStat == OdrHdlStat::Loaded) || (eOdrHdlStat == OdrHdlStat::Init))
    { DBG->LogPrint(0, "INFO: position will not be saved for eOdrHdlStat::" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)); return false; }
    DBG->LogPrint(0, "Save Position ....");

    OdrHdlPara cOdrHdlParaCopy;
    GetOdrHdlPara(cOdrHdlParaCopy);
    if (true == cDBSQLHandler->SavePosition(cSpread, cSetting, lEntryInfo, cOdrHdlParaCopy, eSaveTp))
    { DBG->LogPrint(0, "Position is successfully saved."); return true; }
    else
    { DBG->LogPrint(0, "Fail to save the Position."); return false; }
    
}

// Position: Retrieve
void OrderHandler::RetrievePosition(SaveTp eSaveTp)
{
    try
    {
        
            DBG->LogPrint(0, "Retrieve Position ....");

            bPositionLoadingFlag = true;

            OdrHdlPara cOdrHdlPara;
            time_t cSaveTime = cDBSQLHandler->RetrievePosition(cSpread.sSpdName, cSpread, cSetting, lEntryInfo, cOdrHdlPara, eSaveTp);
            if (cSaveTime == 0)
            { DBG->LogPrint(0, "Fail to retrieve position."); bPositionLoadingFlag = false; return; }

            bMAValid = cOdrHdlPara.bMAValid;
            bHungFlag = cOdrHdlPara.bHungFlag;
            bLargeOpenLoss = cOdrHdlPara.bLargeOpenLoss;

            // correct current status
            if (cOdrHdlPara.eOdrHdlStat != OdrHdlStat::StopAll)
                eOdrHdlStat = cOdrHdlPara.eOdrHdlStat;
            else
                eOdrHdlStat = OdrHdlStat::StopInit;


            if (cOdrHdlPara.eMaType != MaType::CutMA)
                eMaType = cOdrHdlPara.eMaType;
            else
                eMaType = MaType::NormalMA;

            for (int i = 0; i < cSpread.cLegs.size(); i++)
            {
                if (cSpread.cLegs[i].bPriceValid == false)
                {
                    cSpread.cLegs[i].dTheoreticPrc = (cSpread.cLegs[i].dBidP + cSpread.cLegs[i].dAskP) / 2;
                    DBG->LogPrint(0, "Position Saving: No Valid Price, use the mid market price as theoretical one.");
                }
                iHoldNum[i] = cSpread.cLegs[i].iTotalBuyQty - cSpread.cLegs[i].iTotalSellQty;
            }

            EntryNumAdjustOnRiskLimit();
            UpdatePL();
            UpdateSpreadPrice();

            DBG->LogPrint(0, "Position is successfully retrieved, bAutoStartEnabled=" + cSetting.bAutoStartEnabled);

            auto cDuration = time(0) - cSaveTime;
            if (cDuration > 1800)  // half an hour
            {
                SetPauseFlag(true);
                DBG->LogPrint(0, "Warning: the position record is too old, system is paused.");
            }
            else
                DBG->LogPrint(0, "Position loaded");

            // no matter what pause flag was, always set it as pause for position loading.
            bPauseFlag = true;
            if (cSetting.bAutoStartEnabled == true)
            {
                if (cSetting.cAutoStartTime < time(0))
                {
                    cSetting.bAutoStartEnabled = false;
                    DBG->LogPrint(0, "Set bAutoStartEnabled to false. cSetting.cAutoStartTime=" + cCmm->timeToString(cSetting.cAutoStartTime) + 
                        ", CurTime=" + cCmm->timeToString(time(0)));
                }
            }

            bPositionLoadingFlag = false;
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("RetrievePosition" + std::string(cE.what())); }
    bPositionLoadingFlag = false;
}
