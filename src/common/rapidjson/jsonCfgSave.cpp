#include "jsonCfgSave.h"
#include <writer.h>
#include "memorybuffer.h"

#include <iostream>
#include <fstream>



bool loadConfig(rapidjson::Document& confJson, std::string confFilePath)
{
	std::ios_base::openmode openMode = std::ios_base::in | std::ios_base::out | std::ios_base::binary;
	std::ifstream cf(confFilePath, openMode);
	if (cf.is_open() == false) {

		/*openMode |= std::ios_base::trunc;
		cf.open(confFilePath, openMode);
		if (cf.is_open() == false) {
			return false;
		}

		cf.close();*/
		return false;
	}
	
	std::string confStr((std::istreambuf_iterator<char>(cf)), (std::istreambuf_iterator<char>()));
	cf.close();

	if (confStr.empty() == true) {
		return false;
	}
	
	if (confJson.Parse(confStr.c_str()).HasParseError() == true) {
		confJson.Clear();
		return false;
	}

	return true;
}

bool saveConfig(rapidjson::Document& confJson, std::string confFilePath)
{
	if (confJson.IsObject() == false) {
		return false;
	}

	std::ios_base::openmode openMode = std::ios_base::out | std::ios_base::binary | std::ios_base::trunc;
	std::ofstream cf(confFilePath, openMode);
	if (cf.is_open() == false) {
		return false;
	}

	rapidjson::StringBuffer     jsonBuf;
	rapidjson::Writer<rapidjson::StringBuffer>   jsWrite(jsonBuf);
	confJson.Accept(jsWrite);
	
	cf << jsonBuf.GetString();
	cf.close();

	return true;
}
