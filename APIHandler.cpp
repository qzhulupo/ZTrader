#include "APIHandler.h"

void APIHander::Init(DBGClass * cD, DBSQLHandler * cDB)
{
    // initilization
    sStratSerialCode = cCmm->getStratSerialCode();
    DBG = cD;
    cDBSQLHandler = cDB;          

    // get the product
    cDBSQLHandler->RetrieveLocalProduct(lProduct);
    if (lProduct.size() == 0)
    {
        DBG->LogPrintErr("No product can be found locally");
        return;
    }           

    // chekc the contract for product
    bContractFlag = ContractUniqueCheck(lProduct);
    if (!bContractFlag)
    {
        DBG->LogPrintErr("Contract check failed");
        return;
    }

    // generate harsh table    
    sort(lProduct.begin(), lProduct.end());
    hashProduct.clear();
    for (int i = 0; i < lProduct.size(); i++)
    {
        if (lProduct[i].sName!=INVALID_STR)
        {
            DBG->LogPrint(0, "Generate Hash table, Name=" + lProduct[i].sName + ", i=" + std::to_string(i));
            hashProduct[lProduct[i].sName]= i; // hash table is sorted on contract          
        }
        else
        {
            DBG->LogPrintErr("Invalid Name: Contract=" + lProduct[i].sContract);
        }
    }

    // initialize API 
    ZTCSetting cSetting;
    cDBSQLHandler->RetrieveZTCSetting(cSetting);
    std::string appSecretKey = cSetting.sAppKeyZTrader;
    DBG->LogPrint(0, "appSecretKey=" + appSecretKey + ", exchangeType=" +  cSpdAlgo->exchangeTpToString(cSetting.eExchangeType));
    //string appSecretKey = "7bc0b2c2-a752-4558-2e99-25b8a17e1277:031826c1-3d90-20fe-3166-a92c185c9f2b";  // Uat               

    //Set the environment the app needs to run in here
    //tt_net_sdk.ServiceEnvironment environment = tt_net_sdk.ServiceEnvironment.UatCert;
    //switch (cSetting.eExchangeType)
    //{
    //    case ExchangeType.SIM: environment = tt_net_sdk.ServiceEnvironment.ProdSim; break;
    //    case ExchangeType.LIVE: environment = tt_net_sdk.ServiceEnvironment.ProdLive; break;
    //    case ExchangeType.UAT: environment = tt_net_sdk.ServiceEnvironment.UatCert; break;
    //    default:
    //        DBG->LogPrintErr("Wrong ExchangeType");
    //        return;
    //}
    
    //tt_net_sdk.TTAPIOptions apiConfig = new tt_net_sdk.TTAPIOptions(
    //        environment,
        //       appSecretKey,
    //        5000);  //timeout

    tf->Init(DBG);
    tf->RegisterTTPriceUpdateHandler([this](const ProductPrice& cP){ this->OnPrcUpdate(cP); });
    tf->RegisterTTOnOdrAdded([this](const std::string& sSiteOrderKey, double dQty, double dPrice){ this->OnOrderAdded(sSiteOrderKey, dQty, dPrice); });
    tf->RegisterTTOnOdrFilled([this](double dPrice, int iFilledQty, const std::string& sOrderNo, const std::string& sSiteKey){ this->OnOrderFilled(dPrice, iFilledQty, sOrderNo, sSiteKey); });
    tf->RegisterTTOnOdrDeleted([this](const std::string& sSiteOrderKey, int delQty){ this->OnOrderDeleted(sSiteOrderKey, delQty); });
    tf->RegisterTTOnOdrActionRejected([this](const std::string& sSiteOrderKey, int rejectQty){ this->OnOrderActionRejected(sSiteOrderKey, rejectQty);});
    
    //tf->RegisterTTPriceUpdateHandler(OnPrcUpdate);
    tf->StartThread(); 
       //
    //Thread ttApiThread = new Thread(() => tf.Start(apiConfig));
    //ttApiThread.Name = "ttApiThread";
    // ttApiThread.Start();           
}

