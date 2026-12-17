#pragma once

#include <jni.h>

extern JavaVM* jvm;

class ScopedJniEnv {
public:
    explicit ScopedJniEnv(JavaVM* vm = jvm, jint localCapacity = 64)
        : vm_(vm) {
        if (!vm_) return;

        jint status = vm_->GetEnv(reinterpret_cast<void**>(&env_), JNI_VERSION_1_6);
        if (status == JNI_EDETACHED) {
            if (vm_->AttachCurrentThread(&env_, nullptr) != JNI_OK) {
                env_ = nullptr;
                return;
            }
            attached_ = true;
        } else if (status != JNI_OK) {
            env_ = nullptr;
            return;
        }

        // Do not interfere with an exception already owned by the caller.
        // Returning no environment prevents JNI calls while an exception is pending.
        if (env_->ExceptionCheck()) {
            if (attached_) {
                vm_->DetachCurrentThread();
                attached_ = false;
            }
            env_ = nullptr;
            return;
        }

        if (env_->PushLocalFrame(localCapacity) < 0) {
            // PushLocalFrame failure creates/owns this exception. Clear only this
            // constructor-owned failure; do not clear exceptions from other JNI work.
            env_->ExceptionClear();
            if (attached_) vm_->DetachCurrentThread();
            attached_ = false;
            env_ = nullptr;
            return;
        }
        localFrame_ = true;
    }

    ~ScopedJniEnv() {
        // Preserve pending exceptions owned by the caller or current JNI operation.
        // PopLocalFrame cleans only local references and must not clear exceptions.
        if (env_ && localFrame_) env_->PopLocalFrame(nullptr);
        if (attached_) vm_->DetachCurrentThread();
    }

    ScopedJniEnv(const ScopedJniEnv&) = delete;
    ScopedJniEnv& operator=(const ScopedJniEnv&) = delete;

    JNIEnv* get() const { return env_; }

private:
    JavaVM* vm_ = nullptr;
    JNIEnv* env_ = nullptr;
    bool attached_ = false;
    bool localFrame_ = false;
};
