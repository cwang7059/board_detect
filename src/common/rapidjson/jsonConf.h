#ifndef _JSON_CONF_H_
#define _JSON_CONF_H_

#include <string>
#include <mutex>
#include "jsonCfgSave.h"
// 继承jsonConfBase，实现generateDefaultCfg，toJson，getJson 函数
template <typename T>
class jsonConfBase
{
protected:
	// 生成默认配置文件
	virtual void generateDefaultCfg(rapidjson::Document& jsonConf) = 0;

	// json串序列化为结构体
	virtual void toJson(T& cfg, rapidjson::Document& jsonConf) = 0;
	virtual void getJson(T& cfg, rapidjson::Document& jsonConf) = 0;




	std::string				filePath;
	rapidjson::Document		docConfig;
	std::mutex				syncMutex;

public:
	jsonConfBase(std::string file):filePath(file){

	}

	virtual ~jsonConfBase() {

	}

	int saveCfg(T& cfg) {
		std::lock_guard<std::mutex>	locked(syncMutex);

		toJson(cfg, docConfig);
		return saveConfig(docConfig, filePath);
	}

	int loadCfg(T &cfg)
	{
		std::lock_guard<std::mutex>	locked(syncMutex);

		if (loadConfig(docConfig, filePath) == false){
			// ERR_PRT("load config file failed, use default config\n");
			generateDefaultCfg(docConfig);
		}

		getJson(cfg, docConfig);
		return 0;
	}
};



template <typename T>
class jsonConfTool
{
protected:
	std::string				filePath;
	rapidjson::Document		docConfig;
	std::mutex				syncMutex;

public:
	typedef std::function<void(T&, rapidjson::Document&)>	SerializeJson, DeserializeJson;
	typedef std::function<void(rapidjson::Document&)>	DefaultCfg;


	jsonConfTool(std::string file) :filePath(file) {
		
	}

	int saveCfg(T& cfg, SerializeJson& toJson) {
		std::lock_guard<std::mutex>	locked(syncMutex);

		toJson(cfg, docConfig);
		return saveConfig(docConfig, filePath);
	}

	int loadCfg(T &cfg, DeserializeJson& getJson, DefaultCfg& generateDefaultCfg)
	{
		std::lock_guard<std::mutex>	locked(syncMutex);

		if (loadConfig(docConfig, filePath) == false) {
			printf("load config file failed, use default config\n");
			generateDefaultCfg(docConfig);
		}

		getJson(cfg, docConfig);
		return 0;
	}
};

#endif