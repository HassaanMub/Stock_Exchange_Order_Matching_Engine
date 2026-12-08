#pragma once
#include <iostream>
#include <string>
#include <cctype>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <cstdlib>
using namespace std;

// Convert String to Lowercase
inline string toLower(string str){
    for(char &c : str){ c = tolower(c); }
    return str;
}

// Remove leading/trailing whitespace Helper Function
inline string trimString(const string &s){
    size_t start = 0, end = s.size();
    while(start < end && isspace(static_cast<unsigned char>(s[start]))) start++;
    while(end > start && isspace(static_cast<unsigned char>(s[end - 1]))) end--;
    return s.substr(start, end - start);
}

// Numeric Input Validation
inline int readInt(const string &prompt,
                   int minVal = numeric_limits<int>::min(),
                   int maxVal = numeric_limits<int>::max()){
    string line;
    while(true){
        cout << prompt;
        if(!getline(cin, line)) throw runtime_error("Input stream closed");
        line = trimString(line);
        if(line.empty()){
            cout << "Input cannot be empty.\n";
            continue;
        }
        try{
            size_t pos = 0;
            int value = stoi(line, &pos);
            if(pos != line.size()){
                cout << "Please enter a valid whole number.\n";
                continue;
            }
            if(value < minVal || value > maxVal){
                cout << "Value must be between " << minVal << " and " << maxVal << ".\n";
                continue;
            }
            return value;
        } catch(const exception&){
            cout << "Please enter a valid whole number.\n";
        }
    }
}

// Double Input Validation
inline double readDouble(const string &prompt,
                         double minVal = -numeric_limits<double>::max(),
                         double maxVal = numeric_limits<double>::max()){
    string line;
    while(true){
        cout << prompt;
        if(!getline(cin, line)) throw runtime_error("Input stream closed");
        line = trimString(line);
        if(line.empty()){
            cout << "Input cannot be empty.\n";
            continue;
        }
        try{
            size_t pos = 0;
            double value = stod(line, &pos);
            if(pos != line.size() || !isfinite(value)){   // rejects "12abc", "nan", "inf"
                cout << "Please enter a valid number.\n";
                continue;
            }
            if(value < minVal || value > maxVal){
                cout << "Value must be between " << minVal << " and " << maxVal << ".\n";
                continue;
            }
            return value;
        } catch(const exception&){
            cout << "Please enter a valid number.\n";
        }
    }
}

// Round to the 4 decimals that FileHandler saves, so the value survives a reload
inline double roundTo4(double v){ 
    return round(v * 10000.0) / 10000.0;
}

// Price must be > 0 (minimum 0.0001 = smallest saved value)
inline double enterPrice(double &price){
    price = roundTo4(readDouble("Enter Price: ", 0.0001, 1000000.0));
    return price;
}

// Shares must be at least 1
inline int enterShares(int &shares){
    shares = readInt("Enter Shares: ", 1, 1000000);
    return shares;
}

// Money amounts for deposit/withdraw
inline double enterAmount(const string &prompt){
    return roundTo4(readDouble(prompt, 0.0001, 1000000000.0));
}

// Custom Minimum Functions
template <typename T>
inline T minimum(const T a, const T b){
    return (a < b)? a : b;
}
// Custom Swap Function
template <typename T>
inline void swapItems(T &a, T &b){
    T temp = a;
    a = b;
    b = temp;
}

// Generate Salt Function
inline unsigned long long generateSalt() {
    unsigned long long s = 0;
    for(int i = 0; i < 4; i++){
        s = (s << 16) | (rand() & 0xFFFF);
    }
    return s;
}
// Hash Function (FNV-1a Hash)
inline string hashPassword(const string &password, unsigned long long salt){
    string input = to_string(salt) + ":" + password;
    unsigned long long h = 14695981039346656037ULL;
    for(size_t i = 0; i < input.size(); i++){
        h ^= static_cast<unsigned char>(input[i]);
        h *= 1099511628211ULL;
    }
    return to_string(h);
}