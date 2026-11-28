#include <regex>
#include <string>

class Page {
public:
    static std::string extractTableRows(const std::string& html) {
        static const std::regex rowPattern(
            R"(<tr(?:\s(?:[^>"']|"[^"]*"|'[^']*')*)?>([\s\S]*?)</tr\s*>)",
            std::regex_constants::icase);

        std::string rows;
        const std::sregex_iterator end;
        for (auto it = std::sregex_iterator(html.begin(), html.end(), rowPattern);
             it != end; ++it) {
            rows += it->str(1);
            rows += '\n';
        }
        return rows;
    }
};