#ifndef _APIHANDLER_H__
#define _APIHANDLER_H__      


#include "Debug.h"
#include "DBSQLHandler.h"
#include "TTAPIFunc.h"
#include <functional>  // For std::function

// function pointer
using ZTraderPriceUpdateHandler = function<void(const Product&)>; // can be called in lambda function
using ZTraderOdrReportHandler = function<void(const string sSpdName, OdrRpt&)>;
using ZTraderFillHandler = function<void(const string sSpdName, FillObj&)>;
 


class APIHander
{
    private:
    DBGClass * DBG = nullptr;
    DBSQLHandler * cDBSQLHandler = nullptr;       

    // status
    bool bContractFlag = false;
    APIENV eApienv = APIENV::Unknown;
    string sTag50 = "QZHU";

    // XT API Classes
    mutex oOdrLock;
    vector<OrderRcd> lOrderRcd;      

    // product and instrument   
    mutex oPrcLock;    
    vector<Product> lProduct;   
    unordered_map<string, int> hashProduct;   

      // exchange status 
    mutex oGuiDataLock;
    vector<ExchangeStatus> lExchangeStatus;
    vector<string> lRTSpdNameList;
    vector<string> lRTPdNameList;    

    // tt gate way and order set 
    string sStratSerialCode;
    TTAPIFunc tf[1];         

    CMM cCmm[1];
    SpreadAlgo cSpdAlgo[1];

    // function pointer
    ZTraderPriceUpdateHandler ztPriceHandler = nullptr; 
    ZTraderOdrReportHandler ztOdrReportHandler = nullptr;
    ZTraderFillHandler ztFillHandler = nullptr;

    public:

    void Init(DBGClass * cD, DBSQLHandler * cDB);
    inline bool IsAPIShutDown()
    {
      //  return tf.m_isShutdown;
        return true;
    }
    inline void APITermination()
    {
        tf->ThreadTermination();             
    }
    inline void UpdatePrcToAllSpd()
    {
        Product cP;
        for (int iPd = 0; iPd < lProduct.size(); iPd++)
        {
            // one has to check if the price is valid before update price to 
            if (false == lProduct[iPd].bPrcValid)
                continue;

            {lock_guard<mutex> lock(oPrcLock);
                lProduct[iPd].Clone(cP);
                DBG->LogPrint(0, "UpdatePrcToAllSpd(): Contract=" + cP.sContract + ", Bid=" + to_string(cP.dBidP) + ", AskP=" + to_string(cP.dAskP));
            }
            
            // call 
            ztPriceHandler(cP); 
        }
    }
    inline void GetSettlementPrc()
    {          

        DBG->LogPrint(0, "INFO: Get settlement price for all contract.");      
        {lock_guard<mutex> lock(oPrcLock);
            for (int i = 0; i < lProduct.size(); i++)
            {
                if (lProduct[i].dTTPointValue <= 0) continue;                   

                // get the settle price, and set the price limit for the instrument
                //var settlement = null;
                
                DBG->LogPrint(0, "INFO: Contract=" + lProduct[i].sContract + ", dSettleP=" + to_string(lProduct[i].dSettleP));
            }
        }
    }

    // register function pointer
    inline void RegisterPriceUpdateHandler(ZTraderPriceUpdateHandler handler)
    {
        ztPriceHandler = handler;
    }
    inline void RegisterOrderReportHandler(ZTraderOdrReportHandler handler)
    {
        ztOdrReportHandler = handler;
    }
    inline void RegisterFillHandler(ZTraderFillHandler handler)
    {
        ztFillHandler = handler;
    }
    

    // order handling
    inline string SendAnOrder(OrderRcd& cOdr)
    {
        try
        {
            // sim and live check
            if ((eApienv == APIENV::Live) && (cOdr.sSpdName.find("LIVE") != string::npos))
            { DBG->LogPrintErr("SendAnOrder(): can place sim order in live enviorement"); return INVALID_STR; }

            // get the price
            string sAPIName = cSpdAlgo->ConvertToAPIName(cOdr.sContract, cOdr.sExchange);
            int iInstrId = (int)hashProduct[sAPIName];
            double dTTPVMult = lProduct[iInstrId].dTTPVMult;

            // send the order                
            cOdr.sTag50 = GetTag50();   // set tag50
            if (dTTPVMult == 0)
            { DBG->LogPrintErr("SendAnOrder(): Wrong dTTPVMult=" + to_string(dTTPVMult)); return INVALID_STR;  }
            string sSiteKey = tf->SndOdr(cOdr, dTTPVMult);
            if (sSiteKey != INVALID_STR)
            {
                cOdr.sSiteKey = sSiteKey;
                cOdr.eOdrStatus = RTStatus::Placed;   // 2019/05/02 Order is placed but not confirmed yet                 
                {lock_guard<mutex> lock(oOdrLock);     // 2018.04.16 needs a lock to avoid conflict on lOrderRcd                        
                    lOrderRcd.push_back(cOdr);
                    DBG->LogPrint(0, "OrderSent:" + cOdr.sSpdName +
                        ", " + cOdr.sContract +
                        ", " + cSpdAlgo->odrTpToString(cOdr.eOdrNt) +                  // Tag(1)
                        ", iWLeg=" + to_string(cOdr.iWLeg) +             // Tag(2)                                                                       
                        ", Leg=" + to_string(cOdr.iLegId) +              // Tag(3)
                        ", Entry=" + to_string(cOdr.iEntry) +            // Tag(4)
                        ", Qty=" + to_string(cOdr.iQty) +
                        ", Price=" + cOdr.sOdrP +
                        ", Tag50=" + cOdr.sTag50 +
                        ", dTTPVMult=" + to_string(dTTPVMult) +
                        ", " + sSiteKey);
                }
            }
            else
                DBG->LogPrintErr("Faile to place order for SpdName=" + cOdr.sSpdName);
            return sSiteKey;
        }
        catch (exception& cE)
        {
            DBG->LogPrintErr("SendAnOrder():" + string(cE.what()));
        }
        return INVALID_STR;
    }
    inline int DeleteAnOrder(const string& sSiteKey)
    {
        try
        {
            if (true == tf->DeleteAnOrder(sSiteKey))
                DBG->LogPrint(0, "INFO: Delete Order with sitekey=" + sSiteKey);
            else
                DBG->LogPrintErr("Fail to delete the order with sitekey=" + sSiteKey);
        }
        catch (exception& cE)
        {
            DBG->LogPrintErr("UpdateAnOrder_Price():" + string(cE.what()));
        }
        return 0;
    }
    inline bool UpdateAnOrder_Price(const string& sSiteKey, const string& sOdrP, const string& sSpdName, const string& sContract)
    {
        try
        {
            double dTTPVMult = 1;            
            {lock_guard<mutex> lock(oOdrLock);
                // update the order
                int iOid = GetOIdFromSiteKey(sSiteKey);
                if (iOid < 0)
                {
                    DBG->LogPrintErr("UpdateAnOrder_Price: Can't find Order Id from sitekey=" + sSiteKey);
                    return false;
                }

                // in Placed status, the confirmation of order added has not received yet 2019.05.02
                if (lOrderRcd[iOid].eOdrStatus == RTStatus::Placed)
                {
                    DBG->LogPrint(0, "INFO: Order with Sitekey=" + lOrderRcd[iOid].sSiteKey + " is still waiting for confirmation. Can't update the price yet.");
                    return false;
                }
                lOrderRcd[iOid].sOdrP = sOdrP;

                // get the multiplier
                string sAPIName = cSpdAlgo->ConvertToAPIName(lOrderRcd[iOid].sContract, lOrderRcd[iOid].sExchange);
                int iInstrId = (int)hashProduct[sAPIName];
                dTTPVMult = lProduct[iInstrId].dTTPVMult;
                if (dTTPVMult == 0)
                { DBG->LogPrintErr("UpdateAnOrder_Price(): Wrong dTTPVMult==0");  return false; }
            }               

            // 
            double dOdrP = stod(sOdrP) / dTTPVMult;
            bool bSuccess = tf->UpdateOrderPrice(sSiteKey, dOdrP);
            if (bSuccess)
                DBG->LogPrint(0, "INFO: Order price updated for SpdName=" + sSpdName + ", Sitekey=" + sSiteKey + ", NewPrice=" + sOdrP + ", Contract=" + sContract + ", dTTPVMult=" + to_string(dTTPVMult));
            else
                DBG->LogPrint(0, "Fail to update order with Sitekey=" + sSiteKey + ", SpdName=" + sSpdName + ", Contract=" + sContract);
            return bSuccess;
        }
        catch (exception& cE)
        {
            DBG->LogPrintErr("UpdateAnOrder_Price():" + string(cE.what()));
        }
        return false;
    }
    inline void DeleteAllOrdersForSpd(const string& sSpdName)
    {
        try
        {          
            {lock_guard<mutex> lock(oOdrLock);
                for (int i = 0; i < lOrderRcd.size(); i++)
                {
                    if (lOrderRcd[i].sSpdName == sSpdName)
                    {
                        DBG->LogPrint(0, "INFO: Delete Order Contract=" + lOrderRcd[i].sContract + ", SiteKey=" + lOrderRcd[i].sSiteKey + ", SpreadName=" + sSpdName);
                        DeleteAnOrder(lOrderRcd[i].sSiteKey);
                    }
                }
            }
        }
        catch (exception& cE)
        { DBG->LogPrintErr("DeleteAllOrdersForSpd():" + string(cE.what())); }
    }
    inline void DeleteAllConflictOrders( vector<string>& lSiteKey)
    {
        for (int i = 0; i < lSiteKey.size(); i++)
        {
            DBG->LogPrint(0, "INFO: Delete conflict order with Sitekey=" + lSiteKey[i]);
            DeleteAnOrder(lSiteKey[i]);
        }
    }
    inline void DeleteAllOrders()
    {
        try
        {                
            tf->DeleteAllOrders();
            DBG->LogPrint(0, "All orders are deleted.");
        }
        catch (exception& cE)
        { DBG->LogPrintErr("DeleteAllOrders():" + string(cE.what())); }
    }
    inline void RemoveAllNonWorkOdrs()
    {
        try
        {           
            {lock_guard<mutex> lock(oOdrLock);
            vector<OrderRcd> lTmpOdrRcd;
            for (int i = 0; i < lOrderRcd.size(); i++)
            {
                if ((lOrderRcd[i].eOdrStatus == RTStatus::Working) || (lOrderRcd[i].eOdrStatus == RTStatus::Unknown))
                    lTmpOdrRcd.push_back(lOrderRcd[i]);
            }
            lOrderRcd = lTmpOdrRcd;
            }
        }
        catch (exception& cE)
        { DBG->LogPrintErr("RemoveAllRejectedOrder():" + string(cE.what())); }
    }

    // event: on price udpate
    inline void OnInstrmentFound(const string& sName, double dSetP)
    {
        try
        {
            int iInstrId = (int)hashProduct[sName];
            lProduct[iInstrId].dSettleP = dSetP * lProduct[iInstrId].dTTPVMult;  // 2020.03.31
        }
        catch (exception& cE)
        { DBG->LogPrintErr("OnInstrmentFound():" + string(cE.what())); }
    }
    inline void OnPrcUpdate(const ProductPrice& cPrice)
    {
        try
        {
            //cout<<"-----------GOT PRICE-----!!!!!!!!!!!!!!!!!!!!"<<cPrice.sName<<" "<<cPrice.dAskP<<endl;

            if ((cPrice.iAskQ <= 0) || (cPrice.iBidQ <= 0))
            { DBG->LogPrintErr("Wrong qty report, iAskQ=" + to_string(cPrice.iAskQ) + 
                ", iBidQ=" + to_string(cPrice.iBidQ) + ", dAskP=" + to_string(cPrice.dAskP) + ", dBidP=" + to_string(cPrice.dBidP)); return; }
            if ((cPrice.dBidP == 0) && (cPrice.dAskP == 0))
            { DBG->LogPrintErr("Wrong price report, iAskQ=" + to_string(cPrice.iAskQ) + 
                ", iBidQ=" + to_string(cPrice.iBidQ) + ", dAskP=" + to_string(cPrice.dAskP) + ", dBidP=" + to_string(cPrice.dBidP)); return; }
            if (cPrice.dBidP > cPrice.dAskP)
            { DBG->LogPrintErr("Wrong price report, iAskQ=" + to_string(cPrice.iAskQ) + 
                ", iBidQ=" + to_string(cPrice.iBidQ) + ", dAskP=" + to_string(cPrice.dAskP) + ", dBidP=" + to_string(cPrice.dBidP)); return; }                

            // price contract    
            if (hashProduct.find(cPrice.sName) == hashProduct.end()) 
            { cout << "Key " << cPrice.sName << " is not in the hashtable." << endl; return; }
            int iInstrId = (int)hashProduct[cPrice.sName];             
            {lock_guard<mutex> lock(oPrcLock);
                lProduct[iInstrId].iPrcUpdateNum++;
                lProduct[iInstrId].bPrcValid = true;
                lProduct[iInstrId].dBidP = cPrice.dBidP * lProduct[iInstrId].dTTPVMult; // 2020.03.31
                lProduct[iInstrId].iBidQ = cPrice.iBidQ;
                lProduct[iInstrId].dAskP = cPrice.dAskP * lProduct[iInstrId].dTTPVMult;  // 2020.03.31
                lProduct[iInstrId].iAskQ = cPrice.iAskQ;
                lProduct[iInstrId].dSettleP = cPrice.dLastP * lProduct[iInstrId].dTTPVMult;// 2020.03.31
                //cout<<"Set Price"<<lProduct[iInstrId].sContract<<endl;
            }

            // send the price update to the corresponding spreads   
            ztPriceHandler(lProduct[iInstrId]);            
        }
        catch (exception& cE)
        { DBG->LogPrintErr("OnPrcUpdate():" + string(cE.what())); }
    }

    // on order deleted
    inline void OnOrderDeleted(const string& sSiteOrderKey, int delQty)
    {
        try
        {
            string sSpdName = "";           
            {lock_guard<mutex> lock(oOdrLock);
                // get the order ID
                int iOid = GetOIdFromSiteKey(sSiteOrderKey);
                if (iOid < 0)
                {
                    DBG->LogPrintErr("OnOrderDeleted: Can't find Order Id from sitekey=" + sSiteOrderKey);
                    return;
                }
                lOrderRcd[iOid].eOdrStatus = RTStatus::Canceled;
                sSpdName = lOrderRcd[iOid].sSpdName;
                DBG->LogPrint(0, "INFO: Order Deleted with SiteKey=" + sSiteOrderKey + ", SpdName=" + sSpdName + ", delQty=" + to_string(delQty));                   

                // update the order list
                lOrderRcd[iOid].iFillOrDelQty += ( cCmm->Sign(lOrderRcd[iOid].iQty) * abs(delQty));
                if (lOrderRcd[iOid].iFillOrDelQty == lOrderRcd[iOid].iQty)
                {
                    DBG->LogPrint(0, "INFO: OdrRcd Removed, iQty=" + to_string(lOrderRcd[iOid].iQty) + ", SiteKey=" +
                                    lOrderRcd[iOid].sSiteKey + ", Resulted OdrNum=" + to_string(lOrderRcd.size() - 1));
                    lOrderRcd.erase(lOrderRcd.begin() + iOid);
                }
            }

            // send order report and fill information  
            OdrRpt cOdrRpt;
            cOdrRpt.eOdrStatusTp = OdrStatusTp::DelConfirm;
            cOdrRpt.sSiteKey = sSiteOrderKey;
            cOdrRpt.iQty = delQty;               

            // send fill and delete report
            ztOdrReportHandler(sSpdName, cOdrRpt);
        }
        catch (exception& cE)
        {
            DBG->LogPrintErr("OnOrderDeleted():" + string(cE.what()));
        }
    }
    inline void OnOrderAdded(const string& sSiteOrderKey, double dQty, double dPrice)   // 2019.05.02 order added confirmation
    {
        try
        {
            string sSpdName = "";
            
            {lock_guard<mutex> lock(oOdrLock);
                // get the order ID
                int iOid = GetOIdFromSiteKey(sSiteOrderKey);
                if (iOid < 0)
                {
                    DBG->LogPrintErr("OnOrderDeleted: Can't find Order Id from sitekey=" + sSiteOrderKey);
                    return;
                }
                lOrderRcd[iOid].eOdrStatus = RTStatus::Working;
                sSpdName = lOrderRcd[iOid].sSpdName;

                // get the price
                string sAPIName = cSpdAlgo->ConvertToAPIName(lOrderRcd[iOid].sContract, lOrderRcd[iOid].sExchange);
                int iInstrId = (int)hashProduct[sAPIName];
                double dTTPrice = dPrice * lProduct[iInstrId].dTTPVMult;

                DBG->LogPrint(0, "INFO: Order Added Confirmation is received with SiteKey=" + sSiteOrderKey + ", SpdName=" + sSpdName + ", Qty=" + to_string(dQty) + 
                    ", Price="  + to_string(dTTPrice));                  
            }              
        }
        catch (exception& cE)
        {
            DBG->LogPrintErr("OnOrderAdded():" + string(cE.what()));
        }
    }
    inline void OnOrderActionRejected(const string& sSiteOrderKey, int rejectQty)
    {
        try
        {
            string sSpdName = "";           
            {lock_guard<mutex> lock(oOdrLock);
                int iOId = GetOIdFromSiteKey(sSiteOrderKey);
                if (iOId < 0)
                {
                    DBG->LogPrintErr("Can't find correspoding order for the rejection");
                    return;
                }

                // if order is already confirmed to be added, then ignore it.
                if (lOrderRcd[iOId].eOdrStatus != RTStatus::Placed)
                { DBG->LogPrint(0, "INFO: OrderStatus=" + cSpdAlgo->rtStatusToString(lOrderRcd[iOId].eOdrStatus) + ", Not waiting for OrderAdded confirmation, rejection is not handled"); return; }
                
                DBG->LogPrint(0, "INFO: OnOrderActionRejected: SpdName=" + lOrderRcd[iOId].sSpdName + ", OldOrderStatus=" + cSpdAlgo->rtStatusToString(lOrderRcd[iOId].eOdrStatus));
                lOrderRcd[iOId].eOdrStatus = RTStatus::Rejected;
                sSpdName = lOrderRcd[iOId].sSpdName;                                      
            }

            OdrRpt cOdrRpt;
            cOdrRpt.eOdrStatusTp = OdrStatusTp::ActionRej;
            cOdrRpt.sSiteKey = sSiteOrderKey;
            cOdrRpt.iQty = rejectQty;
            cOdrRpt.sAction = "ORD_ACTION_ADD";
          
            ztOdrReportHandler(sSpdName, cOdrRpt);
        }
        catch(const exception& cE)
        {
            DBG->LogPrintErr("OnOrderActionRejected():" + string(cE.what()));
        }
    }
    inline void OnOrderFilled(double dPrice, int iFilledQty, const string& sOrderNo, const string& sSiteKey)
    {
        try
        {
            // update the order list
            string sFullFillSiteKey = INVALID_STR;
            FillObj cFillObj;
            string sSpdName = INVALID_STR;           
            {lock_guard<mutex> lock(oOdrLock);
                int iOid = GetOIdFromSiteKey(sSiteKey);
                if (iOid < 0)
                { DBG->LogPrintErr("OnOrderFilled: Can't find Order Id for sitekey=" + sSiteKey); return; }                    

                // update the parameters
                // cFillObj.dPrice = dPrice;
                cFillObj.iFilledQty = iFilledQty;
                cFillObj.sOrderNo = sOrderNo;
                cFillObj.sSiteKey = sSiteKey;
                cFillObj.sSerialCode = sStratSerialCode;
                cFillObj.sContract = lOrderRcd[iOid].sContract;
                cFillObj.sExchange = lOrderRcd[iOid].sExchange;
                cFillObj.eOdrTp = lOrderRcd[iOid].eOdrNt;
                cFillObj.iWLeg = lOrderRcd[iOid].iWLeg;
                cFillObj.iLegId = lOrderRcd[iOid].iLegId;
                cFillObj.iEntry = lOrderRcd[iOid].iEntry;

                // get the price
                string sAPIName = cSpdAlgo->ConvertToAPIName(cFillObj.sContract, cFillObj.sExchange);
                int iInstrId = (int)hashProduct[sAPIName];
                cFillObj.dPrice = dPrice * lProduct[iInstrId].dTTPVMult;

                sSpdName = lOrderRcd[iOid].sSpdName;
                DBG->LogPrint(0, "OnOrderFillData: " + cFillObj.sContract +
                                ", Qty=" + to_string(cFillObj.iFilledQty) +
                                ", " + cFillObj.sSiteKey +
                                ", " + cSpdAlgo->odrTpToString(cFillObj.eOdrTp) +
                                ", OrderNo=" + cFillObj.sOrderNo +
                                ", Price=" + to_string(cFillObj.dPrice) +
                                ", Exchange=" + cFillObj.sExchange +
                                ", SpdName=" + sSpdName);

                // Fill Qty update
                lOrderRcd[iOid].iFillOrDelQty += cFillObj.iFilledQty;
                if (lOrderRcd[iOid].iFillOrDelQty == lOrderRcd[iOid].iQty)
                {                        
                    sFullFillSiteKey = lOrderRcd[iOid].sSiteKey;
                    DBG->LogPrint(0, "INFO: OdrRcd Removed, iQty=" + to_string(lOrderRcd[iOid].iQty) + ", SiteKey=" +
                        lOrderRcd[iOid].sSiteKey + ", Resulted OdrNum=" + to_string(lOrderRcd.size() - 1));
                    lOrderRcd.erase(lOrderRcd.begin() + iOid);
                }
            }            

            // send the fill to corresponding spread  
            ztFillHandler(sSpdName, cFillObj);            
        }
        catch (exception& cE)
        { DBG->LogPrintErr("OnOrderFillData():" + string(cE.what())); }
    }
    inline void OnExchangeStateUpdate(const string& sExchange, bool bServerUp, bool bOrderBookDownloaded)
    {
        DBG->LogPrint(0, "OnExchangeStateUpdate: Exchange=" + sExchange + ", bServerUp=" +  cCmm->boolToString(bServerUp) + 
            ", bOrderBookDownloaded=" + cCmm->boolToString(bOrderBookDownloaded));
        try
        {
            // record it into excahnge status list
            {lock_guard<mutex> lock(oGuiDataLock);
                int iIndex = GetExchangeIndex(sExchange, lExchangeStatus);
                if (iIndex < 0)
                {
                    ExchangeStatus cExchangeStatus(sExchange);
                    cExchangeStatus.bPrcServerUp = bServerUp;
                    cExchangeStatus.bFillServerUp = bServerUp;
                    cExchangeStatus.bOdrServerUp = bOrderBookDownloaded;
                    lExchangeStatus.push_back(cExchangeStatus);
                    sort(lExchangeStatus.begin(),lExchangeStatus.end()) ;
                    DBG->LogPrint(0, "INFO: Exchange " + sExchange + " is added into list.");
                }
                else
                {
                    lExchangeStatus[iIndex].bPrcServerUp = bServerUp;
                    lExchangeStatus[iIndex].bFillServerUp = bServerUp;
                    lExchangeStatus[iIndex].bOdrServerUp = bOrderBookDownloaded;
                }
            }
        }
        catch (exception& cE) { DBG->LogPrintErr("ttGate_OnExchangeStateUpdate()" + string(cE.what())); }
    }
    inline void OnExchangeStateUpdate(bool bOrderBookDownloaded)
    {
        DBG->LogPrint(0, "OnExchangeStateUpdate: bOrderBookDownloaded=" + bOrderBookDownloaded);
        try
        {
            // record it into excahnge status list
            {lock_guard<mutex> lock(oGuiDataLock);
                for(int i=0; i<lExchangeStatus.size(); i++)
                {                       
                    lExchangeStatus[i].bOdrServerUp = bOrderBookDownloaded;
                }
            }
        }
        catch (exception& cE) { DBG->LogPrintErr("ttGate_OnExchangeStateUpdate()" + string(cE.what())); }
    }
    inline void OnApiInitComplete(bool bIsSim)
    {
        try
        {               
            {lock_guard<mutex> lock(oGuiDataLock);
                if (bIsSim)
                    eApienv = APIENV::Sim;
                else
                    eApienv = APIENV::Live;
            }
        }
        catch (exception& cE) { DBG->LogPrintErr("OnApiInitComplete()" + string(cE.what())); }
    }
     
   
   
    inline void SetTag50(string sTa)
    {
        {lock_guard<mutex> lock(oGuiDataLock);
            sTag50 = sTa;               
        }          
    }
    inline string GetTag50()
    {
        {lock_guard<mutex> lock(oGuiDataLock);
            return sTag50;
        }
    }
    // misc                  
   inline int GetExchangeIndex(const string& sExchange,  vector<ExchangeStatus>& lExStatus)
    {
        if (lExStatus.size() == 0) return -1;
        for (int i = 0; i < lExStatus.size(); i++)
        {
            if (lExStatus[i].sExchange==sExchange)
                return i;
        }
        return -1;
    }
   inline string GetSpdNameFromSiteKey(const string& sSiteKey,  vector<OrderRcd>& lOdr)
    {
        int iOId = 0;
        for (int i = 0; i < lOdr.size(); i++)
        {
            iOId = lOdr.size() - 1 - i;
            if (lOdr[iOId].sSiteKey==sSiteKey)
                return lOdr[iOId].sSpdName;
        }
        return INVALID_STR;
    }
   inline int GetOIdFromSiteKey(const string& sSiteKey)
    {
        int iOId = 0;
       
        for (int i = 0; i < lOrderRcd.size(); i++)
        {
            iOId = lOrderRcd.size() - 1 - i;
            if (lOrderRcd[iOId].sSiteKey==sSiteKey)
                return iOId;
        }
        
        return -1;
    }
  
   inline bool ContractUniqueCheck( vector<Product>& lPd)
    {
        if (lPd.size() < 2) return true;
        sort(lPd.begin(), lPd.end());
        string sContractName = lPd[0].sContract;
        for (int i = 1; i < lPd.size(); i++)
        {
            if (sContractName==lPd[i].sContract)
                return false;
            else
                sContractName = lPd[i].sContract;
        }
        return true;
    }
   
  
};

#endif