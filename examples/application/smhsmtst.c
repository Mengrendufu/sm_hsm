//============================================================================
#include "smhsmtst.h"

// Event & Signals ===========================================================
enum SmHsmTstSig {
    SmHsmTst_dummy = 0,

    A_SIG,
    B_SIG,
    C_SIG,
    D_SIG,
    E_SIG,
    F_SIG,
    G_SIG,
    H_SIG,
    I_SIG,
    J_SIG,
    K_SIG,
    L_SIG,
    M_SIG,
    N_SIG,
    O_SIG,
    P_SIG,

    SmHsmTst_max
};

typedef struct {
    uint16_t sig;
} SmHsmTstEvt;

// SmHsmTst declaration ======================================================
// vvvvvvvvvvvvvvvvvvvvv $declare_class${AOs::SmHsmTst} vvvvvvvvvvvvvvvvvvvvvv
typedef struct SmHsmTst {
    SM_Hsm hsm_;
    VC_Handler init;
    VC_Handler dispatch;
    bool foo;
    SM_StatePtr hist_s2;
    SM_StatePtr hist_s22;
} SmHsmTst;

static void SmHsmTst_init(SmHsmTst * const me, SmHsmTstEvt const * const ie);
static void SmHsmTst_dispatch(SmHsmTst * const me, SmHsmTstEvt const * const e);
// ^^^^^^^^^^^^^^^^^^^^^ $declare_class${AOs::SmHsmTst} ^^^^^^^^^^^^^^^^^^^^^^

// HSM declaration ===========================================================
// vvvvvvvvvvvvvvvvvvvvvvv $declare_sm${AOs::SmHsmTst} vvvvvvvvvvvvvvvvvvvvvvv
static SM_HsmState SM_HSM_ROM SmHsmTst_s1;
static SM_HsmState SM_HSM_ROM SmHsmTst_s11;
static SM_HsmState SM_HSM_ROM SmHsmTst_s12;
static SM_HsmState SM_HSM_ROM SmHsmTst_s2;
static SM_HsmState SM_HSM_ROM SmHsmTst_s21;
static SM_HsmState SM_HSM_ROM SmHsmTst_s22;
static SM_HsmState SM_HSM_ROM SmHsmTst_s221;
static SM_HsmState SM_HSM_ROM SmHsmTst_s222;

static SM_StatePtr SmHsmTst_TOP_initial_(SM_Hsm * const hsm) SM_HSM_RETT;
static SM_StatePtr SmHsmTst_s1_init_(SM_Hsm * const hsm) SM_HSM_RETT;
static SM_RetState SmHsmTst_s1_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_RetState SmHsmTst_s11_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_RetState SmHsmTst_s12_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_StatePtr SmHsmTst_s2_init_(SM_Hsm * const hsm) SM_HSM_RETT;
static void SmHsmTst_s2_exit_(SM_Hsm * const hsm) SM_HSM_RETT;
static SM_RetState SmHsmTst_s2_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_RetState SmHsmTst_s21_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_StatePtr SmHsmTst_s22_init_(SM_Hsm * const hsm) SM_HSM_RETT;
static void SmHsmTst_s22_exit_(SM_Hsm * const hsm) SM_HSM_RETT;
static SM_RetState SmHsmTst_s22_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_RetState SmHsmTst_s221_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
static SM_RetState SmHsmTst_s222_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT;
// ^^^^^^^^^^^^^^^^^^^^^^^ $declare_sm${AOs::SmHsmTst} ^^^^^^^^^^^^^^^^^^^^^^^

// SmHsmTst implementations ==================================================
// vvvvvvvvvvvvvvvvvvvvvv $define_class${AOs::SmHsmTst} vvvvvvvvvvvvvvvvvvvvvv
static void SmHsmTst_init(SmHsmTst * const me, SmHsmTstEvt const * const ie) {
    (void)ie;
    SM_Hsm_init_(&me->hsm_, (SM_InitHandler)SmHsmTst_TOP_initial_);
}

static void SmHsmTst_dispatch(SmHsmTst * const me, SmHsmTstEvt const * const e) {
    SM_Hsm_dispatch_(&me->hsm_, e);
}
// ^^^^^^^^^^^^^^^^^^^^^^ $define_class${AOs::SmHsmTst} ^^^^^^^^^^^^^^^^^^^^^^

// constructor ===============================================================
static SmHsmTst SmHsmTst_inst;

static void SmHsmTst_ctor(void) {
    SmHsmTst * const me = &SmHsmTst_inst;

    me->init = SmHsmTst_init;
    me->dispatch = SmHsmTst_dispatch;

    me->foo = false;

#if SM_HSM_TRACE_ENABLE
    me->hsm_.SM_SEMTRACE_FILTER_FIELD = (unsigned char)SM_SEMTRACE_FILTER_ALL;
    SM_SEMTRACE_REG_OBJ(&me->hsm_, SmHsmTst_inst);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s1, SmHsmTst_s1);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s11, SmHsmTst_s11);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s12, SmHsmTst_s12);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s2, SmHsmTst_s2);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s21, SmHsmTst_s21);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s22, SmHsmTst_s22);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s221, SmHsmTst_s221);
    SM_SEMTRACE_REG_STATE(&SmHsmTst_s222, SmHsmTst_s222);
    SM_SEMTRACE_REG_SIG(&me->hsm_, A_SIG, A_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, B_SIG, B_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, C_SIG, C_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, D_SIG, D_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, E_SIG, E_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, F_SIG, F_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, G_SIG, G_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, H_SIG, H_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, I_SIG, I_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, J_SIG, J_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, K_SIG, K_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, L_SIG, L_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, M_SIG, M_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, N_SIG, N_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, O_SIG, O_SIG);
    SM_SEMTRACE_REG_SIG(&me->hsm_, P_SIG, P_SIG);
#endif // SM_HSM_TRACE_ENABLE
}

// HSM implementations =======================================================
// vvvvvvvvvvvvvvvvvvvvvvv $define_sm${AOs::SmHsmTst} vvvvvvvvvvvvvvvvvvvvvvvv
static SM_HsmState SM_HSM_ROM SmHsmTst_s1 = {
    SM_HSM_TOP, // super
    (SM_InitHandler)&SmHsmTst_s1_init_, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s1_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s11 = {
    (SM_StatePtr)&SmHsmTst_s1, // super
    (SM_InitHandler)0, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s11_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s12 = {
    (SM_StatePtr)&SmHsmTst_s1, // super
    (SM_InitHandler)0, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s12_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s2 = {
    SM_HSM_TOP, // super
    (SM_InitHandler)&SmHsmTst_s2_init_, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)&SmHsmTst_s2_exit_, // exit_
    (SM_StateHandler)&SmHsmTst_s2_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s21 = {
    (SM_StatePtr)&SmHsmTst_s2, // super
    (SM_InitHandler)0, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s21_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s22 = {
    (SM_StatePtr)&SmHsmTst_s2, // super
    (SM_InitHandler)&SmHsmTst_s22_init_, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)&SmHsmTst_s22_exit_, // exit_
    (SM_StateHandler)&SmHsmTst_s22_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s221 = {
    (SM_StatePtr)&SmHsmTst_s22, // super
    (SM_InitHandler)0, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s221_ // handler
};
static SM_HsmState SM_HSM_ROM SmHsmTst_s222 = {
    (SM_StatePtr)&SmHsmTst_s22, // super
    (SM_InitHandler)0, // init_
    (SM_ActionHandler)0, // entry_
    (SM_ActionHandler)0, // exit_
    (SM_StateHandler)&SmHsmTst_s222_ // handler
};

static SM_StatePtr SmHsmTst_TOP_initial_(SM_Hsm * const hsm) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    me->foo = false;
    me->hist_s2 = &SmHsmTst_s21;
    me->hist_s22 = &SmHsmTst_s221;
    return _SM_INIT(&SmHsmTst_s1);
}

static SM_StatePtr SmHsmTst_s1_init_(SM_Hsm * const hsm) SM_HSM_RETT {
    return _SM_INIT(&SmHsmTst_s11);
}
static SM_RetState SmHsmTst_s1_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case A_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s2);
        }
        case N_SIG:
        {
            return _SM_HIST(me->hist_s22);
        }
        case L_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s12);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_RetState SmHsmTst_s11_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case H_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s12);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_RetState SmHsmTst_s12_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case I_SIG:
        {
            return _SM_HIST(me->hist_s2);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_StatePtr SmHsmTst_s2_init_(SM_Hsm * const hsm) SM_HSM_RETT {
    return _SM_INIT(&SmHsmTst_s221);
}
static void SmHsmTst_s2_exit_(SM_Hsm * const hsm) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    me->hist_s2 = SM_Hsm_childState_(hsm, &SmHsmTst_s2);
}
static SM_RetState SmHsmTst_s2_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case F_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s21);
        }
        case G_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s1);
        }
        case K_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s1);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_RetState SmHsmTst_s21_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case J_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s22);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_StatePtr SmHsmTst_s22_init_(SM_Hsm * const hsm) SM_HSM_RETT {
    return _SM_INIT(&SmHsmTst_s221);
}
static void SmHsmTst_s22_exit_(SM_Hsm * const hsm) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    me->hist_s22 = hsm->curr;
}
static SM_RetState SmHsmTst_s22_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case E_SIG:
        {
            if (
                !me->foo
            ) {
                me->foo = true;
                return _SM_HANDLED();
            }
            return _SM_SUPER();
        }
        case M_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s1);
        }
        case O_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s222);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_RetState SmHsmTst_s221_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case B_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s221);
        }
        case C_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s22);
        }
        case D_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s2);
        }
        case E_SIG:
        {
            if (
                me->foo
            ) {
                me->foo = false;
                return _SM_HANDLED();
            }
            return _SM_SUPER();
        }
        case J_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s21);
        }
        default: {
            return _SM_SUPER();
        }
    }
}

static SM_RetState SmHsmTst_s222_(SM_Hsm * const hsm, SmHsmTstEvt const * const e) SM_HSM_RETT {
    SmHsmTst * const me = container_of(hsm, SmHsmTst, hsm_);
    switch (e->sig) {
        case P_SIG:
        {
            return _SM_TRAN(&SmHsmTst_s1);
        }
        default: {
            return _SM_SUPER();
        }
    }
}
// ^^^^^^^^^^^^^^^^^^^^^^^ $define_sm${AOs::SmHsmTst} ^^^^^^^^^^^^^^^^^^^^^^^^

// Orchestration =============================================================
static void SM_Hsm_test_dispatch(enum SmHsmTstSig sig) {
    SmHsmTstEvt e;
    e.sig = (uint16_t)sig;
    SmHsmTst_inst.dispatch(&SmHsmTst_inst, &e);
}

void SmHsmTst_test(void) {
    SmHsmTst_ctor();
    SmHsmTst_inst.init(&SmHsmTst_inst, (SmHsmTstEvt *)0);

    // A B C D E E F G H I J K L I M N O P N
    SM_Hsm_test_dispatch(A_SIG);
    SM_Hsm_test_dispatch(B_SIG);
    SM_Hsm_test_dispatch(C_SIG);
    SM_Hsm_test_dispatch(D_SIG);
    SM_Hsm_test_dispatch(E_SIG);
    SM_Hsm_test_dispatch(E_SIG);
    SM_Hsm_test_dispatch(F_SIG);
    SM_Hsm_test_dispatch(G_SIG);
    SM_Hsm_test_dispatch(H_SIG);
    SM_Hsm_test_dispatch(I_SIG);
    SM_Hsm_test_dispatch(J_SIG);
    SM_Hsm_test_dispatch(K_SIG);
    SM_Hsm_test_dispatch(L_SIG);
    SM_Hsm_test_dispatch(I_SIG);
    SM_Hsm_test_dispatch(M_SIG);
    SM_Hsm_test_dispatch(N_SIG);
    SM_Hsm_test_dispatch(O_SIG);
    SM_Hsm_test_dispatch(P_SIG);
    SM_Hsm_test_dispatch(N_SIG);
}