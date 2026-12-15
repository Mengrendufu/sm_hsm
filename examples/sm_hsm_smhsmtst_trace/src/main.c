//============================================================================
// Copyright (C) 2026 Sunny Matato
//
// This program is free software. It comes without any warranty, to
// the extent permitted by applicable law. You can redistribute it
// and/or modify it under the terms of the Do What The Fuck You Want
// To Public License, Version 2, as published by Sam Hocevar.
// See http://www.wtfpl.net/ for more details.
//============================================================================
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>

#include "sm_port.h"
#include "sm_semtrace.h"
#include "smhsmtst.h"

//============================================================================
pthread_mutex_t SM_SemTrace_critLock = PTHREAD_MUTEX_INITIALIZER;

static FILE *traceOut = NULL;
static int producerDone = 0;

static SM_SEMTRACE_FRAME(32U) l_tracePool[200U];
static void *l_traceQueue[200U];

//============================================================================
void SM_SemTrace_flushByte_(unsigned char byte_) {
    if (traceOut != (FILE *)0) {
        (void)fputc((int)byte_, traceOut);
    }
}

//............................................................................
static void *producerThread(void *arg) {
    (void)arg;
    SmHsmTst_test();
    pthread_mutex_lock(&SM_SemTrace_critLock);
    producerDone = 1;
    pthread_mutex_unlock(&SM_SemTrace_critLock);
    return (void *)0;
}

//............................................................................
static void *pumpThread(void *arg) {
    (void)arg;
    for (;;) {
        int done;
        int drained;

        SM_SemTrace_idle(&SM_SemTrace_inst);

        pthread_mutex_lock(&SM_SemTrace_critLock);
        done = producerDone;
        drained = (SM_SemTrace_inst.nUsed == 0U)
                  && (SM_SemTrace_inst.isTracing == 0U);
        pthread_mutex_unlock(&SM_SemTrace_critLock);

        if (done && drained) {
            break;
        }
        sched_yield();
    }
    return (void *)0;
}

//============================================================================
int main(int argc, char **argv) {
    char const *path = (argc > 1) ? argv[1] : "sm_trace.bin";
    pthread_t pumpId;
    pthread_t producerId;

    traceOut = fopen(path, "wb");
    if (traceOut == (FILE *)0) {
        perror(path);
        return 1;
    }

    SM_SemTrace_ctor(&SM_SemTrace_inst,
                     l_tracePool, (unsigned int)sizeof(l_tracePool),
                     (unsigned char)sizeof(l_tracePool[0]),
                     l_traceQueue,
                     (unsigned char)(sizeof(l_traceQueue) / sizeof(l_traceQueue[0])));

    if (pthread_create(&pumpId, NULL, pumpThread, NULL) != 0) {
        fputs("pthread_create(pump) failed\n", stderr);
        (void)fclose(traceOut);
        return 1;
    }
    if (pthread_create(&producerId, NULL, producerThread, NULL) != 0) {
        fputs("pthread_create(producer) failed\n", stderr);
        pthread_mutex_lock(&SM_SemTrace_critLock);
        producerDone = 1;
        pthread_mutex_unlock(&SM_SemTrace_critLock);
        (void)pthread_join(pumpId, NULL);
        (void)fclose(traceOut);
        return 1;
    }

    (void)pthread_join(producerId, NULL);
    (void)pthread_join(pumpId, NULL);

    (void)fclose(traceOut);
    traceOut = NULL;
    fprintf(stderr, "trace written to %s\n", path);
    return 0;
}
