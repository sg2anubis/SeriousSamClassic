#pragma once
#include <stdint.h>
typedef uint32_t irq_mask_t; irq_mask_t irq_disable(void); void irq_restore(irq_mask_t);
