#include "OrderHandler.h"


// CL: In cycle exit check
void OrderHandler::InCycleExitCheck()
{
    try
    {

        // check positions
        if (false == IsThereOpenPosition()) return;
        if ((eOdrHdlStat != OdrHdlStat::WorkInit) && (eOdrHdlStat != OdrHdlStat::StopInit)) return;

        // check time            
        switch (eExitTp)
        {
            case ExitType::NormalExit:
            case ExitType::SlowCutLoss:
                InCycleLargeOpenLossCheck();
                break;

            case ExitType::BBOExit:
                break;
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("InCycleExitCheck():" + std::string(cE.what()) ); }
}

void OrderHandler::InCycleLargeOpenLossCheck()
{
    try
    {
        if (cSpread.dCycleOpenPL >= 0) return;
        if (false == IsEveryOrderHedged()) return;
        if (bExchangeOpenFlag == false) return;
        if (bLargeOpenLoss == true) return;

        // if the loss is too big, then it will not cut loss and only trigger cutloss fail
        if (abs(cSpread.dCycleOpenPL) > cSpread.dOpenLossLimit)
        {
            bLargeOpenLoss = true;
            SetPauseFlag(true);
            SetWarnEvent(WarnEvent::LargeOpenLoss);
            //StopInitOrder("LargeOpenLoss", true, WarnEvent::LargeOpenLoss);              
            DBG->LogPrint(0, "INFO: InCycleLargeOpenLossCheck, LargeOpenLoss, dCycleOpenPL=" + std::to_string(round(cSpread.dCycleOpenPL))
                + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
                + ", dOpenLossLimit=" + std::to_string(cSpread.dOpenLossLimit)
                + ", dRiskLimitMult=" + std::to_string(cSpread.dRiskLimitMult)
                + ", dLossLimitMult=" + std::to_string(cSpread.dLossLimitMult)
                + ", dSpdP=" + std::to_string(cSpread.dSpdP)
                + ", dMaP=" + std::to_string(cSpread.GetSpdMaP())
                + ", iEntrySign=" + std::to_string(cExitPool.iEntrySign)
                + ", iHoldNum=" + cCmm->arrayToString(iHoldNum, iLegN));
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("InCycleLargeOpenLossCheck():" + std::string(cE.what())); }
}

// Macro: Total process P/L and bad cycle number check
void OrderHandler::MacroRiskCheck()
{
    try
    {
        // get the current P/L        
        double dTotalPL = 0;
        for (int i = 0; i < iLegN; i++)
        {
            dTotalPL += cSpread.cLegs[i].dPL;
        }

        // stop initial trading check
        if (eOdrHdlStat == OdrHdlStat::WorkInit)
        {
            // safegurad reaonability check
            if (false == IsSafeGuardCheckReasonable())
            { StopInitOrder("SaveGuard Too Tight"); }
        }

        if (cSetting.bSafeGuardEnabled == true)
            return;

        // safe guard check
        if ((eOdrHdlStat == OdrHdlStat::WorkInit) || (eOdrHdlStat == OdrHdlStat::StopInit))
        {
            // position check
            for (int i = 0; i < iLegN; i++)
            {
                if (abs(iHoldNum[i]) > abs(cSetting.iMaxSpdPosition * cSpread.cLegs[i].iRatio))
                {
                    StopAllTrading("SafeGuard Position Check Fail", true);
                    DBG->LogPrintErr("Manual Position Check failed on LegId=" + std::to_string(i) +
                        ", iHoldNum=" + std::to_string(iHoldNum[i]) + ", ManualMaxPosition=" + std::to_string(cSetting.iMaxSpdPosition) +
                        ", Ratio=" + std::to_string(cSpread.cLegs[i].iRatio));
                    return;
                }
            }

            // in cycle check maximum PL check
            if (bPauseFlag == false)
            {
                // out cycle maximum PL check
                if ((dTotalPL < 0) && (abs(dTotalPL) > cSetting.dMaxTotalLoss))
                {
                    StopInitOrder("Safeguard Loss Limit Reached 2");
                    SetWarnEvent(WarnEvent::LargeOpenLoss);
                    SetPauseFlag(true);
                    DBG->LogPrint(0, "StopInit: Total Loss is abnormally high!!!! dMaxTotalLoss=" + std::to_string(cSetting.dMaxTotalLoss)
                            + ", dTotalPL=" + std::to_string(dTotalPL));
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("MacroRiskCheck():" + std::string(cE.what())); }
}

void OrderHandler::MaxEntryCheck()
{
    try
    {
        if (eOdrHdlStat != OdrHdlStat::WorkInit) return;

        // point value
        double dSpdPV = abs(cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt);
        if (0 == dSpdPV)
        { StopInitOrder("Point Value=0"); return; }

        if((cSpread.iWLegId >= iLegN) || (cSpread.iWLegId < 0))
        { StopInitOrder("Wrong WLegId=" + cSpread.iWLegId); return; }

        //
        int iMaxE = (int)round(cSpread.dRiskLimit / cSpread.dDeviation / cSpread.dRiskLimitMult / dSpdPV);
        if (iMaxE != cSpread.iMaxEntry)
            StopInitOrder("CorrectMaxE=" + std::to_string(iMaxE));
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("MaxEntryCheck:" + std::string(cE.what())); }
}

// adjust the entry number 
void OrderHandler::EntryNumAdjustOnRiskLimit()
{
    try
    {
        if (false == IsEveryOrderHedged()) return;

        // update today max profit
        double dTodayPL = cSpread.dTodayOutCyclePL + cSpread.dCycleClosedPL - cSpread.dCycleClosedCost;
        if (dTodayPL > cSpread.dTodayMaxProfit) cSpread.dTodayMaxProfit = dTodayPL;
        double dLossFromPeak = cSpread.dTodayMaxProfit - dTodayPL;
        double dSpdPV = abs(cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt);
        if (0 == dSpdPV) return;

        // available credit should never be less than zero
        double dAvailCredit = std::min(cSpread.dRiskLimit - dLossFromPeak, cSpread.dRiskLimit);
        if (cSpread.dCyclePotentialPL < 0)
            dAvailCredit = dAvailCredit - abs(cSpread.dCyclePotentialPL);
        if (dAvailCredit < 0)
        {
            if (eOdrHdlStat == OdrHdlStat::WorkInit)
            {
                StopInitOrder("Loss limit reached");
                std::string sDespString = "Loss limit is reached. dTodayMaxProfit=" + std::to_string(round(cSpread.dTodayMaxProfit*1e2)/1e2) +
                    ", dLossFromPeak=" + std::to_string(round(dLossFromPeak*1e2)/1e2) +
                    ", dRiskLimit=" + std::to_string(cSpread.dRiskLimit) +
                    ", dAvailCredit=" + std::to_string(dAvailCredit);
                DBG->LogPrint(0, sDespString);
            }
        }

        // change entry number: iEntryNum will be non-negative          
        int iEntryNum = (int)round(std::max((double)0, dAvailCredit) / (cSpread.dDeviation * cSpread.dRiskLimitMult) / dSpdPV);
        int iOldEntryNum = GetValidEntryNum();
        if (iEntryNum != iOldEntryNum)
        {
            if (iEntryNum > cSpread.iMaxEntry)
            {
                if (eOdrHdlStat == OdrHdlStat::WorkInit)
                {
                    StopInitOrder("EntryNum is Wrong");
                    DBG->LogPrintErr("EntryNumAdjustOnRiskLimit(): iEntryNum out of range. dRiskLimit=" + std::to_string(cSpread.dRiskLimit)
                        + ", iEntryNum=" + std::to_string(iEntryNum));
                }
                return;
            }

            for (int i = 0; i < lEntryInfo.size(); i++)
            {
                if (lEntryInfo[i].iPairId <= iEntryNum)
                    lEntryInfo[i].bEntryValid = true;
                else
                    lEntryInfo[i].bEntryValid = false;
            }
            DBG->LogPrint(0, "INFO: entry number change from " + std::to_string(iOldEntryNum) + " to " + std::to_string(iEntryNum)
                + ", dTodayMaxProfit=" + std::to_string(cSpread.dTodayMaxProfit)
                + ", dLossFromPeak=" + std::to_string(dLossFromPeak)
                + ", dRiskLimit=" + std::to_string(cSpread.dRiskLimit)
                + ", dAvailCredit=" + std::to_string(dAvailCredit)
                + ", dSpdPV=" + std::to_string(dSpdPV)
                + ", iEntryNum=" + std::to_string(iEntryNum));

            EntryNumUpdateEvent cEntryNumUpdateEvent;
            cEntryNumUpdateEvent.sSpdName = cSpread.sSpdName;
            cEntryNumUpdateEvent.cRcdTime = time(0);
            if (cSpread.cLegs[0].sExchange == "TTSIM")
                cEntryNumUpdateEvent.sExchange = "TTSIM";
            else
                cEntryNumUpdateEvent.sExchange = "LIVE";
            cEntryNumUpdateEvent.sHold = cCmm->arrayToString(iHoldNum, iLegN);

            cEntryNumUpdateEvent.iEntryNum = iEntryNum;
            cEntryNumUpdateEvent.iMaxEntry = cSpread.iMaxEntry;
            cEntryNumUpdateEvent.iPerEntryQty = 1;

            cEntryNumUpdateEvent.iPotentialSize = iPotentialSize;
            cEntryNumUpdateEvent.sResidualSize = cCmm->arrayToString(iResidualSize, iLegN);

            cEntryNumUpdateEvent.dRiskLimit = cSpread.dRiskLimit;
            cEntryNumUpdateEvent.dLossFromPeak = dLossFromPeak;
            cEntryNumUpdateEvent.dPotentialPL = cSpread.dCyclePotentialPL;

            lEntryNumUpdateEvent.push_back(cEntryNumUpdateEvent);
        }

        if ((eOdrHdlStat == OdrHdlStat::WorkInit) && (bPauseFlag == false))
        {
            iPotentialSize = iEntryNum;
            for (int k = 0; k < iLegN; k++)
            {
                iResidualSize[k] = 0;
                for (int i = 0; i < lEntryInfo.size(); i++)
                {
                    if ((false == lEntryInfo[i].bEntryValid) && (false == lEntryInfo[i].IsEntryEmpty(iLegN)))
                        iResidualSize[k] += abs(lEntryInfo[i].iHold[k]) * cCmm->Sign(cSpread.cLegs[k].iRatio);
                }
            }
        }
        else
        {
            iPotentialSize = 0;
            for (int k = 0; k < iLegN; k++)
            {
                iResidualSize[k] = 0;
                for (int i = 0; i < lEntryInfo.size(); i++)
                {
                    iResidualSize[k] += abs(lEntryInfo[i].iHold[k]) * cCmm->Sign(cSpread.cLegs[k].iRatio);
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("EntryNumAdjustOnRiskLimit():" + std::string(cE.what())); }
}

// System: Holding Check
bool OrderHandler::PositionCheck(bool bDbgEnabled)
{
    if (eOdrHdlStat == OdrHdlStat::StopAll) return false;

    // set the maximum holding
    int iMaxHolding = 0;
    for (int i = 0; i < cSpread.iMaxEntry; i++)
        iMaxHolding += abs(lEntryInfo[i].iSpdQty);

    // check total holding
    for (int i = 0; i < iLegN; i++)
    {
        // check holding
        if (abs(iHoldNum[i]) > abs(iMaxHolding * cSpread.cLegs[i].iRatio))
        {
            DBG->LogPrintErr("Total Holding Check Fail!! LegId" + std::to_string(i) +
                ", iMaxHolding=" + std::to_string(iMaxHolding) +
                ", iHoldNum=" + std::to_string(iHoldNum[i]) +
                ", iRatio=" + std::to_string(cSpread.cLegs[i].iRatio));
            return false;
        }
        else if (true == bDbgEnabled)
        {
            DBG->LogPrint(0, "Total Holding Check Passed. LegId" + std::to_string(i) +
                ", iMaxHolding=" + std::to_string(iMaxHolding) +
                ", iHoldNum=" + std::to_string(iHoldNum[i]) +
                ", iRatio=" + std::to_string(cSpread.cLegs[i].iRatio));
        }
    }

    // check the holding for each entry      
    int iMaxEntryHold = 0;
    for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
    {
        for (int iLeg = 0; iLeg < iLegN; iLeg++)
        {
            iMaxEntryHold = abs(lEntryInfo[iEId].iSpdQty * cSpread.cLegs[iLeg].iRatio);
            if (abs(lEntryInfo[iEId].iHold[iLeg]) > iMaxEntryHold)
            {
                DBG->LogPrintErr("Holding on Entry is out of range! iOId=" + std::to_string(iEId) +
                    ", LegId=" + std::to_string(iLeg) + ", iMaxE=" + std::to_string(cSpread.iMaxEntry) +
                    ", iLegN=" + std::to_string(iLegN) + ", iMaxEntryHold=" + std::to_string(iMaxEntryHold) +
                    ", iHoldQ=" + std::to_string(lEntryInfo[iEId].iHold[iLeg]) +
                    ", iSpdQty=" + std::to_string(lEntryInfo[iEId].iSpdQty));
                ShowEntryInfo();
                return false;
            }
            else if (true == bDbgEnabled)
            {
                DBG->LogPrint(0, "Entry Holding Passed: iEntry=" + std::to_string(lEntryInfo[iEId].iEntry) +
                    ", LegId=" + std::to_string(iLeg) + ", iMaxE=" + std::to_string(cSpread.iMaxEntry) +
                    ", iLegN=" + std::to_string(iLegN) + ", iMaxEntryHold=" + std::to_string(iMaxEntryHold) +
                    ", iHoldQ=" + std::to_string(lEntryInfo[iEId].iHold[iLeg]) +
                    ", iSpdQty=" + std::to_string(lEntryInfo[iEId].iSpdQty));
            }
        }
    }

    // if all criterial check passed, then return true;
    return true;
}

// System: Order Size check
bool OrderHandler::OrderSizeCheck(SpdOdr& cSpdOdr)
{
    try
    {
        int iEId = GetEIdOnEntry(cSpdOdr.iEntry);

        // automatically order size check 
        int iLegId = cSpdOdr.iLegId;
        int iMaxSpdOdr = 0;
        switch (cSpdOdr.eOdrTp)
        {
            case OdrTp::InitOdr:
                if (abs(cSpdOdr.iOdrQ) > abs(lEntryInfo[iEId].iSpdQty * cSpread.cLegs[iLegId].iRatio))
                {
                    DBG->LogPrintErr("Auto Init Order Size Check Failed: LegId=" + std::to_string(iLegId) + ", OrderSize=" + std::to_string(cSpdOdr.iOdrQ) +
                        ", iEntry=" +std::to_string( cSpdOdr.iEntry) + ", iOId=" + std::to_string(iEId) + ", SpdQty=" + std::to_string(lEntryInfo[iEId].iSpdQty) +
                        ", iRatio=" + std::to_string(cSpread.cLegs[iLegId].iRatio) + ", eOdrNt=" + cSpdAlgo->odrTpToString(cSpdOdr.eOdrTp));
                    return false;
                }
                break;

            case OdrTp::ExitOdr:                
                for (int i = 0; i < cSpread.iMaxEntry; i++)
                    iMaxSpdOdr += abs(lEntryInfo[i].iSpdQty);
                if (abs(cSpdOdr.iOdrQ) > abs(iMaxSpdOdr * cSpread.cLegs[iLegId].iRatio))
                {
                    DBG->LogPrintErr("Auto Exit Order Size Check Failed: LegId=" +  std::to_string(iLegId) + ", OrderSize=" +  std::to_string(cSpdOdr.iOdrQ) +
                        ", iEntry=" +  std::to_string(cSpdOdr.iEntry) + ", iEId=" +  std::to_string(iEId) + ", SpdQty=" +  std::to_string(lEntryInfo[iEId].iSpdQty) +
                        ", iRatio=" +  std::to_string(cSpread.cLegs[iLegId].iRatio) + ", eOdrNt=" + cSpdAlgo->odrTpToString(cSpdOdr.eOdrTp));
                    return false;
                }
                break;

            case OdrTp::Invalid:
                DBG->LogPrintErr("OrderSizeCheck(): Invalid order type!");
                return false;
                
        }


        // manully order size check
        if (cSetting.bSafeGuardEnabled == true)
        {
            if (abs(cSpdOdr.iOdrQ) > abs(cSetting.iMaxSpdOdrSize * cSpread.cLegs[iLegId].iRatio))
            {
                DBG->LogPrintErr("Manual Exit Order Size Check Failed: LegId=" + std::to_string(iLegId) + ", OrderSize=" +  std::to_string(cSpdOdr.iOdrQ) +
                        ", iEntry=" + std::to_string(cSpdOdr.iEntry) + ", iEId=" + std::to_string(iEId) + ", SpdQty=" + std::to_string(lEntryInfo[iEId].iSpdQty) +
                        ", iRatio=" + std::to_string(cSpread.cLegs[iLegId].iRatio )+ ", eOdrNt=" + cSpdAlgo->odrTpToString(cSpdOdr.eOdrTp) + ", iMaxSpdOdrSize=" + std::to_string(cSetting.iMaxSpdOdrSize));
                return false;
            }
        }

        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OrderSizeCheck(): " + std::string(cE.what())); }

    return false;
}

// Price limit check
void OrderHandler::DailyPriceLimitCheck()
{
    try
    {
        if (IsExchangeOpen(0) == false) return;
        if ((eOdrHdlStat != OdrHdlStat::WorkInit) && (eOdrHdlStat != OdrHdlStat::StopInit)) return;
        if (bPauseFlag == true) return;

        for (int i = 0; i < cSpread.cLegs.size(); i++)
        {
            if (0 == cSpread.cLegs[i].dDailyLimit) continue;
            if ((0 == cSpread.cLegs[i].dSettleP) || (INVALID_DECIMAL == cSpread.cLegs[i].dSettleP)) continue;
            if ((cSpread.cLegs[i].dBidP <= (cSpread.cLegs[i].dSettleP - cSpread.cLegs[i].dDailyLimit))
                || (cSpread.cLegs[i].dAskP >= (cSpread.cLegs[i].dSettleP + cSpread.cLegs[i].dDailyLimit)))
            {
                std::string sStr = "DailyLimitReached: SpreadName=" + cSpread.sSpdName +
                    ", LegId=" + std::to_string(i) +
                    ", Product=" + cSpread.cLegs[i].sProduct +
                    ", BidP=" + std::to_string(cSpread.cLegs[i].dBidP) +
                    ", AskP=" + std::to_string(cSpread.cLegs[i].dAskP) +
                    ", dDailyLimit=" + std::to_string(cSpread.cLegs[i].dDailyLimit) +
                    ", dSettleP=" + std::to_string(cSpread.cLegs[i].dSettleP);
                SetPauseFlag(true);
                SetWarnEvent(WarnEvent::DailyLimitReached);
                StopInitOrder("DailyLimitReached");                       
                DBG->LogPrint(0, "INFO: " + sStr);
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("DailyPriceLimitCheck():" + std::string(cE.what())); }
}

// System: UnliquidCheck
void OrderHandler::IlliquidCheck()
{
    try
    {
        // get the unliquid flag            
        int iLegId = 0;
        bILLiquidFlag = false;
        for (int i = 0; i < iLegN; i++)
        {
            if (cSpread.cLegs[i].bUnliquidFlag == true)
            { bILLiquidFlag = true; iLegId = i; }
        }

        // if it is liquid now 
        if (bILLiquidFlag == false)
        {
            if (iIlliquidCounter > 0)
            {
                iIlliquidCounter = 0;
                DBG->LogPrint(0, "INFO: Market become liquid again, Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP)
                    + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP));
            }
            return;
        }

        iIlliquidCounter++;
        if (iIlliquidCounter == 1)
        {
            DBG->LogPrint(0, "INFO: Market become illiquid, LegId=" + std::to_string(iLegId)
                + ", Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP)
                + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP));
        }
        else if (iIlliquidCounter <= cSpread.dOutRangeDelTimer)
        {
            DBG->LogPrint(0, "INFO: Market still illiquid, LegId=" + std::to_string(iLegId)
                + ", Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP)
                + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP)
                + ", iIlliquidCounter=" + std::to_string(iIlliquidCounter));
        }
        else if (IsThereAnyWorkingInitOdr() == true)
        {
            DBG->LogPrint(0, "INFO: Market illiqid timeout, delete all init orders");
            DeleteAllInitWorkLegOdrInDelayMode();
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("IlliquidCheck():" + std::string(cE.what())); }
}

// System: Sign Check
bool OrderHandler::FillSignCheck(FillObj& cFillObj)
{
    try
    {
        int iEntry = cFillObj.iEntry;
        int iLegId = cFillObj.iLegId;
        int iEId = GetEIdOnEntry(iEntry);
        switch (cFillObj.eOdrTp)
        {
            case OdrTp::InitOdr:
                if (cCmm->Sign(cFillObj.iFilledQty) != cCmm->Sign(lEntryInfo[iEId].iOdrQ[iLegId]))
                    return false;
                break;

            case OdrTp::ExitOdr:
                if (cCmm->Sign(cFillObj.iFilledQty) != cCmm->Sign(-lEntryInfo[iEId].iOdrQ[iLegId]))
                    return false;
                break;

            default:
                return false;
        }
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("FillSignCheck(): " + std::string(cE.what())); return false; }
}

// System: stop all tarding
void OrderHandler::StopAllTrading(const std::string& sDespString, bool bSetEvent)
{
    DBG->LogPrint(0, "INFO: StopAllTrading(): " + sDespString);

    if (eOdrHdlStat != OdrHdlStat::StopAll)
    {
        eOdrHdlStat = OdrHdlStat::StopAll;
        DeleteAllOrders();   // delete all orders  
        if (true == bSetEvent)
        {
            SetWarnEvent(WarnEvent::SystemFail);                   
        }
    }
}

// System: stop all tarding
void OrderHandler::StopInitOrder(const std::string& sDespString)
{
    DBG->LogPrint(0, "INFO: StopInitOrder(): " + sDespString + ", eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));
   
    switch (eOdrHdlStat)
    {
        case OdrHdlStat::WorkInit:
            eOdrHdlStat = OdrHdlStat::StopInit;
            DeleteAllInitWorkLegOdrInDelayMode();
            break;

        default:
            return;
    }
}

