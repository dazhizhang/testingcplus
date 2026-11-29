#include <exception>
#include <iostream>
#include <string>
using std::string;
using std::cout;
using std::exception;
using std::stoi;
using std::max;

// This is the raw data.
string** tableRawData = nullptr;  
// The number of rows must be determined dynamically from the source data.
int trCount = 0;
// each row has three columns: the x-coordinate, the character, and the y-coordinate. 
int tdCount = 3;  

// This is the output grid. Use the y-coordinate as the first index of the 2D array and the x-coordinate as the second. 
// Print the rows in descending order of y, starting with the highest y-coordinate.
string** characterGrid = nullptr; 

// Get the raw HTML of the web page.
string getPageSource(const string& url);

// Extract the table's HTML from the web page.
string extractTableContent (const string& html);

// Get the number of data rows in the table.
int getTrCount(const string& tableContent);
void createRawTable(const string& tableContent);
void printTable(); 
void freeTable();

int main() {
    const string url = "https://docs.google.com/document/d/e/2PACX-1vSvM5gDlNvt7npYHhp_XfsJvuntUhq184By5xO_pA4b_gCWeXb6dM6ZxwN8rE6S4ghUsCj2VKR21oEP/pub";

    try {
        string html = getPageSource(url);
        string tableContent = extractTableContent (html);
        
        if (tableContent.empty()) {
            cout << "no table found\n";
        } else {
        //    cout << tableContent << '\n';
        }

        createRawTable(tableContent);
        printTable(); 
        freeTable();

    } catch (const exception& error) {
        cout << error.what() << '\n';
        return 1;
    }

    return 0;
}

string getPageSource(const string& url) {
    string command = "curl -sS '" + url + "'";
    string body;
    char buffer[4096];

    FILE* fp = popen(command.c_str(), "r");
    if (fp == nullptr) {
        return {};
    }

    while (std::fgets(buffer, sizeof(buffer), fp) != nullptr) {
        body = body + buffer;
    }

    int status = pclose(fp);
    if (status != 0) {
        return {};
    }

    return body;
}

string extractTableContent (const string& html) {

    string openingTag = "<tr ";
    string::size_type first = html.find(openingTag);

    string closingTag = "</tr>";
    string::size_type last = html.rfind(closingTag);

    if (first == string::npos || last == string::npos || last < first) {
        return {};
    }

    string tableContent = html.substr(first, last - first + closingTag.size());

    return tableContent;
}

int getTrCount(const string& tableContent) {
    int count = 0;

    const string trTag = "<tr ";
    string::size_type pos = tableContent.find(trTag);
    while (pos != string::npos) {
        count = count + 1;
        pos = tableContent.find(trTag, pos + trTag.size());
    }
    return count;
}

void createRawTable(const string& tableContent) {
    trCount = getTrCount(tableContent);

    if (trCount <= 1) {
        return;
    }

    const string trEndTag = "</tr>";
    const string tdEndTag = "</td>";

    const string::size_type headerEnd = tableContent.find(trEndTag);

    // The first </tr> closes the header row. The data starts on the next row.
    const int dataRows = trCount - 1;
    string::size_type rowStart = headerEnd + trEndTag.size();

    // An array of row pointers. Each row stores the data enclosed by one <tr>...</tr> pair.
    tableRawData = new string*[dataRows]{};

    try {
        for (int i = 0; i < dataRows; ++i) {
            
            tableRawData[i] = new string[tdCount];
            string::size_type cellStart = rowStart;

            // every row
            const string::size_type rowEnd = tableContent.find(trEndTag, rowStart);
            for (int j = 0; j < tdCount; ++j) {
                // every cell
                const string::size_type cellEnd = tableContent.find(tdEndTag, cellStart);
                // find content inside of the cell 
                const string::size_type spanStart = tableContent.find("<span", cellStart);
                const string::size_type spanOpenEnd = tableContent.find('>', spanStart);
                const string::size_type spanClose = tableContent.find("</span>", spanOpenEnd);
                // get content inside of the cell and store it in the array
                // which is the substring between the closing '>' of the opening <span> tag and the opening '<' of the closing </span> tag.
                tableRawData[i][j] = tableContent.substr(spanOpenEnd + 1, spanClose - spanOpenEnd - 1);
                // move to the next cell
                cellStart = cellEnd + tdEndTag.size();
            }
            // move to the next row
            rowStart = rowEnd + trEndTag.size();
        }
    } catch (...) {
        freeTable();
        throw;
    }
}

void printTable() {

 // Determine the grid dimensions from the maximum x and y coordinates.
    int maxX = 0;
    int maxY = 0;

    for (int i = 0; i < trCount-1; ++i) {
        const int x = stoi(tableRawData[i][0]);
        const int y = stoi(tableRawData[i][2]);
        if (x < 0 || y < 0) {
            throw std::runtime_error("Coordinates must be non-negative integers");
        }

        maxX = max(maxX, x);
        maxY = max(maxY, y);
    }

    const int width = maxX + 1;
    const int height = maxY + 1;

    characterGrid = new string*[height]{};
    for (int i = 0; i < width; ++i) {
        characterGrid[i] = new string[width]{};
    }   
    for (int i = 0; i < height; ++i) {
        for (int j = 0; j < width; ++j) {
            if (characterGrid[i][j].empty()) {
                characterGrid[i][j] = " ";
            }
        }
    }

    for (int i = 0; i < trCount-1; ++i) {
        const int x = stoi(tableRawData[i][0]);
        const int y = stoi(tableRawData[i][2]);
        characterGrid[y][x] = tableRawData[i][1];
    }  

    for (int y = maxY; y >= 0; --y) {
        for (int x = 0; x <= maxX; ++x) {
            cout << characterGrid[y][x];
        }
        cout << '\n';
    }
}

void freeTable() {
    // release tableRawData
    if (tableRawData == nullptr) {
        return;
    }

    for (int i = 0; i < trCount-1; ++i) {
        delete[] tableRawData[i];
    }

    delete[] tableRawData;
    tableRawData = nullptr;

    // release characterGrid
    if (characterGrid == nullptr) {
        return;
    }

    for (int i = 0; i < trCount-1; ++i) {
        delete[] characterGrid[i];
    }

    delete[] characterGrid;
    characterGrid = nullptr;
}
