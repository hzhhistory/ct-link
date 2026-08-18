/*
 * @Date: 2025-04-29 15:01:37
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-26 18:42:23
 * @FilePath: /ct-link/CT_Message/ctl_msg.h
 * @Describe: 
 */
#ifndef CTL_MSG_H__
#define CTL_MSG_H__
#include"ctl_packet.h"
#include"ctl_msg_types.h"
#include"om.h"

#ifdef __cplusplus
extern "C" {
#endif

uint16_t der_send( uint8_t* buffer,
                    pack_head *head,
                    uint8_t speed);


/* Preferred API with explicit role. */
CT_MESSAGE_TYPE_T *ct_message_init_ex(CT_PUB_HEAD_T *head, CT_MESSAGE_ROLE_T role);

/* Backward-compatible legacy API: Type != NULL means subscriber. */
CT_MESSAGE_TYPE_T *ct_message_init(CT_PUB_HEAD_T *head, void *Type);
CT_MESSAGE_STATUS_T ct_message_pub(CT_MESSAGE_TYPE_T *ct_message, void* buff,uint16_t len);
CT_MESSAGE_STATUS_T ct_getmessage(CT_MESSAGE_TYPE_T* ct_message,void* buff);
CT_MESSAGE_STATUS_T ct_message_deinit(CT_MESSAGE_TYPE_T* ct_message);


#ifdef __cplusplus
}
#endif

#endif