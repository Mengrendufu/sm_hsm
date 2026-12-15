//============================================================================
// Copyright (C) 2026 Sunny Matato
//
// This program is free software. It comes without any warranty, to
// the extent permitted by applicable law. You can redistribute it
// and/or modify it under the terms of the Do What The Fuck You Want
// To Public License, Version 2, as published by Sam Hocevar.
// See http://www.wtfpl.net/ for more details.
//============================================================================
#include <stdio.h>
#include <stdlib.h>

#include "sm_port.h"
#include "sm_semtrace.h"
#include "bsp.h"

//============================================================================
void BSP_print(char const * const msg) {
    fprintf(stderr, "%s", msg);
}

// Trace byte sink ===========================================================
void SM_SemTrace_flushByte_(unsigned char byte_) {
    (void)putchar((int)byte_);
}

// DBC =======================================================================
DBC_NORETURN void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "ASSERT: %s:%d\n", module, label);
    exit(-1);
}
