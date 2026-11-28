#include <exception>
#include <iostream>
#include <string>
using std::string;
using std::cout;

int trCount = 0;
int tdCount = 0;
string** table = nullptr;  

string** tablePrint = nullptr; 


string getPageSource(const string& url);
string extractTableContent (const string& html);
int getTrCount(const string& tableContent);
void printTable(); 
void freeTable() ;

void createTable(string html);

int main() {
    const string url = "https://docs.google.com/document/d/e/2PACX-1vSvM5gDlNvt7npYHhp_XfsJvuntUhq184By5xO_pA4b_gCWeXb6dM6ZxwN8rE6S4ghUsCj2VKR21oEP/pub";

    try {
        string html = getPageSource(url);
        string tableContent = extractTableContent (html);
        
        if (tableContent.empty()) {
            cout << "没有找到表格行\n";
        } else {
        //    cout << tableContent << '\n';
        }
        trCount = getTrCount(tableContent);
        tdCount = 3; // 假设每行有三列，分别是 x、字符、y。

        cout << "表格行数：" << trCount << '\n';
        cout << "表格列数：" << tdCount << '\n';

        createTable(tableContent);
        printTable(); 
        freeTable();

    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
}

string getPageSource(const string& url) {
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

string extractTableContent (const string& html) {

    string openingTag = "<tr ";
    auto first = html.find(openingTag);

    string closingTag = "</tr>";
    auto last = html.rfind(closingTag);

    if (first == string::npos || last == string::npos || last < first) {
        trCount = 0;
        tdCount = 0;
        return {};
    }

    string tableContent = html.substr(first, last - first + closingTag.size());

    return tableContent;
}

int getTrCount(const string& tableContent) {
    int count = 0;

    const string trTag = "<tr ";
    auto pos = tableContent.find(trTag);
    while (pos != string::npos) {
        ++count;
        pos = tableContent.find(trTag, pos + trTag.size());
    }
    return count;
}

// 使用你已有的全局变量 trCount 和 tdCount。
void createTable(string html) {

    if (trCount <= 1) {
        return;
    }
    if (tdCount < 3) {
        throw std::runtime_error("每行需要 x、字符、y 三列");
    }

    const string trEndTag = "</tr>";
    const string tdEndTag = "</td>";

    // 第一个 </tr> 结束表头，数据从下一行开始。
    const auto headerEnd = html.find(trEndTag);
    if (headerEnd == string::npos) {
        throw std::runtime_error("找不到表头的 </tr>");
    }

    const int dataRows = trCount - 1;
    auto rowStart = headerEnd + trEndTag.size();

    table = new string*[dataRows]{};

    try {
        for (int i = 0; i < dataRows; ++i) {
            const auto rowEnd = html.find(trEndTag, rowStart);
            if (rowEnd == string::npos) {
                throw std::runtime_error("找不到数据行的 </tr>");
            }

            table[i] = new string[tdCount];
            auto cellStart = rowStart;

            for (int j = 0; j < tdCount; ++j) {
                const auto cellEnd = html.find(tdEndTag, cellStart);
                if (cellEnd == string::npos || cellEnd >= rowEnd) {
                    throw std::runtime_error("这一行的单元格数量不足");
                }

                const auto spanStart = html.find("<span", cellStart);
                const auto spanOpenEnd = html.find('>', spanStart);
                const auto spanClose = html.find("</span>", spanOpenEnd);
                if (spanClose == string::npos || spanClose >= cellEnd) {
                    throw std::runtime_error("找不到该单元格的 <span> 内容");
                }

                table[i][j] = html.substr(
                    spanOpenEnd + 1, spanClose - spanOpenEnd - 1);

                cellStart = cellEnd + tdEndTag.size();
            }

            rowStart = rowEnd + trEndTag.size();
        }

    } catch (...) {
        freeTable();
        throw;
    }

}

void printTable() {
 // 根据最大坐标确定网格尺寸。
    int maxX = 0;
    int maxY = 0;

    for (int i = 0; i < trCount-1; ++i) {
        const int x = std::stoi(table[i][0]);
        const int y = std::stoi(table[i][2]);
        if (x < 0 || y < 0) {
            throw std::runtime_error("坐标必须是非负整数");
        }

        maxX = std::max(maxX, x);
        maxY = std::max(maxY, y);
    }

    const auto width = static_cast<std::size_t>(maxX) + 1;
    const auto height = static_cast<std::size_t>(maxY) + 1;
    std::vector<std::vector<string>> grid(height, std::vector<string>(width, " "));

    tablePrint = new string*[height]{};
    for (std::size_t i = 0; i < width; ++i) {
        tablePrint[i] = new string[width]{};
    }   
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            if (tablePrint[i][j].empty()) {
                tablePrint[i][j] = " ";
            }
        }
    }
    for (int i = 0; i < trCount-1; ++i) {
        const int x = std::stoi(table[i][0]);
        const int y = std::stoi(table[i][2]);
        tablePrint[y][x] = table[i][1];
    }  

    for (int i = 0; i < trCount-1; ++i) {
        const int x = std::stoi(table[i][0]);
        const int y = std::stoi(table[i][2]);
        grid[y][x] = table[i][1];
    }

    // 从上往下打印，每行从左往右。
    /*
    for (int y = maxY; y >= 0; --y) {
        for (const string& character : grid[y]) {
            std::cout << character;
        }
        std::cout << '\n';
    }
    */
    for (int y = maxY; y >= 0; --y) {
        for (int x = 0; x <= maxX; ++x) {
            std::cout << tablePrint[y][x];
        }
        std::cout << '\n';
    }
}

void freeTable() {
    if (table == nullptr) {
        return;
    }

    for (int i = 0; i < trCount-1; ++i) {
        delete[] table[i];
    }

    delete[] table;
    table = nullptr;
}
