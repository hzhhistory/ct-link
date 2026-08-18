/*
 * @Date: 2025-04-29 15:01:28
 * @LastEditors: zhenghaoHeng
 * @LastEditTime: 2025-05-26 18:41:54
 * @FilePath: /ct-link/CT_Message/ctl_msg.c
 * @Describe: 
 */
#include"ctl_msg.h"
#include "om_msg.h"
#include <stdlib.h>
#include <string.h>
#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) && !defined(__STDC_NO_ATOMICS__)
#include <stdatomic.h>
#define CT_MSG_HAS_ATOMIC 1
#else
#define CT_MSG_HAS_ATOMIC 0
#endif
#if !CT_MSG_HAS_ATOMIC && defined(_WIN32)
#include <windows.h>
#define CT_MSG_HAS_WIN_SPINLOCK 1
#else
#define CT_MSG_HAS_WIN_SPINLOCK 0
#endif
#if !CT_MSG_HAS_ATOMIC && !CT_MSG_HAS_WIN_SPINLOCK && (defined(__GNUC__) || defined(__clang__))
#define CT_MSG_HAS_GNU_SPINLOCK 1
#else
#define CT_MSG_HAS_GNU_SPINLOCK 0
#endif
#if !CT_MSG_HAS_ATOMIC && !CT_MSG_HAS_WIN_SPINLOCK && !CT_MSG_HAS_GNU_SPINLOCK
#error "No synchronization backend available for CT_Message topic refs."
#endif

typedef struct CT_TOPIC_REF_NODE_S
{
    CT_topic_t *topic;
    uint32_t refs;
    struct CT_TOPIC_REF_NODE_S *next;
} CT_TOPIC_REF_NODE_T;

static CT_TOPIC_REF_NODE_T *g_topic_ref_head = NULL;
#if CT_MSG_HAS_ATOMIC
static atomic_flag g_topic_ref_guard = ATOMIC_FLAG_INIT;
#elif CT_MSG_HAS_WIN_SPINLOCK
static volatile LONG g_topic_ref_guard = 0;
#elif CT_MSG_HAS_GNU_SPINLOCK
static volatile int g_topic_ref_guard = 0;
#endif

static void ct_topic_ref_lock(void)
{
#if CT_MSG_HAS_ATOMIC
    while (atomic_flag_test_and_set_explicit(&g_topic_ref_guard, memory_order_acquire)) {
    }
#elif CT_MSG_HAS_WIN_SPINLOCK
    while (InterlockedExchange(&g_topic_ref_guard, 1) == 1) {
        Sleep(0);
    }
#elif CT_MSG_HAS_GNU_SPINLOCK
    while (__sync_lock_test_and_set(&g_topic_ref_guard, 1)) {
    }
#endif
}

static void ct_topic_ref_unlock(void)
{
#if CT_MSG_HAS_ATOMIC
    atomic_flag_clear_explicit(&g_topic_ref_guard, memory_order_release);
#elif CT_MSG_HAS_WIN_SPINLOCK
    InterlockedExchange(&g_topic_ref_guard, 0);
#elif CT_MSG_HAS_GNU_SPINLOCK
    __sync_lock_release(&g_topic_ref_guard);
#endif
}

static int ct_topic_ref_acquire(CT_topic_t *topic)
{
    CT_TOPIC_REF_NODE_T *node;
    if (topic == NULL) {
        return 0;
    }

    ct_topic_ref_lock();
    for (node = g_topic_ref_head; node != NULL; node = node->next) {
        if (node->topic == topic) {
            node->refs++;
            ct_topic_ref_unlock();
            return 1;
        }
    }

    node = (CT_TOPIC_REF_NODE_T *)malloc(sizeof(*node));
    if (node == NULL) {
        ct_topic_ref_unlock();
        return 0;
    }
    node->topic = topic;
    node->refs = 1;
    node->next = g_topic_ref_head;
    g_topic_ref_head = node;
    ct_topic_ref_unlock();
    return 1;
}

static int ct_topic_ref_release(CT_topic_t *topic, uint8_t *should_destroy)
{
    CT_TOPIC_REF_NODE_T *node;
    CT_TOPIC_REF_NODE_T *prev = NULL;
    if (should_destroy != NULL) {
        *should_destroy = 0;
    }
    if (topic == NULL) {
        return 0;
    }

    ct_topic_ref_lock();
    for (node = g_topic_ref_head; node != NULL; prev = node, node = node->next) {
        if (node->topic == topic) {
            if (node->refs == 0) {
                ct_topic_ref_unlock();
                return 0;
            }
            node->refs--;
            if (node->refs == 0) {
                if (prev == NULL) {
                    g_topic_ref_head = node->next;
                } else {
                    prev->next = node->next;
                }
                if (should_destroy != NULL) {
                    *should_destroy = 1;
                }
                ct_topic_ref_unlock();
                free(node);
                return 1;
            }
            ct_topic_ref_unlock();
            return 1;
        }
    }
    ct_topic_ref_unlock();
    return 0;
}


uint16_t der_send( uint8_t* buffer,pack_head *head,uint8_t speed)
{
    return packet_data(  buffer,
                        12,
                        head,
                        &speed,
                        sizeof(speed));
    
}

/*
* @brief: 话题的初始化 
* @param: head 话题的结构体
* @param: Type 话题的类型（话题的发布者就不填后面的参数，话题的订阅者初始化时候使用任何flag都可以作为参数）
* @return: CT_MESSAGE_STATUS_T
*/
CT_MESSAGE_TYPE_T *ct_message_init_ex(CT_PUB_HEAD_T *head, CT_MESSAGE_ROLE_T role) {
    CT_MESSAGE_TYPE_T *ct_message = (CT_MESSAGE_TYPE_T*)malloc(sizeof(CT_MESSAGE_TYPE_T));
    if (ct_message == NULL) {
        printf("error: malloc failed\n");
        return NULL;
    }
    memset(ct_message, 0, sizeof(*ct_message));

    if (head == NULL || head->topic_name == NULL || head->topic_len == 0) {
        printf("error: invalid topic head\n");
        goto end;
    }
    if (role != CT_MESSAGE_ROLE_PUBLISH && role != CT_MESSAGE_ROLE_SUBSCRIBE) {
        printf("error: invalid message role\n");
        goto end;
    }

    if (om_init() != OM_OK) {
        printf("error: om_init failed\n");
        goto end;
    }

    CT_topic_t* pub_topic = om_find_topic(head->topic_name, 0);
    if (pub_topic == NULL) {
        pub_topic = om_create_topic(head->topic_name, head->topic_len);
    }
    if (pub_topic == NULL) {
        printf("error: om_create_topic failed\n");
        goto end;
    }

    if (!ct_topic_ref_acquire(pub_topic)) {
        printf("error: topic ref acquire failed\n");
        goto end;
    }

    ct_message->ct_topic = pub_topic; // 直接将指针赋值
    if (role == CT_MESSAGE_ROLE_SUBSCRIBE) {
        CT_suber_t* suber = om_subscribe(pub_topic);
        if (suber == NULL) {
            printf("error: om_subscribe failed\n");
            goto end;
        }
        ct_message->ct_suber = suber; // 直接将指针赋值
    } else {
        ct_message->ct_suber = NULL; // 如果Type为NULL，设置为NULL
    }

    return ct_message;

end:
    if (ct_message != NULL) {
        if (ct_message->ct_topic != NULL) {
            uint8_t should_destroy = 0;
            if (ct_topic_ref_release(ct_message->ct_topic, &should_destroy) && should_destroy) {
                om_msg_del_topic(ct_message->ct_topic);
            }
            ct_message->ct_topic = NULL;
        }
        free(ct_message);
    }

    printf("init failed\n");
    return NULL;
}

CT_MESSAGE_TYPE_T *ct_message_init(CT_PUB_HEAD_T *head, void *Type)
{
    CT_MESSAGE_ROLE_T role = (Type != NULL) ? CT_MESSAGE_ROLE_SUBSCRIBE : CT_MESSAGE_ROLE_PUBLISH;
    return ct_message_init_ex(head, role);
}



/*
* @brief: 发布话题
* @param: topic 发布到本地的话题里面
* @param: buff 发布的数据
* @param: len 发布的数据长度
*/

CT_MESSAGE_STATUS_T ct_message_pub(CT_MESSAGE_TYPE_T *ct_message, void* buff, uint16_t len) {
    if (ct_message == NULL) {
        printf("error: ct_message is NULL\n");
        return CT_MESSAGE_ERROR_PUB;
    }
    if (ct_message->ct_topic == NULL) {
        printf("error: ct_topic is NULL\n");
        return CT_MESSAGE_ERROR_PUB;
    }
    if (len > 0 && buff == NULL) {
        printf("error: invalid publish buffer\n");
        return CT_MESSAGE_ERROR_NULL;
    }

    om_status_t status = om_publish(ct_message->ct_topic, buff, len, false, false);
    if (status != OM_OK) {
        printf("error: om_publish failed with status %d\n", status);
        return CT_MESSAGE_ERROR_PUB;
    }

    return CT_MESSAGE_OK;
}


/*
*   @brief: 将订阅者的消息内容获取
*   @param: CT_MESSAGE_TYPE_T 的结构体
*   @param: buff 订阅者的消息内容
*/

CT_MESSAGE_STATUS_T ct_getmessage(CT_MESSAGE_TYPE_T* ct_message,void* buff)
{
    if (ct_message == NULL) {
        printf("error: ct_message is NULL\n");
        return CT_MESSAGE_ERROR_PUB;
    }
    if (ct_message->ct_suber == NULL || buff == NULL) {
        printf("error: invalid subscriber or buffer\n");
        return CT_MESSAGE_ERROR_NULL;
    }
    om_status_t status= om_suber_export(ct_message->ct_suber, buff,false);
    if(status != OM_OK)
    {
        printf("error: om_suber_export failed\n");
        return CT_MESSAGE_ERROR_EMPTY;
    }
    return CT_MESSAGE_OK;
}

CT_MESSAGE_STATUS_T ct_message_deinit(CT_MESSAGE_TYPE_T* ct_message)
{
    if (ct_message == NULL) {
        return CT_MESSAGE_ERROR_NULL;
    }

    if (ct_message->ct_suber != NULL) {
        if (om_msg_del_suber(ct_message->ct_suber) != OM_OK) {
            return CT_MESSAGE_ERROR_SUB;
        }
        ct_message->ct_suber = NULL;
    }

    if (ct_message->ct_topic != NULL) {
        uint8_t should_destroy = 0;
        if (!ct_topic_ref_release(ct_message->ct_topic, &should_destroy)) {
            return CT_MESSAGE_ERROR;
        }
        if (should_destroy && om_msg_del_topic(ct_message->ct_topic) != OM_OK) {
            return CT_MESSAGE_ERROR;
        }
        ct_message->ct_topic = NULL;
    }

    free(ct_message);
    return CT_MESSAGE_OK;
}
