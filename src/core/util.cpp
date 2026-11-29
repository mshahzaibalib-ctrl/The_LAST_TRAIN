#include "util.h"
#include <iostream>
#include <cstring>
#include <cctype>

// Keep a number between a minimum and a maximum
int clampInt(int val, int minVal, int maxVal)
{
    if (val < minVal) return minVal;
    if (val > maxVal) return maxVal;
    return val;
}

// Remove spaces/newlines from the start and end of a C-string
void trimWhitespace(char* str)
{
    if (str == nullptr) return;

    int start = 0;
    while (str[start] != '\0' && isspace((unsigned char)str[start]))
        start++;

    int end = (int)strlen(str) - 1;
    while (end >= start && isspace((unsigned char)str[end]))
        end--;

    int len = end - start + 1;
    for (int i = 0; i < len; i++)
        str[i] = str[start + i];
    str[len > 0 ? len : 0] = '\0';
}

// True if both C-strings are exactly the same
bool stringEquals(const char* a, const char* b)
{
    if (a == nullptr || b == nullptr) return false;
    return strcmp(a, b) == 0;
}

// Print a title between two lines
void printHeader(const char* title)
{
    std::cout << "\n========================================\n";
    std::cout << "  " << title << "\n";
    std::cout << "========================================\n";
}

// Simple "clear screen" that works everywhere (just blank lines)
void clearScreen()
{
    for (int i = 0; i < 30; i++)
        std::cout << "\n";
}   
