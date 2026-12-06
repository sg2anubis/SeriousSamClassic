#pragma once
#include <stdint.h>
#define MAPLE_FUNC_MEMCARD 0x02000000
#define MAPLE_FUNC_LCD     0x04000000
#define MAPLE_COMMAND_BWRITE 12
#define MAPLE_COMMAND_SETCOND 14
#define MAPLE_FUNC_CLOCK 0x08000000
enum { MAPLE_FRAME_VACANT, MAPLE_FRAME_UNSENT, MAPLE_FRAME_SENT, MAPLE_FRAME_RESPONDED };
struct maple_state_str; typedef struct maple_state_str maple_state_t;
typedef struct maple_frame { int cmd, dst_port, dst_unit, length; volatile int state, queued; void *send_buf; uint8_t *recv_buf;
  void (*callback)(struct maple_state_str *, struct maple_frame *); } maple_frame_t;
typedef struct maple_devinfo { uint32_t functions; uint32_t function_data[3]; uint8_t area_code, connector_direction;
  char product_name[30]; char product_license[60]; uint16_t standby_power, max_power; } maple_devinfo_t;
typedef struct maple_device { int port, unit; maple_frame_t frame; maple_devinfo_t info; } maple_device_t;
maple_device_t *maple_enum_dev(int p, int u);
maple_device_t *maple_enum_type(int n, uint32_t func);
int maple_frame_lock(maple_frame_t *f); void maple_frame_unlock(maple_frame_t *f);
void maple_frame_init(maple_frame_t *f); int maple_queue_frame(maple_frame_t *f);
int maple_queue_remove(maple_frame_t *f);
typedef struct maple_state_str { volatile int dma_cntr, vbl_cntr, dma_in_progress; } maple_state_str_t;
extern struct maple_state_str maple_state;
