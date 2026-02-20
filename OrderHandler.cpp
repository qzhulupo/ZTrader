#include "OrderHandler.h"

bool OrderHandler::LoadNewSpread(const std::string& sSpdName, APIENV eEnv, int iSpdNo, APIHander * pAPIH, DBGClass * pDBG, DBSQLHandler * pDBSQL)
{
    try
    {
        // DBG
        DBG = pDBG;
        cDBSQLHandler = pDBSQL;        
        eApiEnv = eEnv;
        pAPIHander = pAPIH;

         // initialize all the values;        
        DBG->LogPrint(0, "INFO: LoadNewSpread::APIENV=" + cSpdAlgo->apienvTOString(eEnv));

        // before start, first delete all
        if (OdrHdlStat::Init != eOdrHdlStat)
        {
            DBG->LogPrint(0, "LoadNewSpread: Current status is = " + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));
            return false;
        }
      
        // retrieve spread from database
        if (false == cDBSQLHandler->RetrieveSpread(sSpdName, cSpread, lPairList))
        { DBG->LogPrintErr("Fail to load spread: database issue."); return false; }
        cSpread.sSpdName = sSpdName;       // set hte spreadname
        DBG->LogPrintSpreadSpec(cSpread);  

        std::cout<<"To init orderHandler iSpdNo="<<iSpdNo<<std::endl;
        Init();
        std::cout<<"orderHandler is inited for "<<sSpdName<<std::endl;

        // check                
        if (cSpread.cLegs.size() == 0)
        { DBG->LogPrintErr("LoadNewSpread(): Fail to load spread: no leg spec available."); return false; }
        if (lPairList.size() == 0)
        { DBG->LogPrintErr("Fail to load spread: no PairList available."); return false; }
        if (cSpread.iMaxEntry <= 0)
        { DBG->LogPrintErr("Fail to load spread: MaxEntry<=0."); return false; }

        // initialize setting
        cSetting.Init();
        if (true == cDBSQLHandler->RetrieveSetting(cSetting, cSpread.sSpdName))
            DBG->LogPrint(0, "INFO: cSetting has been retrieved from database");
        else
            DBG->LogPrint(0, "INFO: Error in grab cSetting can be retrieved from DB, using default values.");
        DBG->LogPrintSetting(cSetting);

        // get the spread paremeters    
        cTodaySettleTime =  cCmm->GetTodaySettlementTime(cSetting.cSettleTime);
        cSpread.dTodayOutCyclePL = 0;
        DBG->LogPrint(0, "cTodaySettleTime=" + cCmm->timeToString(cTodaySettleTime) );

        bool bOpenPortExit = false;
        while (false == bOpenPortExit)
        {
            int iPort = CLIENT_START_PORT + iSpdNo;
            try
            {            
                cRevUDPSocket = cCmm->openUdpSocket(iPort);
                if(cRevUDPSocket<0)   
                {
                    DBG->LogPrint(0, "FindAvailUdpPort(): failed to open UDPport=" + std::to_string(iPort));
                    iPort = iPort + 300;
                    if (iPort >= CLIENT_START_PORT + 800)
                    { DBG->LogPrintErr("OdrHandleThreadRun(): Can not get valid port, thread is exited"); return false; }
                    continue;
                }          

                DBG->LogPrint(0, "ACT: OdrHandleThreadRun() open UDP port=" + std::to_string(iPort));

                // set port and serialcode
                iOdrHdlPort = iPort;
                sStratSerialCode = DBG->GetStartTimeStr() + cCmm->GetHostName() + std::to_string(iPort);
                DBG->LogPrint(0, "ACT: generate sStratSerialCode=" + sStratSerialCode);
                bOpenPortExit = true;
                continue;
            }
            catch (...)
            {DBG->LogPrintErr("OdrHandleThreadRun(): Can not get valid port, thread is exited  UDPport= " + std::to_string(iPort)); return false; } 
        }  
        if(cRevUDPSocket<0)
        {DBG->LogPrintErr("OdrHandleThreadRun(): Can not get valid port, thread is exited"); return false; }
       

        // start API message box
        APIReload();         

        // set the description                
        DBG->LogPrint(0, "INFO: New spread is loaded."); 

        // start main thread
        StartThread(iSpdNo);              // order handler thread 

        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("LoadNewSpread():" + std::string(cE.what())); }
    return false;
}


void OrderHandler::Init()
{
    sHostName =  cCmm->GetHostName();
    sHostIp = cCmm->GetHostIpAddr();

    // set statas
    iLegN = cSpread.cLegs.size();

    std::cout<<"OrderHandler::Init:"<<sHostName<<" "<<sHostIp<<", iLegN="<<iLegN<<std::endl;       

    // potential size
    iPotentialSize = cSpread.iMaxEntry;            
    for (int i = 0; i < iLegN; i++)
        iResidualSize[i] = 0;

    // current window size
    cSpread.dLastCLWinSize = cSpread.dCLWinSize;

    // cut loss parameres
    cSpread.dCLWinSize_LIVE = cSpread.dCLWinSize;  

    // orders
    lInitSpdOdr.clear();
    lExitSpdOdr.clear();

    // entry info
    for (int i = 0; i < iLegN; i++) iHoldNum[i] = 0;
    ResetEntryInfoList();
    cExitPool.Init();

    // Init MA calculator
    for (int iLegId = 0; iLegId < iLegN; iLegId++)
        cSpread.cLegs[iLegId].cInitMACalculator.Reset();

    // set statatus
    eOdrHdlStat = OdrHdlStat::Loaded;
    eExitTp = ExitType::NormalExit;
    eWarnEvent = WarnEvent::Invalid;
    eMaType = MaType::NormalMA;

    //flags
    bMAValid = false;           // if MA is valid or not 
    bPauseFlag = false;
    bHungFlag = false;

    bInitMACalFlag = false;
    bWaitForManualFlatten = false;
    bCutlossFailFlag = false;
    bILLiquidFlag = false;   // if the market is UnLiquidity, the flag is true;        
    bPositionCancelFlag = false;
    bCloseFormFlag = false;

    // timer        
    cTodaySettleTime =0;
    cDelAllTime = 0;
    cFinalCutTime = 0;
    iSysSecondCounter = 0;
    iIlliquidCounter = 0;

    // backgroud service            
    lFills.clear();
    lSpdFills.clear();
    lCycleInfo.clear();
    lStatistics.clear();
    lPCEvent.clear();

    // initiate socket     
    udpZTMReport = cCmm->openUdpSocket();
    if(udpZTMReport<0)
        DBG->LogPrintErr("Fail to open sockets.");
    
    exitOrderHandler.store(false); 

    // adjust the entry number
    DBG->LogPrint(0, "INFO: OrderHandler is initilized.");
    std::cout<<"OrderHandler is initilized for "<<cSpread.sSpdName<<std::endl;

}

void OrderHandler::StartThread(int iSpdNo)
{  
    // start the thread                
    // thread tTimer([this]() { TimerEventHandler(); });   
    std::thread tOdrHandler([this](int iNo){OdrHandleThreadRun(iNo);}, iSpdNo);
    std::thread tAPIPrc([this](){APIPrcThreadRun();});    
    std::thread tAPIOdr([this](){APIOdrThreadRun();});   

    tAPIPrc.detach();
    tAPIOdr.detach();
    tOdrHandler.detach();        
    DBG->LogPrint(0, "ACT: OrderHandler,tAPIPrc,tAPIPrc Threads are detached.");    
    std::cout<<"Threads tOdrHandler,tAPIPrc,tAPIOdr are started"<<std::endl;    
}       


void OrderHandler::OrderHandlerTermination()
{
    try
    {
        DBG->LogPrint(0, "OrderHandler is to be terminated.");        
       
        // all threads exit
        exitOrderHandler.store(true);        

        // send the close message to console
        if (eOdrHdlStat != OdrHdlStat::Init)
            SndCloseMsg();

        // the UDP ports are closed        
        if(-1 == close(udpZTMReport))
            DBG->LogPrintErr("Fail to close udpZTMReport");
        else
            DBG->LogPrint(0, "udpZTMReport is closed.");
        

        DBG->LogPrint(0, "OrderHandler is terminated.");
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OrderHandlerTermination():" + std::string(cE.what())); } 

}

// Thread call back function for handling the order
void OrderHandler::OdrHandleThreadRun(int iSpdNo)
{  
    
    char recvBuf[4096];
    int recvBufLen = sizeof(recvBuf);
    int bytesReceived = 0;
    Msg cRcvMsg;
    DBG->LogPrint(0, "ACT: OdrHandleThreadRun Thread is started");
    std::cout<<"******ACT: OdrHandleThreadRun Thread is started"<<std::endl;


    //////////////////////////////////////////////////////////////////
    //
    // initilization
    //
    ////////////////////////////////////////////////////////////////////
    // get the UDP port, Note: the udp client has to be newed in the thread that is going to use it. 
    // Note: when the thread is set as backgroud, it is teminated automatically when the GUI thread is done.                                
    // generate the port
    DBG->LogPrint(0, "INFO: OdrHandleThreadRun: iSpdNo=" + std::to_string(iSpdNo));
 
    // open receive port
   
    // start timer and backgroupservice  
    //cOrderHandlerTimer->Init(iOdrHdlPort, DBG);   

   
    // start the thread            
    while(!exitOrderHandler.load())
    {
            // receive  and decode message
        bytesReceived = cCmm->receiveUdpData(cRevUDPSocket, recvBuf, recvBufLen);
        std::string sRcv(recvBuf, bytesReceived);
        DBG->LogPrint(0, "Receives:" + sRcv); 
       
        if (false == DecodeMsg(cRcvMsg, sRcv)) continue;                
               
        {std::lock_guard<std::mutex> lock(oOdrHdlerLock);  
        try
        {            
            if((eOdrHdlStat == OdrHdlStat::Init) && (cRcvMsg.eMsgTp != MessageTp::Exit))
            { DBG->LogPrint(0, "No spread is loaded, received message is not handled"); continue; }

            // handle received messages
            if (cRcvMsg.sSoftwareName == "ZTMonitor")
            {
                switch (cRcvMsg.eMsgTp)
                {
                    case MessageTp::Exit: 
                        {OrderHandlerTermination(); DBG->LogPrint(0, "ACT: OrderHandler Thread is exited."); return;}
                    case MessageTp::LoadSpd: 
                        APIReload(); break;
                    case MessageTp::StopInit: 
                        StopInitOrder("StopInit command is received"); 
                        DBG->LogPrint(0, "ACT: All Init Orders are deleted"); 
                        break;
                    case MessageTp::DelAll: DeleteAllOrders(); StopAllTrading("StopAll command is received", false); break;
                    case MessageTp::TimeOut: OrderHandlerOneSecTimerMsgProc(); break;
                    case MessageTp::ManualSlowCL: OrderHandlerManualSlowCLMsgProc(cRcvMsg.dCLWinSize); break;                              
                    case MessageTp::ManualBBOExit: OrderHandlerBBOExitMsgProc(); break;
                    case MessageTp::Pause: 
                        SetPauseFlag(true); break;
                    case MessageTp::StartTrade:
                        if ((bPauseFlag == true) && (bMAValid == true))
                            OrderHandlerStartMsgProc();
                        else
                            DBG->LogPrint(0, "Can't Start, need pause MA");
                            break;                    
                    case MessageTp::SetMA: SetMA(cRcvMsg.dLegMA); break;
                    case MessageTp::SetMAAsIs: SetMA(); break;
                    case MessageTp::Config: OrderHandlerCfgMsgProc(cRcvMsg); break;
                    case MessageTp::SavePosition:
                        if (SavePosition(SaveTp::Normal))
                            DBG->LogPrint(0, "Position saved");
                        else
                            DBG->LogPrint(0, "Fail to Save Position");
                        break;
                    case MessageTp::LoadPosition:
                        if (eOdrHdlStat == OdrHdlStat::Loaded)
                            RetrievePosition(SaveTp::Normal);
                        else
                            { DBG->LogPrint(0, "INFO: can not load position for eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)); }
                        break;
                    case MessageTp::SetDftTradingTime:
                        cSpdAlgo->SetTradingTimerAsDefault(cSetting, cSpread.sSpdName);
                        cSetting.bAutoStartEnabled = true;
                        cSetting.bAutoEndEnabled = true;
                        cSpdAlgo->SetInitMACalTimerAsDefault(cSetting);
                        DBG->LogPrint( 0,  "Dft Time Taken");
                        SetPauseFlag(true);
                        break;
                    case MessageTp::Close:
                        if ((eOdrHdlStat == OdrHdlStat::Loaded) || (eOdrHdlStat == OdrHdlStat::Init))
                            bCloseFormFlag = true;
                        else if (true == SavePosition(SaveTp::Normal))
                            bCloseFormFlag = true;
                        else
                            DBG->LogPrint(0, "Fail to Save Position");
                        break;                   
                    case MessageTp::Resume:
                        if (cSetting.bAutoStartEnabled == false)
                            SetPauseFlag(false);
                        else
                            DBG->LogPrintErr("AutoStart Set, Cannot Resume.");
                        break;
                    case MessageTp::SetEntryShift: OrderHandlerSetEntryShiftMsgProc(cRcvMsg); break;
                    case MessageTp::SetTraderId: cSpread.sTraderId = cRcvMsg.sTraderId; DBG->LogPrint(0, "INFO: TraderId=" + cSpread.sTraderId); break;
                }
            }
        }
        catch (const std::exception& e) { DBG->LogPrintErr("OdrHandleThreadRun(): " + std::string(e.what())); }
        }//lock
    }      
}



void OrderHandler::OrderHandlerOneSecTimerMsgProc()
{
    try
    {
        if (bCloseFormFlag == true) return;

        // report registration message to the console                                            
        iSysSecondCounter++;       

        SndRegToConsoleAndMonitor();

        // check exchange, delete the order if the exchange status changed
        bool bOldFlag = bExchangeOpenFlag;
        bExchangeOpenFlag = IsExchangeOpen(cSpread.dPreExchangeCloseTimer);
        if (bExchangeOpenFlag != bOldFlag)
        {
            DBG->LogPrint(0, "INFO: Status Change, bExchangeOpenFlag=" + bExchangeOpenFlag);
            if (true == bOldFlag)
            {
                DeleteAllOrdersInDelayMode();
                DBG->LogPrint(0, "All orders are delay deleted.");
            }
        }

        // update MA price
        if (cSpread.IsPrcValid() == false)
        { bServerUpFlag = false; return; }
        else
            bServerUpFlag = true;
        if (bMAValid == false) return;

        // calculate MA 
        if ((bInitMACalFlag == false) && (bExchangeOpenFlag))
        {
            //DBG->LogPrint(0, "Calculate MA price");
            CalculateMAPrice();
        }
        InitMACal();

        // update order handler status
        //DBG->LogPrint(0, "UpdateOdrHandlerStateForEmpltyHolding");
        UpdateOdrHandlerStateForEmpltyHolding();

        // update entry info and order price
        //DBG->LogPrint(0, "UpdateEntryInfoPrice");
        UpdateEntryInfoPrice();

        // adjust order price
        //DBG->LogPrint(0, "AdjustOrderPrice");
        AdjustOrderPrice();

        // Update spread PL
        //DBG->LogPrint(0, "UpdatePL");
        UpdatePL();

        // start stop trade time check
        StartStopTradeTimeCheck();

        // risk management check      
        InCycleExitCheck();   // exit check (including cut loss and flatTimeOut)  
        MacroRiskCheck();     // integrated risk check
        MaxEntryCheck();      // check maximum entry              
        DailyPriceLimitCheck(); // daily limit check

        // adjust entry number based on the loss from PEAK number
        // it should be done before AssignInitSpdOrders();                
        EntryNumAdjustOnRiskLimit();

        // normal checks      
        OdrValidCheck();
        IlliquidCheck();

        // clear the exit order in Delay delete mode.
        if ((iSysSecondCounter % 2) == 1)
            ClearTimeOutDelayDeleteOdrs();

        // holding and quantity check
        if (false == PositionCheck(false))
        { StopAllTrading("Position check fail", true); }

        // cancel the positions if there is any one on both sides
        if (bPositionCancelFlag == true)
        {
            if ((lInitSpdOdr.size() == 0) && (lExitSpdOdr.size() == 0))
            {
                CancelPositions();
                bPositionCancelFlag = false;
            }
        }

        // assign orders
        switch (eExitTp)
        {
            case ExitType::NormalExit:
            case ExitType::SlowCutLoss:                       
                AssignHedgeSpdOrders(); 
                AssignNormalSpdOrders();
                break;                 

            case ExitType::BBOExit:
                AssignBBOExitOdr();
                break;
        }

        // check settle ment time
        //DBG->LogPrint(0, "TodaySettlementTimeCheck");
        TodaySettlementTimeCheck();

        //DBG->LogPrint(0, "one second timer handler is over");
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OrderHandlerOneSecTimerMsgProc():" + std::string(cE.what())); }
}

void OrderHandler::OrderHandlerStartMsgProc()
{
    // change status
    switch (eOdrHdlStat)
    {
        case OdrHdlStat::StopInit:
            eOdrHdlStat = OdrHdlStat::WorkInit;
            break;

        case OdrHdlStat::Loaded:
            eOdrHdlStat = OdrHdlStat::WorkInit;
            break;

        case OdrHdlStat::StopAll:
        case OdrHdlStat::Init:
        case OdrHdlStat::WorkInit:
        default:
            DBG->LogPrint(0, "INFO: Wrong status to restart trading, State=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat));           
            return;
    }

    // check MA
    if (bMAValid == false)
    { DBG->LogPrint(0, "INFO: MA not setted, can not start trading."); return; }

    // turn on switch                    
    bLargeOpenLoss = false;

    // set the status
    DBG->LogPrint(0, "Start Command is received");

    // check the MA schedule setting
    for (int i = 0; i < cSetting.lMASch_StopInit.size(); i++)
        if (cSetting.lMASch_StopInit[i].dWinSizeMlt > 1)
        { StopInitOrder("MASchedule Invalid"); return; }

    // safegurad reaonability check
    if (false == IsSafeGuardCheckReasonable())
    { StopInitOrder("SaveGuard Too Tight"); return; }

    // point value check
    if (false == IsPointValueValid())
    { StopInitOrder("Point Value Invalid"); }

    // point value check
    if (false == IsContractCorrect())
    { StopInitOrder("Contract is wrong"); }

}

void OrderHandler::OrderHandlerManualSlowCLMsgProc(double dCLWinSize)
{
    DBG->LogPrint(0, "Manual Exiting CL=" + std::to_string(dCLWinSize) );

    if (false == IsThereOpenPosition())
    { DBG->LogPrint(0, "No position to exit."); return; }

    if (bHungFlag == true)
    { DBG->LogPrint(0, "INFO: Hung: slowcut disabled"); return; }

    // check status 
    if ((eOdrHdlStat == OdrHdlStat::Init)
        || (eOdrHdlStat == OdrHdlStat::Loaded)
        || (eOdrHdlStat == OdrHdlStat::StopAll))
    {
        DBG->LogPrint(0, "INFO: Status=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat) + " is not suitable for cutloss.");      
    }

    // hedge check
    if (false == IsEveryOrderHedged())
    { DBG->LogPrint(0, "INFO: wait for hedged"); return; }

    // exit type check
    if (eExitTp == ExitType::BBOExit)
    { DBG->LogPrint(0, "INFO:  Wrong ExitTp=" + cSpdAlgo->exitTpToString(eExitTp)); return; }

    // triggered
    cSpread.dCLWinSize_LIVE = dCLWinSize; 
    DBG->LogPrint(0, "INFO: Slow cutloss is triggered, CL Window is  Set to dCLWinSize=" + std::to_string(dCLWinSize));    
    
    // update the MA: get the curretn window size 
    double dMult = 1;
    switch (eMaType)
    {
        case MaType::CutMA: dMult = (double)sqrt((double)cSpread.dCLWinSize_LIVE / (double)cSpread.dLastCLWinSize); break;
        case MaType::AutoExitMA: dMult = (double)sqrt((double)cSpread.dCLWinSize_LIVE / (double)cSpread.dAutoExitWinSize); break;
        default: dMult = (double)sqrt((double)cSpread.dCLWinSize_LIVE / (double)cSpread.dWinSize); break;
    }

    for (int i = 0; i < iLegN; i++)
    {
        cSpread.cLegs[i].dMaP = cSpread.cLegs[i].dTheoreticPrc - dMult * (cSpread.cLegs[i].dTheoreticPrc - cSpread.cLegs[i].dMaP);
    }
    cSpread.dLastCLWinSize = cSpread.dCLWinSize_LIVE;

    // check cut loss type
    eOdrHdlStat = OdrHdlStat::StopInit;
    eExitTp = ExitType::SlowCutLoss;
    eMaType = MaType::CutMA;

    // log
    DBG->LogPrint(0, "INFO: OrderHandlerManualSlowCLMsgProc(), dCycleOpenPL=" + std::to_string(cSpread.dCycleOpenPL)
        + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
        + ", eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)
        + ", bPauseFlag=" + cCmm->boolToString(bPauseFlag)
        + ", dSpdP=" + std::to_string(cSpread.dSpdP)
        + ", dMaP=" + std::to_string(cSpread.GetSpdMaP())
        + ", dMult=" + std::to_string(dMult)
        + ", All orders to be deleted");

    if (true == IsTherePositionToCancel())
        bPositionCancelFlag = true;

    // delete all init orders                
    if (false == DeleteAllOrdersInDelayMode())
    {
        DBG->LogPrint(0, "INFO: OrderHandlerFlattenMsgProc(): no orders on market, place exit order right away.");
        if (false == bPositionCancelFlag)
            AssignNormalSpdOrders();
    }
}

void OrderHandler::OrderHandlerBBOExitMsgProc()
{   
    // check status 
    if ((eOdrHdlStat == OdrHdlStat::Init)
        || (eOdrHdlStat == OdrHdlStat::Loaded)
        || (eOdrHdlStat == OdrHdlStat::StopAll))
    {
        DBG->LogPrint(0, "INFO: Status=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat) + " is not suitable for cutloss.");       
    }
    DBG->LogPrint(0, "INFO: BBOExit function is triggered to place order at market bid/offer");

    eOdrHdlStat = OdrHdlStat::StopInit;
    eExitTp = ExitType::BBOExit;
    cFinalCutTime = time(0);
    bWaitForBBOExit = true;
    bCutlossFailFlag = false;   // wait for flatten 
    bPauseFlag = false;

    // check if there is open position
    bool bOpenPosition = IsThereOpenPosition();

    // set exit pool
    SetExitPool();

    // check if the position is all cancelled.
    if ((false == IsThereOpenPosition()) && (true == bOpenPosition))
    {
        DBG->LogPrint(0, "INFO: Positions are cancelled with each other.");
        HandlerPositionFlattenFill();
    }

    DBG->LogPrint(0, "INFO: OrderHandlerBBOExitMsgProc(), dCycleOpenPL=" + std::to_string(cSpread.dCycleOpenPL)
        + ", dCycleClosedPL=" + std::to_string(cSpread.dCycleClosedPL)
        + ", eOdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)
        + ", bPauseFlag=" + cCmm->boolToString(bPauseFlag)
        + ", dSpdP=" + std::to_string(cSpread.dSpdP)
        + ", dMaP=" + std::to_string(cSpread.GetSpdMaP())
        + ", All init orders to be deleted");

    DBG->LogPrintQtyPrice(0, cSpread);

    if (false == DeleteAllOrdersInDelayMode())
    {
        DBG->LogPrint(0, "INFO: no orders on market, the exit order will be placed right away.");
        AssignBBOExitOdr();
    }
}

void OrderHandler::OrderHandlerCfgMsgProc(Msg& cRcvMsg)
{
    try
    {
        Spread cSpd;
        GetSpdPara(cSpd);
        if (cRcvMsg.dDev != INVALID_DECIMAL) cSpd.dDeviation = cRcvMsg.dDev;
        if (cRcvMsg.dWinSize != INVALID_DECIMAL) cSpd.dWinSize = cRcvMsg.dWinSize;
        if (cRcvMsg.dRiskLimit != INVALID_DECIMAL) cSpd.dRiskLimit = cRcvMsg.dRiskLimit;
        if (cRcvMsg.iMaxE != INVALID_INT) cSpd.iMaxEntry = cRcvMsg.iMaxE;              

        // only part of the parameters get set
        bool bRslt = SetSpdParaOnline(cSpd);

        // save the parameters to the database
        if (bRslt == true)
        {
            SetPauseFlag(true);
            DBG->LogPrint(0, "Cfg Taken");
        }
        else
            DBG->LogPrint(0, "Fail to Cfg");
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OrderHandlerCfgMsgPrc():" + std::string(cE.what())); }
}

void OrderHandler::OrderHandlerSetEntryShiftMsgProc(Msg& cRcvMsg)
{
    try
    {
        cSpread.dPEntryShift = cRcvMsg.dPEntryShift;
        cSpread.dNEntryShift = cRcvMsg.dNEntryShift;

        UpdatePCFlagForEntries();
        UpdateEntryInfoPrice(); // update the entry infor price                                   

        PCEvent cPCEvent;
        cPCEvent.sSpdName = cSpread.sSpdName;
        cPCEvent.cRcdTime = time(0);
        cPCEvent.dPShift = cSpread.dPEntryShift;
        cPCEvent.dNShift = cSpread.dNEntryShift;
        cPCEvent.iNEntry = GetFirstPCNEntry();
        cPCEvent.iPEntry = GetFirstPCPEntry();
        DBG->LogPrint(0, "INFO: PEntryShift=" + std::to_string(cSpread.dPEntryShift) + ", NEntryShift=" + std::to_string(cSpread.dNEntryShift) + 
            ", iNEntry=" + std::to_string(cPCEvent.iNEntry) + ", iPEntry=" + std::to_string(cPCEvent.iPEntry));
        lPCEvent.push_back(cPCEvent);
    }
    catch (const std::exception& cE)
    {
        DBG->LogPrintErr("OrderHandlerSetEntryShiftMsgProc():" + std::string(cE.what()));
    }
}

//  Fill Event Handler            
void OrderHandler::HandleFillEvent(FillObj& cFillObj)
{
    try
    {
        switch (cFillObj.eOdrTp)
        {
            case OdrTp::InitOdr:
                HandleFillForInitOrder(cFillObj);
                break;

            case OdrTp::ExitOdr:
                HandleFillForExitOrder(cFillObj);
                break;

            default:
                DBG->LogPrintErr("OdrNature=" + cSpdAlgo->odrTpToString(cFillObj.eOdrTp) + " is invalid");
                break;
        }

        // update the PL after the fill
        UpdatePL();

        ShowOdrAndEntryStatus();
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("HandleFillEvent():" + std::string(cE.what())); }
}

void OrderHandler::HandleFillForInitOrder(FillObj& cFillObj)
{
    try
    {
        // get the order id and working legID                
        int iWLeg = cFillObj.iWLeg;
        int iEntry = cFillObj.iEntry;
        int iLegId = cFillObj.iLegId;
        int iQty = cFillObj.iFilledQty;
        int iEId = GetEIdOnEntry(iEntry);
        if ((iWLeg >= iLegN) || (iLegId >= iLegN) || (iEntry == 0) )
        { DBG->LogPrintErr("The Old or Leg ID is out of range, stop all "); return; }

        // if it is the final hedge fill,  or if it is wleg order without hedge, then set the spread fill  
        if((iEId<0) || (iEId>=lEntryInfo.size()))
        { DBG->LogPrintErr("HandleFillForInitOrder(): Wrong EId=" + std::to_string(iEId)); return;} 

        // if it is cCycleStartTime
        if (cSpread.cCycleStartTime == 0) cSpread.cCycleStartTime = time(0);

        // update entry info                
        lEntryInfo[iEId].iHold[iLegId] += cFillObj.iFilledQty;
        lEntryInfo[iEId].cInitOdrLastFillTime = time(0);
        if (cCmm->Sign(cFillObj.iFilledQty) != cCmm->Sign(lEntryInfo[iEId].iOdrQ[iLegId]))
        { DBG->LogPrintErr("InitOdr EntrySign Check Fail"); ShowEntryInfo(); StopAllTrading("EntrySign Check Fail", true); return; }
        if (abs(lEntryInfo[iEId].iHold[iLegId]) > abs(lEntryInfo[iEId].iOdrQ[iLegId]))
        { DBG->LogPrintErr("InitOdr EntryQty Check Fail"); ShowEntryInfo(); StopAllTrading("EntryQty Check Fail", true); return; }

        // get the orderid
        int iOId = GetIdOfOrder(cFillObj.sSiteKey, OdrTp::InitOdr);
        if ((iOId<0) || (iOId>=lInitSpdOdr.size())) 
        { DBG->LogPrintErr("Wrong OId"); StopAllTrading("No init order for the fill", true); return; }

        // add the fill                
        lInitSpdOdr[iOId].iFillQ += cFillObj.iFilledQty;
        if (cCmm->Sign(lInitSpdOdr[iOId].iOdrQ) != cCmm->Sign(cFillObj.iFilledQty))
        { StopAllTrading("Init wrong sign fill.", true); return; }
        if (abs(lInitSpdOdr[iOId].iFillQ + lInitSpdOdr[iOId].iDelQ) > abs(lInitSpdOdr[iOId].iOdrQ))
        { StopAllTrading("Init Overfill", true); return; }
            

        // spread 
        if (iLegId != cSpread.iWLegId)
        {
            CalculateAvHedgeDuration(lInitSpdOdr[iOId].dOdrPlaceTime, iLegId);
        }
        else
        {   // place the order for hedge leg and get the filled Qty from     
            for (int i = 0; i < iLegN; i++)
            {
                if (i != cSpread.iWLegId)
                    PlaceInitHedgeLegOdr(iEId, i);
            }
        }        

        AddNewFill(iEId, iLegId, iQty, cFillObj.dPrice);
        if (false == IsThereHedgeInitOrderOnEntry(iEntry))
        {           
            SetSpdFill(lInitSpdOdr[iOId]);            
            lEntryInfo[iEId].ClearLastFill();
        }

        // check if the spread order is full-filled
        DBG->LogPrint(0, "Check if spread order is full-filled ");
        if ((lInitSpdOdr[iOId].iFillQ + lInitSpdOdr[iOId].iDelQ) == lInitSpdOdr[iOId].iOdrQ)
        {            
            lInitSpdOdr.erase(lInitSpdOdr.begin() + iOId);
            ShowOdrAndEntryStatus();
            DBG->LogPrint(0, "ORDER: InitOrder[" + std::to_string(iOId) + "] is fully filled, iEntry= " + std::to_string(iEntry) + ", WLeg=" + std::to_string(iWLeg));
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("HandleFillForInitOrder():" + std::string(cE.what())); }
}

void OrderHandler::HandleFillForExitOrder(FillObj& cFillObj)
{
    try
    {
        int iWLeg = cFillObj.iWLeg;
        int iEntry = cFillObj.iEntry;
        int iLegId = cFillObj.iLegId;
        int iQty = cFillObj.iFilledQty;
        int iEId = GetEIdOnEntry(iEntry);
        if ((iWLeg >= iLegN) || (iLegId >= iLegN) || (iEntry == 0) || (iEId < 0))
        { DBG->LogPrintErr("HandleFillForExitOrder(), The Old or Leg ID is out of range."); StopAllTrading("Wrong Exit Fill", true); return; }

        // entry info updating
        switch (eExitTp)
        {
            case ExitType::NormalExit:
            case ExitType::SlowCutLoss:
                lEntryInfo[iEId].iHold[iLegId] += cFillObj.iFilledQty;
                lEntryInfo[iEId].cExitOdrLastFillTime = time(0);
                if (cCmm->Sign(cFillObj.iFilledQty) == cCmm->Sign(lEntryInfo[iEId].iOdrQ[iLegId]))
                { DBG->LogPrintErr("ExitOrder EntrySign Check Fail"); ShowEntryInfo(); StopAllTrading("EntrySign Check Fail", true); return; }
                if (abs(lEntryInfo[iEId].iHold[iLegId]) > abs(lEntryInfo[iEId].iOdrQ[iLegId]))
                { DBG->LogPrintErr("ExitOrder EntryQty Check Fail"); ShowEntryInfo(); StopAllTrading("EntryQty Check Fail", true); return; }
                break;
            case ExitType::BBOExit:
                cExitPool.iExFillQ[iLegId] += cFillObj.iFilledQty;
                break;
        }

        // get the orderid
        int iOId = GetIdOfOrder(cFillObj.sSiteKey, OdrTp::ExitOdr);
        if (INVALID_INT == iOId) { StopAllTrading("No init order for the fill", true); return; }

        // add fill
        lExitSpdOdr[iOId].iFillQ += cFillObj.iFilledQty;
        if (cCmm->Sign(cFillObj.iFilledQty) != cCmm->Sign(lExitSpdOdr[iOId].iOdrQ))
        { StopAllTrading("Exit Wrong fill sign", true); return; }
        if (abs(lExitSpdOdr[iOId].iFillQ + lExitSpdOdr[iOId].iDelQ) > abs(lExitSpdOdr[iOId].iOdrQ))
        { StopAllTrading("Exit Overfill", true); return; }               

        // get the orderid             
        if (INVALID_INT == iOId)
        {
            DBG->LogPrintErr("HandleFillForExitOrder(): Can not find order for the fill");
            StopAllTrading("No exit order to fill", true);
            return;
        }             

        // adjust the quantity of fill            
        if (iLegId != cSpread.iWLegId)   // non-work leg (no over fill indeed)
        {                
            // if it is hedged, calcaulte the average hedge time
            if (eExitTp != ExitType::BBOExit)
                CalculateAvHedgeDuration(lExitSpdOdr[iOId].dOdrPlaceTime, iLegId);
        }
        else
        {                    
            if (eExitTp != ExitType::BBOExit)
            {
                for (int i = 0; i < iLegN; i++ )
                    if (i != cSpread.iWLegId)
                        PlaceExitHedgeLegOdr(iEId, i);
            }
        }

        // if it is the final hedge fill, then set the spread fill    
        AddNewFill(iEId, iLegId, iQty, cFillObj.dPrice);
        if (false == IsThereHedgeExitOrderOnEntry(iEntry))
        {
            SetSpdFill(lExitSpdOdr[iOId]);
            lEntryInfo[iEId].ClearLastFill();
        }

        // check if the spread order is fully filled
        if ((lExitSpdOdr[iOId].iFillQ + lExitSpdOdr[iOId].iDelQ) == lExitSpdOdr[iOId].iOdrQ)
        {
            lExitSpdOdr.erase(lExitSpdOdr.begin()+iOId);
            DBG->LogPrint(0, "ORDER: EitOrder[" + std::to_string(iOId) + "] is fullly filled and removed.");

            // adjust entry based on the exit order    2008.12.18
            if (false == IsThereOpenPosition())
            {
                HandlerPositionFlattenFill();  // position flattened
            }                   
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("HandleFillForExitOrder()" + std::string(cE.what())); }
}

void OrderHandler::HandlerPositionFlattenFill()
{
    // update PL
    UpdatePL();

    // generate cycle info     
    CycleInfo cCycInfo;            // cycle information              
    UpdateCycleInfo(cCycInfo);
    lCycleInfo.push_back(cCycInfo);

    // generate statistics info to save into SQL
    for (int i = 0; i < cSpread.cLegs.size(); i++)
    {
        Statistics cStatistics;
        cStatistics.sSpdName = cSpread.sSpdName;
        cStatistics.sProduct = cSpread.cLegs[i].sProduct;
        cStatistics.cRcdDate = time(0);
        cStatistics.iWLeg = cSpread.iWLegId;
        cStatistics.iHedgeNum = cSpread.cLegs[i].iHedgeNum; cSpread.cLegs[i].iHedgeNum = 0;
        cStatistics.dAvHedgeDuration = cSpread.cLegs[i].dAvHedgeDuration; cSpread.cLegs[i].dAvHedgeDuration = 0;
        cStatistics.iDepthMsgNum = cSpread.cLegs[i].iDepthMsgNum; cSpread.cLegs[i].iDepthMsgNum = 0;
        cStatistics.iFillNum = cSpread.cLegs[i].iFillNum; cSpread.cLegs[i].iFillNum = 0;
        cStatistics.iOdrUpdateMsgNum = cSpread.cLegs[i].iOdrUpdateMsgNum; cSpread.cLegs[i].iOdrUpdateMsgNum = 0;
        cStatistics.iOdrSentMsgNum = cSpread.cLegs[i].iOdrSentMsgNum; cSpread.cLegs[i].iOdrSentMsgNum = 0;
        cStatistics.iOdrDelMsgNum = cSpread.cLegs[i].iOdrDelMsgNum; cSpread.cLegs[i].iOdrDelMsgNum = 0;
        cStatistics.iOdrUpdateFailNum = cSpread.cLegs[i].iOdrUpdateFailNum; cSpread.cLegs[i].iOdrUpdateFailNum = 0;
        lStatistics.push_back(cStatistics);
    }

    ////////////////////////////////////////////////
    //  clear memory related to cycle
    ////////////////////////////////////////////////
    cSpread.dTodayOutCyclePL += cCycInfo.dRealPL;
    cSpread.cCycleStartTime = 0;
    cSpread.iCycleNo++;

    // clear cycle related parameters
    for (int i = 0; i < iLegN; i++)
    {
        cSpread.cLegs[i].dOpenAvBuyP = 0;
        cSpread.cLegs[i].dOpenAvSellP = 0;
        cSpread.cLegs[i].iOpenBuyQ = 0;
        cSpread.cLegs[i].iOpenSellQ = 0;
        cSpread.cLegs[i].dCyclePL = 0;
    }
    cSpread.dOpenLossLimit = 0;
    cSpread.dLastSpdQty = 0;
    cSpread.dCycleOpenPL = 0;
    cSpread.dCycleClosedPL = 0;
    cSpread.dCycleClosedCost = 0;
    cSpread.dCycleSlippage = 0;
    cSpread.dCyclePotentialPL = 0;

    // exitpool get initialized
    cExitPool.Init();

    // clear parameters           
    bCutlossFailFlag = false;
    bHungFlag = false;

    // cutloss parameters reset to the default values
    cSpread.dCLWinSize_LIVE = cSpread.dCLWinSize; 

    // the current window size
    cSpread.dLastCLWinSize = cSpread.dCLWinSize;

    // large open loss 
    bLargeOpenLoss = false;

    // position cancelling flag
    bPositionCancelFlag = false;

    // reset exit type
    eExitTp = ExitType::NormalExit;
    if ((eMaType == MaType::CutMA) || (eMaType == MaType::AutoExitMA))
    {
        DBG->LogPrint(0, "INFO: MAType is reset to real MA. OlddMaP=" + std::to_string(cSpread.GetSpdMaP()) + ", NewMaP=" +  std::to_string(cSpread.GetRealSpdMaP()));
        cSpread.SetMaPToRealMaP();
        cSpread.iAutoExitStageId = 0;
    }
    eMaType = MaType::NormalMA;


    switch (eExitTp)
    {
        case ExitType::SlowCutLoss:            
        case ExitType::BBOExit:
            eOdrHdlStat = OdrHdlStat::Loaded;
            bPauseFlag = true;
            break;

        case ExitType::NormalExit:
            if (eOdrHdlStat == OdrHdlStat::StopInit)
                eOdrHdlStat = OdrHdlStat::Loaded;
            break;
    }

    // reset sound event
    if ((eWarnEvent == WarnEvent::CutLossFail)
        || (eWarnEvent == WarnEvent::Hung)
        || (eWarnEvent == WarnEvent::LargeOpenLoss))
        eWarnEvent = WarnEvent::Invalid;

    // log
    DBG->LogPrint(0, "INFO: All order exited. eOdrHdlStat" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat)
            + ", eExitTp=" + cSpdAlgo->exitTpToString(eExitTp));
   
}

// Update Order
void OrderHandler::AdjustOrderPrice()
{
    try
    {
        // if it is in StopAll status, no order price will be updated
        if ((eOdrHdlStat == OdrHdlStat::StopAll) || bPauseFlag) return;

        // update the initial orders              
        for (int iOId = 0; iOId < lInitSpdOdr.size(); iOId++)
        {
            // check the order state
            if (OdrStat::NFill != lInitSpdOdr[iOId].eState) continue;

            // if the order is just updated within 20 ms, it will not be updated again
            double dTimeSpan = cSpdAlgo->GetCurTime() - lInitSpdOdr[iOId].dLastUpdateTime;
            if (((dTimeSpan < 0.05) && (lInitSpdOdr[iOId].iPrcUpdateFailCount > 0))
                || (dTimeSpan < 0.01))  // should it be more?
            {
                DBG->LogPrint(26, "INFO: lInitSpdOdr: too early to update order, total seconds=" + std::to_string(dTimeSpan));
                continue;
            }

            // update the order price (through API), Note: even spread price does not change, the order price may change
            UpdateAnInitSpdOdrPrice(iOId);
        }

        // update the price or cutloss             
        for (int iOId = 0; iOId < lExitSpdOdr.size(); iOId++)
        {
            // check the order state
            if (OdrStat::NFill != lExitSpdOdr[iOId].eState) continue;

            // if the order is just updated within 20 ms, it will not be updated again
            double dTimeSpan = cSpdAlgo->GetCurTime() - lExitSpdOdr[iOId].dLastUpdateTime;
            if (((dTimeSpan < 0.05) && (lExitSpdOdr[iOId].iPrcUpdateFailCount > 0))
                || (dTimeSpan < 0.01))
            {
                DBG->LogPrint(26, "INFO: lExitSpdOdr: too early to update order, total seconds=" + std::to_string(dTimeSpan));
                continue;
            }

            // update the order price 
            switch (eExitTp)
            {
                case ExitType::BBOExit: UpdateAnBBOExitOdrPrice(iOId); break;
                default: UpdateAnExitSpdOdrPrice(iOId); break;
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("AdjustOrderPrice():" + std::string(cE.what())); }
}

void OrderHandler::UpdateAnInitSpdOdrPrice(int iOId)
{
    try
    {
        int iEntry = lInitSpdOdr[iOId].iEntry;  
        int iLegId = lInitSpdOdr[iOId].iLegId;                       
        int iEId = GetEIdOnEntry(iEntry);              

        // check the validity of the sitekey
        if (iEId < 0) { DBG->LogPrintErr("UpdateAnInitSpdOdrPrice(): Wrong Entry=" + iEntry); return; }
        if (INVALID_STR == lInitSpdOdr[iOId].sSiteKey) return;
        
        // calculate the price of order
        std::string sPrice = INVALID_STR;
        int iQty = lInitSpdOdr[iOId].iOdrQ - lInitSpdOdr[iOId].iFillQ - lInitSpdOdr[iOId].iDelQ;
        if (iLegId == cSpread.iWLegId) // work leg
        {
            UpdateEntryInfoPrice(iEId);
            sPrice = CalcualteInitWorkLegOdrPrc(iLegId, iEId, iQty, PricingTp::UpdatePrc);
        }
        else  // hedge leg
        {
            sPrice = CalculateHedgeLegOdrPrc(iLegId, iQty, PricingTp::UpdatePrc);
        }

        // judge the order price has been changed
        if (sPrice == lInitSpdOdr[iOId].sPrice) return;

        // update the price            
        bool bSuccess = UpdateAnOrder_Price(lInitSpdOdr[iOId].sSiteKey, sPrice, iLegId);
        lInitSpdOdr[iOId].dLastUpdateTime = cSpdAlgo->GetCurTime();
        if (bSuccess)
        {
            lInitSpdOdr[iOId].sPrice = sPrice;
            if (iLegId == cSpread.iWLegId) // work leg
            { CalculateExpectedFillPrice(iEId, OdrTp::InitOdr); }
            lInitSpdOdr[iOId].iPrcUpdateFailCount = 0;
            DBG->LogPrint(0, "ORDER: InitOrder updated, LegId=" + std::to_string(iLegId)
                + ", WLeg=" + std::to_string(cSpread.iWLegId)
                + ", sPrice=" + sPrice
                + ", sSiteKey=" + lInitSpdOdr[iOId].sSiteKey
                + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP) + "(" + std::to_string(cSpread.cLegs[iLegId].iBidQ) + ")"
                + ", Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP) + "(" + std::to_string(cSpread.cLegs[iLegId].iAskQ) + ")"

                + ", dExpectPrice=" + cCmm->arrayToString(lEntryInfo[iEId].dExpectFillPrice, iLegN));
        }
        else
        {
            lInitSpdOdr[iOId].iPrcUpdateFailCount++;
            DBG->LogPrint(0, "Fail to update init order, sPrice=" + sPrice
                + ", LegId=" + std::to_string(iLegId)
                + ", sSiteKey=" + lInitSpdOdr[iOId].sSiteKey                      
                + ", FailCount=" + std::to_string(lInitSpdOdr[iOId].iPrcUpdateFailCount));
        }
        
        if (lInitSpdOdr[iOId].iPrcUpdateFailCount > PRC_UPDATE_FAIL_MAX_COUNT)
        {
            lInitSpdOdr[iOId].iPrcUpdateFailCount = 0;
            DBG->LogPrintErr("InitOder[" + std::to_string(iOId) + "]: too many price update fail, delete all init order. iEntry=" + std::to_string(lInitSpdOdr[iOId].iEntry) + 
                ",  iPrcUpdateFailCount=" + std::to_string(lInitSpdOdr[iOId].iPrcUpdateFailCount));
            DeleteAllInitOrdersInDelayMode();
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateAnInitSpdOdrPrice:" + std::string(cE.what())); }
}

void OrderHandler::UpdateAnExitSpdOdrPrice(int iOId)
{
    try
    {
        int iLegId = lExitSpdOdr[iOId].iLegId;
        int iEId = GetEIdOnEntry(lExitSpdOdr[iOId].iEntry);

        // check if the quntity for WLeg is 0
        if (iEId < 0) { DBG->LogPrintErr("UpdateAnInitSpdOdrPrice(): Wrong Entry=" + lExitSpdOdr[iOId].iEntry); return; }
        if (INVALID_STR == lExitSpdOdr[iOId].sSiteKey) return;                
        if (0 == lExitSpdOdr[iOId].iOdrQ) { DBG->LogPrintErr(" UpdateAnExitSpdOdrPrice: No order can be updated for ExitOrder=" + iOId); return; }

        // update the spread price
        std::string sPrice = INVALID_STR;
        int iQty = lExitSpdOdr[iOId].iOdrQ - lExitSpdOdr[iOId].iFillQ - lExitSpdOdr[iOId].iDelQ;
        if (iLegId == cSpread.iWLegId) // work leg
        {
            UpdateEntryInfoPrice(iEId);
            sPrice = CalcualteExitWorkLegOdrPrc(iLegId, iEId, iQty, PricingTp::UpdatePrc);                   
        }
        else
        {                    
            sPrice = CalculateHedgeLegOdrPrc(iLegId, iQty, PricingTp::UpdatePrc);
        }

        // judge if it should be updated
        if (sPrice == lExitSpdOdr[iOId].sPrice) return;

        // check the validity of the sitekey. if the sitekey is not valid, just exit              
        bool bSuccess = UpdateAnOrder_Price(lExitSpdOdr[iOId].sSiteKey, sPrice, iLegId);                
        lExitSpdOdr[iOId].dLastUpdateTime = cSpdAlgo->GetCurTime();
        if (bSuccess)
        {
            lExitSpdOdr[iOId].sPrice = sPrice;
            if (iLegId == cSpread.iWLegId) // work leg
            { CalculateExpectedFillPrice(iEId, OdrTp::ExitOdr); }
            lExitSpdOdr[iOId].iPrcUpdateFailCount = 0;
            DBG->LogPrint(0, "ORDER: ExitOrder updated, LegId = " + std::to_string(iLegId)
                + ", WLeg=" + std::to_string(cSpread.iWLegId)
                + ", sPrice=" + sPrice
                + ", Bid=" + std::to_string(cSpread.cLegs[iLegId].dBidP) + "(" + std::to_string(cSpread.cLegs[iLegId].iBidQ) + ")"
                + ", Ask=" + std::to_string(cSpread.cLegs[iLegId].dAskP) + "(" + std::to_string(cSpread.cLegs[iLegId].iAskQ) + ")"
                + ", sSiteKey=" + lExitSpdOdr[iOId].sSiteKey
                + ", dExpectPrice=" + cCmm->arrayToString(lEntryInfo[iEId].dExpectFillPrice, iLegN));
        }
        else
        {
            lExitSpdOdr[iOId].iPrcUpdateFailCount++;
            DBG->LogPrint(0, "Info: Faile to update ExitOrder, sPrice=" + sPrice
                + ", iLegId=" + std::to_string(iLegId)
                + ", sSiteKey=" + lExitSpdOdr[iOId].sSiteKey
                + ", FailCount=" + std::to_string(lExitSpdOdr[iOId].iPrcUpdateFailCount));
        }

        if (lExitSpdOdr[iOId].iPrcUpdateFailCount > PRC_UPDATE_FAIL_MAX_COUNT)
        {
            lExitSpdOdr[iOId].iPrcUpdateFailCount = 0;
            DBG->LogPrintErr("ExitSpdOdr, too many price update fail, delete all exit order. iEntry=" + std::to_string(lExitSpdOdr[iOId].iEntry) + 
                ",  iPrcUpdateFailCount=" + std::to_string(lExitSpdOdr[iOId].iPrcUpdateFailCount));
            DeleteAllExitOrdersInDelayMode();
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateAnExitSpdOdrPrice:" + std::string(cE.what())); }
}

void OrderHandler::UpdateAnBBOExitOdrPrice(int iOId)
{
    try
    {
        // check if the quntity for WLeg is 0
        if (0 == lExitSpdOdr[iOId].iOdrQ) return;                

        // calculate the price of the workingLeg      
        int iLegId = lExitSpdOdr[iOId].iLegId;
        std::string sWLegP = CalculateLegPrcForBBOEixt(iLegId, lExitSpdOdr[iOId].iOdrQ);
        if (INVALID_STR == sWLegP)
        {
            DBG->LogPrintQtyPrice(0, cSpread);
            DBG->LogPrint(0, "UpdateAnExitSpdOdrPrice(): qty issue");
            DeleteAllExitOrdersInDelayMode();
            return;
        }

        // judge if it should be updated
        if (sWLegP == lExitSpdOdr[iOId].sPrice)
            return;

        // check the validity of the sitekey. if the sitekey is not valid, just exit
        bool bSuccess = UpdateAnOrder_Price(lExitSpdOdr[iOId].sSiteKey, sWLegP, iLegId);
        lExitSpdOdr[iOId].dLastUpdateTime = cSpdAlgo->GetCurTime();
        if (bSuccess)
        {
            // only after the price is succesfully updated, the spread take the new price                    
            lExitSpdOdr[iOId].sPrice = sWLegP;
            lExitSpdOdr[iOId].iPrcUpdateFailCount = 0;
            DBG->LogPrint(0, "ORDER: ExitOrder updated, iLegId = " +  std::to_string(iLegId)
                            + ", sWLegP=" + sWLegP
                            + ", sSiteKey=" + lExitSpdOdr[iOId].sSiteKey
                            + ", Bid|Ask=" +  std::to_string(cSpread.cLegs[iLegId].dBidP) + " | " +  std::to_string(cSpread.cLegs[iLegId].dAskP));
        }
        else
        {
            lExitSpdOdr[iOId].iPrcUpdateFailCount++;
            DBG->LogPrint(0, "Info: ExitOrder can not be updated, sWLegP=" + sWLegP
                + ", iLegId=" + std::to_string(iLegId)
                + ", sSiteKey=" + lExitSpdOdr[iOId].sSiteKey[iLegId]
                + ", FailCount=" + std::to_string(lExitSpdOdr[iOId].iPrcUpdateFailCount));
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("UpdateAnExitSpdOdrPrice:" + std::string(cE.what())); }
}

// Delete Order
bool OrderHandler::DeleteAllInitOrdersInDelayMode()
{            
    bool bDelFlag = false;
    int iWLeg = cSpread.iWLegId;
    for (int i = 0; i < lInitSpdOdr.size(); i++)
    {
        // if the order is not hedged, it will not be deleted
        if (lInitSpdOdr[i].eState != OdrStat::NFill)
            continue;
        
        DeleteAnOrder(lInitSpdOdr[i].sSiteKey);
        lInitSpdOdr[i].eState = OdrStat::DelayDel;
        lInitSpdOdr[i].dDelayDelTime = cSpdAlgo->GetCurTime();
        bDelFlag = true;
        DBG->LogPrint(0, "INFO: DeleteAllInitOrders(): Order[" + std::to_string(i) + "]  is deleted." 
            + ", iEntry=" + std::to_string(lInitSpdOdr[i].iEntry)
            + ", iWLeg=" + std::to_string(iWLeg));                
    }

    if (true == bDelFlag)
    {                
        cDelAllTime = time(0);
        ShowOdrAndEntryStatus();
    }
    return bDelFlag;
}
bool OrderHandler::DeleteAllExitOrdersInDelayMode()
{            
    bool bDelFlag = false;
    int iWLeg = 0;
    for (int i = 0; i < lExitSpdOdr.size(); i++)
    {
        if (lExitSpdOdr[i].eState != OdrStat::NFill)
            continue;
        
        DeleteAnOrder(lExitSpdOdr[i].sSiteKey);
        lExitSpdOdr[i].eState = OdrStat::DelayDel;
        lExitSpdOdr[i].dDelayDelTime = cSpdAlgo->GetCurTime();
        bDelFlag = true;
        DBG->LogPrint(0, "INFO: DeleteAllExitOrdersInDelayMode(): Order[" + std::to_string(iWLeg) + "]  is deleted.");
    }               

    if (true == bDelFlag)
    {               
        cDelAllTime = time(0);
        ShowOdrAndEntryStatus();
    }
    return bDelFlag;
}
bool OrderHandler::DeleteAllOrdersInDelayMode()
{
    bool bFlagInit = DeleteAllInitOrdersInDelayMode();
    bool bFlagExit = DeleteAllExitOrdersInDelayMode();
    cDelAllTime = time(0);

    return (bFlagInit | bFlagExit);
}


bool OrderHandler::DeleteAllInitWorkLegOdrInDelayMode()
{
    try
    {
        bool bDelFlag = false;

        for (int i = 0; i < lInitSpdOdr.size(); i++)
        {
            // if the order is not hedged, it will not be deleted
            if (lInitSpdOdr[i].eState != OdrStat::NFill) continue;
            if (lInitSpdOdr[i].iLegId != cSpread.iWLegId) continue;

            DeleteAnOrder(lInitSpdOdr[i].sSiteKey);
            lInitSpdOdr[i].eState = OdrStat::DelayDel;
            lInitSpdOdr[i].dDelayDelTime = cSpdAlgo->GetCurTime();
            bDelFlag = true;
            DBG->LogPrint(0, "INFO: DeleteAllWorkLegOdr(): Order[" + std::to_string(i) + "]  is deleted."
                + ", iEntry=" + std::to_string(lInitSpdOdr[i].iEntry)
                + ", iLegId=" + std::to_string(lInitSpdOdr[i].iLegId));
        }               

        if (true == bDelFlag)
        {
            cDelAllTime = time(0);
            ShowOdrAndEntryStatus();
        }
        return bDelFlag;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("DeleteAllWorkLegOdr():" + std::string(cE.what())); }
    return false;
}

void OrderHandler::ClearTimeOutDelayDeleteOdrs()
{
    try
    {
        double dCurTime = cSpdAlgo->GetCurTime();

        for (int i = 0; i < lInitSpdOdr.size(); i++)
        {
            if ((dCurTime - lInitSpdOdr[i].dDelayDelTime) <= 2) continue;
            if (lInitSpdOdr[i].iDelCounter > ODR_DEL_MAX_COUNT) continue;
            
            switch (lInitSpdOdr[i].eState)
            {
                case OdrStat::DelayDel:
                    DeleteAnOrder(lInitSpdOdr[i].sSiteKey);
                    lInitSpdOdr[i].iDelCounter++;
                    if (lInitSpdOdr[i].iDelCounter > ODR_DEL_MAX_COUNT)
                    {
                        StopInitOrder("DelFail");
                        SetWarnEvent(WarnEvent::SystemFail);                              
                    }
                    break;                              

                case OdrStat::DelCof:
                    if (lInitSpdOdr[i].iOdrQ == (lInitSpdOdr[i].iFillQ +lInitSpdOdr[i].iDelQ))
                    {
                        DBG->LogPrint(0, "INFO: InitOrder Deleted iEntry=" + std::to_string(lInitSpdOdr[i].iEntry) + ", LegId=" + std::to_string(lInitSpdOdr[i].iLegId));
                        lInitSpdOdr.erase(lInitSpdOdr.begin() + i);
                        return;
                    }
                    else if ((dCurTime - lInitSpdOdr[i].dDelConfirmTime) >= DEL_CONFIRM_TIMER)
                    {
                        StopInitOrder("DelFail");
                        SetWarnEvent(WarnEvent::SystemFail);                                
                    }
                    break;
            }
        }

        for (int i = 0; i < lExitSpdOdr.size(); i++)
        {
            if ((dCurTime - lExitSpdOdr[i].dDelayDelTime) <= 2) continue;
            if (lExitSpdOdr[i].iDelCounter > ODR_DEL_MAX_COUNT) continue;
            
            switch (lExitSpdOdr[i].eState)
            {
                case OdrStat::DelayDel:
                    DeleteAnOrder(lExitSpdOdr[i].sSiteKey);
                    lExitSpdOdr[i].iDelCounter++;
                    if (lExitSpdOdr[i].iDelCounter > ODR_DEL_MAX_COUNT)
                    {
                        StopInitOrder("DelFail");
                        SetWarnEvent(WarnEvent::SystemFail);                               
                    }
                    break;

                case OdrStat::DelCof:
                    if (lExitSpdOdr[i].iOdrQ ==  (lExitSpdOdr[i].iFillQ + lExitSpdOdr[i].iDelQ))
                    {
                        DBG->LogPrint(0, "INFO: ExitOdr Deleted iEntry=" + std::to_string(lExitSpdOdr[i].iEntry) + ", iLegId=" + std::to_string(lExitSpdOdr[i].iLegId));
                        lExitSpdOdr.erase( lExitSpdOdr.begin() + i);
                        return;
                    }
                    else if ((dCurTime - lExitSpdOdr[i].dDelConfirmTime) >= DEL_CONFIRM_TIMER)
                    {
                        StopInitOrder("DelFail");
                        SetWarnEvent(WarnEvent::SystemFail);                               
                    }
                    break;
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("ClearTimeOutDelayDeleteOdrs():" + std::string(cE.what())); }
}

// Place Order
void OrderHandler::AssignNormalSpdOrders()
{
    try
    {
        // check the flag and status                                   
        if (false == bExchangeOpenFlag) return;
        if (false == bMAValid) return;
        if ((eOdrHdlStat != OdrHdlStat::WorkInit) && (eOdrHdlStat != OdrHdlStat::StopInit)) return;
        if (true == bPauseFlag) return;
        if (true == bHungFlag) return;
        if (bInitMACalFlag) return;     // If it is calculate init MA, it should not place any normal order.
        if (false == IsEveryOrderHedged()) return;
        if (eExitTp == ExitType::BBOExit) return;
        if ((time(0) - cDelAllTime) <= 1) { DBG->LogPrint(0, "INFO: AssignInitSpdOrders(): InitOrders were just deleted, can't place new orders."); return; }
        if (true == bPositionCancelFlag) { DBG->LogPrint(0, "INFO: In position cancellation process, no normal order will be placed."); return; }
        
        // orders are assigned for different side
        for (int iEntrySign = -1; iEntrySign <= 1; iEntrySign = iEntrySign + 2)
        {
            // roll over check
            if (true == OdrRollOverCheck(iEntrySign)) continue;

            // find the init order to assign
            int iInitEntry = GetEntryForInit(iEntrySign);
            int iInitEId = 0;
            if (iInitEntry != 0) iInitEId = GetEIdOnEntry(iInitEntry);

            // find the exit entry to assign                   
            int iExitEntry = GetEntryForExit(-iEntrySign);
            int iExitEId = 0;
            if (0 != iExitEntry) iExitEId = GetEIdOnEntry(iExitEntry);

            // judge which one should be taken
            OdrTp eOdrTp = OdrTp::Invalid;
            if ((0 == iInitEntry) && (0 == iExitEntry))
                continue;
            else if ((0 == iInitEntry) && (0 != iExitEntry))
                eOdrTp = OdrTp::ExitOdr;
            else if ((0 != iInitEntry) && (0 == iExitEntry))
                eOdrTp = OdrTp::InitOdr;
            else
            {
                if (iEntrySign == -1) // place lower level order first
                {
                    if (lEntryInfo[iInitEId].dSpdPrc >= lEntryInfo[iExitEId].dExSpdPrc)
                        eOdrTp = OdrTp::ExitOdr;
                    else
                        eOdrTp = OdrTp::InitOdr;
                }
                else
                {
                    if (lEntryInfo[iInitEId].dSpdPrc < lEntryInfo[iExitEId].dExSpdPrc)
                        eOdrTp = OdrTp::ExitOdr;
                    else
                        eOdrTp = OdrTp::InitOdr;
                }
            }
                        
            if (eOdrTp == OdrTp::InitOdr)
            {
                // check the range                           
                if (false == lEntryInfo[iInitEId].bInQuoteRange[cSpread.iWLegId]) continue;

                // check if there is any order on this leg
                if (true == IsThereInitOdrOnEntry(iInitEntry)) continue;

                // get the init order on entry for the specific work leg  
                int iOdrQ = CalculateWLegOdrQ(iInitEId, OdrTp::InitOdr);
                if (false == PlaceInitOdr(iInitEntry, iOdrQ))
                    DBG->LogPrint(0, "INFO: Init Order can not be placed for iEntry=" +  std::to_string(iInitEntry)
                        + ", iWLeg=" +  std::to_string(cSpread.iWLegId)
                        + ", iOdrQty=" +  std::to_string(iOdrQ));
            }
            else if (eOdrTp == OdrTp::ExitOdr)
            {
                // check the validity to place order                            
                if (false == lEntryInfo[iExitEId].bExInQuoteRange[cSpread.iWLegId]) continue;

                // check if there is any order on this leg                        
                if (true == IsThereExitOdrOnEntry(iExitEntry)) continue;

                // assing order          
                int iOdrQ = CalculateWLegOdrQ(iExitEId, OdrTp::ExitOdr);
                if (false == PlaceExitOdr(iExitEntry, iOdrQ))
                    DBG->LogPrint(0, "INFO: Exit Order can not be placed for iEntry=" +  std::to_string(iExitEntry)
                        + ", iWLeg=" +  std::to_string(cSpread.iWLegId)
                        + ", iOdrQ=" +  std::to_string(iOdrQ));
            }
            else
                DBG->LogPrintErr("AssignNormalSpdOrders(): Invalide Order Type.");

        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("AssignNormalSpdOrders(): " + std::string(cE.what())); }
}

void OrderHandler::AssignBBOExitOdr()
{
    try
    {
        if (eExitTp != ExitType::BBOExit) return;
        if ((eOdrHdlStat != OdrHdlStat::WorkInit) && (eOdrHdlStat != OdrHdlStat::StopInit)) return;
        if (false == bWaitForBBOExit) return;// check status
        if (false == IsThereOpenPosition()) return; // check open positions
        if ((time(0) - cDelAllTime) <= 1)
        { DBG->LogPrint(0, "INFO: AssignFlattenExitOdr(): Orders were just deleted, can't place new orders."); return; }

        // sart to place flatten order
        bWaitForBBOExit = false;
        cFinalCutTime = time(0);
        DBG->LogPrint(0, "INFO: Start to place oder on best market bid/offer.");

        // delete all orders if it is hung
        DeleteAllOrders();

        // place new exit order after iceberg adjustment
        PlaceBBOExitOdr();
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("AssignFlattenExitOdr():" + std::string(cE.what())); }
}

void OrderHandler::AssignHedgeSpdOrders()
{
    try
    {
        // if the exchange is not open, it will not check the hedgeorderplacement                
        if (!bExchangeOpenFlag) return;               
        if (true == bHungFlag) return;
        if (false == bMAValid) return;
        if (bPauseFlag) return;
        if ((eOdrHdlStat == OdrHdlStat::StopAll) || (eOdrHdlStat == OdrHdlStat::Loaded) || (eOdrHdlStat == OdrHdlStat::Init)) return;                 
        if (eExitTp == ExitType::BBOExit) return;
        if ((time(0)-cDelAllTime) <= 1) { DBG->LogPrint(0, "INFO: AssignHedgeOdrForResume(): Orders were just deleted, can't place new orders."); return; }
        if (true == bPositionCancelFlag) { DBG->LogPrint(0, "INFO: In position cancellation process, no normal order will be placed."); return; }
        if (false == IsEveryOrderHedged()) return;                
        
        for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
        {
            if (lEntryInfo[iEId].IsEntryEmpty(iLegN)) continue;
            for (int iLegId = 0; iLegId < iLegN; iLegId++)
            {
                if (true == PlaceInitHedgeLegOdr(iEId, iLegId))
                    DBG->LogPrint(0, "INFO: Hedge order for InitOdr is placed for Entry=" + lEntryInfo[iEId].iEntry);
                else if (true == PlaceExitHedgeLegOdr(iEId, iLegId))
                    DBG->LogPrint(0, "INFO: Hedge order for ExitOdr is placed for Entry=" + lEntryInfo[iEId].iEntry);
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OrderHandlerPlaceHedgeOdrForResume():" + std::string(cE.what())); }
}

bool OrderHandler::PlaceInitOdr(int iEntry, int iOdrQ)
{
    try
    {                
        int iEId = GetEIdOnEntry(iEntry);

        // if there is any order to placed 
        if (0 == iOdrQ) return false;

        // update entryinfoprice
        UpdateEntryInfoPrice(iEId);

        // initilize the order 
        int iWLegId = cSpread.iWLegId;
        SpdOdr cSpdOdr(OdrTp::InitOdr, cSpread.cLegs[iWLegId].sContract);
        cSpdOdr.iLegId = iWLegId;
        cSpdOdr.iEntry = iEntry;
        cSpdOdr.eState = OdrStat::NFill;
        cSpdOdr.iOdrQ = iOdrQ;
        cSpdOdr.sPrice = CalcualteInitWorkLegOdrPrc(iWLegId, iEId, iOdrQ, PricingTp::PlaceOdr);                                                       

        // determine the qty to be placed                             
        std::string sSiteKey = SendAnOrder(cSpdOdr);

        // save the sitekey for future updating or cancelling
        if (INVALID_STR != sSiteKey)
        {
            cSpdOdr.sSiteKey = sSiteKey;
            cSpdOdr.dOdrPlaceTime = cSpdAlgo->GetCurTime();
            CalculateExpectedFillPrice(iEId, OdrTp::InitOdr);
            lInitSpdOdr.push_back(cSpdOdr);
            DBG->LogPrint(0, "INFO: Init workleg order  placed with iOdrQ=" + std::to_string(iOdrQ) +
                ", iEntry=" +  std::to_string(iEntry) +
                ", iLegId=" +  std::to_string(iWLegId) +
                ", dMapP=" +  std::to_string(cSpread.GetSpdMaP()) +
                ", dSpdP=" +  std::to_string(cSpread.dSpdP));                    
        }
        else
        {
            DBG->LogPrintErr("PlaceInitOdr(): sSiteKey is invalid, fail to send order.");
            StopAllTrading("Fail to send order", true);
            return false;
        }

        ShowOdrAndEntryStatus();
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("PlaceInitOdrOnEntry():" + std::string(cE.what())); }
    return false;
}

bool OrderHandler::PlaceExitOdr(int iEntry, int iExitQty)
{
    try
    {
        if (0 == iExitQty) return false;                
        int iEId = GetEIdOnEntry(iEntry);

        // setup the order unit         
        UpdateEntryInfoPrice(iEId);
        int iWLegId = cSpread.iWLegId;
        SpdOdr cExitSpdOdr(OdrTp::ExitOdr, cSpread.cLegs[iWLegId].sContract);               
        cExitSpdOdr.eState = OdrStat::NFill;
        cExitSpdOdr.iEntry = iEntry;
        cExitSpdOdr.iLegId = iWLegId;
        cExitSpdOdr.iOdrQ = iExitQty;
        cExitSpdOdr.sPrice = CalcualteExitWorkLegOdrPrc(iWLegId, iEId, iExitQty, PricingTp::PlaceOdr);
        
        // send the order                             
        std::string sSiteKey = SendAnOrder(cExitSpdOdr);
        if (INVALID_STR == sSiteKey)
        {
            DBG->LogPrintErr("PlaceAExitWorkLegOrder(): sSiteKey is invalid, order failed to send.");
            StopAllTrading("Fail to send order", true);
            return false;
        }
        else
        {
            cExitSpdOdr.sSiteKey = sSiteKey;                    
            cExitSpdOdr.dOdrPlaceTime = cSpdAlgo->GetCurTime();
            CalculateExpectedFillPrice(iEId, OdrTp::ExitOdr);  
            lExitSpdOdr.push_back(cExitSpdOdr);
        }

        ShowOdrAndEntryStatus();
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("PlaceExitOdr():" + std::string(cE.what())); }
    return false;
}        

void OrderHandler::PlaceBBOExitOdr()
{
    try
    {
        DBG->LogPrint(0, "PlaceBBOExitOdr: Qty=" + cCmm->arrayToString(cExitPool.iExOdrQ, iLegN));
        DBG->LogPrintQtyPrice(0, cSpread);

        
        // calculate the price of the workingLeg: Note: dWorkLegTargetPrice can be less than 0
        for (int iLeg = 0; iLeg < iLegN; iLeg++)
        {
            if (cExitPool.iExOdrQ[iLeg] == 0) continue;                   

            // setup the order unit
            SpdOdr cExitSpdOdr(OdrTp::ExitOdr, cSpread.cLegs[iLeg].sContract);                  
            cExitSpdOdr.eState = OdrStat::NFill;
            cExitSpdOdr.iLegId = iLeg;
            cExitSpdOdr.iEntry = cExitPool.iEntrySign;
            cExitSpdOdr.iOdrQ = cExitPool.iExOdrQ[iLeg];
            cExitSpdOdr.sPrice = CalculateLegPrcForBBOEixt(iLeg, cExitSpdOdr.iOdrQ);

            DBG->LogPrint(0, "INFO: PlaceBBOExitOdr ExitOrder(): Product=" + cSpread.cLegs[iLeg].sProduct +
                ", iOdrQ=" +  std::to_string(cExitSpdOdr.iOdrQ) +
                ", dBidP=" +  std::to_string(cSpread.cLegs[iLeg].dBidP) +
                ", dAskP=" +  std::to_string(cSpread.cLegs[iLeg].dAskP) +
                ", sWLegP=" + cExitSpdOdr.sPrice);

            // send the order                             
            std::string sSiteKey = SendAnOrder(cExitSpdOdr);
            if (INVALID_STR == sSiteKey)
            {
                DBG->LogPrintErr("PlaceFlattenOdr(): sSiteKey is invalid, order failed to send.");
                StopAllTrading("Fail to place order", true);
            }
            else
            {
                cExitSpdOdr.sSiteKey = sSiteKey;
                cExitSpdOdr.dOdrPlaceTime = cSpdAlgo->GetCurTime();                      
                lExitSpdOdr.push_back(cExitSpdOdr);
                
            }
        }

        ShowOdrAndEntryStatus();
        DBG->LogPrint(0, "INFO: Order is added to the list, lExitSpdOdr.size()=" + std::to_string(lExitSpdOdr.size()));
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("PlaceBBOExitOdr():" + std::string(cE.what())); }
}

bool OrderHandler::PlaceInitHedgeLegOdr(int iEId, int iLegId)
{
    try
    {
        if (iLegId == cSpread.iWLegId) return false;

        // get the hedgeQ
        int iOdrQ = CalculateHLegOdrQ(iEId, iLegId, OdrTp::InitOdr);
        if (iOdrQ == 0) return false;

        // initilize the order 
        SpdOdr cSpdOdr(OdrTp::InitOdr, cSpread.cLegs[iLegId].sContract);
        cSpdOdr.iLegId = iLegId;
        cSpdOdr.iEntry = lEntryInfo[iEId].iEntry;
        cSpdOdr.eState = OdrStat::NFill;
        cSpdOdr.sPrice = CalculateHedgeLegOdrPrc(iLegId, iOdrQ, PricingTp::PlaceOdr);
        cSpdOdr.iOdrQ = iOdrQ;

        // send the order                
        std::string sSiteKey = SendAnOrder(cSpdOdr);
        if (INVALID_STR == sSiteKey)
        {
            DBG->LogPrintErr("PlaceInitHedgeLegOdr(): Fail to place hedge order, Contract=" + cSpread.cLegs[iLegId].sContract);
            StopAllTrading("Fail to Send Hedge order", true);
            return false;
        }
        else
        {
            cSpdOdr.sSiteKey = sSiteKey;
            cSpdOdr.dOdrPlaceTime = cSpdAlgo->GetCurTime();
            lInitSpdOdr.push_back(cSpdOdr);
            DBG->LogPrint(0, "INFO: Init Hedge order placed with iOdrQ=" + std::to_string(iOdrQ) +
                ", Price=" + cSpdOdr.sPrice +
                ", Entry=" +  std::to_string(cSpdOdr.iEntry) +
                ", Bid=" +  std::to_string(cSpread.cLegs[iLegId].dBidP) + "(" +  std::to_string(cSpread.cLegs[iLegId].iBidQ) + ")" +
                ", Ask=" +  std::to_string(cSpread.cLegs[iLegId].dAskP) + "(" +  std::to_string(cSpread.cLegs[iLegId].iAskQ) + ")");                    
        }

        ShowOdrAndEntryStatus();
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("PlaceInitHedgeLegOdr():" + std::string(cE.what())); }
    return false;
}

bool OrderHandler::PlaceExitHedgeLegOdr(int iEId, int iLegId)
{
    try
    {
        if (iLegId == cSpread.iWLegId) return false;                  

        int iOdrQ = CalculateHLegOdrQ(iEId, iLegId, OdrTp::ExitOdr);
        if (iOdrQ == 0) return false;

        // initilize the order 
        SpdOdr cSpdOdr(OdrTp::ExitOdr, cSpread.cLegs[iLegId].sContract);
        cSpdOdr.iLegId = iLegId;
        cSpdOdr.iEntry = lEntryInfo[iEId].iEntry;
        cSpdOdr.eState = OdrStat::NFill;
        cSpdOdr.sPrice = CalculateHedgeLegOdrPrc(iLegId, iOdrQ, PricingTp::PlaceOdr);
        cSpdOdr.iOdrQ = iOdrQ;

        // send the order                
        std::string sSiteKey = SendAnOrder(cSpdOdr);
        if (INVALID_STR == sSiteKey)
        {
            DBG->LogPrintErr("PlaceExitHedgeLegOdr(): Fail to place hedge order, Contract=" + cSpread.cLegs[iLegId].sContract + ", Qty=" + std::to_string(cSpdOdr.iOdrQ) + 
                ", Price=" + cSpdOdr.sPrice);
            StopAllTrading("Fail to Send Hedge order", true);
            return false;
        }
        else
        {
            cSpdOdr.sSiteKey = sSiteKey;
            cSpdOdr.dOdrPlaceTime = cSpdAlgo->GetCurTime();
            lExitSpdOdr.push_back(cSpdOdr);
            DBG->LogPrint(0, "INFO: Exit Hedge order placed with iOdrQ=" +  std::to_string(iOdrQ) +
                ", sPrice=" + cSpdOdr.sPrice +
                ", iEntry=" +  std::to_string(cSpdOdr.iEntry) +
                ", Bid=" +  std::to_string(cSpread.cLegs[iLegId].dBidP) + "(" +  std::to_string(cSpread.cLegs[iLegId].iBidQ) + ")" +
                ", Ask=" +  std::to_string(cSpread.cLegs[iLegId].dAskP) + "(" +  std::to_string(cSpread.cLegs[iLegId].iAskQ) + ")");                    
        }

        ShowOdrAndEntryStatus();
        return true;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("PlaceExitHedgeLegOdr():" + std::string(cE.what())); }
    return false;
}

// checks
void OrderHandler::OdrValidCheck()
{
    try
    {
        // check the status 
        if (eExitTp == ExitType::BBOExit) return;
        if (false == IsEveryOrderHedged()) return;

        // init order   
        bool bDelOdr = false;
        int iWLeg = cSpread.iWLegId;
        for (int iOId = 0; iOId < lInitSpdOdr.size(); iOId++)
        {
            // check order status
            if (lInitSpdOdr[iOId].eState != OdrStat::NFill) continue;

            // initial setting
            bDelOdr = false;
            int iEntry = lInitSpdOdr[iOId].iEntry;                   
            int iEId = GetEIdOnEntry(iEntry);

            // check last fill time
            if ((time(0) - lEntryInfo[iEId].cInitOdrLastFillTime) < RESCHEDUL_AFTERFILL_TIMER) continue;

            // trading range check               
            if (true == lEntryInfo[iEId].bInQuoteRange[iWLeg])
            {
                if (lInitSpdOdr[iOId].iOutRangeSec != 0)
                {
                    lInitSpdOdr[iOId].iOutRangeSec = 0;
                    DBG->LogPrint(0, "InRangeAgain: InitOdr[" + std::to_string(iOId) + "]:" + "iWLeg=" + std::to_string(iWLeg) + ", iEntry=" + std::to_string(iEntry) +   
                        ", OderPrc=" + lInitSpdOdr[iOId].sPrice + ", OdrQty=" + std::to_string(lInitSpdOdr[iOId].iOdrQ) + ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP) + 
                        ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
                }
            }
            else
            {
                lInitSpdOdr[iOId].iOutRangeSec++;
                DBG->LogPrint(0, "InitOdr[" + std::to_string(iOId) + "]" + ", iWLeg=" + std::to_string(iWLeg) + ", iEntry=" + std::to_string(iEntry) + 
                    ", iOutRangeSec=" + std::to_string(lInitSpdOdr[iOId].iOutRangeSec) + ", bInQuoteRange=" + std::to_string(lEntryInfo[iEId].bInQuoteRange[iWLeg]) +  
                    ", OderPrc=" + lInitSpdOdr[iOId].sPrice + ", OdrQty=" + std::to_string(lInitSpdOdr[iOId].iOdrQ) + ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP) + 
                    ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
            }
            if (lInitSpdOdr[iOId].iOutRangeSec >= cSpread.dOutRangeDelTimer)
            { bDelOdr = true; DBG->LogPrint(0, "INFO: InitOdr is out of range for " + std::to_string(cSpread.dOutRangeDelTimer) + " seconds, to be removed."); }

            // check if there is better init entry 
            if (false == bDelOdr)
            {
                int iInitEntry = GetEntryForInit(cCmm->Sign(iEntry));
                if ((iInitEntry != 0) && (iInitEntry != iEntry))
                { bDelOdr = true; DBG->LogPrint(0, "INFO: InitOdr is not the nearest order to be placed. Entry=" + std::to_string(iEntry) + ", BestEntry=" + std::to_string(iInitEntry)); }
            }

            // check if there is better exit entry
            if (false == bDelOdr)
            {
                int iExitEntry = GetEntryForExit(-cCmm->Sign(iEntry));
                if (iExitEntry != 0)
                {
                    int iExitEId = GetEIdOnEntry(iExitEntry);
                    if (((iEntry < 0) && (lEntryInfo[iExitEId].dExSpdPrc < lEntryInfo[iEId].dSpdPrc))
                        || ((iEntry > 0) && (lEntryInfo[iExitEId].dExSpdPrc > lEntryInfo[iEId].dSpdPrc)))
                    { bDelOdr = true; DBG->LogPrint(0, "INFO: InitOdr is not as good as possible exit order: InitEntry=" + std::to_string(iEntry) + ", ExitEntry =" + std::to_string(iExitEntry) + 
                        ", InitSpdPrc=" + std::to_string(lEntryInfo[iEId].dSpdPrc) + ", ExitSpdPrc=" + std::to_string(lEntryInfo[iExitEId].dExSpdPrc)); }
                }
            }

            // delete the order                
            if (true == bDelOdr)
            {
                if (INVALID_STR != lInitSpdOdr[iOId].sSiteKey)
                    DeleteAnOrder(lInitSpdOdr[iOId].sSiteKey);
                else
                    DBG->LogPrintErr("TradingRangeCheck(): InitOdr with Invalid Sitekey, iWLeg=" + std::to_string(iWLeg) + ", iEntry=" + std::to_string(lInitSpdOdr[iOId].iEntry));
                lInitSpdOdr[iOId].eState = OdrStat::DelayDel;
                lInitSpdOdr[iOId].dDelayDelTime = cSpdAlgo->GetCurTime();
                DBG->LogPrint(0, "INFO: InitOdr is deleted in delay mode, dDelayDelTime=" + std::to_string(lInitSpdOdr[iOId].dDelayDelTime) + ", iWLeg=" + std::to_string(iWLeg) + 
                    ", iEntry=" + std::to_string(lInitSpdOdr[iOId].iEntry) + ", OderPrc=" + lInitSpdOdr[iOId].sPrice + ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP) + 
                    ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
            }
        }

        // exit order for work init status       
        for (int iOId = 0; iOId < lExitSpdOdr.size(); iOId++)
        {
            // check order status
            if (lExitSpdOdr[iOId].eState != OdrStat::NFill) continue;

            // initial setting
            bDelOdr = false;
            int iEntry = lExitSpdOdr[iOId].iEntry;                    
            int iEId = GetEIdOnEntry(iEntry);

            // check last fill time
            if ((time(0) - lEntryInfo[iEId].cExitOdrLastFillTime) < RESCHEDUL_AFTERFILL_TIMER) continue;

            // trading range check                
            if (true == lEntryInfo[iEId].bExInQuoteRange[iWLeg])
            {
                if (lExitSpdOdr[iOId].iOutRangeSec != 0)
                {
                    lExitSpdOdr[iOId].iOutRangeSec = 0;
                    DBG->LogPrint(0, "InRangeAgain: ExitOdr[" + std::to_string(iOId) + "]:" +
                        "iWLeg=" + std::to_string(iWLeg )+
                        ", iEntry=" + std::to_string(iEntry) +
                        ", OderPrc=" + lExitSpdOdr[iOId].sPrice +
                        ", OdrQty=" + std::to_string(lExitSpdOdr[iOId].iOdrQ) +
                        ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP) +
                        ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
                }
            }
            else
            {
                lExitSpdOdr[iOId].iOutRangeSec++;
                DBG->LogPrint(0, "ExitOdr[" + std::to_string(iOId) + "]:" +
                    "iWLeg=" + std::to_string(iWLeg) +
                    ", iEntry=" + std::to_string(iEntry) +
                    ", iOutRangeSec=" + std::to_string(lExitSpdOdr[iOId].iOutRangeSec) +
                    ", bExInQuoteRange=" + cCmm->boolToString(lEntryInfo[iEId].bExInQuoteRange[iWLeg]) +
                    ", OderPrc=" + lExitSpdOdr[iOId].sPrice +
                    ", OdrQty=" + std::to_string(lExitSpdOdr[iOId].iOdrQ) +
                    ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP) +
                    ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
            }

            if (lExitSpdOdr[iOId].iOutRangeSec >= cSpread.dOutRangeDelTimer)
            { bDelOdr = true; DBG->LogPrint(0, "INFO: ExitOdr is out of range for " + std::to_string(cSpread.dOutRangeDelTimer) + " seconds, to be removed."); }


            // check if there is better exit entry 
            if (false == bDelOdr)
            {
                int iExitEntry = GetEntryForExit(cCmm->Sign(iEntry));
                if ((iExitEntry != 0) && (iExitEntry != iEntry))
                { bDelOdr = true; DBG->LogPrint(0, "INFO: ExitOdr is not the nearest order to be placed. Entry=" + std::to_string(iEntry) + ", BestEntry=" + std::to_string(iExitEntry)); }
            }

            // check if there is better init entry
            if (false == bDelOdr)
            {

                int iInitEntry = GetEntryForInit(-cCmm->Sign(iEntry));
                if (iInitEntry != 0)
                {
                    int iInitEId = GetEIdOnEntry(iInitEntry);
                    if (((iEntry > 0) && (lEntryInfo[iInitEId].dSpdPrc < lEntryInfo[iEId].dExSpdPrc))
                        || ((iEntry < 0) && (lEntryInfo[iInitEId].dSpdPrc > lEntryInfo[iEId].dExSpdPrc)))
                    { bDelOdr = true; 
                      DBG->LogPrint(0, "INFO: ExitOdr is not as good as possible init order: ExitEntry=" + std::to_string(iEntry) + ", InitEntry =" + std::to_string(iInitEntry) + 
                        ", ExitSpdPrc=" + std::to_string(lEntryInfo[iEId].dExSpdPrc) + ", InitSpdPrc=" + std::to_string(lEntryInfo[iInitEId].dExSpdPrc)); 
                    }
                }
            }

            // delete the order
            if (true == bDelOdr)
            {
                if (INVALID_STR != lExitSpdOdr[iOId].sSiteKey)
                    DeleteAnOrder(lExitSpdOdr[iOId].sSiteKey);
                else
                    DBG->LogPrintErr("TradingRangeCheck(): ExitOdr[" + std::to_string(iOId) + "]: Invalid Sitekey");

                // delay delete exit order                    
                lExitSpdOdr[iOId].eState = OdrStat::DelayDel;
                lExitSpdOdr[iOId].dDelayDelTime = cSpdAlgo->GetCurTime();
                DBG->LogPrint(0, "INFO: ExitOdr[" + std::to_string(iOId) + "] is deleted in delay mode"
                    + ", dDelayDelTime=" + std::to_string(lExitSpdOdr[iOId].dDelayDelTime)
                    + ", iWLeg=" + std::to_string(iWLeg)
                    + ", iEntry=" + std::to_string(lExitSpdOdr[iOId].iEntry)
                    + ", OderPrc=" + lExitSpdOdr[iOId].sPrice
                    + ", OdrQty=" + std::to_string(lExitSpdOdr[iOId].iOdrQ)
                    + ", BidP=" + std::to_string(cSpread.cLegs[iWLeg].dBidP)
                    + ", AskP=" + std::to_string(cSpread.cLegs[iWLeg].dAskP));
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OdrValidCheck():" + std::string(cE.what())); }
}

void OrderHandler::StartStopTradeTimeCheck()
{
    try
    {
        if (cSetting.bAutoStartEnabled == true)
        {
            if (cSetting.cAutoStartTime < time(0))
            {
                cSetting.bAutoStartEnabled = false;
                DBG->LogPrint(0, "INFO: Auto Resume Trading cAutoStartTime=" + cCmm->timeToString(cSetting.cAutoStartTime) + ", CurTime=" + cCmm->timeToString(time(0)));
                SetPauseFlag(false);

                if ((eOdrHdlStat == OdrHdlStat::StopAll) || (eOdrHdlStat == OdrHdlStat::Loaded)) return;

                // set BBO
                DBG->LogPrint(0, "INFO: Start to set INITBBO");
                double dSpdMa = cSpread.GetSpdMaP();
                for (int iEId = 0; iEId < lEntryInfo.size(); iEId++)
                {
                    if ((cSpread.dSpdP < dSpdMa) && (lEntryInfo[iEId].iEntry > 0) && (cSpread.dSpdP < lEntryInfo[iEId].dSpdPrc))
                        lEntryInfo[iEId].bInitBBO = true;
                    else if ((cSpread.dSpdP > dSpdMa) && (lEntryInfo[iEId].iEntry < 0) && (cSpread.dSpdP > lEntryInfo[iEId].dSpdPrc))
                        lEntryInfo[iEId].bInitBBO = true;
                    else
                        lEntryInfo[iEId].bInitBBO = false;

                    if (lEntryInfo[iEId].bInitBBO == true)
                        DBG->LogPrint(0, "INFO: InitBBO is set to true for entry=" + std::to_string(lEntryInfo[iEId].iEntry) + ", SpdP=" + std::to_string(cSpread.dSpdP) + 
                            ", MA=" + std::to_string(dSpdMa) + ", EntrySpdP=" + std::to_string(lEntryInfo[iEId].dSpdPrc));
                }
            }
        }

        if (cSetting.bAutoEndEnabled == true)
        {
            if (cSetting.cAutoEndTime < time(0))
            {
                DBG->LogPrint(0, "INFO: Auto Stop Init Trading cAutoEndTime=" + cCmm->timeToString(cSetting.cAutoEndTime)
                    + ", CurTime=" + cCmm->timeToString(time(0))
                    + ", eMaType=" + cSpdAlgo->maTypeToString(eMaType));
                cSetting.bAutoEndEnabled = false;

                if ((eOdrHdlStat == OdrHdlStat::StopAll) || (eOdrHdlStat == OdrHdlStat::Loaded)) return;
                StopInitOrder("Trade TimeOut, Stop Init");

                // set new ma para
                if (true == IsThereOpenPosition() && (eMaType == MaType::NormalMA))
                {
                    eMaType = MaType::AutoExitMA;
                    cSpread.iAutoExitStageId = 0;
                    cSpread.dAutoExitWinSize = cSetting.lMASch_StopInit[0].dWinSizeMlt * cSpread.dWinSize;
                    DBG->LogPrint(0, "INFO: Start to exit with new MA: AutoEndTime=" + cCmm->timeToString(cSetting.cAutoEndTime) +
                        ", iAutoExitStageId=" + std::to_string(cSpread.iAutoExitStageId) +
                        ", dAutoExitWinSize=" + std::to_string(cSpread.dAutoExitWinSize));

                    if (true == IsTherePositionToCancel())
                    {
                        DeleteAllOrdersInDelayMode();
                        bPositionCancelFlag = true;
                    }
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("StartStopTradeTimeCheck():" + std::string(cE.what())); }
}

void OrderHandler::TodaySettlementTimeCheck()
{
    try
    {        
        if (time(0) > cTodaySettleTime)
        {           
            cTodaySettleTime =cCmm->GetTodaySettlementTime(cSetting.cSettleTime);           
            if (true == cSetting.bSettleEnabled)
            {               
                cSpread.dTodayOutCyclePL = 0;
                cSpread.dTodayMaxProfit = 0;
                DBG->LogPrint(0, "INFO: the closed PL is cleared for today's settlement");
            }
        }       
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("TodaySettlementTimeCheck():" + std::string(cE.what())); }
}

bool OrderHandler::OdrRollOverCheck(int iEntrySign)
{
    try
    {
        if (false == IsEveryOrderHedged()) return false;
        if (eExitTp != ExitType::NormalExit) return false;
        if (false == IsThereOpenPosition()) return false;

        // get first exit entry        
        int iExitEntry = GetEntryForExit_RollOver(iEntrySign);
        if (0 == iExitEntry) return false;
        int iExitEId = GetEIdOnEntry(iExitEntry);

        // get first init entry
        int iInitEntry = GetEntryForInit(iEntrySign);
        if (iInitEntry == 0) return false;
        int iInitEId = GetEIdOnEntry(iInitEntry);


        // check the exit and init entry
        if (iEntrySign < 0)
        { if (lEntryInfo[iExitEId].dExSpdPrc < lEntryInfo[iInitEId].dSpdPrc) return false; }
        else if (iEntrySign > 0)
        { if (lEntryInfo[iExitEId].dExSpdPrc > lEntryInfo[iInitEId].dSpdPrc) return false; }
        else
            return false;

        // check if the init entry is empty
        if (lEntryInfo[iInitEId].IsEntryEmpty(iLegN) == false) return false;

        // check the sign
        if ((cCmm->Sign(iExitEntry) != cCmm->Sign(iInitEntry))
            || (abs(iExitEntry) <= abs(iInitEntry)))
        {
            DBG->LogPrintErr("OdrRollOverCheck(): Wong entry found. iExitEntry=" + std::to_string(iExitEntry)
                + ", iInitEntry=" + std::to_string(iInitEntry));
            return false;
        }

        // 
        ShowEntryInfo();
        DBG->LogPrint(0, "INFO: RollOver triggered. iExitEntry=" + std::to_string(iExitEntry) +
            ", dExitMlt=" + std::to_string(lEntryInfo[iExitEId].dExitMlt) +
            ", iExitHold=" + cCmm->arrayToString(lEntryInfo[iExitEId].iHold, iLegN) +
            ", iInitEntry=" + std::to_string(iInitEntry) +
            ", dEntryMlt=" + std::to_string(lEntryInfo[iInitEId].dEntryMlt) +
            ", iEntryHold=" + cCmm->arrayToString(lEntryInfo[iInitEId].iHold, iLegN));


        //  if there is no orders, roll 
        if ((lInitSpdOdr.size() != 0) || (lExitSpdOdr.size() != 0))
        {
            DBG->LogPrint(0, "INFO: RollOver: Delay delete orders in market.");
            DeleteAllOrdersInDelayMode();
            return true;
        }

        // roll over holding
        DBG->LogPrint(0, "INFO: Start to roll over from ExitEntry");
        bool bChangeFlag = false;
        int iRQty[iLegN];
        for (int i = 0; i < iLegN; i++)
        {
            int iExHold = lEntryInfo[iExitEId].iHold[i];
            int iInHold = lEntryInfo[iInitEId].iHold[i];
            int iInOdr = lEntryInfo[iInitEId].iOdrQ[i];

            if (abs(iExHold) <= abs(iInOdr - iInHold))
            {
                lEntryInfo[iExitEId].iHold[i] = 0;
                lEntryInfo[iInitEId].iHold[i] += iExHold;
                iRQty[i] = iExHold;
            }
            else
            {
                lEntryInfo[iExitEId].iHold[i] = iExHold - (iInOdr - iInHold);
                lEntryInfo[iInitEId].iHold[i] = iInOdr;
                iRQty[i] = iInOdr;
            }

            if (iExHold != lEntryInfo[iExitEId].iHold[i])
                bChangeFlag = true;
        }

        if (bChangeFlag == true)
        {
            DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);
            DBG->LogPrint(0, "INFO: Rollover Qty=" + cCmm->arrayToString(iRQty, iLegN));
            UpdatePLForRollOver(iRQty);
            ShowEntryInfo();
        }

        return bChangeFlag;
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("OdrRollOverCheck():" + std::string(cE.what())); }
    return false;
}

void OrderHandler::InitMACal()
{
    try
    {
        // check if InitMaCal is false 
        if (cSetting.bInitMACalEnabled == false)
        {
            if (bInitMACalFlag == true)
            {
                DBG->LogPrint(0, "InitMACal");
                bInitMACalFlag = false;
            }
            return;
        }

        double dLegMA = 0;
        time_t cCurTime = time(0);
        std::string sInitMAStartTime = cCmm->timeToDayString(cCurTime)+ " " + cCmm->timeToHHMMSS(cSetting.cInitMAStartTime);
        std::string sInitMAEndTime = cCmm->timeToDayString(cCurTime) + " " + cCmm->timeToHHMMSS(cSetting.cInitMAEndTime);
        time_t cInitMAStart = cCmm->stringToTimeT(sInitMAStartTime);
        time_t cInitMAEnd = cCmm->stringToTimeT(sInitMAEndTime);

        if (bInitMACalFlag == false)
        {
            // check the time rang
            if ((cCurTime > cInitMAStart) && (cCurTime < cInitMAEnd))
            {
                bInitMACalFlag = true;
                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                    cSpread.cLegs[iLegId].cInitMACalculator.Reset();
                DBG->LogPrint(0, "InitMACal: Start to calculate InitMA");
            }
        }
        else
        {
            if (cCurTime >= cInitMAEnd)
            {
                bInitMACalFlag = false;
                cSetting.bInitMACalEnabled = false;
                DBG->LogPrint(0, "INFO: time passed, the init MA calculation is disabled.");

                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                {
                    dLegMA = cSpread.cLegs[iLegId].cInitMACalculator.GetMA();
                    if (INVALID_DECIMAL == dLegMA) return;

                    cSpread.cLegs[iLegId].dMaP = dLegMA;
                    cSpread.cLegs[iLegId].dRealMaP = dLegMA;
                }

                DBG->LogPrint(0, "InitMACal: Set New Moving Average as dMaP=" + std::to_string(cSpread.GetSpdMaP()) +
                    ", cInitMAEnd=" + cCmm->timeToString(cInitMAEnd));

                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                    cSpread.cLegs[iLegId].cInitMACalculator.Reset();

            }
            else if (cCurTime < cInitMAStart)
            {
                bInitMACalFlag = false;
                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                    cSpread.cLegs[iLegId].cInitMACalculator.Reset();
                DBG->LogPrintErr("InitMACal(): Stop calculating InitMA. cInitMAStart=" +  cCmm->timeToString(cInitMAStart));
            }
            else
            {
                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                {
                    if (cSpread.cLegs[iLegId].IsExchangeOpen(0) == true)
                        cSpread.cLegs[iLegId].cInitMACalculator.AddOnePrc(cSpread.cLegs[iLegId].dTheoreticPrc);
                }

                for (int iLegId = 0; iLegId < iLegN; iLegId++)
                {
                    if (cSpread.cLegs[iLegId].IsExchangeOpen(0) == true)
                    {
                        dLegMA = cSpread.cLegs[iLegId].cInitMACalculator.GetMA();
                        if (INVALID_DECIMAL == dLegMA) return;

                        cSpread.cLegs[iLegId].dMaP = dLegMA;
                        cSpread.cLegs[iLegId].dRealMaP = dLegMA;
                    }
                }
            }
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("InitMACal()" + std::string(cE.what())); }
}

// Position Cancellation
void OrderHandler::CancelPositions()
{
    try
    {
        bool bFlag = true;
        int iSearchCounter = 0;
        int iPEntry = 0;
        int iNEntry = 0;

        DBG->LogPrint(0, "INFO: Start to cancel positions.");
        DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);
        while (bFlag)
        {
            iPEntry = GetFirstValidEntryForCancellation(1);
            iNEntry = GetFirstValidEntryForCancellation(-1);
            iSearchCounter++;

            if ((iPEntry == 0) || (iNEntry == 0))
            { bFlag = false; continue; }

            if (iSearchCounter > cSpread.iMaxEntry * 2 + 1)
            { DBG->LogPrintErr("CancelPositions(): Too many searchings."); bFlag = false; continue; }

            int iPEId = GetEIdOnEntry(iPEntry);
            int iNEId = GetEIdOnEntry(iNEntry);

            if (abs(lEntryInfo[iPEId].iHold[cSpread.iWLegId]) >= abs(lEntryInfo[iNEId].iHold[cSpread.iWLegId]))
            {
                // check the size
                for (int i = 0; i < iLegN; i++)
                {
                    if (abs(lEntryInfo[iPEId].iHold[i]) < abs(lEntryInfo[iNEId].iHold[i]))
                    {
                        DBG->LogPrintErr("CancelPositions(): P-Position check wrong for iPEntry=" + std::to_string(iPEntry) + ", iNEntry=" + std::to_string(iNEntry));
                        DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);
                        bFlag = false;
                    }
                }

                // cancel the size
                DBG->LogPrint(0, "INFO: Start: P>N: iPEId=" + std::to_string(iPEId) +
                    ", iNEId=" + std::to_string(iNEId) +
                    ", iPHold=" + cCmm->arrayToString(lEntryInfo[iPEId].iHold, iLegN) +
                    ", iNHold=" + cCmm->arrayToString(lEntryInfo[iNEId].iHold, iLegN));
                for (int i = 0; i < iLegN; i++)
                {
                    lEntryInfo[iPEId].iHold[i] = lEntryInfo[iPEId].iHold[i] + lEntryInfo[iNEId].iHold[i];
                    lEntryInfo[iNEId].iHold[i] = 0;
                }
                DBG->LogPrint(0, "INFO: End: P>N: iPEId=" + std::to_string(iPEId) +
                    ", iNEId=" + std::to_string(iNEId) +
                    ", iPHold=" + cCmm->arrayToString(lEntryInfo[iPEId].iHold, iLegN) +
                    ", iNHold=" + cCmm->arrayToString(lEntryInfo[iNEId].iHold, iLegN));
            }
            else
            {
                // check the size
                for (int i = 0; i < iLegN; i++)
                {
                    if (abs(lEntryInfo[iNEId].iHold[i]) < abs(lEntryInfo[iPEId].iHold[i]))
                    {
                        DBG->LogPrintErr("CancelPositions(): N-Position check wrong for iPEntry=" + std::to_string(iPEntry) + ", iNEntry=" + std::to_string(iNEntry));
                        DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);
                        bFlag = false;
                    }
                }

                // cancel the size
                DBG->LogPrint(0, "INFO: Start: N>P: iPEId=" + std::to_string(iPEId) +
                    ", iNEId=" + std::to_string(iNEId) +
                    ", iPHold=" + cCmm->arrayToString(lEntryInfo[iPEId].iHold, iLegN) +
                    ", iNHold=" + cCmm->arrayToString(lEntryInfo[iNEId].iHold, iLegN));
                for (int i = 0; i < iLegN; i++)
                {
                    lEntryInfo[iNEId].iHold[i] = lEntryInfo[iNEId].iHold[i] + lEntryInfo[iPEId].iHold[i];
                    lEntryInfo[iPEId].iHold[i] = 0;
                }
                DBG->LogPrint(0, "INFO: End: N>P: iPEId=" + std::to_string(iPEId) +
                    ", iNEId=" + std::to_string(iNEId) +
                    ", iPHold=" + cCmm->arrayToString(lEntryInfo[iPEId].iHold, iLegN) +
                    ", iNHold=" + cCmm->arrayToString(lEntryInfo[iNEId].iHold, iLegN));
            }
        }
        DBG->LogPrint(0, "INFO: positions cancellation is completed.");
        DBG->LogPrintEntryInfoList(lEntryInfo, iLegN);

        // check if the there is any position 
        if (false == IsThereOpenPosition())
        {
            HandlerPositionFlattenFill();
        }
    }
    catch (const std::exception& cE)
    { DBG->LogPrintErr("CancelPositions():" + std::string(cE.what())); }
}