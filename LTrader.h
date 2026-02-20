#ifndef _LTRADER_H__
#define _LTRADER_H__  

#include "Debug.h"
#include "OrderHandler.h"
#include "BGServiceHandler.h" 

class LTrader 
{
    // private 
    private:
        DBGClass DBG[1];
        DBSQLHandler cDBSQLHandler[1];
        BGServiceHandler cBGServiceHandler[1];   
    
    public:
        OrderHandler cOrderHandler;
        inline LTrader(){};
        LTrader(const std::string& sSpdName, int iSpdNo, APIENV eEnv, APIHander * pAPIHander, InitCfg& cCfg);
        inline ~LTrader()
        {           
           TerminateLTrader();
        }       
        inline void TerminateLTrader()
        {
            cOrderHandler.OrderHandlerTermination();            
            cBGServiceHandler->Exit();
        }
};

#endif

