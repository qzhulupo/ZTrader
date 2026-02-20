#include "OrderHandler.h"


void OrderHandler::APIReload()
{
    try
    {
        cMsgBoxPrc.Init(cSpread);
        cMsgBoxOdrAndCmd.Init(cSpread.sSpdName);
        bMsgBoxInited = true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("TTReload():" + std::string(cE.what())); }
}

// thread run
void OrderHandler::APIPrcThreadRun()
{
    MsgPrc cMsgPrc;
    DBG->LogPrint(0, "ACT: APIPrcThreadRun thread is initiated.");

    while (!exitOrderHandler.load())
    {
        cMsgBoxPrc.cEventPrc.WaitOne();
        if (false == bMsgBoxInited) continue;

        cMsgBoxPrc.GetPrcUpdate(cMsgPrc);

        // andler the         
        {std::lock_guard<std::mutex> lock(oOdrHdlerLock);  
        HandlerPrcUpdate(cMsgPrc);
        }
          
    }
    DBG->LogPrint(0, "INFO: APIPrcThreadRun is exited.");
}


void OrderHandler::APIOdrThreadRun()
{
    std::string sDesp = "";
    std::vector<FillObj> lFillObj;
    std::vector<OdrRpt> lOdrRpt;
    std::vector<MessageTp> lMsg;
    DBG->LogPrint(0, "ACT: APIOdrThreadRun thread is initiated.");

    while (!exitOrderHandler.load())
    {
        cMsgBoxOdrAndCmd.cEventOdr.WaitOne();
        if (false == bMsgBoxInited) continue;        

        // order info including fill and other information
        cMsgBoxOdrAndCmd.GetFill(lFillObj);
        cMsgBoxOdrAndCmd.GetRpt(lOdrRpt);
        cMsgBoxOdrAndCmd.GetMsgs(lMsg);
        {std::lock_guard<std::mutex> lock(oOdrHdlerLock);

        // fill  
        if (lFillObj.size() > 0)
        {
            for (int i = 0; i < lFillObj.size(); i++) 
                APIOnOrderFillData(lFillObj[i]);               
        }

        // odrRpt
        if (lOdrRpt.size() > 0)
        {
            for (int i = 0; i < lOdrRpt.size(); i++)
            {
                
                switch (lOdrRpt[i].eOdrStatusTp)
                {
                    case OdrStatusTp::DelConfirm:
                        APIOnOrderDeleted(lOdrRpt[i].sSiteKey, lOdrRpt[i].iQty);
                        break;

                    case OdrStatusTp::ActionRej:
                        APIOnOrderActionRejected(lOdrRpt[i].sSiteKey, lOdrRpt[i].sAction, lOdrRpt[i].sInfo);
                        break;
                }
                
            }
        }
       
        // message
        if (lMsg.size() > 0)
        {
            for (int i = 0; i < lMsg.size(); i++)
            {

                switch (lMsg[i])
                {
                    case MessageTp::SavePosition:
                        if (true == SavePosition(SaveTp::Normal))  // true: autosave
                            sDesp = "Position saved";
                        else
                            sDesp = "Fail to Save Position";
                        break;

                    case MessageTp::LoadPosition:
                        if (eOdrHdlStat == OdrHdlStat::Loaded)
                            RetrievePosition(SaveTp::Normal);
                        else
                        {
                            DBG->LogPrint(0, "INFO: can not load position for eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));
                            sDesp = "Can not load position";
                        }
                        break;

                    case MessageTp::LoadAutoSavePosition:
                        if (eOdrHdlStat == OdrHdlStat::Loaded)
                            RetrievePosition(SaveTp::Auto);   // load auto save positions
                        else
                        {
                            DBG->LogPrint(0, "INFO: can not load position for eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));
                            sDesp = "Can not load position";
                        }
                        break;

                    case MessageTp::Close:
                        if ((eOdrHdlStat == OdrHdlStat::Loaded) || (eOdrHdlStat == OdrHdlStat::Init))
                            bCloseFormFlag = true;
                        else if (true == SavePosition(SaveTp::Normal))
                            bCloseFormFlag = true;
                        else
                            sDesp = "Fail to Save Position";
                        break;
                    case MessageTp::SetMAAsIs: SetMA(); break;
                    case MessageTp::StartTrade:
                        if ((bPauseFlag == true) && (bMAValid == true))
                            OrderHandlerStartMsgProc();
                        break;
                    case MessageTp::Pause: SetPauseFlag(true); break;
                    case MessageTp::Resume: SetPauseFlag(false); break;
                    case MessageTp::StopInit: StopInitOrder("StopInit Msg Received"); break;
                    case MessageTp::TimeOut: OrderHandlerOneSecTimerMsgProc(); break;
                }
            }
        }
        }// lock        
    }
    DBG->LogPrint(0, "INFO: APIOdrThreadRun is exited.");
}

// price 
void OrderHandler::HandlerPrcUpdate(MsgPrc& cMsgPrc)
{      

    for (int iInstrId = 0; iInstrId < iLegN; iInstrId++)
    {
        //cout<<"---------------------------HandlerPrcUpdate got the price:"<<cSpread.cLegs[iInstrId].sContract<<cMsgPrc.bLegPrcValid[iInstrId]<<endl;
        if (cMsgPrc.bLegPrcValid[iInstrId] == false) continue;

        //cout<<"---------------------------HandlerPrcUpdate got the price:"<<cSpread.cLegs[iInstrId].sContract<<endl;
        if (bCloseFormFlag == true) { DBG->LogPrint(0, "HandlerPrcUpdate stop, bCloseFormFlag=true."); return; }

        // get the statistics
        cSpread.cLegs[iInstrId].iDepthMsgNum++;
        cSpread.cLegs[iInstrId].dSettleP = cMsgPrc.dSettlement[iInstrId];

        //cout<<"Ready to feed the price "<<cMsgPrc.dAPIBidP[iInstrId]<<endl;

        // if it is the first OnNotifyDepthData message
        if (false == cSpread.cLegs[iInstrId].bPriceValid)
        {
            // set the value to true
            if ((cMsgPrc.iAPIBidQ[iInstrId] != 0) && (cMsgPrc.iAPIAskQ[iInstrId] != 0))
            {
                DBG->LogPrint(0, "INFO: Instr[" + std::to_string(iInstrId) + "]: First PrcUpdate, Contract=" + cSpread.cLegs[iInstrId].sContract);
                std::cout<<"First price for"<<cSpread.cLegs[iInstrId].sContract<<std::endl;
                cSpread.cLegs[iInstrId].dTickSize = cMsgPrc.dTickSize[iInstrId];
                cSpread.cLegs[iInstrId].dPointValue = cMsgPrc.dPointValue[iInstrId];
                cSpread.cLegs[iInstrId].bPriceValid = true;

                // log display
                DBG->LogPrint(0, "INFO: Instr[" + std::to_string(iInstrId) + "]: First PrcUpdate, " + cSpread.cLegs[iInstrId].sContract
                    + ", Bid(" + std::to_string(cMsgPrc.dAPIBidP[iInstrId]) + "," + std::to_string(cMsgPrc.iAPIBidQ[iInstrId]) + ")"
                    + ", Ask(" + std::to_string(cMsgPrc.dAPIAskP[iInstrId]) + "," + std::to_string(cMsgPrc.iAPIAskQ[iInstrId]) + ")"
                    + ", TickStep=" + std::to_string(cSpread.cLegs[iInstrId].dTickSize)
                    + ", PointValue=$" + std::to_string(cSpread.cLegs[iInstrId].dPointValue));
            }
            else
                return;
        }


        // update the price and quantity ladder
        cSpread.cLegs[iInstrId].dBidP = cMsgPrc.dAPIBidP[iInstrId];
        cSpread.cLegs[iInstrId].iBidQ = cMsgPrc.iAPIBidQ[iInstrId];
        cSpread.cLegs[iInstrId].dAskP = cMsgPrc.dAPIAskP[iInstrId];
        cSpread.cLegs[iInstrId].iAskQ = cMsgPrc.iAPIAskQ[iInstrId];

        // update the price on leg
        if (true == cSpread.cLegs[iInstrId].bPriceValid)
        {
            double dPrc = CalculateInstruPrice(iInstrId);
            if (dPrc != INVALID_DECIMAL)
                cSpread.cLegs[iInstrId].dTheoreticPrc = dPrc;
        }

        // update the spread price 
        if (true == IsItReadyToCalculateSpreadPrice())
            UpdateSpreadPrice();
        else
            return;

        // if the MA price is not valid yet, then the price update will not be handled
        if (bMAValid == true)
            AdjustOrderPrice();
    }   
}

// orders
void OrderHandler::APIOnOrderFillData(FillObj& cFillObj)
{
    try
    {  
        DBG->LogPrint(0, "INFO: OnOrderFillData: " + cSpdAlgo->odrTpToString(cFillObj.eOdrTp) +
        ", sContract=" + cFillObj.sContract + 
        ", Entry=" + std::to_string(cFillObj.iEntry) +
        ", WLeg=" + std::to_string(cFillObj.iWLeg) +
        ", LegId=" + std::to_string(cFillObj.iLegId) +
        ", Qty=" + std::to_string(cFillObj.iFilledQty) +
        ", Price=" + std::to_string(cFillObj.dPrice) +
        ", SiteKey=" + cFillObj.sSiteKey +
        ", OrderNo=" + cFillObj.sOrderNo);

        // update the statistics value
        if(cFillObj.iLegId >= cSpread.cLegs.size())
        {
            DBG->LogPrintErr("Wrong legId=" + cSpread.cLegs.size());
            return;
        }
        cSpread.cLegs[cFillObj.iLegId].iFillNum += abs(cFillObj.iFilledQty);

        // update and insert the fill to the memory             
        cFillObj.sSpreadName = cSpread.sSpdName;
        cFillObj.cFillTime = time(0);
        cFillObj.sProduct = cSpread.cLegs[cFillObj.iLegId].sProduct;
        cFillObj.sAccount = cSpread.sAccount;
        lFills.push_back(cFillObj);

        // fill sign check
        if (false == FillSignCheck(cFillObj))
        {
            DBG->LogPrintErr("Failed on fill sign check. StopAll!");
            StopAllTrading("Fill Sign Check Fail", true);
            return;
        }

        

        // update the leg P/L
        DBG->LogPrint(0, "To UpdateHoldingInfoOnFill ");
        UpdateHoldingInfoOnFill(cFillObj);

        // handle the fill event
        DBG->LogPrint(0, "To HandleFillEvent ");
        HandleFillEvent(cFillObj);

    
        DBG->LogPrint(0, "Fill is handled ");
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrint(0, "INFO: APIOnOrderFillData():" + std::string(cE.what())); }
}

void OrderHandler::APIOnOrderDeleted(const std::string& sSiteOrderKey, int delQty)
{
    try
    {
       
        DBG->LogPrint(0, "INFO: Order Deleted with SiteKey=" + sSiteOrderKey + ", delQty=" + std::to_string(delQty));
        if (bCloseFormFlag == true) { DBG->LogPrint(0, "ttOrderSet_OnOrderDeleted stop, bCloseFormFlag=true."); return; }

        // match the init order
        for (int i = 0; i < lInitSpdOdr.size(); i++)
        {
            if (sSiteOrderKey==lInitSpdOdr[i].sSiteKey)
            {
                DBG->LogPrint(0, "INFO: InitOrder Deleted. OdrQ=" + std::to_string(lInitSpdOdr[i].iOdrQ) + ", Filled=" + std::to_string(lInitSpdOdr[i].iFillQ) + 
                    ", DelQty=" + std::to_string(delQty));
                if (abs(lInitSpdOdr[i].iOdrQ - lInitSpdOdr[i].iFillQ) == delQty)
                {
                    DBG->LogPrint(0, "INFO: InitOrder Deleted, iEntry=" + std::to_string(lInitSpdOdr[i].iEntry) + ", LegId=" + std::to_string(lInitSpdOdr[i].iLegId));
                    lInitSpdOdr.erase(lInitSpdOdr.begin() + i);                                
                }
                else
                {
                    lInitSpdOdr[i].eState = OdrStat::DelCof;
                    lInitSpdOdr[i].dDelConfirmTime = cSpdAlgo->GetCurTime();
                    lInitSpdOdr[i].iDelQ = cCmm->Sign(lInitSpdOdr[i].iOdrQ) * delQty;
                    DBG->LogPrint(0, "INFO: InitOdr enter DelCof Status, waiting for fill...");

                    if (abs(lInitSpdOdr[i].iDelQ + lInitSpdOdr[i].iFillQ) > abs(lInitSpdOdr[i].iOdrQ)) { 
                        StopAllTrading("Wrong Del Qty", true); 
                        DBG->LogPrintErr("APIOnOrderDeleted(): Init, iOdrQ=" + std::to_string(lInitSpdOdr[i].iOdrQ) + 
                        ", iDelQ=" + std::to_string(lInitSpdOdr[i].iDelQ) + ", iFillQ=" + std::to_string(lInitSpdOdr[i].iFillQ)); 
                    }
                }
                return;
            }
        }

        // match the exit order if no init order is found
        for (int i = 0; i < lExitSpdOdr.size(); i++)
        {
            if (sSiteOrderKey==lExitSpdOdr[i].sSiteKey)
            {
                DBG->LogPrint(0, "INFO: ExitOrder Deleted. OdrQ=" + std::to_string(lExitSpdOdr[i].iOdrQ) + ", Filled=" + std::to_string(lExitSpdOdr[i].iFillQ) + 
                    ", DelQty=" + std::to_string(delQty));
                if (abs(lExitSpdOdr[i].iOdrQ - lExitSpdOdr[i].iFillQ) == delQty)
                {
                    DBG->LogPrint(0, "INFO: ExitOdr Deleted, iEntry=" + std::to_string(lExitSpdOdr[i].iEntry) + ", LegId=" + std::to_string(lExitSpdOdr[i].iLegId));                   
                    lExitSpdOdr.erase(lExitSpdOdr.begin()+i);                                                                
                }
                else
                {
                    lExitSpdOdr[i].eState = OdrStat::DelCof;
                    lExitSpdOdr[i].dDelConfirmTime = cSpdAlgo->GetCurTime();
                    lExitSpdOdr[i].iDelQ = cCmm->Sign(lExitSpdOdr[i].iOdrQ) * delQty;
                    DBG->LogPrint(0, "INFO: ExitOdr enter DelCof Status, waiting for fill...");

                    if (abs(lExitSpdOdr[i].iDelQ + lExitSpdOdr[i].iFillQ) > abs(lExitSpdOdr[i].iOdrQ)) { 
                        StopAllTrading("Wrong Del Qty", true); 
                        DBG->LogPrintErr("APIOnOrderDeleted(): Exit, iOdrQ=" + std::to_string(lExitSpdOdr[i].iOdrQ) + ", iDelQ=" + std::to_string(lExitSpdOdr[i].iDelQ) + 
                            ", iFillQ=" + std::to_string(lExitSpdOdr[i].iFillQ)); 
                    }                          
                }
                return;
            }
        }

        // no order can be found 
        DBG->LogPrint(0, "Warning: No order can be found for SiteKey=" + sSiteOrderKey);
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("APIOnOrderDeleted():" + std::string(cE.what())); }
}

void OrderHandler::APIOnOrderActionRejected(const std::string& sSiteOrderKey, const std::string& sRejAction, const std::string& sRejectMessage)
{
    try
    {
        DBG->LogPrintErr("OnOrderActionRejected: SpdName=" + cSpread.sSpdName + ", SiteKey=" + sSiteOrderKey + ", Action=" + sRejAction + ", sRejectMessage=" + sRejectMessage);
     
        if (sRejAction=="ORD_ACTION_ADD")
        {
            if (bPauseFlag == false)
            {
                DeleteAllOrders();
                SetWarnEvent(WarnEvent::SystemFail);
                SetPauseFlag(true);
                DBG->LogPrintErr("Order placement is failed.");
            }
        }
        
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("ttOrderSet_OnOrderActionRejected():" + std::string(cE.what())); }
}

/////////////////////////////
//  functions using API
////////////////////////////////////
bool OrderHandler::UpdateAnOrder_Price(const std::string& sSiteKey, const std::string& sOdrP, int iLeg)
{
    try
    {

        bool bSuccess = pAPIHander->UpdateAnOrder_Price(sSiteKey, sOdrP, cSpread.sSpdName, cSpread.cLegs[iLeg].sContract);
        if (bSuccess)          // update Order (0:change, 1:cancel/replace)   
        {
            DBG->LogPrint(0, "Price Updated,  sSiteKey=" + sSiteKey + ", sOdrP=" + sOdrP);
            cSpread.cLegs[iLeg].iOdrUpdateMsgNum++;
        }
        else
            cSpread.cLegs[iLeg].iOdrUpdateFailNum++;
        return bSuccess;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateOneOrderPrice():" + std::string(cE.what())); }
    return false;
}

std::string OrderHandler::SendAnOrder(SpdOdr& cSpdOdr)
{
    std::string sSiteKey = INVALID_STR;
    int iLegId = cSpdOdr.iLegId;
    try
    {
        // check the total P/L loss
        MacroRiskCheck();

        // Check Holdnum
        if (false == PositionCheck(false))
        {
            DBG->LogPrintErr("Holding Check Failed!!!");
            StopAllTrading("Holding Check Fail", true);
            return INVALID_STR;
        }

        // order size check
        if (false == OrderSizeCheck(cSpdOdr))
        {
            DBG->LogPrintErr("OrderSize Check Failed!!!");
            StopAllTrading("OrderSize Check Fail", true);
            return INVALID_STR;
        }

        // check if the tatus is stop all
        if ((eOdrHdlStat == OdrHdlStat::StopAll) || (eOdrHdlStat == OdrHdlStat::Init) || (eOdrHdlStat == OdrHdlStat::Loaded))
        { DBG->LogPrintErr("SendAnOrder(): Can not place order for wrong status, eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)); return INVALID_STR; }

        // start to send order
        DBG->LogPrint(0, "INFO: Start Sending Order: iLegId=" + std::to_string(iLegId)
                    + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP) + "(" + std::to_string(cSpread.cLegs[iLegId].iBidQ)
                    + "), Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP) + "(" + std::to_string(cSpread.cLegs[iLegId].iAskQ)
                    + "), Price=" + cSpdOdr.sPrice
                    + ", OdrQ=" + std::to_string(cSpdOdr.iOdrQ));

        OrderRcd cOrderRcd;
        cOrderRcd.iLegId = iLegId;
        cOrderRcd.iQty = cSpdOdr.iOdrQ;
        cOrderRcd.iFillOrDelQty = 0;
        cOrderRcd.sOdrP = cSpdOdr.sPrice;
        cOrderRcd.eOdrNt = cSpdOdr.eOdrTp;
        cOrderRcd.iWLeg = cSpread.iWLegId;
        cOrderRcd.iEntry = cSpdOdr.iEntry;
        cOrderRcd.sContract = cSpdOdr.sContract;               
        cOrderRcd.sExchange = cSpread.cLegs[iLegId].sExchange;
        cOrderRcd.sTTAccount = cSpread.cLegs[iLegId].sTTAccount;               
        cOrderRcd.sSpdName = cSpread.sSpdName;               
        sSiteKey = pAPIHander->SendAnOrder(cOrderRcd);
        if (sSiteKey == INVALID_STR)
        {
            StopAllTrading("SndOdr Fail to place", true);
        }
        else
        {
            cSpread.cLegs[iLegId].iOdrSentMsgNum++;
            DBG->LogPrint(0, "OrderSent:" + cSpread.cLegs[iLegId].sContract +                   
                ", " + sStratSerialCode +                  
                ", " + cSpdAlgo->odrTpToString(cSpdOdr.eOdrTp) +                  
                ", iWLeg=" + std::to_string(cOrderRcd.iWLeg) +
                ", Leg=" + std::to_string(iLegId) +     
                ", Entry=" + std::to_string(cSpdOdr.iEntry) +     
                ", Qty=" + std::to_string(cSpdOdr.iOdrQ) +
                ", Price=" + cSpdOdr.sPrice + 
                ", TTAccount=" + cSpread.cLegs[iLegId].sTTAccount +
                ", " + sSiteKey);
        }
    }
    catch (const std::exception& cE)
    {
        StopAllTrading("SndOdr Fail to place", true);
        DBG->LogPrintErr("SndOdr:" + std::string(cE.what()));
        return INVALID_STR;
    }
    return sSiteKey;
}

void OrderHandler::DeleteAnOrder(const std::string& sSiteKey)
 {
    DBG->LogPrint(0, "INFO: Delete order with SiteKey=" + sSiteKey);    
    if (INVALID_STR == sSiteKey)
    { DBG->LogPrint(0, "INFO: Invalid Sitekey"); return; }
    try
    {
        pAPIHander->DeleteAnOrder(sSiteKey);
        for (int i = 0; i < iLegN; i++)
            cSpread.cLegs[i].iOdrDelMsgNum++;

        DBG->LogPrint(0, "INFO: Order with SiteKey=" + sSiteKey + " is deleted." );               
    }
    catch (const std::exception& cE)
    {
        DBG->LogPrintErr("DeleteOneOrder()" + std::string(cE.what()));                
    }
}

void OrderHandler::DeleteAllOrders()
{
    try
    {
        cDelAllTime = time(0);
        DBG->LogPrint(0, "INFO: DeleteAllOrders(): All orders are deleted for Process=" + sStratSerialCode);
        pAPIHander->DeleteAllOrdersForSpd(cSpread.sSpdName);

        for (int i = 0; i < iLegN; i++)
            cSpread.cLegs[i].iOdrDelMsgNum++;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("DeleteAllOrders():" + std::string(cE.what())); }

}
