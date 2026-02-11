#include "SpreadAlgo.h"


 //{ AutoStart, AutoStop, Config, ConfigAck,  CycleInfo, Close, DelAll,Exit, EventReport, Fill, LoadSpd, LoadPosition, LoadAutoSavePosition, ManualSlowCL,     
//        ManualBBOExit, Pause, Registration, Resume, SavePosition, SetEntryShift, SetMA, SetMAAsIs, SetDftTradingTime, SetDftTradingTimeAck,
 //       SetTraderId, SpdFill, StartTrade, StopInit,  TimeOut, Focus, PCEvent, EntryNumUpdateEvent, Invalid };

map<MessageTp, string> MapMessageTpToString = {  // unordered_map use hash table
    { MessageTp::AutoStart, "AutoStart" },
    { MessageTp::AutoStop, "AutoStop" },
    { MessageTp::Config, "Config" },
    { MessageTp::ConfigAck, "ConfigAck" },
    { MessageTp::CycleInfo, "CycleInfo" },
    { MessageTp::Close, "Close" },
    { MessageTp::DelAll, "DelAll" },
    { MessageTp::Exit, "Exit" },
    { MessageTp::EventReport, "EventReport" },
    { MessageTp::Fill, "Fill" },
    { MessageTp::LoadSpd, "LoadSpd" },
    { MessageTp::LoadPosition, "LoadPosition" },
    { MessageTp::LoadAutoSavePosition, "LoadAutoSavePosition" },
    { MessageTp::ManualSlowCL, "ManualSlowCL" },
    { MessageTp::ManualBBOExit, "ManualBBOExit" },
    { MessageTp::Pause, "Pause" },
    { MessageTp::Registration, "Registration" },
    { MessageTp::Resume, "Resume" },
    { MessageTp::SavePosition, "SavePosition" },
    { MessageTp::SetEntryShift, "SetEntryShift" },
    { MessageTp::SetMA, "SetMA" },
    { MessageTp::SetMAAsIs, "SetMAAsIs" },
    { MessageTp::SetDftTradingTime, "SetDftTradingTime" },
    { MessageTp::SetDftTradingTimeAck, "SetDftTradingTimeAck" },
    { MessageTp::SetTraderId, "SetTraderId" },
    { MessageTp::SpdFill, "SpdFill" },
    { MessageTp::StartTrade, "StartTrade" },
    { MessageTp::StopInit, "StopInit" },
    { MessageTp::TimeOut, "TimeOut" },
    { MessageTp::Focus, "Focus" },
    { MessageTp::PCEvent, "PCEvent" },
    { MessageTp::EntryNumUpdateEvent, "EntryNumUpdateEvent" },
    { MessageTp::Invalid, "Invalid" }
};

map<string, MessageTp> MapStringToMessageTp = {
    { "AutoStart", MessageTp::AutoStart },
    { "AutoStop", MessageTp::AutoStop },
    { "Config", MessageTp::Config },
    { "ConfigAck", MessageTp::ConfigAck },
    { "CycleInfo", MessageTp::CycleInfo },
    { "Close", MessageTp::Close },
    { "DelAll", MessageTp::DelAll },
    { "Exit", MessageTp::Exit },
    { "EventReport", MessageTp::EventReport },
    { "Fill", MessageTp::Fill },
    { "LoadSpd", MessageTp::LoadSpd },
    { "LoadPosition", MessageTp::LoadPosition },
    { "LoadAutoSavePosition", MessageTp::LoadAutoSavePosition },
    { "ManualSlowCL", MessageTp::ManualSlowCL },
    { "ManualBBOExit", MessageTp::ManualBBOExit },
    { "Pause", MessageTp::Pause },
    { "Registration", MessageTp::Registration },
    { "Resume", MessageTp::Resume },
    { "SavePosition", MessageTp::SavePosition },
    { "SetEntryShift", MessageTp::SetEntryShift },
    { "SetMA", MessageTp::SetMA },
    { "SetMAAsIs", MessageTp::SetMAAsIs },
    { "SetDftTradingTime", MessageTp::SetDftTradingTime },
    { "SetDftTradingTimeAck", MessageTp::SetDftTradingTimeAck },
    { "SetTraderId", MessageTp::SetTraderId },
    { "SpdFill", MessageTp::SpdFill },
    { "StartTrade", MessageTp::StartTrade },
    { "StopInit", MessageTp::StopInit },
    { "TimeOut", MessageTp::TimeOut },
    { "Focus", MessageTp::Focus },
    { "PCEvent", MessageTp::PCEvent },
    { "EntryNumUpdateEvent", MessageTp::EntryNumUpdateEvent },   
    { "Invalid", MessageTp::Invalid }
};


map<string, OdrHdlStat> MapOdrHdlStat = {
    {"Init", OdrHdlStat::Init}, {"Loaded", OdrHdlStat::Loaded}, {"WorkInit", OdrHdlStat::WorkInit}, {"StopInit", OdrHdlStat::StopInit}, {"StopAll", OdrHdlStat::StopAll}  
    };

map<string, string> MapMonth3T1 = {
    {"Jan", "F"},   {"Feb", "G"},   {"Mar", "H"}, {"Apr", "J"},
    {"May", "K"},   {"Jun", "M"},   {"Jul", "N"}, {"Aug", "Q"},
    {"Sep", "U"},   {"Oct", "V"},   {"Nov", "X"}, {"Dec", "Z"} 
    };


bool SpreadAlgo::ReadCfgFile(InitCfg& cCfg)   
{
    
    try
    {
        string sFilename = "/home/qzhu/ZTrader/cfg.txt";
        ifstream file(sFilename); // Open the file
        if (!file.is_open()) { cerr << "Error opening file: " << sFilename <<endl; return false; }

        string line;
        while (getline(file, line)) 
        {        
            if (line.empty() || line[0] == '#') continue; // Skip comments and empty lines
            stringstream ss(line);
            string key, value;                
            if (getline(ss, key, '=') && getline(ss, value)) // Split the line at '='
            {   
                key.erase(key.find_last_not_of(" \n\r\t") + 1);// Trim whitespace from key and value
                value.erase(0, value.find_first_not_of(" \n\r\t"));
                cout << key << ": " << value << endl;

                if(key == "trustedconnection") cCfg.bTrustConnection = cCmm->stringToBool(value);
                else if(key == "server") cCfg.sServer = value;
                else if(key == "port") cCfg.iPort = stoi(value);
                else if(key == "userid") cCfg.sUserId = value;
                else if(key == "password") cCfg.sPassword = value;
                else if(key == "logpath") cCfg.sLogPath = value;
                else if(key == "hostip") cCfg.sHostIP = value;   
                        
            }           
        } 
        return true;
    }
    catch(...)
    { cout<<"Error:ReadCfgFile"<<endl; }
    return false;
};

void SpreadAlgo::SetTradingTimerAsDefault(Setting& cSetInfo, const string& sSpdName)
{
    vector<string> lTmp;

    // Convert it to local time
    time_t now = time(0);   
    tm* local_time = localtime(&now);   // automatically includes daylight change   
    int weekday = local_time->tm_wday; // Get the current day of the week

    switch (weekday)
    {
        case 0: // sunday
            lTmp = cCmm->splitString(cSetInfo.sAutoStartSundayDft, "|");
            cSetInfo.cAutoStartTime = cCmm->stringToTimeT(lTmp[0]) + stoi(lTmp[1]) * 86400;         
            lTmp  = cCmm->splitString(cSetInfo.sAutoStopSundayDft, "|");
            cSetInfo.cAutoEndTime = cCmm->stringToTimeT(lTmp[0]) + stoi(lTmp[1]) * 86400;          
            break;

        case 5:   // only need to set the DAY strategy
            if ( true == cCmm->containsSubstring(sSpdName, "DAY"))
            {
                lTmp = cCmm->splitString(cSetInfo.sAutoStartWeekdayDft, "|");
                cSetInfo.cAutoStartTime = cCmm->stringToTimeT(lTmp[0]) + stoi(lTmp[1]) * 86400;  
                lTmp = cCmm->splitString(cSetInfo.sAutoStopWeekdayDft, "|");
                cSetInfo.cAutoEndTime = cCmm->stringToTimeT(lTmp[0]) + (stoi(lTmp[1])+2) * 86400;  
            }
            else
            {
                lTmp = cCmm->splitString(cSetInfo.sAutoStartWeekdayDft, "|"); 
                cSetInfo.cAutoStartTime =  cCmm->stringToTimeT(lTmp[0]) + (stoi(lTmp[1])+2) * 86400;                
                lTmp = cCmm->splitString(cSetInfo.sAutoStopWeekdayDft, "|");  
                cSetInfo.cAutoEndTime = cCmm->stringToTimeT(lTmp[0]) + (stoi(lTmp[1])+2) * 86400;                 
            }
            break;

        case 6:
            return;

        default:
            lTmp = cCmm->splitString(cSetInfo.sAutoStartWeekdayDft, "|"); 
            cSetInfo.cAutoStartTime =  cCmm->stringToTimeT(lTmp[0]) + stoi(lTmp[1]) * 86400;  
            lTmp = cCmm->splitString(cSetInfo.sAutoStopWeekdayDft, "|");  
            cSetInfo.cAutoEndTime = cCmm->stringToTimeT(lTmp[0]) + stoi(lTmp[1]) * 86400;  
            break;
    }
}

void SpreadAlgo::SetInitMACalTimerAsDefault(Setting &cSetInfo)
{

    vector<string> sTmp;
     // Convert it to local time
    time_t now = time(0);   
    tm* local_time = localtime(&now);   // automatically includes daylight change   
    int weekday = local_time->tm_wday; // Get the current day of the week
    if (weekday = 0) // sunday
    {
        sTmp =  cCmm->splitString(cSetInfo.sInitMACalSundayDft, "|");
        cSetInfo.bInitMACalEnabled = cCmm->stringToBool(sTmp[0]);
        cSetInfo.cInitMAStartTime = cCmm->stringToTimeT(sTmp[1]);
        cSetInfo.cInitMAEndTime = cCmm->stringToTimeT(sTmp[2]);
    }
    else
    {
        sTmp = cCmm->splitString(cSetInfo.sInitMACalWeedayDft, "|"); 
        cSetInfo.bInitMACalEnabled = cCmm->stringToBool(sTmp[0]);
        cSetInfo.cInitMAStartTime = cCmm->stringToTimeT(sTmp[1]);
        cSetInfo.cInitMAEndTime = cCmm->stringToTimeT(sTmp[2]);
    }
 }




        







