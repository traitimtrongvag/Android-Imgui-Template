#ifndef JNISTUFF
#define JNISTUFF

#include "../../Includes/obfuscate.h"
#include "../../Includes/ScopedJniEnv.h"

static char s[150];
JavaVM *jvm;

bool PrepareLooper(JNIEnv* env) {
    jclass looperClass = env->FindClass(OBFUSCATE("android/os/Looper"));
    if (!looperClass || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }

    jmethodID myLooper = env->GetStaticMethodID(
        looperClass, OBFUSCATE("myLooper"), OBFUSCATE("()Landroid/os/Looper;"));
    if (!myLooper || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }
    jobject currentLooper = env->CallStaticObjectMethod(looperClass, myLooper);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }
    if (currentLooper) return true;

    jmethodID prepare = env->GetStaticMethodID(looperClass, OBFUSCATE("prepare"), OBFUSCATE("()V"));
    if (!prepare || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return false;
    }
    env->CallStaticVoidMethod(looperClass, prepare);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }
    return true;
}

jobject getGlobalContext(JNIEnv *env)
{
    jclass activityThread = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
    if (!activityThread || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    jmethodID currentActivityThread = env->GetStaticMethodID(activityThread, OBFUSCATE("currentActivityThread"), OBFUSCATE("()Landroid/app/ActivityThread;"));
    if (!currentActivityThread || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        env->DeleteLocalRef(activityThread);
        return nullptr;
    }
    jobject at = env->CallStaticObjectMethod(activityThread, currentActivityThread);
    if (!at || env->ExceptionCheck()) {
        env->ExceptionClear();
        env->DeleteLocalRef(activityThread);
        return nullptr;
    }
    jmethodID getApplication = env->GetMethodID(activityThread, OBFUSCATE("getApplication"), OBFUSCATE("()Landroid/app/Application;"));
    if (!getApplication || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        if (at) env->DeleteLocalRef(at);
        env->DeleteLocalRef(activityThread);
        return nullptr;
    }
    jobject context = env->CallObjectMethod(at, getApplication);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        context = nullptr;
    }
    if (at) env->DeleteLocalRef(at);
    env->DeleteLocalRef(activityThread);
    return context;
}

int ShowSoftKeyboardInput() {
    ScopedJniEnv jni;
    JNIEnv *env = jni.get();
    if (!env) return 0;
    if (!PrepareLooper(env)) return 0;

    do {
        jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
        if (!activityThreadClass || env->ExceptionCheck()) break;

        jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
        if (!sCurrentActivityThreadField || env->ExceptionCheck()) break;
        jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
        if (!sCurrentActivityThread || env->ExceptionCheck()) break;

        jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
        if (!mInitialApplicationField || env->ExceptionCheck()) break;
        jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
        if (!mInitialApplication || env->ExceptionCheck()) break;

        jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
        if (!contextClass || env->ExceptionCheck()) break;
        jfieldID fieldINPUT_METHOD_SERVICE = env->GetStaticFieldID(contextClass, OBFUSCATE("INPUT_METHOD_SERVICE"), OBFUSCATE("Ljava/lang/String;"));
        if (!fieldINPUT_METHOD_SERVICE || env->ExceptionCheck()) break;
        jobject INPUT_METHOD_SERVICE = env->GetStaticObjectField(contextClass, fieldINPUT_METHOD_SERVICE);
        if (!INPUT_METHOD_SERVICE || env->ExceptionCheck()) break;
        jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"), OBFUSCATE("(Ljava/lang/String;)Ljava/lang/Object;"));
        if (!getSystemServiceMethod || env->ExceptionCheck()) break;
        jobject imm = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, INPUT_METHOD_SERVICE);
        if (!imm || env->ExceptionCheck()) break;

        jclass classInputMethodManager = env->FindClass(OBFUSCATE("android/view/inputmethod/InputMethodManager"));
        if (!classInputMethodManager || env->ExceptionCheck()) break;
        // toggleSoftInput(0, 0) toggles keyboard visibility.
        // Limitation: deprecated at API 31. From Android S onward it only has an effect
        // when the calling app holds IME focus. showSoftInput(View, int) would be more
        // reliable but requires a View, which this windowless native overlay does not have.
        jmethodID toggleSoftInputId = env->GetMethodID(classInputMethodManager, OBFUSCATE("toggleSoftInput"), OBFUSCATE("(II)V"));
        if (!toggleSoftInputId || env->ExceptionCheck()) break;

        env->CallVoidMethod(imm, toggleSoftInputId, 0, 0);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
    return 0;
}

void HideSoftKeyboardInput() {
    ScopedJniEnv jni;
    JNIEnv *env = jni.get();
    if (!env) return;

    if (!PrepareLooper(env)) return;

    do {
        jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
        if (!activityThreadClass || env->ExceptionCheck()) break;

        jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
        if (!sCurrentActivityThreadField || env->ExceptionCheck()) break;
        jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
        if (!sCurrentActivityThread || env->ExceptionCheck()) break;

        jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
        if (!mInitialApplicationField || env->ExceptionCheck()) break;
        jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
        if (!mInitialApplication || env->ExceptionCheck()) break;

        jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
        if (!contextClass || env->ExceptionCheck()) break;
        jfieldID fieldINPUT_METHOD_SERVICE = env->GetStaticFieldID(contextClass, OBFUSCATE("INPUT_METHOD_SERVICE"), OBFUSCATE("Ljava/lang/String;"));
        if (!fieldINPUT_METHOD_SERVICE || env->ExceptionCheck()) break;
        jobject INPUT_METHOD_SERVICE = env->GetStaticObjectField(contextClass, fieldINPUT_METHOD_SERVICE);
        if (!INPUT_METHOD_SERVICE || env->ExceptionCheck()) break;
        jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"), OBFUSCATE("(Ljava/lang/String;)Ljava/lang/Object;"));
        if (!getSystemServiceMethod || env->ExceptionCheck()) break;
        jobject imm = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, INPUT_METHOD_SERVICE);
        if (!imm || env->ExceptionCheck()) break;

        jclass classInputMethodManager = env->FindClass(OBFUSCATE("android/view/inputmethod/InputMethodManager"));
        if (!classInputMethodManager || env->ExceptionCheck()) break;
        jmethodID hideSoftInputFromWindowId = env->GetMethodID(classInputMethodManager, OBFUSCATE("hideSoftInputFromWindow"), OBFUSCATE("(Landroid/os/IBinder;I)Z"));
        if (!hideSoftInputFromWindowId || env->ExceptionCheck()) break;

        // Architectural limitation: hideSoftInputFromWindow() requires a valid IBinder window
        // token obtained from View.getWindowToken(). This project is a windowless native
        // overlay with no View, Activity, or registered Window, so no valid token is
        // obtainable. Passing null is not documented as valid by the Android API.
        // On many devices and OS versions this call will silently do nothing; there is
        // no reliable way to programmatically hide the keyboard from a windowless context.
        env->CallBooleanMethod(imm, hideSoftInputFromWindowId, (jobject)nullptr, 0);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
}

int PollUnicodeChars() {
    // PollUnicodeChars() has no call sites in this project and is never invoked.
    //
    // Architectural limitation: getUnicodeChar() must be called on a live
    // android.view.KeyEvent *instance* (carrying keyCode + metaState), not on the
    // class object. No KeyEvent instance is available from this native GL thread;
    // key events arrive via AInputEvent in ImGui_ImplAndroid_HandleInputEvent(),
    // which uses the NDK AKeyEvent_* accessors directly and injects key-down/up
    // events into ImGuiIO via io.AddKeyEvent(). Unicode text from a software
    // keyboard is delivered through the InputConnection mechanism, which requires
    // an android.view.View — not available in a windowless native overlay.
    //
    // If unicode text input becomes necessary, the correct approach is to implement
    // an InputConnection on a hidden View and push characters via io.AddInputCharacter().
    // See: https://github.com/ocornut/imgui/issues/3446
    return 0;
}

std::string getClipboard() {
    std::string result;
    ScopedJniEnv jni;
    JNIEnv *env = jni.get();
    if (!env) return result;

    if (!PrepareLooper(env)) return result;

    do {
        jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
        if (!activityThreadClass || env->ExceptionCheck()) break;

        jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
        if (!sCurrentActivityThreadField || env->ExceptionCheck()) break;
        jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
        if (!sCurrentActivityThread || env->ExceptionCheck()) break;

        jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
        if (!mInitialApplicationField || env->ExceptionCheck()) break;
        jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
        if (!mInitialApplication || env->ExceptionCheck()) break;

        jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
        if (!contextClass || env->ExceptionCheck()) break;
        jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"), OBFUSCATE("(Ljava/lang/String;)Ljava/lang/Object;"));
        if (!getSystemServiceMethod || env->ExceptionCheck()) break;

        jstring str = env->NewStringUTF(OBFUSCATE("clipboard"));
        if (!str || env->ExceptionCheck()) break;
        jobject clipboardManager = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, str);
        if (!clipboardManager || env->ExceptionCheck()) break;

        jclass ClipboardManagerClass = env->FindClass(OBFUSCATE("android/content/ClipboardManager"));
        if (!ClipboardManagerClass || env->ExceptionCheck()) break;
        jmethodID getText = env->GetMethodID(ClipboardManagerClass, OBFUSCATE("getText"), OBFUSCATE("()Ljava/lang/CharSequence;"));
        if (!getText || env->ExceptionCheck()) break;

        jclass CharSequenceClass = env->FindClass(OBFUSCATE("java/lang/CharSequence"));
        if (!CharSequenceClass || env->ExceptionCheck()) break;
        jmethodID toStringMethod = env->GetMethodID(CharSequenceClass, OBFUSCATE("toString"), OBFUSCATE("()Ljava/lang/String;"));
        if (!toStringMethod || env->ExceptionCheck()) break;

        jobject text = env->CallObjectMethod(clipboardManager, getText);
        if (env->ExceptionCheck()) break;
        if (text) {
            jstring jstr = (jstring) env->CallObjectMethod(text, toStringMethod);
            if (jstr && !env->ExceptionCheck()) {
                const char* chars = env->GetStringUTFChars(jstr, nullptr);
                if (chars) {
                    result = chars;
                    env->ReleaseStringUTFChars(jstr, chars);
                }
            }
        }
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
    return result;
}

void writeClipboard(const std::string& text) {
    ScopedJniEnv jni;
    JNIEnv *env = jni.get();
    if (!env) return;

    if (!PrepareLooper(env)) return;

    do {
        jclass activityThreadClass = env->FindClass(OBFUSCATE("android/app/ActivityThread"));
        if (!activityThreadClass || env->ExceptionCheck()) break;

        jfieldID sCurrentActivityThreadField = env->GetStaticFieldID(activityThreadClass, OBFUSCATE("sCurrentActivityThread"), OBFUSCATE("Landroid/app/ActivityThread;"));
        if (!sCurrentActivityThreadField || env->ExceptionCheck()) break;
        jobject sCurrentActivityThread = env->GetStaticObjectField(activityThreadClass, sCurrentActivityThreadField);
        if (!sCurrentActivityThread || env->ExceptionCheck()) break;

        jfieldID mInitialApplicationField = env->GetFieldID(activityThreadClass, OBFUSCATE("mInitialApplication"), OBFUSCATE("Landroid/app/Application;"));
        if (!mInitialApplicationField || env->ExceptionCheck()) break;
        jobject mInitialApplication = env->GetObjectField(sCurrentActivityThread, mInitialApplicationField);
        if (!mInitialApplication || env->ExceptionCheck()) break;

        jclass contextClass = env->FindClass(OBFUSCATE("android/content/Context"));
        if (!contextClass || env->ExceptionCheck()) break;
        jmethodID getSystemServiceMethod = env->GetMethodID(contextClass, OBFUSCATE("getSystemService"), OBFUSCATE("(Ljava/lang/String;)Ljava/lang/Object;"));
        if (!getSystemServiceMethod || env->ExceptionCheck()) break;
        jfieldID clipboardServiceField = env->GetStaticFieldID(contextClass, OBFUSCATE("CLIPBOARD_SERVICE"), OBFUSCATE("Ljava/lang/String;"));
        if (!clipboardServiceField || env->ExceptionCheck()) break;
        jobject clipboardService = env->GetStaticObjectField(contextClass, clipboardServiceField);
        if (!clipboardService || env->ExceptionCheck()) break;

        jobject clipboardManager = env->CallObjectMethod(mInitialApplication, getSystemServiceMethod, clipboardService);
        if (!clipboardManager || env->ExceptionCheck()) break;

        jclass clipboardManagerClass = env->FindClass(OBFUSCATE("android/content/ClipboardManager"));
        if (!clipboardManagerClass || env->ExceptionCheck()) break;
        jmethodID setTextMethod = env->GetMethodID(clipboardManagerClass, OBFUSCATE("setText"), OBFUSCATE("(Ljava/lang/CharSequence;)V"));
        if (!setTextMethod || env->ExceptionCheck()) break;

        jstring jText = env->NewStringUTF(text.c_str());
        if (!jText || env->ExceptionCheck()) break;
        env->CallVoidMethod(clipboardManager, setTextMethod, jText);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
}

#endif JNISTUFF
