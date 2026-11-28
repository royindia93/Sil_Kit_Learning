// STAND-IN for FE_SiL_Core's Core_Component.h (rebuilt from the notes, for compile checks only).
// Simplified: no path/min/max validation, no type string. Behaviour that matters is kept:
// inputs are dropped unless Active, outputs are sent only when Active.
#pragma once
#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include "Core_Log.h"
#include "Core_Parameters.h"
#include "Core_StateMachine.h"

#define MESSAGE_BUFFER_SIZE 2048

class cCore_Component : public cCore_StateMachine, public cCore_Log {
public:
    cCore_Component(std::string name_, std::string description_)
        : cCore_StateMachine(), cCore_Log(name_), name(name_), description(description_) {}
protected:
    std::string name, description;
};

template <typename T, class Type>
struct sParameter {
    std::string name, description;
    T value{}, defaultValue{};
protected:
    cCore_Log* m_loggingClass;
    void (Type::*m_ValueChangedCallbackPtr)(T) = nullptr;
public:
    explicit sParameter(cCore_Log* loggingClass) : m_loggingClass(loggingClass) {}
    void defineParameter(std::string n, std::string d, T def, void (Type::*cb)(T) = nullptr) {
        name = std::move(n); description = std::move(d); value = def; defaultValue = def; m_ValueChangedCallbackPtr = cb;
    }
    void changeParameterValue(Type* inst, T arg) {
        if (m_ValueChangedCallbackPtr) ((*inst).*m_ValueChangedCallbackPtr)(arg);
        value = arg;
        m_loggingClass->log_info("Parameter '%s' changed", name.c_str());
    }
    cCore_Log* getLogger() { return m_loggingClass; }
};

template <typename T, class Type>
struct sInput {
    std::string name, description, type;
    std::unique_ptr<T[]> data;
    int32_t dataSize = 0;
    void (Type::*receiveDataFcnPtr)() = nullptr;
    Type* component = nullptr;

    void defineInput(std::string n, std::string d, Type* comp, void (Type::*fcn)(), std::string t = "") {
        name = std::move(n); description = std::move(d); component = comp; receiveDataFcnPtr = fcn; type = std::move(t);
    }
    void receiveData(int32_t size, T* newData, Type* instance) {
        if (*instance->getState() != cCore_StateMachine::eState::Active) return;   // dropped unless Active
        data = std::make_unique<T[]>(1);
        data[0] = *newData;
        dataSize = size;
        (instance->*receiveDataFcnPtr)();
    }
};

struct sOutputBase {
    virtual ~sOutputBase() = default;
    virtual const std::string& getName() const = 0;
};

template <typename T, class Type>
struct sOutput : sOutputBase {
    std::string name, description, type;
    std::unique_ptr<T[]> data;
    int32_t dataSize = 0;
    void (Type::*sendDataFcnPtr)(uint64_t) = nullptr;
    Type* component = nullptr;

    const std::string& getName() const override { return name; }
    void defineOutput(std::string n, std::string d, Type* comp, void (Type::*fcn)(uint64_t)) {
        name = std::move(n); description = std::move(d); component = comp; sendDataFcnPtr = fcn;
    }
    void initData(int32_t sizeBytes) { data = std::make_unique<T[]>(sizeBytes / sizeof(T)); dataSize = sizeBytes; }
    void assignData(T* newData) {
        if (!data) { component->log_error("assignData called before initData on '%s'", name.c_str()); return; }
        std::copy(newData, newData + dataSize / sizeof(T), data.get());
    }
    void sendData(uint64_t timestamp, Type* instance) {
        if (*instance->getState() != cCore_StateMachine::eState::Active) return;   // only when Active
        (instance->*sendDataFcnPtr)(timestamp);
    }
};

template <class Type>
struct sTrigger {
    std::string name;
    bool (Type::*FcnPtr)() = nullptr;
    void defineTrigger(std::string n, bool (Type::*fcn)()) { name = std::move(n); FcnPtr = fcn; }
};
