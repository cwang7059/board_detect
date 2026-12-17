#include <unistd.h>

#include "netComm.h"
#include "netMsgServerAgent.h"
#include "nodeDevice.h"
#include "mlog4cplus.h"
#include "mlog.h"

int main(void){

    log4cplus::Initializer initializer;
    log4cplus_cfg_init();

    BiDirectionalQueueManager<std::string> mq;
    netMsgServer server(mq);
    server.devNodeInit();

    netMsgServerAgent msgAgent(mq);
    msgAgent.serverInit("0.0.0.0",HOST_MACHINE_SERVER_PORT);

    while(1){
        sleep(5);
    }

    return 0;
}