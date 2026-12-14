#ifndef TEXT_H
#define TEXT_H

#include <cctype>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>
using namespace std;

inline string trimText(const string& text) {
    size_t start = 0;
    size_t end = text.size();
    while (start < end && isspace((unsigned char)text[start])) start++;
    while (end > start && isspace((unsigned char)text[end - 1])) end--;
    return text.substr(start, end - start);
}

inline string toLowerText(string text) {
    for (size_t i = 0; i < text.size(); i++) text[i] = (char)tolower((unsigned char)text[i]);
    return text;
}

inline string toUpperText(string text) {
    for (size_t i = 0; i < text.size(); i++) text[i] = (char)toupper((unsigned char)text[i]);
    return text;
}

inline string cleanText(string text) {
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '\t' || text[i] == '\n' || text[i] == '\r') text[i] = ' ';
    }
    return trimText(text);
}

inline string urlDecode(const string& text, bool plusIsSpace) {
    string result;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '+' && plusIsSpace) {
            result += ' ';
        } else if (text[i] == '%' && i + 2 < text.size() &&
                   isxdigit((unsigned char)text[i + 1]) && isxdigit((unsigned char)text[i + 2])) {
            char digits[3] = { text[i + 1], text[i + 2], 0 };
            result += (char)strtol(digits, 0, 16);
            i += 2;
        } else {
            result += text[i];
        }
    }
    return result;
}

inline map<string, string> parseForm(const string& text) {
    map<string, string> values;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find('&', start);
        if (end == string::npos) end = text.size();
        string pair = text.substr(start, end - start);
        if (!pair.empty()) {
            size_t equals = pair.find('=');
            if (equals == string::npos) {
                values[urlDecode(pair, true)] = "";
            } else {
                values[urlDecode(pair.substr(0, equals), true)] = urlDecode(pair.substr(equals + 1), true);
            }
        }
        start = end + 1;
    }
    return values;
}

#endif
