#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>

class HttpClient {
public:
    std::string get(const std::string& url) const {
        // 用单引号包住 URL，并转义 URL 自带的单引号。
        std::string command = "curl --fail --silent --show-error --globoff -- '";
        for (char ch : url) {
            if (ch == '\'') {
                command += "'\\''";
            } else {
                command += ch;
            }
        }
        command += '\'';

        std::unique_ptr<std::FILE, decltype(&::pclose)> pipe(
            ::popen(command.c_str(), "r"), &::pclose);
        if (!pipe) {
            throw std::runtime_error("无法启动 curl");
        }

        std::string body;
        char buffer[4096];
        while (const auto bytes = std::fread(buffer, 1, sizeof(buffer), pipe.get())) {
            body.append(buffer, bytes);
        }

        const bool readFailed = std::ferror(pipe.get()) != 0;
        const int status = ::pclose(pipe.release());
        if (readFailed || status != 0) {
            throw std::runtime_error("获取网页失败");
        }

        return body;
    }
};