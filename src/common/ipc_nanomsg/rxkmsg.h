#ifndef _NNMSG_H_
#define _NNMSG_H_

#ifdef __cplusplus
extern "C"{
#endif



// msg pub/sub 	ipc path
void* rxk_pub_url(const char* url);
int rxk_pub_msg(char*msg,int length,void* pubhdr);
int rxk_pub_close(void** pubhdr);


// 默认会订阅全部消息
void* rxk_sub_url(const char* url);

// 如果需要制定订阅的消息，需要先取消订阅先前的topic。
//如果修改订阅失败，查看下是否是取消topic未正确填写
int rxk_sub_topic(const char* topic,int length,void* subhdr);
int rxk_sub_cancel_topic(const char* topic,int length,void* subhdr);

int rxk_sub_listen(void* subhdr,int (*recv_sub)(char* data,int length,void* user),void* usr_data);
int rxk_sub_close(void** subhdr);



//******************************req/rep**********************************
void* rxk_rep_url(const char* url);
int rxk_rep_listen(void* hdl,int (*recv_req)(char* reqStr,int length,char**repStr,int *msglen));
int rxk_rep_close(void** rephdl);

void* rxk_req_url(const char* url);
// 无论对方是否接收到，始终都会写入成功。如果reponse未响应，内部会重复请求
int rxk_req_send(void* reqhdl,char* data,int length);
// timeout 2s(timeout = 2000) 
int rxk_req_recv(void* reqhdl,char* data[],int maxlen,int timeout);
int rxk_req_close(void** reqhdl);


#ifdef __cplusplus
}
#endif

#endif