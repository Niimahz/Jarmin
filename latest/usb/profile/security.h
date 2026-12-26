#ifndef J407_SECURITY_H
#define J407_SECURITY_H
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>
/* Provider must supply genuine conditioned cryptographic entropy. A return of 1
 * is a contract, not proof of hardware quality. No timer/PRNG fallback. All
 * callbacks must remain valid, and must not call OpenSSL or allocate via it.
 * Install before any OpenSSL call; thread IDs unique until explicit cleanup. */
typedef struct {
 uint32_t version,size;
 void *ctx;
 uintptr_t (*thread_id)(void *);
 void (*yield)(void *);
 int (*entropy)(void *,uint8_t *,size_t); /* exactly n bytes or failure */
 void *(*mutex_new)(void *); /* nonrecursive, owner-checked mutex required */
 int (*mutex_free)(void *,void *);
 int (*mutex_lock)(void *,void *);
 int (*mutex_unlock)(void *,void *);
 void *(*cv_new)(void *);
 int (*cv_free)(void *,void *);
 int (*cv_wait)(void *,void *,void *); /* atomically release/reacquire mutex */
 int (*cv_notify)(void *,void *,int);
} j407_services;
int j407_install(const j407_services *);
int j407_entropy_read(uint8_t *,size_t);
int j407_ready(void);
/* No POSIX thread creation: application owns threads and invokes cleanup at
 * exit. OpenSSL internal worker pool is disabled in this candidate. */
typedef struct {void *handle;} j407_mutex;
typedef struct {void *handle;} j407_cv;
typedef struct {atomic_uint state;} j407_once;
typedef unsigned j407_key;
typedef uintptr_t j407_tid;
typedef int j407_attr;
#define J407_ONCE_INIT {0}
int j407_mutex_init(j407_mutex *,const j407_attr *);
int j407_mutex_destroy(j407_mutex *);
int j407_mutex_lock(j407_mutex *);
int j407_mutex_unlock(j407_mutex *);
int j407_cv_init(j407_cv *,const void *);
int j407_cv_destroy(j407_cv *);
int j407_cv_wait(j407_cv *,j407_mutex *);
int j407_cv_signal(j407_cv *);
int j407_cv_broadcast(j407_cv *);
int j407_once_run(j407_once *,void (*)(void));
int j407_key_create(j407_key *,void (*)(void *));
int j407_key_delete(j407_key);
void *j407_getspecific(j407_key);
int j407_setspecific(j407_key,const void *);
/* EBUSY: recursive cleanup or remaining TLS; identity changes quarantine
 * the slot. Destructor callbacks must return normally. Key deletion is
 * rejected while that key has an executing destructor. */
int j407_thread_cleanup(void);
/* Preflight only: caller still owns the live identity and teardown is serialized. */
int j407_thread_can_stop(void);
j407_tid j407_self(void);
int j407_equal(j407_tid,j407_tid);
#endif

