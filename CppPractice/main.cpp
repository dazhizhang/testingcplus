#include "http_client.hpp"
#include <exception>
#include <iostream>
#include <string>
using std::string;
using std::cout;

static int trCount = 0;
static int tdCount = 0;

static string extractTableRows(const string& html);
void createTable(string html);

int main() {
    const string url = "https://docs.google.com/document/d/e/2PACX-1vSvM5gDlNvt7npYHhp_XfsJvuntUhq184By5xO_pA4b_gCWeXb6dM6ZxwN8rE6S4ghUsCj2VKR21oEP/pub";

    try {
        HttpClient http;
        string html = http.get(url);
        string rows = extractTableRows(html);

        cout << "表格行数：" << trCount << '\n';
        cout << "表格列数：" << tdCount << '\n';

        createTable(rows);
        
        if (rows.empty()) {
            cout << "没有找到表格行\n";
        } else {
            cout << rows << '\n';
        }


    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }

    return 0;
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
    string** table = new string*[dataRows]{};

    const auto freeTable = [table, dataRows] {
        for (int i = 0; i < dataRows; ++i) {
            delete[] table[i];
        }
        delete[] table;
    };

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

        // 根据最大坐标确定网格尺寸。
        int maxX = 0;
        int maxY = 0;

        for (int i = 0; i < dataRows; ++i) {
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

        for (int i = 0; i < dataRows; ++i) {
            const int x = std::stoi(table[i][0]);
            const int y = std::stoi(table[i][2]);
            grid[y][x] = table[i][1];
        }

        // 从上往下打印，每行从左往右。
        for (int y = maxY; y >= 0; --y) {
            for (const string& character : grid[y]) {
                std::cout << character;
            }
            std::cout << '\n';
        }
    } catch (...) {
        freeTable();
        throw;
    }

    freeTable();
}

static string extractTableRows(const string& html) {
    auto first = html.find("<tr");

    // 跳过 <track> 等同样以 <tr 开头的标签。
    while (first != string::npos) {
        const auto next = first + 3;
        if (next < html.size() &&
            (html[next] == '>' ||
             std::isspace(static_cast<unsigned char>(html[next])))) {
            break;
        }
        first = html.find("<tr", next);
    }

    const string closingTag = "</tr>";
    const auto last = html.rfind(closingTag);

    if (first == string::npos || last == string::npos || last < first) {
        trCount = 0;
        tdCount = 0;
        return {};
    }

    string rows = html.substr(first, last - first + closingTag.size());

    int count = 0;
    for (auto pos = rows.find(closingTag); pos != string::npos;
         pos = rows.find(closingTag, pos + closingTag.size())) {
        ++count;
    }

    const string firstRow = rows.substr(0, rows.find(closingTag));
    const string tdClosingTag = "</td>";

    int cells = 0;
    for (auto pos = firstRow.find(tdClosingTag); pos != string::npos;
         pos = firstRow.find(tdClosingTag, pos + tdClosingTag.size())) {
        ++cells;
    }

    trCount = count;
    tdCount = cells;
    return rows;
}