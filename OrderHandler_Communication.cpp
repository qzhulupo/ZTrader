#include "OrderHandler.h"

// System: report the reg to Console
void OrderHandler::SndRegToConsoleAndMonitor()
{
    // setup the status update 
    try
    {
        //cout<<"SndRegToConsoleAndMonitor"<<endl;
        string sRegMsg = EncodeRegMsg();
        if (cSetting.bCommEnabled == true)
        {            
            cCmm->sendUDPPacket(udpZTMReport, cSetting.sZTMIpAddr, cSetting.iZTMPort, sRegMsg);
            //cout<<"SNDTO: SndMsgToConsole: " <<cSetting.sZTMIpAddr<<":"<<cSetting.iZTMPort<<","<<sRegMsg<<endl;   
            //DBG->LogPrint(0, "SNDTO:" + cSetting.sZTMIpAddr + "::" + to_string(cSetting.iZTMPort) + ", RegMsg=" + sRegMsg);         
        }

        if (1 == (iSysSecondCounter % 300))
        {
            if (cSetting.bCommEnabled == true)
                DBG->LogPrint(0, "SNDTO:" + cSetting.sZTMIpAddr + "::" + to_string(cSetting.iZTMPort) + ", RegMsg=" + sRegMsg);
            else
                DBG->LogPrint(0, "AliveMsg:" + sRegMsg);
        }
    }
    catch (exception& cE)
    { DBG->LogPrintErr("SndRegToConsoleAndMonitor(): sZTMIpAddr=" + cSetting.sZTMIpAddr + ", iZTMPort=" + to_string(cSetting.iZTMPort) + ", Err=" + string(cE.what())); }
}

// System: report the reg to Console if the position changed
void OrderHandler::SndMsgToMonitor(const string& sMsg)
{
    // setup the status update 
    try
    {
        cCmm->sendUDPPacket(udpZTMReport, cSetting.sZTMIpAddr, cSetting.iZTMPort, sMsg);          
        DBG->LogPrint(0, "SNDTO: SndMsgToMonitor: IP=" + cSetting.sZTMIpAddr + ", Port=" + to_string(cSetting.iZTMPort)  + ", " + sMsg);
    }
    catch (exception& cE)
    { DBG->LogPrintErr("SndRegToMonitor(): Ip=" + cSetting.sZTMIpAddr + ", Port=" + to_string(cSetting.iZTMPort) + "Err=" + string(cE.what())); }
}


// Encode: registration message
string OrderHandler::EncodeRegMsg()
{             
    int iHld[iLegN];
    double dLegMA[iLegN];
    double dBidP[iLegN];
    double dAskP[iLegN];

    for (int i = 0; i < iLegN; i++)
    {
        iHld[i] = iHoldNum[i]; 
        dBidP[i] = cSpread.cLegs[i].dBidP;
        dAskP[i] = cSpread.cLegs[i].dAskP;
        if (bMAValid == true)  
            dLegMA[i] = cSpread.cLegs[i].dMaP;
        else
            dLegMA[i] = 0;
    }

    string sHold = cCmm->arrayToString(iHld, iLegN);   
    string sLegMA = cCmm->arrayToString(dLegMA, iLegN);
    string sBidP = cCmm->arrayToString(dBidP, iLegN);
    string sAskP = cCmm->arrayToString(dAskP, iLegN);

    // MA
    double dMaP = 0;
    if (bMAValid == true)    
        dMaP = round(cSpread.GetSpdMaP()*1e6)/1e6;    
    else
        dMaP = 0;   

    // distance
    double dDistance = 0;
    if (bMAValid == true)
    {
        double dCurWinSize = GetCurrentWinSize();
        double dDevMult = (double)sqrt((double)dCurWinSize / (double)cSpread.dWinSize);
        if (dDevMult == 0) dDevMult = 1;
        dDistance = (cSpread.dSpdP - cSpread.GetSpdMaP()) / (dDevMult * cSpread.dDeviation);
    }

    string sExchange = "LIVE";
    if (eApiEnv == APIENV::Sim)
        sExchange = "TTSIM";

    string sSnd = "";
    int iTradeSize = cSpread.iMaxEntry;
    sSnd = "SoftwareName=LTrader,";
    sSnd += "MsgTp=" + cSpdAlgo->messageTpToString(MessageTp::Registration) + ",";
    sSnd += "SpdName=" + cSpread.sSpdName + ",";
    sSnd += "HostName=" + sHostName + ",";
    sSnd += "IpAddr=" + sHostIp + ",";
    sSnd += "Port=" + to_string(iOdrHdlPort) + ",";
    sSnd += "Exchange=" + sExchange + ",";    
    sSnd += "HoldNum=" + sHold + ",";       
    sSnd += "MaxE=" + to_string(cSpread.iMaxEntry) + ",";
    sSnd += "CurMaxE=" + to_string(GetValidEntryNum()) + ",";
    sSnd += "LegN=" + to_string(iLegN) + ",";
    sSnd += "WinSize=" + cCmm->doubleToString(cSpread.dWinSize) + ",";
    sSnd += "CurWinSize=" + cCmm->doubleToString(GetCurrentWinSize()) + ",";
    sSnd += "Dev=" + cCmm->doubleToString(cSpread.dDeviation) + ",";
    sSnd += "RiskLimit=" + cCmm->doubleToString(cSpread.dRiskLimit) + ",";    
    sSnd += "TradeSize=" + to_string(iTradeSize) + ",";
    sSnd += "PotentialSize=" + to_string(iPotentialSize) + ",";
    sSnd += "ResidualSize=" + cCmm->arrayToString(iResidualSize, iLegN) + ",";
    sSnd += "OpenPL=" + to_string(int(round(cSpread.dCycleOpenPL))) + ",";
    sSnd += "ClosedPL=" + to_string(int(round(cSpread.dTodayOutCyclePL + cSpread.dCycleClosedPL - cSpread.dCycleClosedCost))) + ",";
    sSnd += "CycPPL=" + to_string(int(round(cSpread.dCyclePotentialPL))) + ",";
    sSnd += "OdrHdlStat=" + cSpdAlgo->odrHdlStatToString(eOdrHdlStat) + ",";
    sSnd += "MaP=" + cCmm->doubleToString(dMaP) + ",";
    sSnd += "LegMA=" + sLegMA + ",";
    sSnd += "SpdP=" + cCmm->doubleToString(cSpread.dSpdP) + ",";
    sSnd += "SpdBidP=" + cCmm->doubleToString(cSpread.dBidP) + ",";
    sSnd += "SpdAskP=" + cCmm->doubleToString(cSpread.dAskP) + ",";
    sSnd += "BidP=" + sBidP + ",";
    sSnd += "AskP=" + sAskP + ",";
    sSnd += "PauseFlag=" + cCmm->boolToString(bPauseFlag) + ",";
    sSnd += "WarnEvent=" + cSpdAlgo->warnEventToString(eWarnEvent) + ",";
    sSnd += "OdrNum=" + to_string(lInitSpdOdr.size()) + "|" + to_string(lExitSpdOdr.size()) + ",";
    sSnd += "Distance=" + cCmm->doubleToString(dDistance) + ",";
    sSnd += "ServerUp=" + cCmm->boolToString(bServerUpFlag) + ",";
    sSnd += "EntryShift=" + cCmm->doubleToString(cSpread.dPEntryShift) + "|" + cCmm->doubleToString(cSpread.dNEntryShift) + ",";
    sSnd += "TraderId=" + cSpread.sTraderId + ",";

    if (cSetting.bAutoStartEnabled == true) sSnd += "StartTime=" + cCmm->timeToString(cSetting.cAutoStartTime) + ",";
    if (cSetting.bAutoEndEnabled == true) sSnd += "EndTime=" + cCmm->timeToString(cSetting.cAutoEndTime) + ",";

    sSnd += "RegTime=" + cCmm->timeToString(time(0));

    return sSnd;
}

// Snd: spread fill message
void OrderHandler::SndSpdFillMsg(SpdFillObj& cSpdFill)
{
    string sSnd = "SoftwareName=LTrader,";
    sSnd += "MsgTp=" + cSpdAlgo->messageTpToString(MessageTp::SpdFill) + ",";
    sSnd += "SpdName=" + cSpread.sSpdName + ",";
    sSnd += "HostName=" + sHostName + ",";
    sSnd += "IpAddr=" + sHostIp + ",";
    sSnd += "Port=" + to_string(iOdrHdlPort) + ",";

    // add spread inforamtion
    sSnd += "HoldNum=" + cCmm->arrayToString(iHoldNum, iLegN) + ",";
    sSnd += "ResidualSize=" +cCmm->arrayToString(iResidualSize, iLegN) + ",";

    sSnd += "SpdFillTime=" + cCmm->timeToString(cSpdFill.cTime) + ",";
    sSnd += "SpdFillQty=" +  to_string(round(cSpdFill.dQty*100)/100) + ",";
    sSnd += "SpdFillPrc=" + to_string(round(cSpdFill.dAvSpdPrice*1e10)/1e10) + ",";
    sSnd += "SpdFillExpectPrc=" + to_string(round(cSpdFill.dExpectSpdPrc*1e10)/1e10)+ ",";
    sSnd += "SpdFillEntry=" + to_string(cSpdFill.iEntry) + ",";
    sSnd += "CycleNo=" + to_string(cSpdFill.iCycleNo) + ",";
    sSnd += "SpdFillOdrNt=" + cSpdAlgo->odrTpToString(cSpdFill.eOdrTp);

    SndMsgToMonitor(sSnd);    
}

// Snd: close message
void OrderHandler::SndCloseMsg()
{
    string sSnd = "SoftwareName=LTrader,";
    sSnd += "MsgTp=" + cSpdAlgo->messageTpToString(MessageTp::Close) + ",";
    sSnd += "SpdName=" + cSpread.sSpdName + ",";
    sSnd += "HostName=" + sHostName + ",";
    sSnd += "IpAddr=" + sHostIp + ",";
    sSnd += "Port=" + to_string(iOdrHdlPort) + ",";
    sSnd += "Exchange=" + cSpread.cLegs[0].sExchange + ",";

    SndMsgToMonitor(sSnd);    
}

// decode message
bool OrderHandler::DecodeMsg(Msg& cMsg, string& sRcv)
{
    try
    {
        // message initialized
        cMsg.Init();
        vector<string> vPara = cCmm->splitString( sRcv, ",");
        string sHoldNum = "";
        string sLegMA = "";

        for (int j = 0; j < vPara.size(); j++)
        {            
            vector<string> sNameValue = cCmm->splitString(vPara[j], "=");
            if("SoftwareName"==sNameValue[0]) cMsg.sSoftwareName = sNameValue[1];
            else if("MsgTp"==sNameValue[0])cMsg.eMsgTp = cSpdAlgo->stringToMessageTp(sNameValue[1]);
            else if("SpdName"==sNameValue[0])cMsg.sSpdName = sNameValue[1];
            else if("HostName"==sNameValue[0])cMsg.sHostName = sNameValue[1];
            else if("TraderId"==sNameValue[0])cMsg.sTraderId = sNameValue[1];
            else if("IpAddr"==sNameValue[0])cMsg.sIpAddr = sNameValue[1];
            else if("Port"==sNameValue[0])cMsg.iPort = stoi(sNameValue[1]);
            else if("MaxE"==sNameValue[0])cMsg.iMaxE = stoi(sNameValue[1]);
            else if("LegN"==sNameValue[0])cMsg.iLegN = stoi(sNameValue[1]);          
            else if("WinSize"==sNameValue[0])cMsg.dWinSize = stod(sNameValue[1]);            
            else if("Dev"==sNameValue[0])cMsg.dDev = stod(sNameValue[1]);  
            else if("RiskLimit"==sNameValue[0])cMsg.dRiskLimit = stod(sNameValue[1]);                   
            else if("TradeSize"==sNameValue[0])cMsg.iTradeSize = stoi(sNameValue[1]);           
            else if("CycleOpenPL"==sNameValue[0])cMsg.dCycleOpenPL = stod(sNameValue[1]);             
            else if("ClosedPL"==sNameValue[0])cMsg.dClosedPL = stod(sNameValue[1]);                                    
            else if("TodayPL"==sNameValue[0])cMsg.dTodayPL = stod(sNameValue[1]);            
            else if("OdrHdlStat"==sNameValue[0])cMsg.eOdrHdlStat = cSpdAlgo->stringToOdrHdlStat(sNameValue[1]);           
            else if("MaP"==sNameValue[0])cMsg.dMaP = stod(sNameValue[1]);             
            else if("SpdP"==sNameValue[0])cMsg.dSpdP = stod(sNameValue[1]);              
            else if("ILLiquidFlag"==sNameValue[0])cMsg.bILLiquidFlag = cCmm->stringToBool(sNameValue[1]);         
            else if("PauseFlag"==sNameValue[0])cMsg.bPauseFlag = cCmm->stringToBool(sNameValue[1]);   
            else if("RegInterval"==sNameValue[0])cMsg.iRegInterval = stoi(sNameValue[1]);  
            else if("HoldNum"==sNameValue[0])sHoldNum = sNameValue[1];
            else if("TimerTp"==sNameValue[0])cMsg.eTimerTp = cSpdAlgo->stringToTimerTp(sNameValue[1]);  
            else if("TimerMsg"==sNameValue[0]) cMsg.sTimerMsg = sNameValue[1];           
            else if("LegMA"==sNameValue[0]) sLegMA = sNameValue[1];             
            else if("PEntryShift"==sNameValue[0]) cMsg.dPEntryShift = stod(sNameValue[1]);            
            else if("NEntryShift"==sNameValue[0]) cMsg.dNEntryShift = stod(sNameValue[1]); 
            else if("CLWinSize"==sNameValue[0]) cMsg.dCLWinSize = stod(sNameValue[1]); 
            else DBG->LogPrintErr("DecodeMsg Wrong element " + sNameValue[0]);        
        }

        if (sHoldNum.size()>0){
            vector<string> sEP = cCmm->splitString(sHoldNum, "|"); 
            for (int iLegId = 0; iLegId < sEP.size(); iLegId++)
                cMsg.iHoldNum[iLegId] = stoi(sEP[iLegId]);            
        }

        if (sLegMA.size()>0){
            vector<string> sLMA =cCmm->splitString(sLegMA, "|"); 
            for (int iLegId = 0; iLegId < sLMA.size(); iLegId++)
                cMsg.dLegMA[iLegId] = stod(sLMA[iLegId]);                    
        }
               
        return true;
    }
    catch (const exception& e)
    { DBG->LogPrintErr("DecodeRegMsg(): " + string(e.what())); }
    return false;
}
