#ifndef _TTAPIFUNC_H__
#define _TTAPIFUNC_H__    


#include "Structure.h"
#include "SpreadAlgo.h"
#include "Debug.h"
#include <functional>  // For std::function
#include <atomic>


using TTPriceUpdateHandler = function<void(const ProductPrice&)>; // can be called in lambda function
using TTOdrAddedHandler = function<void(const string& sSiteOrderKey, double dQty, double dPrice)>; 
using TTOdrFilledHandler = function<void(double dPrice, int iFilledQty, const string& sOrderNo, const string& sSiteKey)>; 
using TTOdrDeleteHandler = function<void(const string& sSiteOrderKey, int delQty)>; 
using TTOdrActionRejected = function<void(const string& sSiteOrderKey, int rejectQty)>; 

class TTAPIFunc
{
    private:
    
    bool m_isShutdown = false;
    DBGClass * DBG = nullptr;       
    //private TTAPI m_apiInstance = null;          // API
    //private WorkerDispatcher m_disp = null;                 // Dispacher   
    //private PriceSubscription m_ps = null;                  // Price   (need to be disposed)
    //private TradeSubscription m_TradeSubscription = null;   // Order   (need to be disposed)      
    //private MarketCatalog m_marketCatalog = null;           // Market Status        
    //private InstrumentLookup m_req = null;      // instrument look up   
    bool m_shutdownInProcess = false;

    //vector<Instrument> lInstrument = new List<Instrument>();
    //private List<Market> lMarket = new List<Market>();
    //private Hashtable hashInstr = new Hashtable();

    //private Account m_account = null;
    bool m_isOrderBookDownloaded = false;

    InitCfg cCfg;
    SpreadAlgo cSpdAlgo[1];
    CMM cCmm[1];

    atomic<bool> exit;     
    TTPriceUpdateHandler ttPriceHandler = nullptr;     
    TTOdrAddedHandler  ttOdrAddedHandler = nullptr;
    TTOdrFilledHandler ttOdrFilledhandler = nullptr;
    TTOdrDeleteHandler ttOdrDeletedHandler = nullptr;
    TTOdrActionRejected ttOdrActionRejected = nullptr;
    int iOdrUDPSocket = 0;
    mutex oOdrUDPSocket;


    public:    
    inline void Init(DBGClass * cDbg)
    {
        DBG = cDbg;
        exit.store(false);

        cSpdAlgo->ReadCfgFile(cCfg);
        iOdrUDPSocket = cCmm->openUdpSocket();
        
    } 

    inline void RegisterTTPriceUpdateHandler(TTPriceUpdateHandler handler)
    {
        ttPriceHandler = handler;
    }
    inline void RegisterTTOnOdrAdded(TTOdrAddedHandler handler)
    {
        ttOdrAddedHandler = handler;
    }
    inline void RegisterTTOnOdrFilled(TTOdrFilledHandler handler)
    {
        ttOdrFilledhandler = handler;
    }
    inline void RegisterTTOnOdrDeleted(TTOdrDeleteHandler handler)
    {
        ttOdrDeletedHandler = handler;
    }
    inline void RegisterTTOnOdrActionRejected(TTOdrActionRejected handler)
    {
        ttOdrActionRejected = handler;
    }

    inline void StartThread()
    {
        thread tTTAPIPrc([this](){TTAPIThreadRun();});
        tTTAPIPrc.detach();

        thread tTTAPIOdr([this](){TTAPIOdrThreadRun();});
        tTTAPIOdr.detach();
    }

    inline void TTAPIThreadRun()
    {
        char recvBuf[2048];
        int recvBufLen = sizeof(recvBuf);
        int bytesReceived = 0;        
        DBG->LogPrint(0, "ACT: TTAPIThreadRun Thread is started");
        APIMsg cMsg;

        int cRevUDPSocket = cCmm->openUdpSocket(50805);
        while(!exit.load())
        {
            // receive  and decode message
            bytesReceived = cCmm->receiveUdpData(cRevUDPSocket, recvBuf, recvBufLen);
            string sRcv(recvBuf);
            //DBG->LogPrint(0, "Receives:" + sRcv);
            DecodeAPIMsg(sRcv, cMsg);

            switch(cMsg.eMsgTp)
            {
                case APIMsgTp::PrcUpdate:
                    {
                        ProductPrice cPdPrc; 
                        cPdPrc.sName = cMsg.sName;  cPdPrc.dBidP = cMsg.dBidP;  cPdPrc.dAskP = cMsg.dAskP; cPdPrc.iBidQ = cMsg.iBidQ;  cPdPrc.iAskQ = cMsg.iAskQ;
                        ttPriceHandler(cPdPrc);
                    } 
                    break;
                
                default:
                    DBG->LogPrintErr("Wrong Message");
                    break;
            }                     
        }

        DBG->LogPrint(0, "");
        cCmm->closeUdpSocket(cRevUDPSocket);
    }

    inline void TTAPIOdrThreadRun()
    {
        char recvBuf[2048];
        int recvBufLen = sizeof(recvBuf);
        int bytesReceived = 0;       
        DBG->LogPrint(0, "ACT: TTAPIOdrThreadRun Thread is started");      
        APIMsg cMsg;

        int iOdrUDPSocket = cCmm->openUdpSocket(50806);
        while(!exit.load())
        {
            // receive  and decode message
            bytesReceived = cCmm->receiveUdpData(iOdrUDPSocket, recvBuf, recvBufLen);
            string sRcv(recvBuf);
            DBG->LogPrint(0, "Receives:" + sRcv);
            DecodeAPIMsg(sRcv, cMsg);

            switch(cMsg.eMsgTp)
            {
                case APIMsgTp::OnOrderAdded:
                    ttOdrAddedHandler(cMsg.sLocalKey, cMsg.iOdrQ, cMsg.dOdrP);                                  
                    break;

                case APIMsgTp::OnOrderFilled:
                    ttOdrFilledhandler(cMsg.dOdrP, cMsg.iFilledQ, cMsg.sOdrNo, cMsg.sLocalKey);
                    break;

                case APIMsgTp::OnOrderDeleted:
                    ttOdrDeletedHandler(cMsg.sLocalKey, cMsg.iDelQ);
                    break;

                case APIMsgTp::OnOrderActionRejected:
                    ttOdrActionRejected(cMsg.sLocalKey, cMsg.iOdrQ);
                    break;
                
                default:
                    DBG->LogPrintErr("Wrong Message");
                    break;
            }                     
        }

        DBG->LogPrint(0, "TTAPIOdrThreadRun is exited");
        cCmm->closeUdpSocket(iOdrUDPSocket);
    }

    inline void ThreadTermination()
    {
        exit.store(true);        
    }
   
    inline string SndOdr(OrderRcd cOrder, double dTTPVMult)
    {
        try
        {     

            string sLocalKey=GenerateSiteKey();
            stringstream ss;
            ss<<"MsgTp=SndOdr"<<",Contract="<<cOrder.sContract<<", Exchange="<<cOrder.sExchange<<",OdrQ="<<cOrder.iQty<<",OdrP="<<cOrder.sOdrP<<",Tag50="<<cOrder.sTag50<<", LocalKey="<<sLocalKey;

            {lock_guard<mutex> lock(oOdrUDPSocket);  
                if( true == cCmm->sendUDPPacket(iOdrUDPSocket, "192.168.0.241", 50805, ss.str()))
                {
                    DBG->LogPrint(0, "SndOdr:" + ss.str());
                    return sLocalKey;
                } 
                else 
                    return INVALID_STR;
            }     
                 
        }
        catch (exception& cE)
        { DBG->LogPrintErr("SndOdr():" + string(cE.what())); }
        return INVALID_STR;
    }

    inline bool DeleteAnOrder(string sSiteKey)
    {
        try
        {
            // Get the order profile from the previous order.
          //  Order cOrder = m_TradeSubscription.Orders[sSiteKey];
         //   OrderProfile orderProfile = cOrder.GetOrderProfile();
          //  orderProfile.Action = OrderAction.Delete;
          //  m_TradeSubscription.SendOrder(orderProfile);
            stringstream ss;
            ss<<"MsgTp=DelOdr"<<", LocalKey="<<sSiteKey;
            DBG->LogPrint(0, "DeleteAnOrder:" + ss.str());

             {lock_guard<mutex> lock(oOdrUDPSocket);  
                if( true == cCmm->sendUDPPacket(iOdrUDPSocket, "192.168.0.241", 50805, ss.str()))
                {
                    DBG->LogPrint(0, "Delete Order Message is sent.");
                    return true;
                } 
                else 
                {
                    DBG->LogPrintErr("Fail to delete order with sitekey=" + sSiteKey);
                    return false;
                }
            }   
            
        }
        catch (exception& cE)
        { DBG->LogPrintErr("DeleteOrder():" + string(cE.what())); }
        return false;
    }

     // update order pirce
    inline bool UpdateOrderPrice(string sSiteKey, double dOdrP)
    {
        try
        {
            // Get the order profile from the previous order.
           // Order cOrder = m_TradeSubscription.Orders[sSiteKey];
            //OrderProfile orderProfile = cOrder.GetOrderProfile();
           // orderProfile.Action = OrderAction.Change;
            //orderProfile.LimitPrice = Price.FromDecimal(cOrder.Instrument, dOdrP); //? needs to change to the instrument
           // orderProfile.OrderType = OrderType.Limit;
           // bool bSuccess = m_TradeSubscription.SendOrder(orderProfile);               
           // return bSuccess;
            stringstream ss;
            ss<<"MsgTp=UpdateOdrPrc"<<", LocalKey="<<sSiteKey<<", OdrP="<<dOdrP;
            DBG->LogPrint(0, "UpdateOrderPrice:" + ss.str());

             {lock_guard<mutex> lock(oOdrUDPSocket);  
                if( true == cCmm->sendUDPPacket(iOdrUDPSocket, "192.168.0.241", 50805, ss.str()))
                {
                    DBG->LogPrint(0, "UpdateOrderPrice Message is sent.");
                    return true;
                } 
                else 
                {
                    DBG->LogPrintErr("Fail to UpdateOrderPrice with sitekey=" + sSiteKey);
                    return false;
                }
            }     

        }
        catch (exception& cE)
        { DBG->LogPrintErr("UpdateOrderPrice():" + string(cE.what())); }
        return false;
    }

    inline bool DeleteAllOrders()
    { 
        try
        {
         //   m_TradeSubscription.DeleteAll();
            string sMsg= "MsgTp=DelAllOdr";
            DBG->LogPrint(0, "DelAllOdr:" + sMsg);

             {lock_guard<mutex> lock(oOdrUDPSocket);  
                if( true == cCmm->sendUDPPacket(iOdrUDPSocket, "192.168.0.241", 50805, sMsg))
                {
                    DBG->LogPrint(0, "Delete Order Message is sent.");
                    return true;
                } 
                else 
                {
                    DBG->LogPrintErr("Fail to send delete all order message.");
                    return false;
                }
            }   
            return true;
        }
        catch (exception& cE)
        { DBG->LogPrintErr("DeleteOrder():" + string(cE.what())); }
        return false;
    }

        // decode message
    inline bool DecodeAPIMsg(const string& sRcv, APIMsg& cMsg)
    {
        try
        {
            // message initialized      
            cMsg.Init();      
            vector<string> vPara = cCmm->splitString( sRcv, ",");         

            for (int j = 0; j < vPara.size(); j++)
            {            
                vector<string> sNameValue = cCmm->splitString(vPara[j], "=");
                if("MsgTp"==sNameValue[0])cMsg.eMsgTp = cSpdAlgo->stringToAPIMsgTp(sNameValue[1]);
                else if("Name"==sNameValue[0]) cMsg.sName = sNameValue[1];
                else if("BidP"==sNameValue[0]) cMsg.dBidP = stod(sNameValue[1]);   
                else if("AskP"==sNameValue[0]) cMsg.dAskP = stod(sNameValue[1]);  
                else if("BidQ"==sNameValue[0]) cMsg.iBidQ = stoi(sNameValue[1]); 
                else if("AskQ"==sNameValue[0]) cMsg.iAskQ = stoi(sNameValue[1]); 
                else if(("LastP"==sNameValue[0])||("LasP"==sNameValue[0])) cMsg.dLastP = stod(sNameValue[1]);   
                else if("LocalKey"==sNameValue[0]) cMsg.sLocalKey = sNameValue[1];
                else if("OdrQ"==sNameValue[0]) cMsg.iOdrQ = stoi(sNameValue[1]); 
                else if("OdrP"==sNameValue[0]) cMsg.dOdrP = stod(sNameValue[1]);   
                else if("FilledQ"==sNameValue[0]) cMsg.iFilledQ = stoi(sNameValue[1]); 
                else if("OdrNo"==sNameValue[0]) cMsg.sOdrNo = sNameValue[1]; 
                else if("DelQ"==sNameValue[0]) cMsg.iDelQ = stoi(sNameValue[1]); 
                      
            }    
                
            return true;
        }
        catch (const exception& e)
        { DBG->LogPrintErr("DecodeAPIMsg(): " + string(e.what())); }
        return false;
    }

    inline string GenerateSiteKey()
    {
        auto now = chrono::system_clock::now();
        auto now_us = chrono::time_point_cast<chrono::microseconds>(now);
        auto epoch = now_us.time_since_epoch();
        auto microseconds = chrono::duration_cast<chrono::microseconds>(epoch).count();

        // Convert microseconds to a hexadecimal string for compact representation
        std::stringstream ss;
        ss << std::hex << microseconds;
        return ss.str();
    }


};


#endif