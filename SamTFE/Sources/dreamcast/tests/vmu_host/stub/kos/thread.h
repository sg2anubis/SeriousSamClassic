#pragma once
#include <stddef.h>
void thd_pass(void);
typedef int prio_t;
#define PRIO_DEFAULT 10
typedef struct kthread { void *(*routine)(void *); void *param; int bRan; } kthread_t;
typedef struct kthread_attr {
  bool create_detached; size_t stack_size; void *stack_ptr; prio_t prio; const char *label;
} kthread_attr_t;
kthread_t *thd_create_ex(const kthread_attr_t *attr, void *(*routine)(void *), void *param);
int thd_join(kthread_t *thd, void **value_ptr);
void thd_sleep(unsigned ms);
