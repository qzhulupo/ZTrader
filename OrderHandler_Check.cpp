#include "OrderHandler.h"


// check if all instrument prices are valid
bool OrderHandler::IsItReadyToCalculateSpreadPrice()
{
    for (int i = 0; i < cSpread.cLegs.size(); i++)
    {
        if ((false == cSpread.cLegs[i].bPriceValid) && (bPositionLoadingFlag == false)) return false;
        if ((0 == cSpread.cLegs[i].iAskQ) || (0 == cSpread.cLegs[i].iBidQ))
        {    // 2009.12.10
            DBG->LogPrintErr("IsItReadyToCalculateSpreadPrice(): Wong quantity price");
            return false;
        }
    }
    return true;
}

// judge if all order are hedged
bool OrderHandler::IsEveryOrderHedged()
{
    // init order
    for (int i = 0; i < lInitSpdOdr.size(); i++)
    {
        if(lInitSpdOdr[i].iLegId != cSpread.iWLegId)
            return false;
    }

    // exit order
    for (int i = 0; i < lExitSpdOdr.size(); i++)
    {
        if (lExitSpdOdr[i].iLegId != cSpread.iWLegId)
            return false;
    }

    // if all the orders are hedged
    return true;
}

// check if there is unfilled hedge order
bool OrderHandler::IsThereHedgeInitOrderOnEntry(int iEntry)
{
    for (int i = 0; i < lInitSpdOdr.size(); i++)
    {
        if ((lInitSpdOdr[i].iEntry == iEntry) && (lInitSpdOdr[i].iLegId != cSpread.iWLegId))
        {
            if (lInitSpdOdr[i].iOdrQ != (lInitSpdOdr[i].iFillQ + lInitSpdOdr[i].iDelQ))
                return true;
        }
    }
    return false;
}
bool OrderHandler::IsThereHedgeExitOrderOnEntry(int iEntry)
{
    for (int i = 0; i < lExitSpdOdr.size(); i++)
    {
        if ((lExitSpdOdr[i].iEntry == iEntry) && (lExitSpdOdr[i].iLegId != cSpread.iWLegId))
        {
            if (lExitSpdOdr[i].iOdrQ != (lExitSpdOdr[i].iFillQ + lExitSpdOdr[i].iDelQ))
                return true;
        }
    }
    return false;
}

// judge if there is any exit order
bool OrderHandler::IsThereAnyWorkingInitOdr()
{
    if (lInitSpdOdr.size() == 0) return false;

    for (int i = 0; i < lInitSpdOdr.size(); i++)
    {
        if (lInitSpdOdr[i].eState == OdrStat::NFill)
            return true;
    }
    return false;
}

// position check        
bool OrderHandler::IsThereOpenPosition()
{
    // check all entries and all holding to make sure there is no any positions
    for (int i = 0; i < lEntryInfo.size(); i++)
    {
        if (lEntryInfo[i].IsEntryEmpty(iLegN) == false)
            return true;
    }
    for (int i = 0; i < iLegN; i++)
    {
        if (iHoldNum[i] != 0)
            return true;
    }
    return false;
}

//
bool OrderHandler::IsThereOdrOnSign(int iSign)
{
    for (int i = 0; i < lInitSpdOdr.size(); i++)
    {
        if (cCmm->Sign(lInitSpdOdr[i].iEntry) == iSign)
            return true;
    }

    for (int i = 0; i < lExitSpdOdr.size(); i++)
    {
        if (cCmm->Sign(lExitSpdOdr[i].iEntry) == -iSign)
            return true;
    }
    return false;
}

// check if the order price has fallen into quote range
bool OrderHandler::IsEntryPriceInQuoteRange(double dLegP, int iLegQty)
{
    try
    {
        int iWLeg = cSpread.iWLegId;
        if (iLegQty > 0)
        {
            if ((dLegP >= cSpread.cLegs[iWLeg].dBidP - cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iEntryQD)
                && (dLegP <= cSpread.cLegs[iWLeg].dBidP + cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iEntryRange))
                return true;
        }
        else if (iLegQty < 0)
        {
            if ((dLegP <= cSpread.cLegs[iWLeg].dAskP + cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iEntryQD)
                && (dLegP >= cSpread.cLegs[iWLeg].dAskP - cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iEntryRange))
                return true;
        }
        else
            return false;                
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("IsEntryPriceInTradingRange() " + std::string(cE.what()));  }
    return false;
}

bool OrderHandler::IsExitPriceInQuoteRange(double dLegP, int iLegQty)
{
    try
    {
        // only when there is holding, the quote range is counted
        int iWLeg = cSpread.iWLegId;
        if (iLegQty > 0)
        {
            if (dLegP >= cSpread.cLegs[iWLeg].dBidP - cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iExitQD)
                return true;
        }
        else if (iLegQty < 0)
        {
            if (dLegP <= cSpread.cLegs[iWLeg].dAskP + cSpread.cLegs[iWLeg].dTickSize * cSpread.cLegs[iWLeg].iExitQD)
                return true;
        }
        else
            return false;               
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("IsEntryPriceInTradingRange() " + std::string(cE.what()));}
    return false; 
}

// check if the exit order is in quote range for a specific entry
bool OrderHandler::IsEntryInQuoteRangeForExit(int iEntry)
{
    int iEId = GetEIdOnEntry(iEntry);
    for (int i = 0; i < iLegN; i++)
    {
        if ((lEntryInfo[iEId].bExInQuoteRange[i] == true) && (i == cSpread.iWLegId))
            return true;
    }
    return false;
}       

// judge if there is a working order on a working leg
bool OrderHandler::IsThereInitOdrOnEntry(int iEntry)
{
    for (int iOId = 0; iOId < lInitSpdOdr.size(); iOId++)
    {
        if (lInitSpdOdr[iOId].iEntry == iEntry)
            return true;
    }
    return false;
}

// judge if there is a working order on a working leg
bool OrderHandler::IsThereExitOdrOnEntry(int iEntry)
{
    for (int iOId = 0; iOId < lExitSpdOdr.size(); iOId++)
    {
        if (lExitSpdOdr[iOId].iEntry == iEntry)
            return true;
    }
    return false;
}

// safeguard check reasonablility
bool OrderHandler::IsSafeGuardCheckReasonable()
{
    if (cSetting.bSafeGuardEnabled == false) return true;

    // get the maximum possible position 
    int iEId = 0;
    int iMaxPosition = 0;
    for (int iEntry = 1; iEntry <= cSpread.iMaxEntry; iEntry++)
    {
        iEId = GetEIdOnEntry(iEntry);
        iMaxPosition += abs(lEntryInfo[iEId].iSpdQty);
    }

    // maximum position
    if (cSetting.iMaxSpdPosition < iMaxPosition)
    {
        DBG->LogPrint(0, "IsSafeGuardCheckReasonable(): iMaxSpdPosition=" + std::to_string(cSetting.iMaxSpdPosition) + " is too tight");
        return false;
    }

    // maximum order size
    if (cSetting.iMaxSpdOdrSize < iMaxPosition)
    {
        DBG->LogPrint(0, "IsSafeGuardCheckReasonable(): iMaxSpdOdrSize=" + std::to_string(cSetting.iMaxSpdOdrSize) + " is too tight");
        return false;
    }

    // maximum in cycle loss
    if (cSetting.dMaxTotalLoss < cSpdAlgo->GetEstimatedSafeGuardLimit(cSpread, iMaxPosition))
    {
        DBG->LogPrint(0, "IsSafeGuardCheckReasonable(): dMaxInCycleLoss=" + std::to_string(cSetting.dMaxTotalLoss) + " is too tight");
        return false;
    }
    return true;
}

// point value check
bool OrderHandler::IsPointValueValid()
{
    for (int i = 0; i < iLegN; i++)
    {
        if (cSpread.cLegs[i].dPointValue <= 0)
            return false;
    }

    double dSpdPV = cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt;
    for (int i = 0; i < iLegN; i++)
    {
        double dLegPV = cSpread.cLegs[i].dPointValue * cSpread.cLegs[i].iRatio / cSpread.cLegs[i].dMlt;
        if (abs(dSpdPV - dLegPV) * cSpread.dDeviation > 0.01)
        {
            DBG->LogPrintErr("PointValue Check Failed: dSpdPV=" + std::to_string(dSpdPV) + ", LegId=" + std::to_string(i) + ", dLegPV=" + std::to_string(dLegPV));
            return false;
        }
    }
    return true;
}

// contract check
bool OrderHandler::IsContractCorrect()
{
    for (int i = 0; i < iLegN; i++)
    {
        if(!cCmm->containsSubstring(cSpread.cLegs[i].sContract, cSpread.cLegs[i].sProduct))
            return false;
    }           
    return true;
}

// get settlement time
bool OrderHandler::IsExchangeOpen(double dPreExChangeCloseTimer)
{

    for (int i = 0; i < iLegN; i++)
    {
        if (false == cSpread.cLegs[i].IsExchangeOpen(dPreExChangeCloseTimer))
            return false;
    }
    return true;
}

//
bool OrderHandler::IsTherePositionToCancel()
{
    int iPEntry = GetFirstValidEntryForCancellation(1);
    int iNEntry = GetFirstValidEntryForCancellation(-1);

    if ((iPEntry > 0) && (iNEntry < 0))
    {
        DBG->LogPrint(0, "INFO: Position can be cancelled, iPEntry=" + std::to_string(iPEntry) + ", iNEntry=" + std::to_string(iNEntry));
        return true;
    }
    else
        return false;
}

