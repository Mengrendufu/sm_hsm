//============================================================================
// Copyright (C) 2026 Sunny Matato
//
// This program is free software. It comes without any warranty, to
// the extent permitted by applicable law. You can redistribute it
// and/or modify it under the terms of the Do What The Fuck You Want
// To Public License, Version 2, as published by Sam Hocevar.
// See http://www.wtfpl.net/ for more details.
//============================================================================
#ifndef SM_PORT_H_
#define SM_PORT_H_

// Contract layer ============================================================
// The library sources use the SM_* contract macros; the port supplies them.
// This host port maps them onto QuantumLeaps DBC (MIT).
#include "dbc_assert.h"

#define SM_DEFINE_MODULE(name_) DBC_MODULE_NAME(name_)
#define SM_ERROR(dummy_)        DBC_ERROR(__LINE__)
#define SM_ASSERT(cond_)        DBC_ASSERT(__LINE__, (cond_))
#define SM_ALLEGE(cond_)        DBC_ALLEGE(__LINE__, (cond_))
#define SM_REQUIRE(cond_)       DBC_REQUIRE(__LINE__, (cond_))
#define SM_ENSURE(cond_)        DBC_ENSURE(__LINE__, (cond_))

// HSM trace port ============================================================
// This example explicitly enables semantic trace and uses a pthread mutex
// for the trace runtime critical sections.
#ifndef SM_HSM_TRACE_ENABLE
#define SM_HSM_TRACE_ENABLE 1
#endif // SM_HSM_TRACE_ENABLE

#ifndef SM_SEMTRACE_ENABLE
#define SM_SEMTRACE_ENABLE 1
#endif // SM_SEMTRACE_ENABLE

#include <pthread.h>

extern pthread_mutex_t SM_SemTrace_critLock;

#define SM_SEMTRACE_CRITICAL_SECTION_STAT
#define SM_SEMTRACE_CRITICAL_SECTION_ENTRY() \
    pthread_mutex_lock(&SM_SemTrace_critLock)
#define SM_SEMTRACE_CRITICAL_SECTION_EXIT() \
    pthread_mutex_unlock(&SM_SemTrace_critLock)

#include "sm_semtrace.h"

#if SM_HSM_TRACE_ENABLE

#define SM_HSM_TRACE_TOP_INIT(me_, target_) \
    SM_SEMTRACE_TOP_INIT((me_), (target_))
#define SM_HSM_TRACE_INIT(me_, source_, target_) \
    SM_SEMTRACE_INIT((me_), (source_), (target_))
#define SM_HSM_TRACE_ENTRY(me_, state_) \
    SM_SEMTRACE_ENTRY((me_), (state_))
#define SM_HSM_TRACE_EXIT(me_, state_) \
    SM_SEMTRACE_EXIT((me_), (state_))
#define SM_HSM_TRACE_TRAN(me_, source_, target_) \
    SM_SEMTRACE_TRAN((me_), (source_), (target_))
#define SM_HSM_TRACE_EVT_PROCESS(me_, e_, state_, result_) \
    SM_SEMTRACE_EVT_PROCESS((me_), (*(uint16_t const *)(e_)), \
                            (state_), (result_))

#endif // SM_HSM_TRACE_ENABLE

// SM_Hsm port. ==============================================================
// #define SM_HSM_ROM const
// #define SM_HSM_RETT
#include <stdbool.h>

//............................................................................
#include <stddef.h> // offsetof
#ifndef container_of
#define container_of(ptr_, type_, member_) \
    ((type_ *)((char *)(ptr_) - offsetof(type_, member_)))
#endif // container_of

//============================================================================
#include "sm_hsm.h"

#endif // SM_PORT_H_
