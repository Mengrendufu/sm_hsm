//============================================================================
// Copyright (C) 2026 Sunny Matato
//
// This program is free software. It comes without any warranty, to
// the extent permitted by applicable law. You can redistribute it
// and/or modify it under the terms of the Do What The Fuck You Want
// To Public License, Version 2, as published by Sam Hocevar.
// See http://www.wtfpl.net/ for more details.
//============================================================================
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "sm_port.h"
#include "sm_semtrace.h"
#include "bsp.h"

SM_DEFINE_MODULE("bsp")

//============================================================================
void BSP_print(char const * const msg) {
    fprintf(stderr, "%s", msg);
}

// Trace UDP packet runtime ==================================================
#define BSP_TRACE_ADDR "127.0.0.1"
#define BSP_TRACE_PORT 55000U

static unsigned char BSP_wire_[128];
static unsigned int BSP_wireLen_;
static HdlcEncoderSink_Frame BSP_frame_;
static int BSP_sock_ = -1;
static struct sockaddr_in BSP_peer_;

static void BSP_semTraceEmit_(uint8_t byte) {
    if (BSP_wireLen_ < sizeof(BSP_wire_)) {
        BSP_wire_[BSP_wireLen_++] = byte;
    }
}

static void BSP_semTraceGc_(uint8_t const *raw) {
    (void)raw; // retained by SM_SemTrace until txDone
}

static void BSP_semTraceNotify_(HdlcEncoderStatus status) {
    if (status == HDLC_ENCODER_READY) {
        SM_SemTrace_txWaitDone(&SM_SemTrace_inst);
        (void)sendto(BSP_sock_, BSP_wire_, BSP_wireLen_, 0U,
                     (struct sockaddr const *)&BSP_peer_, sizeof BSP_peer_);
        SM_SemTrace_txDone(&SM_SemTrace_inst);
    }
}

void BSP_semTraceCtor(SM_SemTrace * const me) {
    BSP_sock_ = socket(AF_INET, SOCK_DGRAM, 0);
    SM_REQUIRE(BSP_sock_ >= 0);
    (void)memset(&BSP_peer_, 0, sizeof BSP_peer_);
    BSP_peer_.sin_family = AF_INET;
    BSP_peer_.sin_port = htons((uint16_t)BSP_TRACE_PORT);
    SM_ALLEGE(inet_pton(AF_INET, BSP_TRACE_ADDR, &BSP_peer_.sin_addr) == 1);

    BSP_frame_.raw = (uint8_t const *)0;
    BSP_frame_.emit = &BSP_semTraceEmit_;
    BSP_frame_.gc = &BSP_semTraceGc_;
    HdlcEncoder_ctor(&me->encoder, &HdlcFraming_defaultVtbl,
                     &BSP_semTraceNotify_);
}

void SM_SemTrace_triggerSending(SM_SemTrace * const me,
                                unsigned char *fb) {
    BSP_wireLen_ = 0U;
    BSP_frame_.raw = fb;
    HdlcEncoder_init(&me->encoder, &BSP_frame_);
}

void BSP_semTraceIdle(SM_SemTrace * const me) {
    SM_SemTrace_idle(me);
}

// DBC =======================================================================
DBC_NORETURN void DBC_fault_handler(char const *module, int label) {
    fprintf(stderr, "ASSERT: %s:%d\n", module, label);
    exit(-1);
}
