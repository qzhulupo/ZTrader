#include "OrderHandler.h"

// SET: entry information
void OrderHandler::ResetEntryInfoList()
{
    try
    {     
        // get a pair list sorted by init level 
        sort(lPairList.begin(), lPairList.end());
        std::vector<PairDef> lInitPairList;
        lInitPairList.clear();
        for (int i = 0; i < cSpread.iMaxEntry; i++)
        {
            PairDef cPair;
            lPairList[i].Clone(cPair);
            lInitPairList.push_back(cPair);
        }
        sort(lInitPairList.begin(), lInitPairList.end(), [](PairDef p1, PairDef p2)
        { return p1.dEntryLevel < p2.dEntryLevel; });

        // get the maximum trade size
        iPotentialSize = cSpread.iMaxEntry;

        // negative entries
        lEntryInfo.clear();
        for (int iEntryV = cSpread.iMaxEntry; iEntryV >= 1; iEntryV--)
        {

            EntryInfo cNEntryInfo;
            cNEntryInfo.iEntry = -iEntryV;
            cNEntryInfo.iPairId = lInitPairList[iEntryV - 1].iPairId;
            cNEntryInfo.dEntryMlt = lInitPairList[iEntryV - 1].dEntryLevel;
            cNEntryInfo.dExitMlt = lInitPairList[iEntryV - 1].dExitLevel;
            cNEntryInfo.iSpdQty = -1;
            for (int iLeg = 0; iLeg < iLegN; iLeg++)
            {
                cNEntryInfo.iOdrQ[iLeg] = cSpread.cLegs[iLeg].iRatio * cNEntryInfo.iSpdQty;
            }
            lEntryInfo.push_back(cNEntryInfo);
        }

        // positive entries
        for (int iEntryV = 1; iEntryV <= cSpread.iMaxEntry; iEntryV++)
        {
            EntryInfo cPEntryInfo;
            cPEntryInfo.iEntry = iEntryV;
            cPEntryInfo.iPairId = lInitPairList[iEntryV - 1].iPairId;
            cPEntryInfo.dEntryMlt = -lInitPairList[iEntryV - 1].dEntryLevel;
            cPEntryInfo.dExitMlt = -lInitPairList[iEntryV - 1].dExitLevel;
            cPEntryInfo.iSpdQty = 1;
            for (int iLeg = 0; iLeg < iLegN; iLeg++)
            {
                cPEntryInfo.iOdrQ[iLeg] = cSpread.cLegs[iLeg].iRatio * cPEntryInfo.iSpdQty;
            }
            lEntryInfo.push_back(cPEntryInfo);
        }

        // get the exit index list
        lExitIndex.clear();
        for (int iEntryV = 1; iEntryV <= cSpread.iMaxEntry; iEntryV++)
        {
            ExitIndex cExitIndex;
            cExitIndex.iEntryValue = iEntryV;
            cExitIndex.dExitValue = lInitPairList[iEntryV - 1].dExitLevel;
            lExitIndex.push_back(cExitIndex);
        }
        sort(lExitIndex.begin(), lExitIndex.end());

        // entryinfo list
        DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);
    }
    catch (const std::exception& e)
    { DBG->LogPrintErr("ResetEntryInfoList():" + std::string(e.what())); }
    catch(...)
    { DBG->LogPrintErr("ResetEntryInfoList():"); }
}

// SET: exit pool
void OrderHandler::SetExitPool()
{
    // move all the entry holding to the exit pool 
    cExitPool.Init();

    cExitPool.iEntrySign = GetEntrySignOnHolding();
    for (int i = 0; i < iLegN; i++)
    {
        cExitPool.iExOdrQ[i] = -iHoldNum[i];
    }

    // clear position for entry
    for (int i = 0; i < lEntryInfo.size(); i++)
        lEntryInfo[i].ClearPosition();
}

// SET: sound event which has different priority
void OrderHandler::SetWarnEvent(WarnEvent eEvent)
{
    switch (eEvent)
    {
        case WarnEvent::SystemFail:
            eWarnEvent = WarnEvent::SystemFail;
            break;

        case WarnEvent::Hung:
            if (eWarnEvent != WarnEvent::SystemFail)
                eWarnEvent = WarnEvent::Hung;
            DBG->LogPrint(0, "Warning: StopInit Event, current eWarnEvent=" + cSpdAlgo->warnEventToString(eWarnEvent));
            break;

        case WarnEvent::LargeOpenLoss:
            if ((eWarnEvent != WarnEvent::SystemFail) && (eWarnEvent != WarnEvent::Hung))
            {
                eWarnEvent = WarnEvent::LargeOpenLoss;
            }           
            DBG->LogPrint(0, "Warning: LargeOpenLoss Event, current eWarnEvent=" + cSpdAlgo->warnEventToString(eWarnEvent) + ", CurrentTime=" + cCmm->timeToString(time(0)) + 
                ",FinalCutTime=" + cCmm->timeToString(cFinalCutTime));
            break;

        case WarnEvent::CutLossFail:
            if ((eWarnEvent != WarnEvent::SystemFail) && (eWarnEvent != WarnEvent::Hung) && (eWarnEvent != WarnEvent::LargeOpenLoss))
            {
                eWarnEvent = WarnEvent::CutLossFail;
            }
            DBG->LogPrint(0, "Warning: CutLossFail Event, current eWarnEvent=" + cSpdAlgo->warnEventToString(eWarnEvent) + ", CurrentTime=" + cCmm->timeToString(time(0)) + 
                ",FinalCutTime=" + cCmm->timeToString(cFinalCutTime));
            break;

        case WarnEvent::DailyLimitReached:
            if ((eWarnEvent != WarnEvent::SystemFail) && (eWarnEvent != WarnEvent::Hung) && (eWarnEvent != WarnEvent::LargeOpenLoss))
            {
                eWarnEvent = WarnEvent::DailyLimitReached;
            }           
            DBG->LogPrint(0, "Warning: DailyLimitReached Event, current eWarnEvent=" + cSpdAlgo->warnEventToString(eWarnEvent));
            break;
    }
}

void OrderHandler::AddNewFill(int iEId, int iLeg, int iQty, double dPrc)
{
    try
    {
        if ((lEntryInfo[iEId].iLastFillQty[iLeg] != 0) && (cCmm->Sign(iQty) != cCmm->Sign(lEntryInfo[iEId].iLastFillQty[iLeg])))
        {
            DBG->LogPrintErr("AddNewFill(): Wrong Sign, iLastFillQty=" + std::to_string(lEntryInfo[iEId].iLastFillQty[iLeg]) + ", iQty=" + std::to_string(iQty));
            lEntryInfo[iEId].ClearLastFill(); 
        }

        int iNewQty = lEntryInfo[iEId].iLastFillQty[iLeg] + iQty;
        if (lEntryInfo[iEId].iLastFillQty[iLeg] == 0)
            lEntryInfo[iEId].dLastFillPrice[iLeg] = dPrc;
        else
            lEntryInfo[iEId].dLastFillPrice[iLeg] = (lEntryInfo[iEId].iLastFillQty[iLeg] * lEntryInfo[iEId].dLastFillPrice[iLeg] + dPrc * iQty) / iNewQty;
        lEntryInfo[iEId].iLastFillQty[iLeg] = iNewQty;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("AddNewFill():" + std::string(cE.what())); }
}    


// SET: Spread fill
void OrderHandler::SetSpdFill(SpdOdr& cSpdOdr)
{
    int iEId = GetEIdOnEntry(cSpdOdr.iEntry);
    if((iEId<0) || (iEId>=lEntryInfo.size()))
    {DBG->LogPrintErr("SetSpdFill, Wong EID=" + std::to_string(iEId)); return;}
    DBG->LogPrint(0, "SetSpdFill calculation started. Legsize=" + std::to_string(cSpread.cLegs.size()) + ", EId=" + std::to_string(iEId)
         + ", SIZE qTY=" + std::to_string(sizeof(lEntryInfo[iEId].iLastFillQty)) + ", lastp=" + std::to_string(sizeof(lEntryInfo[iEId].dLastFillPrice))
        + ", expectp=" + std::to_string(sizeof(lEntryInfo[iEId].dExpectFillPrice)));

    // set up the fill object
    SpdFillObj cSpdFill;
    cSpdFill.sSerialCode = sStratSerialCode;
    cSpdFill.cTime = time(0);
    cSpdFill.sSpdName = cSpread.sSpdName;
    cSpdFill.dQty = GetSpdQty( lEntryInfo[iEId].iLastFillQty);

    DBG->LogPrint(0, "GetSpdQty IS DONE");
    
    cSpdFill.sExchange = cSpread.cLegs[0].sExchange;
    cSpdFill.iEntry = cSpdOdr.iEntry;
    cSpdFill.dAvSpdPrice = CalculateAvSpdFillPrice(lEntryInfo[iEId].dLastFillPrice);
    cSpdFill.dExpectSpdPrc = CalculateAvSpdFillPrice(lEntryInfo[iEId].dExpectFillPrice);
    cSpdFill.eOdrTp = cSpdOdr.eOdrTp;
    cSpdFill.iCycleNo = cSpread.iCycleNo;
    DBG->LogPrint(0, "SetSpdFill calculation started.");

    // update the cycle slippage
    double dSlippage = 0;
    double dSpdPV = abs(cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt);
    dSlippage = round((cSpdFill.dAvSpdPrice - cSpdFill.dExpectSpdPrc) * dSpdPV * cSpdFill.dQty *1e2)/1e2;  // dQty can be positive or negative
    cSpread.dCycleSlippage += dSlippage;
    if (dSlippage != 0)
    {
        DBG->LogPrint(0, "INFO: Slippage incurred. dQty=" + std::to_string(cSpdFill.dQty)
            + ", dSpdPV=" + std::to_string(dSpdPV)
            + ", dAvSpdPrice=" + std::to_string(cSpdFill.dAvSpdPrice)
            + ", dExpectSpdPrc=" + std::to_string(cSpdFill.dExpectSpdPrc)
            + ", dSlippage=" + std::to_string(dSlippage));
    }

    // save the spread price
    lSpdFills.push_back(cSpdFill);

    DBG->LogPrint(0, "to SndSpdFillMsg.");

    // report the position change to ZTMonitor
    SndSpdFillMsg(cSpdFill);
}

// state
void OrderHandler::UpdateOdrHandlerStateForEmpltyHolding()
{
    try
    {
        if (true == IsThereOpenPosition()) return;

        if ((eMaType == MaType::CutMA) || (eMaType == MaType::AutoExitMA))
        {
            DBG->LogPrint(0, "INFO: UpdateOdrHandlerStateForEmpltyHolding:: MAType is reset to real MA. OlddMaP=" + std::to_string(cSpread.GetSpdMaP()) + ", NewMaP=" + std::to_string(cSpread.GetRealSpdMaP()));
            cSpread.SetMaPToRealMaP();
            eMaType = MaType::NormalMA;
        }

        // reset entrysign and exit           
        eExitTp = ExitType::NormalExit;
        if (eOdrHdlStat == OdrHdlStat::StopInit)
            eOdrHdlStat = OdrHdlStat::Loaded;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateOdrHandlerStateForEmpltyHolding():" + std::string(cE.what())); }
}

// PRICE: Update the spread price after receiving depth price update
void OrderHandler::UpdateSpreadPrice()
{            
    try
    {
        // update the spread price and quantity
        double dBidPrice = 0;
        double dAskPrice = 0;  
        for (int i = 0; i < cSpread.cLegs.size(); i++)
        {
            // 2009.01.06 
            if (cSpread.cLegs[i].iRatio > 0)
            {
                dBidPrice += cSpread.cLegs[i].dBidP * cSpread.cLegs[i].dMlt;
                dAskPrice += cSpread.cLegs[i].dAskP * cSpread.cLegs[i].dMlt;
            }
            else
            {
                dBidPrice += cSpread.cLegs[i].dAskP * cSpread.cLegs[i].dMlt;
                dAskPrice += cSpread.cLegs[i].dBidP * cSpread.cLegs[i].dMlt;
            }                  
        }

        // 2009.12.10
        if (false == IsItReadyToCalculateSpreadPrice())
            return;

        // 2009.03.25
        cSpread.dBidP = dBidPrice; 
        cSpread.dAskP = dAskPrice;

        // calculate the current spread price
        double dTmp = CalculateSpdPrice();
        if (dTmp != INVALID_DECIMAL)
            cSpread.dSpdP = dTmp;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateSpreadPrice()" + std::string(cE.what())); }
}

// PC control: update the Position control flag
void OrderHandler::UpdatePCFlagForEntries()
{
    for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
    {
        double dSpdMaP = cSpread.GetSpdMaP();
        lEntryInfo[iEId].iPCControl = 0;

        if ((lEntryInfo[iEId].iEntry > 0) && (cSpread.dPEntryShift > 0))  // positive entries
        {
            double dNewEntryPrc = dSpdMaP + (lEntryInfo[iEId].dEntryMlt - cSpread.dPEntryShift) * cSpread.dDeviation;
            if (dNewEntryPrc < cSpread.dSpdP)
                lEntryInfo[iEId].iPCControl = 1;
        }
        else if ((lEntryInfo[iEId].iEntry < 0) && (cSpread.dNEntryShift > 0))  // negative entries
        {
            double dNewEntryPrc = dSpdMaP + (lEntryInfo[iEId].dEntryMlt + cSpread.dNEntryShift) * cSpread.dDeviation;
            if (dNewEntryPrc > cSpread.dSpdP)
                lEntryInfo[iEId].iPCControl = 1;
        }
    }
}

// PRICE: update the entryinfo prices
void OrderHandler::UpdateEntryInfoPrice()
{
    try
    {
        // calculate the spread price            
        for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
        {
            lEntryInfo[iEId].dSpdPrc = CalculateEntryInitSpdPrc(lEntryInfo[iEId].iEntry);
            lEntryInfo[iEId].dExSpdPrc = CalculateEntryExitSpdPrc(lEntryInfo[iEId].iEntry);

            // calculate the WLeg price
            for (int iLegId = 0; iLegId < iLegN; iLegId++)
            {
                if (iLegId == cSpread.iWLegId)
                {
                    lEntryInfo[iEId].dInitLegPrc[iLegId] = CalculateTheoreticWLegPrcForEntry(iLegId, lEntryInfo[iEId].dSpdPrc, lEntryInfo[iEId].iSpdQty, lEntryInfo[iEId].iOdrQ[iLegId]);
                    lEntryInfo[iEId].dExitLegPrc[iLegId] = CalculateTheoreticWLegPrcForEntry(iLegId, lEntryInfo[iEId].dExSpdPrc, -lEntryInfo[iEId].iSpdQty, -lEntryInfo[iEId].iOdrQ[iLegId]);

                    // check if it is in the quote range
                    lEntryInfo[iEId].bInQuoteRange[iLegId] = IsEntryPriceInQuoteRange(lEntryInfo[iEId].dInitLegPrc[iLegId], lEntryInfo[iEId].iOdrQ[iLegId]);
                    lEntryInfo[iEId].bExInQuoteRange[iLegId] = IsExitPriceInQuoteRange(lEntryInfo[iEId].dExitLegPrc[iLegId], -lEntryInfo[iEId].iHold[iLegId]);                         
                }
                else
                {
                    // get the price array and quantity array
                    if (cCmm->Sign(cSpread.cLegs[iLegId].iRatio * lEntryInfo[iEId].iEntry) < 0)
                    {
                        lEntryInfo[iEId].dInitLegPrc[iLegId] = cSpread.cLegs[iLegId].dBidP;
                        lEntryInfo[iEId].dExitLegPrc[iLegId] = cSpread.cLegs[iLegId].dAskP;
                    }
                    else
                    {
                        lEntryInfo[iEId].dInitLegPrc[iLegId] = cSpread.cLegs[iLegId].dAskP;
                        lEntryInfo[iEId].dExitLegPrc[iLegId] = cSpread.cLegs[iLegId].dBidP;
                    }                      
                }                        
            }

            // handler Init BBO for first cycle
            if (lEntryInfo[iEId].bInitBBO == true)
            {
                if (lEntryInfo[iEId].iEntry > 0)
                {
                    if (cSpread.dSpdP > lEntryInfo[iEId].dSpdPrc)
                    {
                        lEntryInfo[iEId].bInitBBO = false;
                        DBG->LogPrint(0, "INFO: bInitBBO is reset to false for iEntry=" + std::to_string(lEntryInfo[iEId].iEntry) + ", dSpdP=" + std::to_string(cSpread.dSpdP) + 
                            ", EntrySpdP=" + std::to_string(lEntryInfo[iEId].dSpdPrc));
                    }
                }
                else if (lEntryInfo[iEId].iEntry < 0)
                {
                    if (cSpread.dSpdP < lEntryInfo[iEId].dSpdPrc)
                    {
                        lEntryInfo[iEId].bInitBBO = false;
                        DBG->LogPrint(0, "INFO: bInitBBO is reset to false for iEntry=" + std::to_string(lEntryInfo[iEId].iEntry) + ", dSpdP=" + std::to_string(cSpread.dSpdP) + 
                            ", EntrySpdP=" + std::to_string(lEntryInfo[iEId].dSpdPrc));
                    }
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateEntryInfoPrice():" + std::string(cE.what())); }
}

void OrderHandler::UpdateEntryInfoPrice(int iEId)
{
    try
    {
        // calculate the spread price 
        lEntryInfo[iEId].dSpdPrc = CalculateEntryInitSpdPrc(lEntryInfo[iEId].iEntry);
        lEntryInfo[iEId].dExSpdPrc = CalculateEntryExitSpdPrc(lEntryInfo[iEId].iEntry);

        // calculate the WLeg price
        for (int iLegId = 0; iLegId < iLegN; iLegId++)
        {
            if (iLegId == cSpread.iWLegId)
            {
                lEntryInfo[iEId].dInitLegPrc[iLegId] = CalculateTheoreticWLegPrcForEntry(iLegId, lEntryInfo[iEId].dSpdPrc, lEntryInfo[iEId].iSpdQty, lEntryInfo[iEId].iOdrQ[iLegId]);
                lEntryInfo[iEId].dExitLegPrc[iLegId] = CalculateTheoreticWLegPrcForEntry(iLegId, lEntryInfo[iEId].dExSpdPrc, -lEntryInfo[iEId].iSpdQty, -lEntryInfo[iEId].iOdrQ[iLegId]);

                // check if it is in the quote range
                lEntryInfo[iEId].bInQuoteRange[iLegId] = IsEntryPriceInQuoteRange(lEntryInfo[iEId].dInitLegPrc[iLegId], lEntryInfo[iEId].iOdrQ[iLegId]);
                lEntryInfo[iEId].bExInQuoteRange[iLegId] = IsExitPriceInQuoteRange(lEntryInfo[iEId].dExitLegPrc[iLegId], -lEntryInfo[iEId].iHold[iLegId]);
            }
            else
            {
                // get the price array and quantity array
                if (cCmm->Sign(cSpread.cLegs[iLegId].iRatio * lEntryInfo[iEId].iEntry) < 0)
                {
                    lEntryInfo[iEId].dInitLegPrc[iLegId] = cSpread.cLegs[iLegId].dBidP;
                    lEntryInfo[iEId].dExitLegPrc[iLegId] = cSpread.cLegs[iLegId].dAskP;
                }
                else
                {
                    lEntryInfo[iEId].dInitLegPrc[iLegId] = cSpread.cLegs[iLegId].dAskP;
                    lEntryInfo[iEId].dExitLegPrc[iLegId] = cSpread.cLegs[iLegId].dBidP;
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateEntryInfoPrice():" + std::string(cE.what())); }
}

// PRICE: update the price and quanity ladder
/*void OrderHandler::UpdatePrcQtyLadder(int iLeg)
{
    try
    {                
        cSpread.cLegs[iLeg].dBidP = cMsgPrc.dAPIBidP[iLeg];
        cSpread.cLegs[iLeg].iBidQ = cMsgPrc.iAPIBidQ[iLeg];
        cSpread.cLegs[iLeg].dAskP = cMsgPrc.dAPIAskP[iLeg];
        cSpread.cLegs[iLeg].iAskQ = cMsgPrc.iAPIAskQ[iLeg];
    }
    catch (const exception& cE)
    { DBG->LogPrintErr("UpdatePrcQtyLadder(): " + string(cE.what())); }
}  */    

// PL: update the PL on fill event
void OrderHandler::UpdateHoldingInfoOnFill(FillObj& cFillObj)
{
    try
    {
        int iId = cFillObj.iLegId;
        int iQ = abs(cFillObj.iFilledQty);
        double dP = cFillObj.dPrice;


        if( (iId<0) || (iId>=sizeof(iHoldNum)) || (iId>=cSpread.cLegs.size()))
        {
            DBG->LogPrintErr("iId out of range=" + std::to_string(iId)+ ", SizeofHoldNum=" + std::to_string(sizeof(iHoldNum)));
            return;
        }

        // record the holding and current working entry
        iHoldNum[iId] += cFillObj.iFilledQty;

        // get old price            
        double dAvBuyP = cSpread.cLegs[iId].dAvBuyPrice;
        double dAvSellP = cSpread.cLegs[iId].dAvSellPrice;
        int iTotalBuyQ = cSpread.cLegs[iId].iTotalBuyQty;
        int iTotalSellQ = cSpread.cLegs[iId].iTotalSellQty;

        double dOpenBuyP = cSpread.cLegs[iId].dOpenAvBuyP;
        double dOpenSellP = cSpread.cLegs[iId].dOpenAvSellP;
        int iOpenBuyQ = cSpread.cLegs[iId].iOpenBuyQ;
        int iOpenSellQ = cSpread.cLegs[iId].iOpenSellQ;

        // update the parameters
        if (cFillObj.iFilledQty < 0)      // short fill
        {
            cSpread.cLegs[iId].iTotalSellQty = iTotalSellQ + iQ;
            cSpread.cLegs[iId].dAvSellPrice = (dAvSellP * iTotalSellQ + iQ * dP) / cSpread.cLegs[iId].iTotalSellQty;
            cSpread.cLegs[iId].iOpenSellQ = iOpenSellQ + iQ;
            cSpread.cLegs[iId].dOpenAvSellP = (dOpenSellP * iOpenSellQ + iQ * dP) / cSpread.cLegs[iId].iOpenSellQ;
        }
        else
        {
            cSpread.cLegs[iId].iTotalBuyQty = iTotalBuyQ + iQ;
            cSpread.cLegs[iId].dAvBuyPrice = (dAvBuyP * iTotalBuyQ + iQ * dP) / cSpread.cLegs[iId].iTotalBuyQty;
            cSpread.cLegs[iId].iOpenBuyQ = iOpenBuyQ + iQ;
            cSpread.cLegs[iId].dOpenAvBuyP = (dOpenBuyP * iOpenBuyQ + iQ * dP) / cSpread.cLegs[iId].iOpenBuyQ;
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateLegPLInfo():" + std::string(cE.what())); }
}

// PL: update spread P/L
void OrderHandler::UpdatePL()
{
    try
    {
        if (IsExchangeOpen(cSpread.dPreExchangeCloseTimer) == false) return;

        // get the current cycle PL
        double dCyclePL = 0;
        for (int iId = 0; iId < iLegN; iId++)
        {
            // get the instrument price of the instrument             
            double dInstrPrc = cSpread.cLegs[iId].dTheoreticPrc;
            if (INVALID_DECIMAL == dInstrPrc) return;

            // calculat the overall P/L     
            cSpread.cLegs[iId].dPL = (cSpread.cLegs[iId].iTotalSellQty * (cSpread.cLegs[iId].dAvSellPrice - dInstrPrc)
                + cSpread.cLegs[iId].iTotalBuyQty * (dInstrPrc - cSpread.cLegs[iId].dAvBuyPrice))
                * cSpread.cLegs[iId].dPointValue;

            // open P/L calculation (P/L within a cycle without transaction cost         
            cSpread.cLegs[iId].dCyclePL = (cSpread.cLegs[iId].iOpenSellQ * (cSpread.cLegs[iId].dOpenAvSellP - dInstrPrc)
                + cSpread.cLegs[iId].iOpenBuyQ * (dInstrPrc - cSpread.cLegs[iId].dOpenAvBuyP))
                * cSpread.cLegs[iId].dPointValue;

            dCyclePL += cSpread.cLegs[iId].dCyclePL;
        }

        // update the close PL and losslimit
        if (true == IsEveryOrderHedged())
        {
            // get the fill spread qty and PL loss limit               
            double dSpdQty = GetTotalAbsSpdQty(); // GetSpdQty(iHoldNum);                    
            double dSpdPV = abs(cSpread.cLegs[0].dPointValue * cSpread.cLegs[0].iRatio / cSpread.cLegs[0].dMlt);
            double dSpdTransCost = 0;
            for (int i = 0; i < iLegN; i++)
                dSpdTransCost += abs(2 * cSpread.cLegs[i].iRatio * cSpread.cLegs[i].dCost);

            if ((eOdrHdlStat == OdrHdlStat::WorkInit) || (eOdrHdlStat == OdrHdlStat::StopInit))
                cSpread.dOpenLossLimit = abs(dSpdQty * cSpread.dLossLimitMult * cSpread.dDeviation * dSpdPV);

            // update the closed PL if any position get exited.
            if (abs(dSpdQty) < abs(cSpread.dLastSpdQty))   // some position get exited
            {
                cSpread.dCycleClosedPL += (dCyclePL - cSpread.dCycleClosedPL) * abs(cSpread.dLastSpdQty - dSpdQty) / abs(cSpread.dLastSpdQty);
                cSpread.dCycleClosedCost += abs(cSpread.dLastSpdQty - dSpdQty) * dSpdTransCost;

                DBG->LogPrint(0, "INFO: dCyclePL=" +  std::to_string(dCyclePL)
                    + ", dCycleOpenPL=" + std::to_string(dCyclePL - cSpread.dCycleClosedPL)
                    + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
                    + ", dCycleClosedCost=" + std::to_string(cSpread.dCycleClosedCost));
            }

            // update the LastSpdQty
            if (cSpread.dLastSpdQty != dSpdQty)
            {
                DBG->LogPrint(0, "INFO: SpdQty change, OldQty=" + std::to_string(cSpread.dLastSpdQty) + ", NewQty=" + std::to_string(dSpdQty));
                cSpread.dLastSpdQty = dSpdQty;
            }
        }

        // update the ope PL
        cSpread.dCycleOpenPL = dCyclePL - cSpread.dCycleClosedPL;

        // update the potential PL
        if ((true == IsEveryOrderHedged()) && (true == cSpread.IsPrcValid()))
            cSpread.dCyclePotentialPL = CalculatePotentailPL();
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdatePL(): " + std::string(cE.what())); }
}

//
void OrderHandler::UpdatePLForRollOver(int iRQty[])
{
    try
    {
        // spread Qty for rollover                   
        double dRSpdQty = GetSpdQty(iRQty);
        double dSpdQty = GetTotalAbsSpdQty();
        if (dRSpdQty == 0) { DBG->LogPrint(0, "INFO: UpdatePLForRollOver: Qty=0"); return; }

        // update the closed PL if any position get exited.
        DBG->LogPrint(0, "INFO: UpdatePLForRollOver(Before): dRSpdQty=" + std::to_string(dRSpdQty)
            + ", dSpdQty=" + std::to_string(dSpdQty)
            + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
            + ", dCycleOpenPL=" + std::to_string(cSpread.dCycleOpenPL));

        // ClosedPL
        double dCyclePL = cSpread.dCycleOpenPL + cSpread.dCycleClosedPL;
        cSpread.dCycleClosedPL += cSpread.dCycleOpenPL * abs(dRSpdQty) / (abs(dSpdQty) + abs(dRSpdQty));
        cSpread.dCycleOpenPL = dCyclePL - cSpread.dCycleClosedPL;

        DBG->LogPrint(0, "INFO: UpdatePLForRollOver(After): dSpdQty=" + std::to_string(dSpdQty)
            + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
            + ", dCycleOpenPL=" + std::to_string(cSpread.dCycleOpenPL));
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdatePLForRollOver():" + std::string(cE.what())); }
}

// PL: update max P/L
void OrderHandler::UpdateCycleInfo(CycleInfo& cCycInfo)
{

    cCycInfo.sSpdName = cSpread.sSpdName;
    cCycInfo.iLegN = iLegN;

    // set the end time of cycle
    cCycInfo.cStartTime = cSpread.cCycleStartTime;


    cCycInfo.cEndTime = time(0);
    cCycInfo.iCycleNo = cSpread.iCycleNo;


    if (eApiEnv == APIENV::Sim)
        cCycInfo.sExchange = "TTSIM";
    else if(eApiEnv == APIENV::Live)
        cCycInfo.sExchange = "LIVE";
    else
        cCycInfo.sExchange = INVALID_STR;
    cCycInfo.sAccount = cSpread.sAccount;


    // get the cycle quantity
    for (int i = 0; i < iLegN; i++)
    {
        if (cSpread.cLegs[i].iRatio > 0)
            cCycInfo.iQty[i] = cSpread.cLegs[i].iOpenBuyQ;
        else
            cCycInfo.iQty[i] = -cSpread.cLegs[i].iOpenSellQ;
    }

    // calculate the transaction cost and cycle PL                       
    cCycInfo.dTransCost = 0;
    double dCyclePL = 0;
    for (int i = 0; i < iLegN; i++)
    {
        cCycInfo.dTransCost += cSpread.cLegs[i].dCost * 2 * abs(cCycInfo.iQty[i]);
        dCyclePL += cSpread.cLegs[i].dCyclePL;
    }

    // get real PL
    cCycInfo.dRealPL = dCyclePL - cCycInfo.dTransCost;

    // get the slippage and the worst PL in cycle
    cCycInfo.dSlippage = cSpread.dCycleSlippage;

    // manual cutloss flag
    cCycInfo.bManualFlattenFlag = false;
    switch (eExitTp)
    {
        case ExitType::SlowCutLoss:               
            cCycInfo.bManualFlattenFlag = true;
            break;
        
        case ExitType::BBOExit:
            cCycInfo.bManualFlattenFlag = true;
            cCycInfo.dSlippage = 0;
            DBG->LogPrint(0, "INFO: ManualFlatten, Slippage is set to 0");
            break;
    }


    // eex bad cycle flag
    DBG->LogPrint(0, "INFO: CycleInfo: iCycleNo=" + std::to_string(cCycInfo.iCycleNo)
            + ", dRealPL=" + std::to_string(cCycInfo.dRealPL)
            + ", dTransCost=" + std::to_string(cCycInfo.dTransCost)
            + ", dTodayOutCyclePL=" + std::to_string(cSpread.dTodayOutCyclePL)
            + ", dTodayMaxProfit=" + std::to_string(cSpread.dTodayMaxProfit)
            + ", dCycleSlippage=" + std::to_string(cCycInfo.dSlippage));
}       

// GET: get a workleg for flatten
int OrderHandler::GetWLegForFlatten()
{
    double dMaxRatio = 0;
    int iWLeg = 0;
    for (int i = 0; i < iLegN; i++)
    {
        double dLegRatio = abs(((double)cExitPool.iExOdrQ[i]) / cSpread.cLegs[i].iRatio);
        if (dLegRatio > dMaxRatio)
        { iWLeg = i; dMaxRatio = dLegRatio; }
    }
    return iWLeg;
}

// GET: get entry for exit
int OrderHandler::GetEntryForExit(int iEntrySign)
{
    // check the EID
    int iEId = 0;
    int iEntry = 0;
    for (int i = 0; i < cSpread.iMaxEntry; i++)
    {
        iEntry = iEntrySign * lExitIndex[i].iEntryValue;
        iEId = GetEIdOnEntry(iEntry);

        // check if the exit entry in the range
        if (false == IsEntryInQuoteRangeForExit(iEntry))
            continue;

        // check if there is position
        if (lEntryInfo[iEId].IsEntryEmpty(iLegN) == false)
            return iEntry;
    }
    return 0;
}

// GET: get exit entry for RollOver
int OrderHandler::GetEntryForExit_RollOver(int iEntrySign)
{
    // check the EID
    int iEId = 0;
    int iEntry = 0;
    for (int i = 0; i < cSpread.iMaxEntry; i++)
    {
        iEntry = iEntrySign * lExitIndex[i].iEntryValue;
        iEId = GetEIdOnEntry(iEntry);

        // check if there is position
        if (lEntryInfo[iEId].IsEntryEmpty(iLegN) == false)
            return iEntry;
    }
    return 0;
}

// GET: get entry for enter
int OrderHandler::GetEntryForInit(int iEntrySign)
{
    if (eOdrHdlStat != OdrHdlStat::WorkInit) return 0;
    if (bLargeOpenLoss == true) return 0;
    if (bILLiquidFlag == true) return 0;

    int iEntry = 0;
    int iEid = 0;
    for (int iEntryValue = 1; iEntryValue <= cSpread.iMaxEntry; iEntryValue++)
    {
        iEntry = iEntrySign * iEntryValue;
        iEid = GetEIdOnEntry(iEntry);

        // if the entry is already fully filled, then go to the next entry
        if (true == lEntryInfo[iEid].IsEntryFullFilled(iLegN)) continue;

        // if the entry is not valid because the available credit is less than limit
        if (false == lEntryInfo[iEid].bEntryValid) continue;

        // check if the entry in trading range, if this entry is not in range, higher entry is not worth checking
        if (true == lEntryInfo[iEid].IsEntryInQuoteRange(iLegN))
            return iEntry;
    }
    return 0;
}

// GET: get entry for cut
int OrderHandler::GetEntryForFastCut(int iEntrySign)
{
    // check the EID
    int iEId = 0;
    int iEntry = 0;
    for (int i = 0; i < cSpread.iMaxEntry; i++)
    {
        iEntry = iEntrySign * lExitIndex[i].iEntryValue;
        iEId = GetEIdOnEntry(iEntry);
        if (lEntryInfo[iEId].IsEntryEmpty(iLegN) == false)
            return iEntry;
    }
    return 0;
}

// GET: get sum of entry position on entry sign
int OrderHandler::GetSumOfEntryPositionOnEntrySign(int iEntrySign, int iLegId)
{
    int iSum = 0;
    for (int i = 0; i < lEntryInfo.size(); i++)
    {
        if (cCmm->Sign(lEntryInfo[i].iEntry) == iEntrySign)
            iSum += lEntryInfo[i].iHold[iLegId];
    }
    return iSum;
}

// GET: get entry sign on holding
int OrderHandler::GetEntrySignOnHolding()
{
    for (int i = 0; i < iLegN; i++)
    {
        if (iHoldNum[i] != 0)
        {
            return cCmm->Sign(iHoldNum[i] * cSpread.cLegs[i].iRatio);
        }
    }
    return 0;
}

// get the order Id based on entry
int OrderHandler::GetEIdOnEntry(int iEntry)
{
    if (iEntry < 0)
        return iEntry + cSpread.iMaxEntry;
    else if (iEntry > 0)
        return iEntry + cSpread.iMaxEntry - 1;
    else
    {
        DBG->LogPrintErr("GetOIdOnEntry(): iEntry=0, Return value is wrong");
        return -1;
    }
}

// GET: get order id on entry
int OrderHandler::GetIdOfOrder(const std::string& sSitekey, OdrTp eOdrTp)
{
    if (eOdrTp == OdrTp::InitOdr)
    {
        for (int i = 0; i < lInitSpdOdr.size(); i++)
        {
            if (lInitSpdOdr[i].sSiteKey == sSitekey)
                return i;
        }
        return -1;
    }
    else
    {
        for (int i = 0; i < lExitSpdOdr.size(); i++)
        {
            if (lExitSpdOdr[i].sSiteKey == sSitekey)
                return i;
        }
        return INVALID_INT;
    }
}

// GET: get the distance
double OrderHandler::GetDistance(double dDev)
{
    if (bMAValid == false)
        return INVALID_DECIMAL;
    else
    {
        return (cSpread.dSpdP - cSpread.GetSpdMaP()) / dDev;
    }
}

// GET: get the valid entry number
int OrderHandler::GetValidEntryNum()
{
    try
    {
        int iNum = 0;
        for (int i = 0; i < lEntryInfo.size(); i++)
        {
            if (lEntryInfo[i].iEntry < 0) continue;
            if (lEntryInfo[i].bEntryValid == true)
                iNum++;
        }
        return iNum;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("GetValidEntryNum():" + std::string(cE.what())); }
    return INVALID_INT;
}

// GET: get spd qty
double OrderHandler::GetSpdQty(int iQty[])
{
    try
    {       
        double dSpdQty = 0;
        double dSpdQtyLeg = 0;
        for (int i = 0; i < iLegN; i++)
        {
            dSpdQtyLeg = ((double)iQty[i]) / cSpread.cLegs[i].iRatio;
            dSpdQty += dSpdQtyLeg / iLegN;           
        }
        
        return dSpdQty;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("GetSpdQty:" + std::string(cE.what())); }
    return 0;
}

// GET: get total spdQty
double OrderHandler::GetTotalAbsSpdQty()
{
    double dSpdQty = 0;
    for (int i = 0; i < lEntryInfo.size(); i++)
    {
        if (lEntryInfo[i].IsEntryEmpty(iLegN) == true) continue;
        dSpdQty += abs(GetSpdQty(lEntryInfo[i].iHold));
    }
    return dSpdQty;
}                

// GET: get current windowsize
double OrderHandler::GetCurrentWinSize()
{
    switch (eMaType)
    {
        case MaType::CutMA:
            return cSpread.dCLWinSize_LIVE;

        case MaType::AutoExitMA:
            return cSpread.dAutoExitWinSize;

        case MaType::NormalMA:
        default:
            return cSpread.dWinSize;

    }
}

// GET: get valid entry for cancelation
int OrderHandler::GetFirstValidEntryForCancellation(int iEntrySign)
{
    int iEntry = 0;
    int iEId = 0;
    for (int i = 0; i < cSpread.iMaxEntry; i++)
    {
        iEntry = (cSpread.iMaxEntry - i) * iEntrySign;
        iEId = GetEIdOnEntry(iEntry);

        if (lEntryInfo[iEId].IsEntryEmpty(iLegN) == true) continue;
        if (lEntryInfo[iEId].IsEntryValidForCancellation(iLegN, cSpread) == false) continue;

        return iEntry;
    }
    return 0;
}

// GET: get first PC control Entry
int OrderHandler::GetFirstPCNEntry()
{
    int iEId = 0;
    for (int i = 1; i <= cSpread.iMaxEntry; i++)
    {
        iEId = GetEIdOnEntry(-i);
        if (lEntryInfo[iEId].iPCControl == 1)
            return -i;
    }
    return 0;
}

// GET: get first PC control Entry
int OrderHandler::GetFirstPCPEntry()
{
    int iEId = 0;
    for (int i = 1; i <= cSpread.iMaxEntry; i++)
    {
        iEId = GetEIdOnEntry(i);
        if (lEntryInfo[iEId].iPCControl == 1)
            return i;
    }
    return 0;
}

// System: show order status
void OrderHandler::ShowOdrStatus(int iOId, SpdOdr& cSpdOdr, OdrTp eOdrTp)
{
    std::string sOut = "ORDERSTAT: " + cSpdAlgo->odrTpToString(eOdrTp);
    sOut += "Order[" + std::to_string(iOId) + "]: Qty=" + std::to_string(cSpdOdr.iOdrQ);
    sOut += ", Fill=" + std::to_string(cSpdOdr.iFillQ);
    sOut += ", Del=" + std::to_string(cSpdOdr.iDelQ);
    sOut += ", SiteKey=" + cSpdOdr.sSiteKey;
    sOut += ", Entry=" + std::to_string(cSpdOdr.iEntry);
    sOut += ", LegId=" + std::to_string(cSpdOdr.iLegId);            
    sOut += ", Price=" + cSpdOdr.sPrice;
    sOut += ", State=" + cSpdAlgo->odrStateToString(cSpdOdr.eState);
    sOut += ", WLeg=" + std::to_string(cSpread.iWLegId);           
    DBG->LogPrint(0, sOut);
}

void OrderHandler::ShowEntryInfo()
{
    // entry info           
    for (int i = 0; i < lEntryInfo.size(); i++)
    {
        DBG->LogPrint(0, "EntryInfo[" + std::to_string(i) + "], Entry=" + std::to_string(lEntryInfo[i].iEntry)
            + ", Qty=" + cCmm->arrayToString(lEntryInfo[i].iOdrQ, iLegN)
            + ", Hold=" + cCmm->arrayToString(lEntryInfo[i].iHold, iLegN));
    }
}

void OrderHandler::ShowOdrAndEntryStatus()
{
    // init order
    DBG->LogPrint(0, "----------------------------------------------------------------------------");
    DBG->LogPrint(0, "INFO: eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));

    for (int i = 0; i < lInitSpdOdr.size(); i++)
        ShowOdrStatus(i, lInitSpdOdr[i], OdrTp::InitOdr);

    for (int i = 0; i < lExitSpdOdr.size(); i++)
        ShowOdrStatus(i, lExitSpdOdr[i], OdrTp::ExitOdr);


    int iEntryHoldN[iLegN];
    int iEntryHoldP[iLegN];
    for (int i = 0; i < iLegN; i++)
    {
        iEntryHoldN[i] = GetSumOfEntryPositionOnEntrySign(-1, i);
        iEntryHoldP[i] = GetSumOfEntryPositionOnEntrySign(1, i);
    }
    DBG->LogPrint(0, "Total Hold=" + cCmm->arrayToString(iHoldNum, iLegN)
        + ", EntryHoldN=" + cCmm->arrayToString(iEntryHoldN, iLegN)
        + ", EntryHoldP=" + cCmm->arrayToString(iEntryHoldP, iLegN));

    // cutloss exit pool 
    if (eExitTp != ExitType::NormalExit)
        DBG->LogPrint(0, "ExitPool, EntrySign=" + std::to_string(cExitPool.iEntrySign)
            + ", Qty=" + cCmm->arrayToString(cExitPool.iExOdrQ, iLegN)
            + ", Hold=" + cCmm->arrayToString(cExitPool.iExFillQ, iLegN));
    DBG->LogPrint(0, "-----------------------------------------------------------------------------");
}

// get exchange index in the list
int OrderHandler::GetExchangeIndex(const std::string& sExchange, std::vector<ExchangeStatus>& lExStatus)
{
    if (lExStatus.size() == 0) return -1;
    for (int i = 0; i < lExStatus.size(); i++)
    {
        if (lExStatus[i].sExchange==sExchange)
            return i;
    }
    return -1;
}




