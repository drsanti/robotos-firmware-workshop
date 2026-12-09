#pragma once
#include <stdint.h>
#ifndef RB_LCD_COLUMN_ONCE
#define RB_LCD_COLUMN_ONCE 0
#endif
#ifdef RAP_P0_DIAGNOSTICS
void rb_p0_checkpoint(unsigned stage);
void rb_p0_flush_record(uint64_t elapsed_us, int rc);
#else
static inline void rb_p0_checkpoint(unsigned stage) { (void)stage; }
#endif
