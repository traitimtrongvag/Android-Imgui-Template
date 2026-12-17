//
// Created by letha on 9/9/2021.
//

#ifndef IMGUIANDROID_FILEWRAPPER_H
#define IMGUIANDROID_FILEWRAPPER_H
#include "../../Includes/ScopedJniEnv.h"
class File
{
public:
    File(std::string path)
    {
        ScopedJniEnv jni;
        auto env = jni.get();
        if (!env) return;

        auto context_class = env->FindClass("android/content/Context");
        auto file_class = env->FindClass("java/io/File");
        if (!context_class || !file_class || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return;
        }
        auto get_files_dir_method = env->GetMethodID(context_class, "getFilesDir", "()Ljava/io/File;");
        auto file_get_path = env->GetMethodID(file_class, "getAbsolutePath", "()Ljava/lang/String;");
        if (!get_files_dir_method || !file_get_path || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return;
        }

        auto context = getGlobalContext(env);
        if (!context) return;
        auto file_object = env->CallObjectMethod(context, get_files_dir_method);
        if (!file_object || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return;
        }
        auto jpath = (jstring) env->CallObjectMethod(file_object, file_get_path);
        if (!jpath || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return;
        }
        const char* path_chars = env->GetStringUTFChars(jpath, nullptr);
        if (!path_chars || env->ExceptionCheck()) {
            if (env->ExceptionCheck()) env->ExceptionClear();
            return;
        }

        this->path = std::string(path_chars) + "/" + path;
        env->ReleaseStringUTFChars(jpath, path_chars);
    }
    bool file_exists()
    {
        if (access(path.c_str(), F_OK) == -1)
            return false;

        return true;
    }
    std::string read_content()
    {
        const std::ifstream input_stream(path, std::ios_base::binary);

        if (input_stream.fail()) {
            throw std::runtime_error("Failed to open file");
        }

        std::stringstream buffer;
        buffer << input_stream.rdbuf();

        return buffer.str();
    }
    std::ifstream get_stream()
    {
        return std::ifstream(path);
    }
    void write_text(std::string content)
    {

        std::ofstream fs(path.c_str());
        if (!fs.is_open()) {

            fs.open(path.c_str(), std::ios::out);
        }
        fs << content;

    }
    int write_text(const char* content, bool force = false)
    {
        FILE* file = fopen(path.c_str(),force ? "w+" : "wx");
        int wrote;
        if (file != NULL)
        {
            fputs(content, file);
            wrote = fflush(file);


            fclose(file);
        }
        return wrote;
    }
private:
    std::string path;
};
#endif //IMGUIANDROID_FILEWRAPPER_H
