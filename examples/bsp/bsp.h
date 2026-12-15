//============================================================================
// Copyright (C) 2026 Sunny Matato
//
// This program is free software. It comes without any warranty, to
// the extent permitted by applicable law. You can redistribute it
// and/or modify it under the terms of the Do What The Fuck You Want
// To Public License, Version 2, as published by Sam Hocevar.
// See http://www.wtfpl.net/ for more details.
//============================================================================
#ifndef BSP_H_
#define BSP_H_

//============================================================================
#include "smhsmtst_port.h"
#include "sm_semtrace.h"

//============================================================================
void BSP_print(char const * const msg);
void BSP_semTraceCtor(SM_SemTrace * const me);
void BSP_semTraceIdle(SM_SemTrace * const me);

#endif // BSP_H_
