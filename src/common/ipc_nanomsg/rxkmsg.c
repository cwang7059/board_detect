#include "rxkmsg.h"
#include <nanomsg/nn.h>
#include <nanomsg/pubsub.h>
#include <nanomsg/reqrep.h>

#include <pthread.h>
#include <memory.h>
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>



void* rxk_pub_url(const char* url){
	if(url ){
		int *pub_socket = malloc(sizeof(int));
		*pub_socket = nn_socket(AF_SP,NN_PUB);
		if(*pub_socket < 0){
			printf("error create pub socket\n");
			free(pub_socket);
			return NULL;
		}

		if(nn_bind(*pub_socket,url) < 0){
			printf("error create pub socket\n");
			nn_close(*pub_socket);
			free(pub_socket);
			return NULL;
		}

		return pub_socket;
	}

	return NULL;
}


int rxk_pub_msg(char*msg,int length,void* pubhdr){
	if(msg && pubhdr && length > 0){
		return nn_send(*(int *)pubhdr,msg,length,0);	
	}

	return -1;
}


int rxk_pub_close(void** pubhdr){
	if(pubhdr && *(int**)pubhdr){
		int socket = *(*(int**)pubhdr);
		int ret = nn_close(socket);
		free(*pubhdr);
		*pubhdr = NULL;
		return ret;
	}

	return 0;
}



/*********************sub******************************/


typedef int (*sub_data)(char* data,int length,void* user);
struct param_subscribe
{
	int 		sub_socket;
	int 		flag_remove;
	sub_data 	recv_sub;
	void*		usr_data;
	struct param_subscribe *next;
};


struct param_subscribe *list_suber = NULL;
pthread_t thr_sub_msg;
pthread_once_t once = PTHREAD_ONCE_INIT;
pthread_mutex_t mutex_suber = PTHREAD_MUTEX_INITIALIZER;
volatile int sub_running_flag = 0;

#define MAX_SUBER 32

void* rxk_sub_url(const char* url){
	if(url){
		int *sub_socket = malloc(sizeof(int));
		*sub_socket = nn_socket(AF_SP,NN_SUB);
		if(*sub_socket < 0){
			printf("error nn_socket sub\n");
			free(sub_socket);
			return NULL;
		}

		if (nn_setsockopt(*sub_socket, NN_SUB, NN_SUB_SUBSCRIBE, "", 0) < 0)
		{
			printf("error nn_setsockopt");
			nn_close(*sub_socket);
			free(sub_socket);
			return NULL;
		}

		if(nn_connect(*sub_socket,url) < 0){
			printf("error nn_socket sub\n");
			nn_close(*sub_socket);
			free(sub_socket);
			return NULL;
		}
		return sub_socket;
	}

	return NULL;
}


int rxk_sub_topic(const char* topic,int length,void* subhdr){
	if (subhdr)
	{
		if (nn_setsockopt(*(int *)subhdr, NN_SUB, NN_SUB_SUBSCRIBE, topic, length) < 0)
		{
			printf("error sub msg %s\n",topic);
			return -1;
		}

		return 0;
	}
	return -1;
}

int rxk_sub_cancel_topic(const char* topic,int length,void* subhdr){
	if (subhdr)
	{
		if (nn_setsockopt(*(int *)subhdr, NN_SUB, NN_SUB_UNSUBSCRIBE, topic, length) < 0)
		{
			printf("error unsub msg %s\n",topic);
			return -1;
		}
		return 0;
	}

	return -1;
}



void* thr_listen_sub(void* param __attribute__((unused))){

	struct nn_pollfd fdSet[MAX_SUBER] = {};

	while(sub_running_flag){


		char *dataMsg = NULL;
		int suberIndex = 0;
		struct param_subscribe last = {};
		struct param_subscribe *iter = list_suber,*bak = &last;
		struct param_subscribe* arr_set[128] = {};
		memset(fdSet,0,sizeof(struct nn_pollfd) * MAX_SUBER);

		//remove unuse socket
		pthread_mutex_lock(&mutex_suber);
		while(iter){
			if(iter->flag_remove){
				nn_close(iter->sub_socket);
				struct param_subscribe *tmp = iter;
				iter = iter->next;
				free(tmp);
				continue;
			}else{

				fdSet[suberIndex].fd = iter->sub_socket;
				fdSet[suberIndex].events = NN_POLLIN;
				//fdSet[suberIndex].user = iter;

				arr_set[suberIndex] = iter;
				//printf("cb addr %p\n",iter->recv_sub);
				suberIndex++;
				
				bak->next = iter;
				bak = bak->next;
			}
			iter = iter->next;
		}

		list_suber = last.next;
		pthread_mutex_unlock(&mutex_suber);

		if (suberIndex == 0 )
		{
			usleep(50*1000);
			continue;
		}

		
		printf("suberIndex %d\n",suberIndex);

		int ret = nn_poll(fdSet,suberIndex,2000);
		if(ret  == 0){
			continue;
		}
		else if (ret > 0)
		{

			while (suberIndex > 0)
			{
				if (fdSet[suberIndex - 1].revents & NN_POLLIN)
				{
					int length_recv = nn_recv(fdSet[suberIndex - 1].fd, &dataMsg, NN_MSG, 0);
					if (length_recv > 0)
					{
						
						struct param_subscribe *iter = arr_set[suberIndex - 1];
						iter->recv_sub(dataMsg, length_recv,iter->usr_data);
						
						nn_freemsg(dataMsg);
					}
				}
				suberIndex--;
			}
		}
		else
		{
			printf("Error nn_poll \n");
		}
	}

	return NULL;
}

void once_run(){
	pthread_create(&thr_sub_msg,NULL,thr_listen_sub,NULL);
}

int rxk_sub_listen(void* subhdr,int (*recv_sub)(char* data,int length,void* user),void* usr_data){
	if (subhdr && recv_sub){

		struct param_subscribe *suber = malloc(sizeof(struct param_subscribe));
		memset(suber,0,sizeof(struct param_subscribe));
		suber->sub_socket = *(int*)subhdr;
		suber->recv_sub = recv_sub;
		suber->usr_data = usr_data;

		pthread_mutex_lock(&mutex_suber);
		if(list_suber){
			struct param_subscribe *last = list_suber;
			while(last && last->next){
				last = last->next;
			}
			last->next = suber;
		}else{
			list_suber = suber;
		}
		pthread_mutex_unlock(&mutex_suber);
		

		sub_running_flag = 1;
		int ret = pthread_once(&once,once_run);
		if(ret < 0){
			sub_running_flag = 0;
			printf("error creat poll thread listen sub msg\n");
			return -1;
		}
		
		return 0;
	}
	return -1;
}

int rxk_sub_close(void** subhdr){
	if (subhdr && *subhdr){
		struct param_subscribe *iter = list_suber;

		pthread_mutex_lock(&mutex_suber);
		while(iter){
			if(iter->sub_socket == *(*(int**)subhdr)){
				iter->flag_remove = 1;
				break;
			}
			iter = iter->next;
		}
		pthread_mutex_unlock(&mutex_suber);
		
		free(*subhdr);
		*subhdr = NULL;
		return 0;
	}

	return -1;
}


/***********************************req/rep********************************************/

typedef int (*recv_msg_req)(char* reqData,int length,char**repMsg,int *msglen);

struct rep_info{
	int sockFD;
	int thr_run_flag;
	pthread_t thr_listen;
	//struct rep_info* next;
	recv_msg_req msg_req;
};


struct rep_info* req_info_list = NULL;
pthread_mutex_t mutex_rep = PTHREAD_MUTEX_INITIALIZER;

void *rxk_rep_url(const char *url)
{
	if (url)
	{
		int sockRep = nn_socket(AF_SP, NN_REP);
		if (sockRep < 0)
		{
			printf("error nn_socket rep server %d\n",sockRep);
			return NULL;
		}

		int ret = nn_bind(sockRep, url);
		if ( ret < 0)
		{
			printf("error nn_bind rep url %s\n",url);
			perror("error nn_bind rep url");
			return NULL;
		}

		struct rep_info* node = malloc(sizeof(struct rep_info));
		memset(node,0,sizeof(struct rep_info));
		node->sockFD = sockRep;
/*
		pthread_mutex_lock(&mutex_rep);
		if(req_info_list){
			struct rep_info *last = req_info_list;
			while(last && last->next){
				last = last->next;
			}
			last->next = node;
		}else{
			req_info_list = node;
		}
		pthread_mutex_unlock(&mutex_rep);
*/
		return node;
	}
	return NULL;
}

void *thr_rep_listen(void* param){
	struct rep_info *node = param;
	
	while(node->thr_run_flag){
		char *data = NULL;
		struct nn_pollfd fdSet[1] = {};
		fdSet->fd = node->sockFD;
		fdSet->events = NN_POLLIN;

		int ret = nn_poll(fdSet,1,2000);
		if(ret  == 0){
			continue;
		}
		else if (ret > 0)
		{
			
			if (fdSet[0].revents & NN_POLLIN)
			{
				int length_recv = nn_recv(fdSet[0].fd, &data, NN_MSG, 0);
				//printf("msg recv %d\n",length_recv);
				if (length_recv > 0)
				{
					char *resStr = NULL;
					int length = 0;
					node->msg_req(data,length_recv,&resStr,&length);
					// printf("thr_rep_listen reposne length :%d ",length);
					// for(int i = 0;i<length;i++){
					// 	printf(" %x",resStr[i]);
					// }
					// printf("\n");
					
					if(resStr){
						nn_send(fdSet[0].fd,resStr,length,0);
					}
					nn_freemsg(data);
				}
			}
		}
		else
		{
			printf("Error nn_poll \n");
		}
	}
	return NULL;
}

int rxk_rep_listen(void* hdl,int (*recv_req)(char* reqData,int length,char**repMsg,int *msglen)){
	if (hdl)
	{
		struct rep_info *node = hdl;
		if (!node->thr_run_flag)
		{
			node->msg_req = recv_req;
			node->thr_run_flag = 1;
			int ret = pthread_create(&node->thr_listen,NULL,thr_rep_listen,hdl);
			if(ret < 0){
				printf("req listen error\n");
				return -1;
			}
			return 0;
		}
	}
	return -1;
}


int rxk_rep_close(void** rephdl){
	if(rephdl){
		struct rep_info *node = *rephdl;
		node->thr_run_flag = 0;
		pthread_join(node->thr_listen,NULL);

		nn_close(node->sockFD);
		free(*rephdl);
		*rephdl = NULL;
		return 0;
	}
	return -1;
}




















void *rxk_req_url(const char *url)
{
	if (url)
	{
		int *sockReq = malloc(sizeof(int));
		*sockReq = nn_socket(AF_SP, NN_REQ);
		if (*sockReq < 0)
		{
			printf("error nn_socket req\n");
			return NULL;
		}

		if (nn_connect(*sockReq, url) < 0){
			printf("error nn_connect req\n");
			return NULL;
		}

		return sockReq;
	}
	return NULL;
}

int rxk_req_send(void* reqhdl,char* data,int length){
	
	return nn_send(*(int*)reqhdl,data,length,0);
}

int rxk_req_recv(void* reqhdl,char* data[],int maxlen,int timeout){

	int ret = nn_setsockopt(*(int*)reqhdl,NN_SOL_SOCKET,NN_RCVTIMEO,&timeout,sizeof(timeout));
	if(ret < 0){
		printf("error nn_setsockopt\n");
		return -1;
	}

	return	nn_recv(*(int*)reqhdl,data,maxlen,0);
}

int rxk_req_close(void** reqhdl){
	if(reqhdl && *(int**)reqhdl){
		nn_close(*(*(int**)reqhdl));
		free(*reqhdl);
		*reqhdl = NULL;
		return 0;
	}
	return -1;
}

