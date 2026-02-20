#include "LTrader.h"


LTrader::LTrader(const std::string& sSpdName, int iSpdNo, APIENV eEnv, APIHander * pAPIHander, InitCfg& cCfg)
{ 
    try
    {
        std::cout<<"Start LTrader:"<<sSpdName<<std::endl;
        if (sSpdName == INVALID_STR)  
        {std::cout<<"LTrader(): Invalid spread name"<<std::endl; return; }  

        DBG->Init(sSpdName, cCfg);      
        cDBSQLHandler->Init(DBG, cCfg); 
        DBG->LogPrint(0, "DBG and cDBSQLHandler are both initiated");         
            
        // load the new spread to the order handler            
        if(false == cOrderHandler.LoadNewSpread(sSpdName, eEnv, iSpdNo, pAPIHander, DBG, cDBSQLHandler))
        {DBG->LogPrintErr("Fail to LoadNewSpread."); return;};
       
        cBGServiceHandler->Init(&cOrderHandler, DBG, cDBSQLHandler);
        cBGServiceHandler->StartThread();          // background service thread   
        

        std::cout<<"Spread: "<<sSpdName<<" is started with No="<<iSpdNo<<std::endl;
    }
    catch(const std::exception& e)
    { std::cerr << e.what() << '\n';  }    
   
}
