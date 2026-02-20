#ifndef _TTAPIFUNC_H__
#define _TTAPIFUNC_H__    


#include "Structure.h"
#include "SpreadAlgo.h"
#include "Debug.h"
#include <functional>  // For std::function
#include <atomic>


using TTPriceUpdateHandler = std::function<void(const ProductPrice&)>; // can be called in lambda function
using TTOdrAddedHandler = std::function<void(const std::string& sSiteOrderKey, double dQty, double dPrice)>; 
using TTOdrFilledHandler = std::function<void(double dPrice, int iFilledQty, const std::string& sOrderNo, const std::string& sSiteKey)>; 
using TTOdrDeleteHandler = std::function<void(const std::string& sSiteOrderKey, int delQty)>; 
using TTOdrActionRejected = std::function<void(const std::string& sSiteOrderKey, int rejectQty)>; 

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

    std::atomic<bool> exit;     
    TTPriceUpdateHandler ttPriceHandler = nullptr;     
    TTOdrAddedHandler  ttOdrAddedHandler = nullptr;
    TTOdrFilledHandler ttOdrFilledhandler = nullptr;
    TTOdrDeleteHandler ttOdrDeletedHandler = nullptr;
    TTOdrActionRejected ttOdrActionRejected = nullptr;
    int iOdrUDPSocket = 0;
    std::mutex oOdrUDPSocket;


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
        std::thread tTTAPIPrc([this](){TTAPIThreadRun();});
        tTTAPIPrc.detach();

        std::thread tTTAPIOdr([this](){TTAPIOdrThreadRun();});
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
            std::string sRcv(recvBuf);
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
            std::string sRcv(recvBuf);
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
   
    inline std::string SndOdr(OrderRcd cOrder, double dTTPVMult)
    {
        try
        {     

            std::string sLocalKey=GenerateSiteKey();
            std::stringstream ss;
            ss<<"MsgTp=SndOdr"<<",Contract="<<cOrder.sContract<<", Exchange="<<cOrder.sExchange<<",OdrQ="<<cOrder.iQty<<",OdrP="<<cOrder.sOdrP<<",Tag50="<<cOrder.sTag50<<", LocalKey="<<sLocalKey;

            {std::lock_guard<std::mutex> lock(oOdrUDPSocket);  
                if( true == cCmm->sendUDPPacket(iOdrUDPSocket, "192.168.0.241", 50805, ss.str()))
                {
                    DBG->LogPrint(0, "SndOdr:" + ss.str());
                    return sLocalKey;
                } 
                else 
                    return INVALID_STR;
            }     
                 
        }
        catch (std::exception& cE)
        { DBG->LogPrintErr("SndOdr():" + std::string(cE.what())); }
        return INVALID_STR;
    }

    inline bool DeleteAnOrder(std::string sSiteKey)
    {
        try
        {
            // Get the order profile from the previous order.
          //  Order cOrder = m_TradeSubscription.Orders[sSiteKey];
         //   OrderProfile orderProfile = cOrder.GetOrderProfile();
          //  orderProfile.Action = OrderAction.Delete;
          //  m_TradeSubscription.SendOrder(orderProfile);
            std::stringstream ss;
            ss<<"MsgTp=DelOdr"<<", LocalKey="<<sSiteKey;
            DBG->LogPrint(0, "DeleteAnOrder:" + ss.str());

             {std::lock_guard<std::mutex> lock(oOdrUDPSocket);  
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
        catch (std::exception& cE)
        { DBG->LogPrintErr("DeleteOrder():" + std::string(cE.what())); }
        return false;
    }

     // update order pirce
    inline bool UpdateOrderPrice(std::string sSiteKey, double dOdrP)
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
            std::stringstream ss;
            ss<<"MsgTp=UpdateOdrPrc"<<", LocalKey="<<sSiteKey<<", OdrP="<<dOdrP;
            DBG->LogPrint(0, "UpdateOrderPrice:" + ss.str());

             {std::lock_guard<std::mutex> lock(oOdrUDPSocket);  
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
        catch (std::exception& cE)
        { DBG->LogPrintErr("UpdateOrderPrice():" + std::string(cE.what())); }
        return false;
    }

    inline bool DeleteAllOrders()
    { 
        try
        {
         //   m_TradeSubscription.DeleteAll();
            std::string sMsg= "MsgTp=DelAllOdr";
            DBG->LogPrint(0, "DelAllOdr:" + sMsg);

             {std::lock_guard<std::mutex> lock(oOdrUDPSocket);  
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
        catch (std::exception& cE)
        { DBG->LogPrintErr("DeleteOrder():" + std::string(cE.what())); }
        return false;
    }

        // decode message
    inline bool DecodeAPIMsg(const std::string& sRcv, APIMsg& cMsg)
    {
        try
        {
            // message initialized      
            cMsg.Init();      
            std::vector<std::string> vPara = cCmm->splitString( sRcv, ",");         

            for (int j = 0; j < vPara.size(); j++)
            {            
                std::vector<std::string> sNameValue = cCmm->splitString(vPara[j], "=");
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
        catch (const std::exception& e)
        { DBG->LogPrintErr("DecodeAPIMsg(): " + std::string(e.what())); }
        return false;
    }

    inline std::string GenerateSiteKey()
    {
        auto now = std::chrono::system_clock::now();
        auto now_us = std::chrono::time_point_cast<std::chrono::microseconds>(now);
        auto epoch = now_us.time_since_epoch();
        auto microseconds = std::chrono::duration_cast<std::chrono::microseconds>(epoch).count();

        // Convert microseconds to a hexadecimal string for compact representation
        std::stringstream ss;
        ss << std::hex << microseconds;
        return ss.str();
    }


};


#endif