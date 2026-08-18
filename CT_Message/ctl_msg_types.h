/*
 * @Date: 2025-05-26 16:56:48
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-26 18:16:26
 * @FilePath: /ct-link/CT_Message/ctl_msg_types.h
 * @Describe: 
 */
#ifndef CTL_MSG_TYPES_H__
#define CTL_MSG_TYPES_H__

#include<string.h>
#include"om_core.h"

#define SUBSCRIBE 0x01
#define PUBLISH 0x02

typedef om_topic_t CT_topic_t ;
typedef om_suber_t CT_suber_t ;

typedef enum
{   
    CT_MESSAGE_OK = 0,
    CT_MESSAGE_ERROR = -1,
    CT_MESSAGE_ERROR_NULL=-2,
    CT_MESSAGE_ERROR_SUB=-3,
    CT_MESSAGE_ERROR_PUB=-4,
    CT_MESSAGE_ERROR_FULL=-5,
    CT_MESSAGE_ERROR_EMPTY=-6,
    CT_MESSAGE_ERROR_NOT_INIT=-7

}CT_MESSAGE_STATUS_T;

typedef enum
{
    CT_MESSAGE_ROLE_PUBLISH = 0,
    CT_MESSAGE_ROLE_SUBSCRIBE = 1
} CT_MESSAGE_ROLE_T;

typedef struct
{
    char * topic_name;
    uint8_t topic_len;

}CT_PUB_HEAD_T;

typedef struct
{
    CT_topic_t *ct_topic;
    CT_suber_t * ct_suber;

}CT_MESSAGE_TYPE_T;


#endif