#include "OrderHandler.h"


// Price: Calculate the traditional theoretica spread price
double OrderHandler::CalculateSpdPrice()
{
    double dSpdPrc = 0;
    double dLegPrc = 0;
    for (int iLeg = 0; iLeg < cSpread.cLegs.size(); iLeg++)
    {
        if ((false == cSpread.cLegs[iLeg].bPriceValid) && (bPositionLoadingFlag == false)) return INVALID_DECIMAL;

        dLegPrc = cSpread.cLegs[iLeg].dTheoreticPrc;
        if (INVALID_DECIMAL == dLegPrc)
            return INVALID_DECIMAL;
        else
            dSpdPrc += dLegPrc * cSpread.cLegs[iLeg].dMlt;
    }
    return dSpdPrc;
}

// Price: Calculate the instrument price
double OrderHandler::CalculateInstruPrice(int iLeg)
{
    if ((0 == cSpread.cLegs[iLeg].iBidQ) || (0 == cSpread.cLegs[iLeg].iAskQ))
    {
        DBG->LogPrintErr("CalculateInstruPrice(): Instr[" + std::to_string(iLeg) + "], AskQ=" + std::to_string(cSpread.cLegs[iLeg].iAskQ) + 
            ", BidQ=" + std::to_string(cSpread.cLegs[iLeg].iBidQ));
        return INVALID_DECIMAL;
    }

    // weighted price
    double dPw = (cSpread.cLegs[iLeg].iAskQ * cSpread.cLegs[iLeg].dBidP + cSpread.cLegs[iLeg].iBidQ * cSpread.cLegs[iLeg].dAskP)
                / (cSpread.cLegs[iLeg].iBidQ + cSpread.cLegs[iLeg].iAskQ);

    // middle market price 
    double dPm = (cSpread.cLegs[iLeg].dBidP + cSpread.cLegs[iLeg].dAskP) / 2;

    // last theoretical price 
    double dLastTheoreticalPrc = cSpread.cLegs[iLeg].dTheoreticPrc;

    // check the unliquid flag                    
    if (round((cSpread.cLegs[iLeg].dAskP - cSpread.cLegs[iLeg].dBidP) / cSpread.cLegs[iLeg].dTickSize) > cSpread.cLegs[iLeg].iIlliquidThr)
        cSpread.cLegs[iLeg].bUnliquidFlag = true;
    else
        cSpread.cLegs[iLeg].bUnliquidFlag = false;

    //  calculate the delta
    if (cSpread.cLegs[iLeg].dTickSize <= 0)
    { DBG->LogPrintErr("CalculateInstruPrice(): invalid dTickSize=" + std::to_string(cSpread.cLegs[iLeg].dTickSize)); return INVALID_DECIMAL; }
    int iInstrDelta = (int)round((cSpread.cLegs[iLeg].dAskP - cSpread.cLegs[iLeg].dBidP) / cSpread.cLegs[iLeg].dTickSize);
    if (iInstrDelta <= 0) return dPm;

    // determine which theoretical price to use
    double dLegPrc = INVALID_DECIMAL;
    if (iInstrDelta <= cSpread.cLegs[iLeg].iMMThr)
        dLegPrc = dPw;
    else if ((iInstrDelta <= cSpread.cLegs[iLeg].iOMMThr) && (iInstrDelta > cSpread.cLegs[iLeg].iMMThr))
        dLegPrc = dPm;
    else
    {
        if (dLastTheoreticalPrc == INVALID_DECIMAL)
            dLegPrc = dPm;
        else
        {
            if (dLastTheoreticalPrc < cSpread.cLegs[iLeg].dBidP)
                dLegPrc = cSpread.cLegs[iLeg].dBidP;
            else if (dLastTheoreticalPrc > cSpread.cLegs[iLeg].dAskP)
                dLegPrc = cSpread.cLegs[iLeg].dAskP;
            else
                dLegPrc = dLastTheoreticalPrc;
        }
    }
    return dLegPrc;
}

// Price: Entry price
double OrderHandler::CalculateEntryInitSpdPrc(int iEntry)
{
    int iEId = GetEIdOnEntry(iEntry);
    double dSpdMaP = cSpread.GetSpdMaP();

    // 
    if ((true == lEntryInfo[iEId].IsEntryFullFilled(iLegN)) || (true == lEntryInfo[iEId].IsEntryEmpty(iLegN)))
    {
        lEntryInfo[iEId].dNShift = cSpread.dNEntryShift;
        lEntryInfo[iEId].dPShift = cSpread.dPEntryShift;
    }
    else // parital filled case
    {
        if (lEntryInfo[iEId].iPCControl == 1)
        {
            if ((iEntry > 0) && (cSpread.dPEntryShift > 0)) // positive entries
                return dSpdMaP + (lEntryInfo[iEId].dEntryMlt - abs(lEntryInfo[iEId].dPShift)) * cSpread.dDeviation;
            else if ((iEntry < 0) && (cSpread.dNEntryShift > 0))  // negative entries
                return dSpdMaP + (lEntryInfo[iEId].dEntryMlt + abs(lEntryInfo[iEId].dNShift)) * cSpread.dDeviation;
        }
    }

    // PC control
    if (lEntryInfo[iEId].iPCControl == 1)
    {
        if ((iEntry > 0) && (cSpread.dPEntryShift > 0)) // positive entries
            return dSpdMaP + (lEntryInfo[iEId].dEntryMlt - abs(cSpread.dPEntryShift)) * cSpread.dDeviation;
        else if ((iEntry < 0) && (cSpread.dNEntryShift > 0))  // negative entries
            return dSpdMaP + (lEntryInfo[iEId].dEntryMlt + abs(cSpread.dNEntryShift)) * cSpread.dDeviation;
    }

    // normal price
    return dSpdMaP + lEntryInfo[iEId].dEntryMlt * cSpread.dDeviation;
}

// Price: Entry eixt price
double OrderHandler::CalculateEntryExitSpdPrc(int iEntry)
{
    int iEId = GetEIdOnEntry(iEntry);

    double dMult = 1;
    double dSpdMA = cSpread.GetSpdMaP();
    switch (eMaType)
    {

        case MaType::AutoExitMA:
            dMult = (double)sqrt((double)cSpread.dAutoExitWinSize / (double)cSpread.dWinSize);
            return dSpdMA + dMult * lEntryInfo[iEId].dExitMlt * cSpread.dDeviation;

        case MaType::CutMA:
            dMult = (double)sqrt((double)cSpread.dCLWinSize_LIVE / (double)cSpread.dWinSize);
            return dSpdMA + dMult * lEntryInfo[iEId].dExitMlt * cSpread.dDeviation;

        case MaType::NormalMA:
        default:
            return dSpdMA + lEntryInfo[iEId].dExitMlt * cSpread.dDeviation;

    }
}       

// Order: calculate the spread order price for exit order
double OrderHandler::CalculateExitSpdOrderPrice(int iEntry)
{
    double dExitSpdPrc = INVALID_DECIMAL;
    switch (eExitTp)
    {
        case ExitType::NormalExit:
        case ExitType::SlowCutLoss:
            dExitSpdPrc = CalculateEntryExitSpdPrc(iEntry);
            break;
        
        case ExitType::BBOExit:
            dExitSpdPrc = cSpread.dSpdP;
            break;
    }

    if (dExitSpdPrc != INVALID_DECIMAL)
        return dExitSpdPrc;
    else
    {
        DBG->LogPrintErr("CalculateExitSpdOrderPrice(): No valid dExitSpdPrc available, eExitTp=" + cSpdAlgo->exitTpToString(eExitTp));
        return cSpread.GetSpdMaP();
    }
}

// Statistics: Calculate the hedge duration
void OrderHandler::CalculateAvHedgeDuration(double dHedgeStartTime, int iLegId)
{
    double dCurTime = cSpdAlgo->GetCurTime();
    double dHedgeDuration = dCurTime - dHedgeStartTime;


    cSpread.cLegs[iLegId].dAvHedgeDuration = (cSpread.cLegs[iLegId].dAvHedgeDuration * cSpread.cLegs[iLegId].iHedgeNum + dHedgeDuration) / (cSpread.cLegs[iLegId].iHedgeNum + 1);
    cSpread.cLegs[iLegId].iHedgeNum++;

    DBG->LogPrint(0, "INFO: iLegId=" + std::to_string(iLegId)
        + ", HedgeDuration=" + std::to_string(dHedgeDuration)
        + ", AvHedgeDuration=" + std::to_string(cSpread.cLegs[iLegId].dAvHedgeDuration)
        + ", iHedgeCounter=" + std::to_string(cSpread.cLegs[iLegId].iHedgeNum));
}

// Statistics: Calculate expected fill price
void OrderHandler::CalculateExpectedFillPrice(int iEId, OdrTp eOdrTp)
{
    if (eOdrTp == OdrTp::InitOdr)
    {
        for (int i = 0; i < iLegN; i++)
        {
            if(i == cSpread.iWLegId) 
            {
                if ((lEntryInfo[iEId].iOdrQ[i] > 0) && (lEntryInfo[iEId].dInitLegPrc[i] > cSpread.cLegs[i].dAskP))
                {
                    DBG->LogPrint(0, "INFO: Take ask price");
                    lEntryInfo[iEId].dExpectFillPrice[i] = cSpread.cLegs[i].dAskP;
                }
                else if ((lEntryInfo[iEId].iOdrQ[i] < 0) && (lEntryInfo[iEId].dInitLegPrc[i] < cSpread.cLegs[i].dBidP))
                {
                    DBG->LogPrint(0, "INFO: Take bid price");
                    lEntryInfo[iEId].dExpectFillPrice[i] = cSpread.cLegs[i].dBidP;
                }
                else
                    lEntryInfo[iEId].dExpectFillPrice[i] = lEntryInfo[iEId].dInitLegPrc[i];
            }
            else
                lEntryInfo[iEId].dExpectFillPrice[i] = lEntryInfo[iEId].dInitLegPrc[i];
        }
        
    }
    else if (eOdrTp == OdrTp::ExitOdr)
    {
        for (int i = 0; i < iLegN; i++)
        {
            if (i == cSpread.iWLegId)
            {
                if ((lEntryInfo[iEId].iOdrQ[i] > 0) && (lEntryInfo[iEId].dExitLegPrc[i] < cSpread.cLegs[i].dBidP))
                {
                    DBG->LogPrint(0, "INFO: Take Bid price");
                    lEntryInfo[iEId].dExpectFillPrice[i] = cSpread.cLegs[i].dBidP;
                }
                else if ((lEntryInfo[iEId].iOdrQ[i] < 0) && (lEntryInfo[iEId].dExitLegPrc[i] > cSpread.cLegs[i].dAskP))
                {
                    DBG->LogPrint(0, "INFO: Take Ask price");
                    lEntryInfo[iEId].dExpectFillPrice[i] = cSpread.cLegs[i].dAskP;
                }
                else
                    lEntryInfo[iEId].dExpectFillPrice[i] = lEntryInfo[iEId].dExitLegPrc[i];
            }
            else
                lEntryInfo[iEId].dExpectFillPrice[i] = lEntryInfo[iEId].dExitLegPrc[i];
        }
    }

    DBG->LogPrint(0, "INFO: Entry=" + std::to_string(lEntryInfo[iEId].iEntry) +
        ", OdrTp=" + cSpdAlgo->odrTpToString(eOdrTp) +
        ", ExpectFillPrice=" + cCmm->arrayToString(lEntryInfo[iEId].dExpectFillPrice, iLegN) +
        ", WLeg=" + std::to_string(cSpread.iWLegId));
    DBG->LogPrintQtyPrice(0, cSpread);     
}

// calcualte order qty
int OrderHandler::CalculateWLegOdrQ(int iEId, OdrTp eOdrTp)
{
    int iWLeg = cSpread.iWLegId;
    if (eOdrTp == OdrTp::InitOdr)
        return lEntryInfo[iEId].iOdrQ[iWLeg] - lEntryInfo[iEId].iHold[iWLeg];
    else if (eOdrTp == OdrTp::ExitOdr)
        return -lEntryInfo[iEId].iHold[iWLeg];
    else
        return 0;
}

// calculate hedge order quantity
int OrderHandler::CalculateHLegOdrQ(int iEId, int iLegId, OdrTp eOdrTp)
{
    try
    {
        int iWLeg = cSpread.iWLegId;
        double dTargetHoldQ = ((double)(lEntryInfo[iEId].iHold[iWLeg])) / lEntryInfo[iEId].iOdrQ[iWLeg] * lEntryInfo[iEId].iOdrQ[iLegId];
        int iTargetHoldQ = (int)round(dTargetHoldQ);

        // get the potentail fill Qty from the order
        int iPotentialFillQ = 0;
        for (int iOId = 0; iOId < lInitSpdOdr.size(); iOId++)
        {
            if (lInitSpdOdr[iOId].iEntry != lEntryInfo[iEId].iEntry) continue;
            if (lInitSpdOdr[iOId].iLegId == iWLeg) continue;
            iPotentialFillQ += (lInitSpdOdr[iOId].iOdrQ - lInitSpdOdr[iOId].iFillQ - lInitSpdOdr[iOId].iDelQ);

        }
        for (int iOId = 0; iOId < lExitSpdOdr.size(); iOId++)
        {
            if (lExitSpdOdr[iOId].iEntry != lEntryInfo[iEId].iEntry) continue;
            if (lExitSpdOdr[iOId].iLegId == iWLeg) continue;
            iPotentialFillQ += (lExitSpdOdr[iOId].iOdrQ - lExitSpdOdr[iOId].iFillQ - lExitSpdOdr[iOId].iDelQ);
        }

        // get the hedge Qty
        int iHedgeQty = iTargetHoldQ - (lEntryInfo[iEId].iHold[iLegId] + iPotentialFillQ);
        if (iPotentialFillQ != 0)
        {
            DBG->LogPrint(0, "INFO: Entry=" + std::to_string(lEntryInfo[iEId].iEntry) +
                ", LegId=" + std::to_string(iLegId) +
                ", TargetQ=" + std::to_string(iTargetHoldQ) +
                ", HoldQ=" + cCmm->arrayToString(lEntryInfo[iEId].iHold, iLegN) +
                ", HedgeQ=" + std::to_string(iHedgeQty) +
                ", PotentialFillQ=" + std::to_string(iPotentialFillQ));
        }

        if (0 == iHedgeQty) return 0;
        if (eOdrTp == OdrTp::InitOdr)
        {
            if (cCmm->Sign(iHedgeQty) != cCmm->Sign(lEntryInfo[iEId].iOdrQ[iLegId]))
                return 0;
        }
        else if (eOdrTp == OdrTp::ExitOdr)
        {
            if (cCmm->Sign(iHedgeQty) != -cCmm->Sign(lEntryInfo[iEId].iOdrQ[iLegId]))
                return 0;
        }
        else
        {
            return 0;
        }
        return iHedgeQty;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("CalculateHLegOdrQ():" + std::string(cE.what())); }
    StopAllTrading("WrongHedgeQty", true);
    return 0;
}    

// CutLoss: calculate the work leg price for cut loss
std::string OrderHandler::CalculateLegPrcForBBOEixt(int iLegId, int iOdrQ)
{
    // calculate the price                     
    if (0 == iOdrQ) return INVALID_STR;

    // get the price
    double dWLegP = 0;
    if (INVALID_DECIMAL == dWLegP) return INVALID_STR;
    if (iOdrQ > 0)
        dWLegP = cSpread.cLegs[iLegId].dBidP;
    else
        dWLegP = cSpread.cLegs[iLegId].dAskP;
    std::string sWLegP = cSpread.cLegs[iLegId].GetRoundPrice(RoundPrcTp::Nearest, dWLegP);          

    return sWLegP;
}

// Order: get the price of the hedge leg order (for init, exit and spec orders)  
std::string OrderHandler::CalculateHedgeLegOdrPrc(int iLegId, int iNewOrderQty, PricingTp eTp)
{
    double dPrice = 0;
    double dTickPrice = cSpread.cLegs[iLegId].dTickSize;

    if (iNewOrderQty > 0)
    {
        if ((cSpread.cLegs[iLegId].iBidQ <= abs(iNewOrderQty)) && (eTp == PricingTp::UpdatePrc))
            dPrice = cSpread.cLegs[iLegId].dBidP - dTickPrice; // retreat
        else // BBO
            dPrice = std::min(cSpread.cLegs[iLegId].dAskP - dTickPrice, cSpread.cLegs[iLegId].dBidP);
    }
    else
    {
        if ((cSpread.cLegs[iLegId].iAskQ <= abs(iNewOrderQty)) && (eTp == PricingTp::UpdatePrc))
            dPrice = cSpread.cLegs[iLegId].dAskP + dTickPrice;  // retreat
        else
            dPrice = std::max(cSpread.cLegs[iLegId].dBidP + dTickPrice, cSpread.cLegs[iLegId].dAskP);
    }
    return cSpread.cLegs[iLegId].GetRoundPrice(RoundPrcTp::Nearest, dPrice);
}

// Order Price:
std::string OrderHandler::CalcualteInitWorkLegOdrPrc(int iLegId, int iEId, int iOdrQ, PricingTp eTp)
{

    double dTickPrice = cSpread.cLegs[iLegId].dTickSize;
    double dPrice = lEntryInfo[iEId].dInitLegPrc[iLegId];
    if (iOdrQ > 0)
    {
        if ((cSpread.cLegs[iLegId].iBidQ <= abs(iOdrQ)) && (eTp == PricingTp::UpdatePrc))
            dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dBidP - dTickPrice);  // retreat
        else // BBO
        {
            dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dBidP);
            dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dAskP - dTickPrice);
        }
    }
    else
    {
        if ((cSpread.cLegs[iLegId].iAskQ <= abs(iOdrQ)) && (eTp == PricingTp::UpdatePrc))
            dPrice = std::max(cSpread.cLegs[iLegId].dAskP + dTickPrice, dPrice);  // retreat if only myself
        else// BBO
        {
            dPrice = std::max(dPrice, cSpread.cLegs[iLegId].dAskP);
            dPrice = std::max(dPrice, cSpread.cLegs[iLegId].dBidP + dTickPrice);
        }
    }
    return cSpread.cLegs[iLegId].GetRoundPrice(RoundPrcTp::Nearest, dPrice);
}


std::string OrderHandler::CalcualteExitWorkLegOdrPrc(int iLegId, int iEId, int iOdrQ, PricingTp eTp)
{
    double dPrice = lEntryInfo[iEId].dExitLegPrc[iLegId];
    if (true == cSpread.bExitBBO)
    {
        double dTickPrice = cSpread.cLegs[iLegId].dTickSize;
        if (iOdrQ > 0)
        {
            if ((cSpread.cLegs[iLegId].iBidQ <= abs(iOdrQ)) && (eTp == PricingTp::UpdatePrc))
                dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dBidP - dTickPrice);  // retreat
            else // BBO
            {
                dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dBidP);
                dPrice = std::min(dPrice, cSpread.cLegs[iLegId].dAskP - dTickPrice);
            }
        }
        else
        {
            if ((cSpread.cLegs[iLegId].iAskQ <= abs(iOdrQ)) && (eTp == PricingTp::UpdatePrc))
                dPrice = std::max(cSpread.cLegs[iLegId].dAskP + dTickPrice, dPrice);  // retreat if only myself
            else// BBO
            {
                dPrice = std::max(dPrice, cSpread.cLegs[iLegId].dAskP);
                dPrice = std::max(dPrice, cSpread.cLegs[iLegId].dBidP + dTickPrice);
            }
        }
    }
    return cSpread.cLegs[iLegId].GetRoundPrice(RoundPrcTp::Nearest, dPrice);
}

// Fills: calculate the average fill price for the spread
double OrderHandler::CalculateAvSpdFillPrice(double dPrc[])
{
    double dRslt = 0;
    for (int i = 0; i < iLegN; i++)
    {
        if (dPrc[i] != INVALID_DECIMAL)
        {
            dRslt += cSpread.cLegs[i].dMlt * dPrc[i];
        }
        else
        {
            dRslt += cSpread.cLegs[i].dMlt * (cSpread.cLegs[i].dAskP + cSpread.cLegs[i].dBidP) / 2;
            DBG->LogPrint(0, "INFO: CalculateAvSpdFillPrice(): Wrong dLastFillPrice for leg" + std::to_string(i) + ", use market price instead.");
        }
    }
    return dRslt;
}

// MA Calculate the MA price
void OrderHandler::CalculateMAPrice()
{
    try
    {
        // calculate the real MaP
        double dPho = (cSpread.dWinSize * 60 - 1) / (cSpread.dWinSize * 60 + 1);
        for (int iLegId = 0; iLegId < iLegN; iLegId++)
        {
            if ((true == cSpread.cLegs[iLegId].IsExchangeOpen(0)) && (cSpread.cLegs[iLegId].dTheoreticPrc != INVALID_DECIMAL))
                cSpread.cLegs[iLegId].dRealMaP = dPho * cSpread.cLegs[iLegId].dRealMaP + (1 - dPho) * cSpread.cLegs[iLegId].dTheoreticPrc;
        }

        // use other window size
        if (eMaType == MaType::CutMA)
            dPho = (cSpread.dCLWinSize_LIVE * 60 - 1) / (cSpread.dCLWinSize_LIVE * 60 + 1);
        else if (eMaType == MaType::AutoExitMA)
            dPho = (cSpread.dAutoExitWinSize * 60 - 1) / (cSpread.dAutoExitWinSize * 60 + 1);

        // get the current MA
        for (int iLegId = 0; iLegId < iLegN; iLegId++)
        {
            if ((true == cSpread.cLegs[iLegId].IsExchangeOpen(0)) && (cSpread.cLegs[iLegId].dTheoreticPrc != INVALID_DECIMAL))
                cSpread.cLegs[iLegId].dMaP = dPho * cSpread.cLegs[iLegId].dMaP + (1 - dPho) * cSpread.cLegs[iLegId].dTheoreticPrc;
        }

        // adjust the MA if 
        if (eMaType == MaType::AutoExitMA)
        {
            // adjust window size if the stage changed
            if (cSpread.iAutoExitStageId >= cSetting.lMASch_StopInit.size())
            { DBG->LogPrintErr("CalculateMAPrice: Wrong parameters, cSpread.iAutoExitStageId=" + std::to_string(cSpread.iAutoExitStageId) + ", lMASch_StopInit.size()=" + std::to_string(cSetting.lMASch_StopInit.size())); return; }

            if (cSpread.iAutoExitStageId < cSetting.lMASch_StopInit.size() - 1)
            {
                double dOffSetMin = (double)(time(0) - cSetting.cAutoEndTime)/60;
                if (dOffSetMin > cSetting.lMASch_StopInit[cSpread.iAutoExitStageId + 1].dTimeMin)
                {
                    // change the window size
                    double dOldAutoExitWinSize = cSpread.dAutoExitWinSize;
                    cSpread.iAutoExitStageId = cSpread.iAutoExitStageId + 1;
                    cSpread.dAutoExitWinSize = cSetting.lMASch_StopInit[cSpread.iAutoExitStageId].dWinSizeMlt * cSpread.dWinSize;

                    // adjust the MA again
                    double dOldMA = cSpread.GetSpdMaP();
                    double dMult = (double)sqrt((double)cSpread.dAutoExitWinSize / (double)dOldAutoExitWinSize);
                    for (int iLegId = 0; iLegId < iLegN; iLegId++)
                    {
                        if (cSpread.cLegs[iLegId].dTheoreticPrc != INVALID_DECIMAL)
                            cSpread.cLegs[iLegId].dMaP = cSpread.cLegs[iLegId].dTheoreticPrc - dMult * (cSpread.cLegs[iLegId].dTheoreticPrc - cSpread.cLegs[iLegId].dMaP);
                    }
                    DBG->LogPrint(0, "INFO: StageId=" + std::to_string(cSpread.iAutoExitStageId)
                        + ", OldAutoExitWinSize=" + std::to_string(dOldAutoExitWinSize)
                        + ", AutoExitWinSize=" + std::to_string(cSpread.dAutoExitWinSize)
                        + ", SpdPrice=" + std::to_string(cSpread.dSpdP)
                        + ", oldMa=" + std::to_string(dOldMA)
                        + ", newMa=" + std::to_string(cSpread.GetSpdMaP()));
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("CalculateMAPrice(): " + std::string(cE.what())); }
}

// Potential PL
double OrderHandler::CalculatePotentailPL()
{
    // get the spread point value
    double dSpdPV = abs(cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt);
    double dSpdQ = 0;

    // get the delta PL
    double dDeltaPL = 0;
    switch (eExitTp)
    {
        case ExitType::NormalExit:
        case ExitType::SlowCutLoss:                
            dDeltaPL = 0;
            for (int i = 0; i < lEntryInfo.size(); i++)
            {
                if (lEntryInfo[i].IsEntryEmpty(iLegN) == true) continue;
                dSpdQ = GetSpdQty(lEntryInfo[i].iHold);
                dDeltaPL += (lEntryInfo[i].dExSpdPrc - cSpread.dSpdP) * dSpdQ * dSpdPV;
            }
            break;
        
        case ExitType::BBOExit:
            dDeltaPL = 0;
            break;
    }

    // get the total openPL
    return cSpread.dCycleOpenPL + dDeltaPL;
}

// Order: pre Caculate the price for the working leg
double OrderHandler::CalculateTheoreticWLegPrcForEntry(int iWLeg, double dSpdPrc, int iSpdOrderQy, int iWLegQty)
{
    // protection 
    if (0 == iSpdOrderQy) return INVALID_DECIMAL;

    // calculate the price
    double dPrice = 0;      // price array of a leg          
    double dLegPriceSum = 0;
    for (int iLeg = 0; iLeg < iLegN; iLeg++)
    {
        if (iLeg == iWLeg) continue;

        // note: since the ordre is placed by iceberg, the order qty is supposed to be 1.
        //       therefore, the SpdQty of the entry is not considered here. (2010.12.02)
        int iLegOrderQty = cSpread.cLegs[iLeg].iRatio;

        // get the price array and quantity array
        if (iSpdOrderQy > 0)   // bid
        {
            if (cSpread.cLegs[iLeg].iRatio < 0)
                dPrice = cSpread.cLegs[iLeg].dBidP;  
            else
                dPrice = cSpread.cLegs[iLeg].dAskP;  
        }
        else // ask
        {
            if (cSpread.cLegs[iLeg].iRatio < 0)
                dPrice = cSpread.cLegs[iLeg].dAskP;  
            else
                dPrice = cSpread.cLegs[iLeg].dBidP;  
        } 
        dLegPriceSum += dPrice * cSpread.cLegs[iLeg].dMlt;
    }

    double dWLegP = (dSpdPrc - dLegPriceSum) / cSpread.cLegs[iWLeg].dMlt;
    if (iWLegQty > 0)
        dWLegP = cSpread.cLegs[iWLeg].GetDoublelRoundPrice(RoundPrcTp::Down, dWLegP);
    else
        dWLegP = cSpread.cLegs[iWLeg].GetDoublelRoundPrice(RoundPrcTp::Up, dWLegP);
    return dWLegP;
}      
        


