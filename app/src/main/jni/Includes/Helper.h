#pragma once

#include <jni.h>
#include <string>
#include <cstring>
#include <cstdio>
#include "ScopedJniEnv.h"

/////////////////////////////////////////////////////////////////////////////
// Helper.h - JNI / Android utility functions                             //
// Provides: package info, app context, version, URL opener,              //
//           build timestamp, and media-volume reader.                    //
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
// getPackageName                                                          //
// Returns the app package name (e.g. "com.example.game") via JNI.       //
/////////////////////////////////////////////////////////////////////////////
inline std::string getPackageName(JNIEnv* env, jobject context) {
    if (!env || !context) return "";

    if (env->PushLocalFrame(4) < 0) {
        env->ExceptionClear();
        return "";
    }

    std::string pkg;
    do {
        jclass contextClass = env->GetObjectClass(context);
        if (!contextClass || env->ExceptionCheck()) break;

        jmethodID mid = env->GetMethodID(contextClass, "getPackageName", "()Ljava/lang/String;");
        if (!mid || env->ExceptionCheck()) break;

        jstring packageName = (jstring)env->CallObjectMethod(context, mid);
        if (!packageName || env->ExceptionCheck()) break;

        const char* pkgChars = env->GetStringUTFChars(packageName, nullptr);
        if (!pkgChars || env->ExceptionCheck()) break;
        pkg = pkgChars;
        env->ReleaseStringUTFChars(packageName, pkgChars);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);
    return pkg;
}


/////////////////////////////////////////////////////////////////////////////
// getApplicationContext                                                   //
// Retrieves the global Application context using ActivityThread.         //
// Returns a GLOBAL reference; caller must call DeleteGlobalRef() on it. //
/////////////////////////////////////////////////////////////////////////////
inline jobject getApplicationContext() {
    ScopedJniEnv jni;
    JNIEnv* env = jni.get();
    if (!env) return nullptr;

    jclass activityThread = env->FindClass("android/app/ActivityThread");
    if (!activityThread || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    jmethodID currentApp = env->GetStaticMethodID(activityThread, "currentApplication", "()Landroid/app/Application;");
    if (!currentApp || env->ExceptionCheck()) {
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    jobject app = env->CallStaticObjectMethod(activityThread, currentApp);
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return nullptr;
    }
    if (!app) return nullptr;
    // Promote to a global reference so it survives the ScopedJniEnv local frame
    // and any subsequent DetachCurrentThread. Caller must DeleteGlobalRef().
    jobject globalApp = env->NewGlobalRef(app);
    if (!globalApp) {
        // NewGlobalRef failed (OOM); clear the pending OutOfMemoryError.
        if (env->ExceptionCheck()) env->ExceptionClear();
        return nullptr;
    }
    return globalApp;
}


/////////////////////////////////////////////////////////////////////////////
// getVersion (overload 1)                                                 //
// Returns the app versionName given an existing JNIEnv + context.        //
// Falls back to "Unknown" if any JNI call fails.                         //
/////////////////////////////////////////////////////////////////////////////
inline std::string getVersion(JNIEnv* env, jobject context) {
    if (!env || !context) return "Unknown";

    if (env->PushLocalFrame(8) < 0) {
        env->ExceptionClear();
        return "Unknown";
    }

    std::string version = "Unknown";
    do {
        jclass contextClass = env->GetObjectClass(context);
        if (!contextClass || env->ExceptionCheck()) break;

        jmethodID getPackageManager = env->GetMethodID(contextClass, "getPackageManager", "()Landroid/content/pm/PackageManager;");
        if (!getPackageManager || env->ExceptionCheck()) break;
        jobject packageManager = env->CallObjectMethod(context, getPackageManager);
        if (!packageManager || env->ExceptionCheck()) break;

        jmethodID getPackageNameMethod = env->GetMethodID(contextClass, "getPackageName", "()Ljava/lang/String;");
        if (!getPackageNameMethod || env->ExceptionCheck()) break;
        jstring packageName = (jstring)env->CallObjectMethod(context, getPackageNameMethod);
        if (!packageName || env->ExceptionCheck()) break;

        jclass packageManagerClass = env->GetObjectClass(packageManager);
        if (!packageManagerClass || env->ExceptionCheck()) break;
        jmethodID getPackageInfo = env->GetMethodID(packageManagerClass, "getPackageInfo", "(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;");
        if (!getPackageInfo || env->ExceptionCheck()) break;
        jobject packageInfo = env->CallObjectMethod(packageManager, getPackageInfo, packageName, 0);
        if (!packageInfo || env->ExceptionCheck()) break;

        jclass packageInfoClass = env->GetObjectClass(packageInfo);
        if (!packageInfoClass || env->ExceptionCheck()) break;
        jfieldID versionNameField = env->GetFieldID(packageInfoClass, "versionName", "Ljava/lang/String;");
        if (!versionNameField || env->ExceptionCheck()) break;
        jstring versionName = (jstring)env->GetObjectField(packageInfo, versionNameField);
        if (!versionName || env->ExceptionCheck()) break;

        const char* versionChars = env->GetStringUTFChars(versionName, nullptr);
        if (!versionChars || env->ExceptionCheck()) break;
        version.assign(versionChars);
        env->ReleaseStringUTFChars(versionName, versionChars);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
    env->PopLocalFrame(nullptr);
    return version;
}


/////////////////////////////////////////////////////////////////////////////
// getVersion (overload 2 - no args)                                       //
// Convenience wrapper: attaches JNI, fetches context, returns version.   //
/////////////////////////////////////////////////////////////////////////////
inline std::string getVersion() {
    ScopedJniEnv jni;
    JNIEnv* env = jni.get();
    if (!env) return "Unknown";

    jobject context = getApplicationContext();
    if (!context) return "Unknown";
    std::string version = getVersion(env, context);
    env->DeleteGlobalRef(context);
    return version;
}


/////////////////////////////////////////////////////////////////////////////
// OpenUrl                                                                 //
// Launches an external URL in the device browser via an ACTION_VIEW      //
// Intent. Requires FLAG_ACTIVITY_NEW_TASK.                               //
/////////////////////////////////////////////////////////////////////////////
void OpenUrl(const char* url) {
    if (!url) return;

    ScopedJniEnv jni;
    JNIEnv* env = jni.get();
    if (!env) return;

    do {
        jclass activityThread = env->FindClass("android/app/ActivityThread");
        if (!activityThread || env->ExceptionCheck()) break;
        jmethodID currentActivityThread = env->GetStaticMethodID(
            activityThread, "currentActivityThread", "()Landroid/app/ActivityThread;");
        if (!currentActivityThread || env->ExceptionCheck()) break;
        jobject at = env->CallStaticObjectMethod(activityThread, currentActivityThread);
        if (!at || env->ExceptionCheck()) break;

        jmethodID getApplication = env->GetMethodID(
            activityThread, "getApplication", "()Landroid/app/Application;");
        if (!getApplication || env->ExceptionCheck()) break;
        jobject context = env->CallObjectMethod(at, getApplication);
        if (!context || env->ExceptionCheck()) break;

        jclass intentCls = env->FindClass("android/content/Intent");
        if (!intentCls || env->ExceptionCheck()) break;
        jmethodID intentCtor = env->GetMethodID(
            intentCls, "<init>", "(Ljava/lang/String;Landroid/net/Uri;)V");
        if (!intentCtor || env->ExceptionCheck()) break;

        jclass uriCls = env->FindClass("android/net/Uri");
        if (!uriCls || env->ExceptionCheck()) break;
        jmethodID parse = env->GetStaticMethodID(
            uriCls, "parse", "(Ljava/lang/String;)Landroid/net/Uri;");
        if (!parse || env->ExceptionCheck()) break;

        jstring jUrl   = env->NewStringUTF(url);
        if (!jUrl || env->ExceptionCheck()) break;
        jobject uri    = env->CallStaticObjectMethod(uriCls, parse, jUrl);
        if (!uri || env->ExceptionCheck()) break;
        jstring action = env->NewStringUTF("android.intent.action.VIEW");
        if (!action || env->ExceptionCheck()) break;
        jobject intent = env->NewObject(intentCls, intentCtor, action, uri);
        if (!intent || env->ExceptionCheck()) break;

        /* Add FLAG_ACTIVITY_NEW_TASK so the Intent can start outside an Activity */
        jfieldID flagField = env->GetStaticFieldID(intentCls, "FLAG_ACTIVITY_NEW_TASK", "I");
        if (!flagField || env->ExceptionCheck()) break;
        jint flag = env->GetStaticIntField(intentCls, flagField);
        if (env->ExceptionCheck()) break;

        jmethodID addFlags = env->GetMethodID(
            intentCls, "addFlags", "(I)Landroid/content/Intent;");
        if (!addFlags || env->ExceptionCheck()) break;
        env->CallObjectMethod(intent, addFlags, flag);
        if (env->ExceptionCheck()) break;

        jclass contextCls = env->GetObjectClass(context);
        if (!contextCls || env->ExceptionCheck()) break;
        jmethodID startActivity = env->GetMethodID(
            contextCls, "startActivity", "(Landroid/content/Intent;)V");
        if (!startActivity || env->ExceptionCheck()) break;
        env->CallVoidMethod(context, startActivity, intent);
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
}


/////////////////////////////////////////////////////////////////////////////
// BuildTime                                                               //
// Returns compile-time date/time as a formatted string:                  //
// "DD-MM-YYYY HH:MM:SS (UTC+0)" - useful for About tab.                 //
/////////////////////////////////////////////////////////////////////////////
static std::string BuildTime() {
    const char* date = __DATE__;  /* e.g. "Feb 18 2026" */
    const char* time = __TIME__;  /* e.g. "18:00:00"    */

    char monthStr[4];
    int  day, year;
    sscanf(date, "%3s %d %d", monthStr, &day, &year);

    int month = 0;
    #define CMP(m, n) if (strcmp(monthStr, m) == 0) month = n;
    CMP("Jan",1) CMP("Feb",2) CMP("Mar",3) CMP("Apr",4)
    CMP("May",5) CMP("Jun",6) CMP("Jul",7) CMP("Aug",8)
    CMP("Sep",9) CMP("Oct",10) CMP("Nov",11) CMP("Dec",12)
    #undef CMP

    char buffer[64];
    snprintf(buffer, sizeof(buffer), "%02d-%02d-%d %s (UTC+0)", day, month, year, time);
    return std::string(buffer);
}


/////////////////////////////////////////////////////////////////////////////
// getCurrentVolume                                                        //
// Reads the current media stream volume (STREAM_MUSIC = 3) via JNI.     //
// Returns -1 on failure or if jvm is not available.                      //
/////////////////////////////////////////////////////////////////////////////
int getCurrentVolume() {
    ScopedJniEnv jni;
    JNIEnv* env = jni.get();
    if (!env) return -1;

    int volume = -1;

    do {
        jclass activityThread = env->FindClass(oxorany("android/app/ActivityThread"));
        if (!activityThread || env->ExceptionCheck()) break;
        jmethodID currentApplication = env->GetStaticMethodID(
            activityThread, oxorany("currentApplication"), oxorany("()Landroid/app/Application;"));
        if (!currentApplication || env->ExceptionCheck()) break;
        jobject context = env->CallStaticObjectMethod(activityThread, currentApplication);
        if (!context || env->ExceptionCheck()) break;

        jclass contextClass = env->GetObjectClass(context);
        if (!contextClass || env->ExceptionCheck()) break;
        jmethodID getSystemService = env->GetMethodID(
            contextClass, oxorany("getSystemService"),
            oxorany("(Ljava/lang/String;)Ljava/lang/Object;"));
        if (!getSystemService || env->ExceptionCheck()) break;
        jstring audioServiceStr = env->NewStringUTF(oxorany("audio"));
        if (!audioServiceStr || env->ExceptionCheck()) break;
        jobject audioManager = env->CallObjectMethod(context, getSystemService, audioServiceStr);
        if (!audioManager || env->ExceptionCheck()) break;

        jclass audioManagerClass = env->GetObjectClass(audioManager);
        if (!audioManagerClass || env->ExceptionCheck()) break;
        jmethodID getStreamVolume = env->GetMethodID(
            audioManagerClass, oxorany("getStreamVolume"), oxorany("(I)I"));
        if (!getStreamVolume || env->ExceptionCheck()) break;
        volume = env->CallIntMethod(audioManager, getStreamVolume, 3);
        if (env->ExceptionCheck()) volume = -1;
    } while (false);

    if (env->ExceptionCheck()) env->ExceptionClear();
    return volume;
}
