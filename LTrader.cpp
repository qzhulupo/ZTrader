#include "LTrader.h"


LTrader::LTrader(const string& sSpdName, int iSpdNo, APIENV eEnv, APIHander * pAPIHander, InitCfg& cCfg)
{ 
    try
    {
        cout<<"Start LTrader:"<<sSpdName<<endl;
        if (sSpdName == INVALID_STR)  
        {cout<<"LTrader(): Invalid spread name"<<endl; return; }  

        DBG->Init(sSpdName, cCfg);      
        cDBSQLHandler->Init(DBG, cCfg); 
        DBG->LogPrint(0, "DBG and cDBSQLHandler are both initiated");         
            
        // load the new spread to the order handler            
        if(false == cOrderHandler.LoadNewSpread(sSpdName, eEnv, iSpdNo, pAPIHander, DBG, cDBSQLHandler))
        {DBG->LogPrintErr("Fail to LoadNewSpread."); return;};
       
        cBGServiceHandler->Init(&cOrderHandler, DBG, cDBSQLHandler);
        cBGServiceHandler->StartThread();          // background service thread   
        

        cout<<"Spread: "<<sSpdName<<" is started with No="<<iSpdNo<<endl;
    }
    catch(const exception& e)
    { cerr << e.what() << '\n';  }    
   
}
