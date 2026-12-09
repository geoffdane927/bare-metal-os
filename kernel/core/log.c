#include "kernel.h"
void log_info(const char *s){serial_write("[nova] ");serial_write(s);serial_putc('\n');}
void log_warn(const char *s){serial_write("[warn] ");serial_write(s);serial_putc('\n');}
