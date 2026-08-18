#ifndef CTL_LOCK_H__
#define CTL_LOCK_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ct_pack_lock_fn)(void *lock_ctx);
typedef void (*ct_pack_unlock_fn)(void *lock_ctx);

typedef struct
{
    void *lock_ctx;
    ct_pack_lock_fn lock;
    ct_pack_unlock_fn unlock;
} CT_UNPACK_PORT_T;

/* Platform layer registers lock callbacks here. */
void ct_unpack_port_set(const CT_UNPACK_PORT_T *port);

/* Internal and advanced users can fetch current callbacks. */
void ct_unpack_port_get(CT_UNPACK_PORT_T *port_out);

#ifdef __cplusplus
}
#endif

#endif
