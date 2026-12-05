#pragma once
#include <iostream>
#include <string>
#include <cctype>
using namespace std;

// Convert String to Lowercase
inline string toLower(string str){
    for(char &c : str){ c = tolower(c); }
    return str;
}

inline double enterPrice(double &price){
    do{
        cout<<"Enter Price: ";
        cin>>price;
    } while(price < 0);
    return price;
}
inline int enterShares(int &shares){
    do{
        cout<<"Enter Price: ";
        cin>>shares;
    } while(shares < 0);
    return shares;
}

// Custom Algorithm Functions
template <typename T>
inline T& minimum(const T& a, const T& b){
    return (a < b) ? a : b;
}
template <typename T>
inline void swapItems(T &a, T &b){
    T temp = a;
    a = b;
    b = temp;
}