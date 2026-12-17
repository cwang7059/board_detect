#include "protocol_node.h"
#include <string.h>

void make_response_str(uint16_t cmd, uint8_t code, char *repStr, int *msglen, const char *desc)
{
    // char *pRep = *repStr;
    repStr[0] = (cmd >> 8) & 0xFF;
    repStr[1] = cmd & 0xFF;

    repStr[2] = code;
    *msglen = 3 + snprintf(repStr + 3, 512, "%s", desc);
}

void make_response_str(uint16_t cmd, uint8_t code, const char *desc, std::string &resStr)
{
    resStr.clear();
    resStr.reserve(3 + strlen(desc));
    resStr.push_back((cmd >> 8) & 0xFF);
    resStr.push_back(cmd & 0xFF);
    resStr.push_back(code);
    resStr.append(desc);
}