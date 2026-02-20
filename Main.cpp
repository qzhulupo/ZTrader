#include "Debug.h"
#include "Structure.h"
#include "DBSQLHandler.h"
#include "ZTrader.h"

class test
{
    private:
    int itestss[MAX_SPREAD_LEG] = {0,0,0,0};

    public:
    test(){}

    void mytest(int Qty[])
    {
        for(int i=0; i<2; i++)
        {
            double d = ((double)Qty[i])/6;
            std::cout<<d<<std::endl;
        }            
    }

    
};


int main()
{
   

   /*  InitCfg cCfg;

    CMM cCmm[1];
    SpreadAlgo cSpdAlgo[1];
    DBGClass DBG[1];
  
    cSpdAlgo->ReadCfgFile(cCfg);
    DBG->InitZTraderDBG(cCfg);

    cout<<"start dbsql"<<endl;
    DBSQLHandler cDBsql[1];   
    
    cout<<"init"<<endl;
    cDBsql->Init(DBG, cCfg);


    Spread cSpd;
    vector<PairDef> lPair;
    cDBsql->RetrieveSpread("SIM_DAY_1GC-2URO", cSpd, lPair);
    
    vector<string> lHostName;
    cDBsql->RetrieveHostNameList(lHostName);

    DBG->LogPrint(0, "SETTING");

    Setting cSetting;
    cDBsql->RetrieveSetting(cSetting, "SIM_DAY_1GC-2URO");

    vector<Spread> lSpd;
    cDBsql->RetrieveAllLocalSpdPara(lSpd);
    for(Spread cSpd:lSpd)
        DBG->LogPrintSpreadSpec(cSpd);
    cout<<"lSpdSize="<<lSpd.size()<<endl;

    cout<<"-------------------------------"<<endl;
   
    cDBsql->RetrieveProduct();
        
    

  time_t tt = time(0);
    string stt = cCmm->timeToString(tt);
    cout<<tt<<" "<<stt<<endl;
    time_t t2 = cCmm->stringToTimeT(stt);
    time_t t3 = t2 + 86400;
    cout<<t2<<" "<<cCmm->timeToString(t2)<<endl;
    cout<<t3<<" "<<cCmm->timeToString(t3)<<endl;

    double dx= (double)10/2;

    cout<<cCmm->roundToDigitString(dx, 6)<<endl;

    time_t cAutoStartTime = cCmm->stringToTimeT("17:30:00");
    time_t cAutoEndTime = cCmm->stringToTimeT("06:00:00") + 86400;

    time_t curTime = round(cSpdAlgo->GetCurTime());
    cout<<"curTime = "<<curTime<<"string="<<cCmm->timeToString(curTime)<<endl;
    cout<<"timenow=" << time(0)<<endl;
    cout<<"short time="<<cCmm->timeToHHMMSS(time(0))<<endl;
    string sTime = cCmm->timeToDayString(time(0)) + " " + cCmm->timeToHHMMSS(time(0));
    cout<<sTime<<"  "<<cCmm->timeToString(cCmm->stringToTimeT(sTime));

    int itestss[MAX_SPREAD_LEG] = {2,3,4,5};
    test t;
    t.mytest(itestss);*/
    


    ZTrader cZTrader;
    cZTrader.Init();
    std::cout<<"ZTrader is started"<<std::endl;

    while(true)
    {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        cZTrader.OneSecondTimerToAll(); // heartbeat

    }
    
    //
    return 0;
    
}

