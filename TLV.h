#pragma once
#include <vector>
#include <gsl/gsl>
using namespace std;

class TLV {
public:
    TLV();
    TLV(const unsigned char tag, const vector<unsigned char>& data);
    // Пакет, разобранный из сети: тип span сам несёт границу буфера,
    // чтение за пределами данных исключено (GSL, этап 4 из ANALYSIS.md)
    TLV(gsl::span<const unsigned char> raw_data);

    void getData(vector<unsigned char>& res) const;
    unsigned short getFullLength() const;
    void getPacket(vector<unsigned char>& res) const;
private:
    unsigned char tag;
    unsigned short length;
    vector<unsigned char> data;
};
