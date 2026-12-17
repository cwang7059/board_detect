#include "sysRunCfg.h"
#include "stringbuffer.h"
#include "writer.h"
#include "mlog4cplus.h"

DevSysRunCfg 	sysRunCfg;
void devCfgToJson(DevSysRunCfg &cfg, rapidjson::Document &jsonConf)
{
    rapidjson::Document doc;
	doc.SetObject();

    doc.AddMember("enableVGS", cfg.enableVGS, doc.GetAllocator());
	doc.AddMember("offsetX", cfg.offsetX, doc.GetAllocator());
	doc.AddMember("offsetY", cfg.offsetY, doc.GetAllocator());
    doc.AddMember("xTrackEccentric", cfg.xTrackEccentric, doc.GetAllocator());
	doc.AddMember("yTrackEccentric", cfg.yTrackEccentric, doc.GetAllocator());

    jsonConf.CopyFrom(doc,jsonConf.GetAllocator());
}


void devCfgFromJson(DevSysRunCfg& cfg, rapidjson::Document& jsonConf) {

    cfg.enableVGS = jsonConf.HasMember("enableVGS")?jsonConf["enableVGS"].GetBool():true;
	cfg.offsetX = jsonConf.HasMember("offsetX")?jsonConf["offsetX"].GetInt():960;
	cfg.offsetY = jsonConf.HasMember("offsetY")?jsonConf["offsetY"].GetInt():256;
    cfg.xTrackEccentric = jsonConf.HasMember("xTrackEccentric")?jsonConf["xTrackEccentric"].GetInt():960;
	cfg.yTrackEccentric = jsonConf.HasMember("yTrackEccentric")?jsonConf["yTrackEccentric"].GetInt():256;

}


void genDefaultDevCfg(rapidjson::Document& jsonConf) 
{
	rapidjson::Document doc;
	doc.SetObject();

	doc.AddMember("enableVGS", true, doc.GetAllocator());
	doc.AddMember("offsetX", 960, doc.GetAllocator());
	doc.AddMember("offsetY", 256, doc.GetAllocator());
	doc.AddMember("detectBoardIP", "192.168.1.173", doc.GetAllocator());
	doc.AddMember("xTrackEccentric", 960, doc.GetAllocator());
	doc.AddMember("yTrackEccentric", 256, doc.GetAllocator());

	jsonConf.CopyFrom(doc, jsonConf.GetAllocator());
}

void onvifCfgFromJson(DevSysRunCfg &cfg, rapidjson::Document &jsonConf)
{
       strcpy(cfg.detectBoardIP, "192.168.1.173");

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
        for(int i(0);i<jsonConf["DeviceInfo"]["deviceEthInfo"].Size();i++){
            if(jsonConf["DeviceInfo"]["deviceEthInfo"][i].HasMember("deviceEthIp") && jsonConf["DeviceInfo"]["deviceEthInfo"][i]["deviceEthIp"].IsString()){
                strcpy(cfg.detectBoardIP, jsonConf["DeviceInfo"]["deviceEthInfo"][i]["deviceEthIp"].GetString());
                char *p = strrchr(cfg.detectBoardIP,'.');
                int ip = atoi(p+1) + 1;
                snprintf(p+1,4,"%d", ip);

                INFO_PRT("trackBoardIP:%s\n",cfg.detectBoardIP);       
            }
        }
    }else{
        ERR_PRT("error no onvif jsoncfg no DeviceInfo[\"deviceEthInfo\"] no member\n");
        return;
    }

    return;
}
