// STAND-IN for FE_SiL_Core's Core_StateMachine.h (rebuilt from the notes, for compile checks only).
#pragma once

class cCore_StateMachine {
public:
    enum struct eState { Uninitialized, Inactive, Active };
    virtual ~cCore_StateMachine() = default;

    // Template Method: the base class fixes the order, children fill in the steps.
    bool init()   { if (state != eState::Uninitialized) return false;
                    if (comp_init() && framework_init()) { state = eState::Inactive; return true; } return false; }
    bool start()  { if (state != eState::Inactive) return false;
                    if (comp_start()) { state = eState::Active; return true; } return false; }
    bool stop()   { if (state != eState::Active) return false;
                    if (comp_stop()) { state = eState::Inactive; return true; } return false; }
    bool deinit() { if (state == eState::Uninitialized) return true;
                    if (state == eState::Active) stop();
                    if (comp_deinit() && framework_deinit()) { state = eState::Uninitialized; return true; } return false; }
    eState* getState() { return &state; }

protected:
    cCore_StateMachine() : state(eState::Uninitialized) {}
    virtual bool comp_init() = 0;
    virtual bool comp_start() = 0;
    virtual bool comp_stop() = 0;
    virtual bool comp_deinit() = 0;
    virtual bool framework_init() = 0;
    virtual bool framework_deinit() = 0;

private:
    eState state;
};
