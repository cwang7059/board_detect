#include "sysRunCfg.h"
#include "stringbuffer.h"
#include "writer.h"
#include "mlog4cplus.h"

// 全局运行参数
DevSysRunCfg      sysRunCfg;
void devCfgToJson(DevSysRunCfg &cfg, rapidjson::Document &jsonConf)
{
    rapidjson::Document doc;
	doc.SetObject();

    doc.AddMember("trackOffsetX", cfg.trackOffsetX, doc.GetAllocator());
	doc.AddMember("trackOffsetY", cfg.trackOffsetY, doc.GetAllocator());

    doc.AddMember("detectOffsetX", cfg.detectOffsetX, doc.GetAllocator());
	doc.AddMember("detectOffsetY", cfg.detectOffsetY, doc.GetAllocator());

    // 方位
    doc.AddMember("panLeft", cfg.panLeft, doc.GetAllocator());
	doc.AddMember("panRight", cfg.panRight, doc.GetAllocator());
    doc.AddMember("panSpd", cfg.panSpd, doc.GetAllocator());

    // 俯仰
    doc.AddMember("tiltDown", cfg.tiltDown, doc.GetAllocator());
    doc.AddMember("tiltUp", cfg.tiltUp, doc.GetAllocator());
    doc.AddMember("tiltSpd", cfg.tiltSpd, doc.GetAllocator());


    // 调测
    doc.AddMember("enableVGS", cfg.enableVGS, doc.GetAllocator());
    jsonConf.CopyFrom(doc,jsonConf.GetAllocator());
}


void devCfgFromJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf) {

    cfg.detectOffsetX = jsonConf["detectOffsetX"].GetInt();
    cfg.detectOffsetY = jsonConf["detectOffsetY"].GetInt();
    cfg.trackOffsetX = jsonConf["trackOffsetX"].GetInt();
    cfg.trackOffsetY = jsonConf["trackOffsetY"].GetInt();

    cfg.panLeft = jsonConf["panLeft"].GetInt();
    cfg.panRight = jsonConf["panRight"].GetInt();
    cfg.panSpd = jsonConf["panSpd"].GetInt();
    cfg.tiltUp = jsonConf["tiltUp"].GetInt();
    cfg.tiltDown = jsonConf["tiltDown"].GetInt();

    
    cfg.tiltSpd = jsonConf["tiltSpd"].GetDouble();

    cfg.enableVGS = jsonConf["enableVGS"].GetBool();
}


void genDefaultDevCfg(rapidjson::Document& jsonConf) 
{
	rapidjson::Document doc;
	doc.SetObject();

	doc.AddMember("trackOffsetX", 960, doc.GetAllocator());
	doc.AddMember("trackOffsetY", 256, doc.GetAllocator());

    doc.AddMember("detectOffsetX", 0, doc.GetAllocator());
	doc.AddMember("detectOffsetY", 0, doc.GetAllocator());

    // 方位
    doc.AddMember("panLeft", 85, doc.GetAllocator());
	doc.AddMember("panRight", -85, doc.GetAllocator());
    doc.AddMember("panSpd", 10, doc.GetAllocator());

    // 俯仰
    doc.AddMember("tiltDown", 60, doc.GetAllocator());
    doc.AddMember("tiltUp", -10, doc.GetAllocator());
    doc.AddMember("tiltSpd", (double)10.1, doc.GetAllocator());

    // 调测
    doc.AddMember("enableVGS", true, doc.GetAllocator());

	jsonConf.CopyFrom(doc, jsonConf.GetAllocator());
}


void onvifCfgFromJson(DevSysRunCfg &cfg, rapidjson::Document &jsonConf)
{
    strcpy(cfg.trackBoardIP, "192.168.1.172");

    if(!jsonConf.HasMember("DeviceInfo") || !jsonConf["DeviceInfo"].IsObject()){
        ERR_PRT("error no onvif jsoncfg no DeviceInfo param\n");
        return;
    }

    if (!jsonConf["DeviceInfo"].HasMember("deviceEthInfo") || !jsonConf["DeviceInfo"]["deviceEthInfo"].IsArray())
    {
        ERR_PRT("error no onvif jsoncfg no DeviceInfo[\"deviceEthInfo\"] param\n");
        return;
    }

    if(jsonConf["DeviceInfo"]["deviceEthInfo"].Size() > 0){
        for(size_t i(0);i<jsonConf["DeviceInfo"]["deviceEthInfo"].Size();i++){
            if(jsonConf["DeviceInfo"]["deviceEthInfo"][i].HasMember("deviceEthIp") && jsonConf["DeviceInfo"]["deviceEthInfo"][i]["deviceEthIp"].IsString()){
                strcpy(cfg.trackBoardIP, jsonConf["DeviceInfo"]["deviceEthInfo"][i]["deviceEthIp"].GetString());
                char *p = strrchr(cfg.trackBoardIP,'.');
                int ip = atoi(p+1) - 1;
                snprintf(p+1,4,"%d", ip);

                INFO_PRT("trackBoardIP:%s\n",cfg.trackBoardIP);       
            }
        }
    }else{
        ERR_PRT("error no onvif jsoncfg no DeviceInfo[\"deviceEthInfo\"] no member\n");
        return;
    }

    return;
}
