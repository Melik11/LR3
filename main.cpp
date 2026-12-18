#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <cstdint>
#include <string>
using namespace std;

const int rate = 44100;

#pragma pack(push, 1)
struct WavHeader {
    char chunkId[4] = {'R','I','F','F'};
    uint32_t chunkSize;
    char format[4] = {'W','A','V','E'};
    char subchunk1Id[4] = {'f','m','t',' '};
    uint32_t subchunk1Size = 16;
    uint16_t audioFormat = 1;
    uint16_t numChannels = 1;
    uint32_t sampleRate = rate;
    uint32_t byteRate = rate * 2;
    uint16_t blockAlign = 2;
    uint16_t bitsPerSample = 16;
    char subchunk2Id[4] = {'d','a','t','a'};
    uint32_t subchunk2Size;
};
#pragma pack(pop)

bool write_wav(string name, const vector<int16_t>& data) {
    ofstream file(name, ios::binary);
    if (!file) return false;

    WavHeader h;
    h.subchunk2Size = data.size() * 2;
    h.chunkSize = 36 + h.subchunk2Size;

    file.write((const char*)&h, sizeof(h));
    file.write((const char*)data.data(), h.subchunk2Size);
    file.close();
    return !file.fail();
}

bool read_wav(string name, vector<int16_t>& data) {
    ifstream file(name, ios::binary);
    WavHeader h;
    file.read((char*)&h, sizeof(h));
    if (!file) return false;

    if (string(h.chunkId, 4) != "RIFF") return false;
    if (string(h.format, 4) != "WAVE") return false;
    if (string(h.subchunk1Id, 4) != "fmt ") return false;
    if (string(h.subchunk2Id, 4) != "data") return false;

    if (h.audioFormat != 1 || h.numChannels != 1) return false;
    if (h.bitsPerSample != 16 || h.sampleRate != rate) return false;
    if (h.subchunk2Size % 2 != 0) return false;


    data.resize(h.subchunk2Size / 2);
    file.read((char*)data.data(), h.subchunk2Size);
    return !file.fail();
}


int16_t clamp(double x) {
    if (x > 32767) return 32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

vector<int16_t> make_sine(double freq, double seconds, double amp) {
    const double pi = 3.141592653589793;
    int n = (int)(rate * seconds);
    vector<int16_t> data(n);
    for (int i = 0; i < n; i++) {
        double x = 32767 * amp * sin(2 * pi * freq * i / rate);
        data[i] = clamp(x);
    }
    return data;
}

void change_volume(vector<int16_t>& data, double k) {
    for (size_t i = 0; i < data.size(); i++) {
        data[i] = clamp(data[i] * k);
    }
}

vector<int16_t> echo(const vector<int16_t>& data, double k, size_t D) {
    vector<int16_t> result = data;
    result.resize(data.size() + D, 0); 

    for (size_t i = D; i < result.size(); i++) {
        result[i] = clamp(result[i] + k * data[i - D]);
    }
    return result;
}

int main() {
    vector<int16_t> data;
    string choice;
    cout << "1 - Создать тон 440 Гц\n2 - Взять музыку из track.wav\n";
    cout << "Введите 1 или 2 и нажмите Enter: ";
    getline(cin, choice);

    if (choice == "1") {
        data = make_sine(440, 2, 0.6);
    } else if (choice == "2") {
        if (!read_wav("track.wav", data) && !read_wav("../track.wav", data))
            return 1;
    } else {
        cout << "Нужно выбрать 1 или 2.\n";
        return 1;
    }

    if (!write_wav("input.wav", data)) return 1;
    cout << "input.wav готов. Enter - сделать тише.";
    cin.get();

    if (!read_wav("input.wav", data)) return 1;
    change_volume(data, 0.5);
    if (!write_wav("volume.wav", data)) return 1;
    cout << "\nvolume.wav готов. Enter - добавить эхо.";
    cin.get();

    int D = rate / 4;
    vector<int16_t> result = echo(data, 0.5, D);
    if (!write_wav("output.wav", result)) return 1;
    cout << "\noutput.wav готов. Задержка эха 0,25 с.\n";
    return 0;
}
