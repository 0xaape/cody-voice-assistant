#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <fstream>
#include <string>
#include <windows.h>
#include <mmsystem.h>
#include "vosk_api.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "libvosk.lib")

using namespace std;

string botName = "Коди";
bool showLogs = true;
string zapretPath = "";
string soundsDir = "sounds\\";
string modelDir = "model";
string relaxUrl = "https://youtube.com";

string readRuLine() {
    wchar_t wbuf[256];
    DWORD read = 0;
    ReadConsoleW(GetStdHandle(STD_INPUT_HANDLE), wbuf, 255, &read, NULL);
    if (read >= 2) {
        wbuf[read - 2] = 0;
        char utf8buf[512];
        WideCharToMultiByte(CP_UTF8, 0, wbuf, -1, utf8buf, 512, NULL, NULL);
        return string(utf8buf);
    }
    return "";
}

void initPaths() {
    char buf[MAX_PATH];
    GetModuleFileNameA(NULL, buf, MAX_PATH);
    string exePath = buf;
    int pos = exePath.find_last_of("\\/");
    string exeDir = exePath.substr(0, pos + 1);
    string variants[] = { "", "cody_orig\\", "..\\", "..\\..\\", "..\\..\\cody_orig\\" };

    ifstream checkWork("sounds\\done.wav");
    if (checkWork.good()) {
        checkWork.close();
        soundsDir = "sounds\\";
        modelDir = "model";
        return;
    }
    for (int i = 0; i < 5; i++) {
        string testSound = exeDir + variants[i] + "sounds\\done.wav";
        ifstream f(testSound);
        if (f.good()) {
            f.close();
            soundsDir = exeDir + variants[i] + "sounds\\";
            modelDir = exeDir + variants[i] + "model";
            return;
        }
    }
}

void playAudio(string fileName) {
    string fullPath = soundsDir + fileName;
    ifstream check(fullPath);
    if (!check.good()) {
        cout << "[ОШИБКА] Нет файла: " << fullPath << endl;
        return;
    }
    check.close();
    char shortPath[MAX_PATH];
    GetShortPathNameA(fullPath.c_str(), shortPath, MAX_PATH);
    mciSendStringA("close my_snd", NULL, 0, NULL);
    string cmdOpen = string("open \"") + shortPath + "\" alias my_snd";
    MCIERROR err = mciSendStringA(cmdOpen.c_str(), NULL, 0, NULL);
    if (err != 0) {
        char errBuf[256];
        mciGetErrorStringA(err, errBuf, 256);
        cout << "[ОШИБКА MCI] " << errBuf << endl;
        return;
    }
    mciSendStringA("play my_snd wait", NULL, 0, NULL);
    mciSendStringA("close my_snd", NULL, 0, NULL);
}

void testAudio() {
    cout << "\n[ТЕСТ] Папка звуков: " << soundsDir << endl;
    playAudio("wait.wav");
    playAudio("done.wav");
    cout << "[ТЕСТ] Готово.\n" << endl;
}

void saveConfig() {
    ofstream f("cody_config.txt");
    f << botName << "\n" << (showLogs ? "1\n" : "0\n") << zapretPath << "\n";
    f.close();
}

void loadConfig() {
    ifstream f("cody_config.txt");
    if (f.is_open()) {
        string l1, l2, l3;
        getline(f, l1); getline(f, l2); getline(f, l3);
        if (l1 != "") botName = l1;
        if (l2 == "0") showLogs = false;
        if (l2 == "1") showLogs = true;
        zapretPath = l3;
        f.close();
    }
    else {
        saveConfig();
    }
}

string getTextFromJson(string json) {
    int start = json.find("\"text\" : \"");
    if (start == -1) return "";
    start += 10;
    int end = json.find("\"", start);
    if (end == -1) return "";
    return json.substr(start, end - start);
}

bool isMyName(string text) {
    string words[] = {
        "коди", "коде", "куди", "конде", "конди",
        "ходе", "ходи", "входе", "хотя", "куде",
        "кодя", "кади", "котик", "коды", "коду",
        "код", "годе", "годи", "костя", "коля",
        "по день", "входит", "ходит"
    };
    for (int i = 0; i < 23; i++) {
        if (text.find(words[i]) != -1) return true;
    }
    string lowerName = botName;
    for (int i = 0; i < lowerName.length(); i++) {
        if (lowerName[i] >= 'A' && lowerName[i] <= 'Z') lowerName[i] += 32;
    }
    return (text.find(lowerName) != -1);
}

void hideAllWindows() {
    if (showLogs) cout << "[БОТ] Сворачиваю окна..." << endl;
    playAudio("wait.wav");
    keybd_event(VK_LWIN, 0, 0, 0);
    keybd_event('D', 0, 0, 0);
    Sleep(50);
    keybd_event('D', 0, KEYEVENTF_KEYUP, 0);
    keybd_event(VK_LWIN, 0, KEYEVENTF_KEYUP, 0);
    playAudio("done.wav");
}

bool launchZapret() {
    if (zapretPath == "") {
        cout << "[ОШИБКА] Укажи путь к запрету в 3 пункте!" << endl;
        return false;
    }
    ifstream f(zapretPath);
    if (!f.good()) {
        cout << "[ОШИБКА] Файл не найден: " << zapretPath << endl;
        return false;
    }
    f.close();
    int slashPos = zapretPath.find_last_of("/\\");
    string folder = (slashPos != -1) ? zapretPath.substr(0, slashPos) : "";
    ShellExecuteA(NULL, "runas", zapretPath.c_str(), NULL, folder.c_str(), SW_MINIMIZE);
    return true;
}

void openYoutube() {
    if (showLogs) cout << "[БОТ] Запускаю YouTube..." << endl;
    playAudio("wait.wav");
    if (launchZapret()) Sleep(1500);
    ShellExecuteA(NULL, "open", "https://youtube.com", NULL, NULL, SW_SHOWNORMAL);
    playAudio("done.wav");
}

void startRelax() {
    if (showLogs) cout << "[БОТ] Включаю режим релакс..." << endl;
    playAudio("wait.wav");
    if (launchZapret()) Sleep(1500);
    ShellExecuteA(NULL, "open", relaxUrl.c_str(), NULL, NULL, SW_SHOWNORMAL);
    playAudio("done.wav");
}

void startVoiceControl() {
    vosk_set_log_level(-1);
    VoskModel* model = vosk_model_new(modelDir.c_str());
    if (model == NULL) {
        cout << "[ОШИБКА] Не нашел модель: " << modelDir << endl;
        return;
    }
    VoskRecognizer* rec = vosk_recognizer_new(model, 16000.0f);
    WAVEFORMATEX wf = { WAVE_FORMAT_PCM, 1, 16000, 32000, 2, 16, 0 };
    HWAVEIN mic;
    if (waveInOpen(&mic, 0, &wf, 0, 0, CALLBACK_NULL) != 0) {
        if (waveInOpen(&mic, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != 0) {
            cout << "[ОШИБКА] Микрофон не работает!" << endl;
            return;
        }
    }
    WAVEHDR headers[4];
    static char buffers[4][4096];
    for (int i = 0; i < 4; i++) {
        ZeroMemory(&headers[i], sizeof(WAVEHDR));
        headers[i].lpData = buffers[i];
        headers[i].dwBufferLength = 4096;
        waveInPrepareHeader(mic, &headers[i], sizeof(WAVEHDR));
        waveInAddBuffer(mic, &headers[i], sizeof(WAVEHDR));
    }
    waveInStart(mic);
    cout << "[МИКРОФОН] Слушаю! Зови меня: " << botName << endl;
    playAudio("done.wav");

    while (true) {
        for (int i = 0; i < 4; i++) {
            if (headers[i].dwFlags & WHDR_DONE) {
                if (vosk_recognizer_accept_waveform(rec, headers[i].lpData, headers[i].dwBytesRecorded) == 1) {
                    string text = getTextFromJson(vosk_recognizer_result(rec));
                    if (text != "") {
                        if (showLogs) cout << "[УСЛЫШАЛ] " << text << endl;
                        if (text.find("релакс") != -1 || text.find("ривас") != -1 || text.find("ревас") != -1 || text.find("пилатес") != -1 || text.find("и вас") != -1) {
                            startRelax();
                        }
                        else if (isMyName(text)) {
                            if (text.find("сверни") != -1 || text.find("окна") != -1 || text.find("скрой") != -1) hideAllWindows();
                            else if (text.find("запрет") != -1 || text.find("обход") != -1 || text.find("запер") != -1) { playAudio("wait.wav"); if (launchZapret()) playAudio("done.wav"); }
                            else if (text.find("ютуб") != -1 || text.find("еду") != -1 || text.find("юту") != -1 || text.find("туб") != -1 || text.find("открой") != -1) openYoutube();
                            else if (text.find("покажись") != -1 || text.find("консоль") != -1) { playAudio("wait.wav"); ShowWindow(GetConsoleWindow(), SW_RESTORE); playAudio("done.wav"); }
                            else if (text.find("спрячься") != -1 || text.find("скройся") != -1) { playAudio("wait.wav"); ShowWindow(GetConsoleWindow(), SW_MINIMIZE); playAudio("done.wav"); }
                            else if (text.find("выход") != -1 || text.find("стоп") != -1 || text.find("хватит") != -1 || text.find("в их") != -1) {
                                playAudio("wait.wav");
                                waveInStop(mic); waveInClose(mic);
                                vosk_recognizer_free(rec); vosk_model_free(model);
                                playAudio("done.wav");
                                return;
                            }
                        }
                    }
                }
                waveInAddBuffer(mic, &headers[i], sizeof(WAVEHDR));
            }
        }
        Sleep(10);
    }
}

int main() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
    initPaths();
    loadConfig();
    int choice = -1;
    while (choice != 0) {
        cout << "\n=== МЕНЮ (" << botName << ") ===\n1. Поменять имя бота\n2. Показывать логи (" << (showLogs ? "ДА" : "НЕТ") << ")\n3. Указать путь к zapret (" << zapretPath << ")\n4. Запустить YouTube + обход\n5. Запустить только Zapret\n6. Включить режим Релакс\n7. Включить голосовое управление\n8. Тест звука\n0. Выход\nВыбор: ";
        cin >> choice;
        cin.ignore();
        if (choice == 1) {
            cout << "Новое имя: ";
            string n = readRuLine();
            if (n != "") { botName = n; saveConfig(); playAudio("done.wav"); }
        }
        else if (choice == 2) {
            showLogs = !showLogs; saveConfig(); playAudio("done.wav");
        }
        else if (choice == 3) {
            cout << "Путь к .bat файлу: ";
            string p = readRuLine();
            if (p != "") {
                if (p.length() > 2 && p[0] == '"') p = p.substr(1, p.length() - 2);
                zapretPath = p; saveConfig(); playAudio("done.wav");
            }
        }
        else if (choice == 4) openYoutube();
        else if (choice == 5) { playAudio("wait.wav"); if (launchZapret()) playAudio("done.wav"); }
        else if (choice == 6) startRelax();
        else if (choice == 7) startVoiceControl();
        else if (choice == 8) testAudio();
    }
    return 0;
}
