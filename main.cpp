#include <iostream>
#include <fstream>
#include <string>
#include <cctype>
#include <windows.h>

using namespace std;

string GLOBAL_TEXT;

void rus() {
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
}

string vvod() {
    HANDLE hStdin = GetStdHandle(STD_INPUT_HANDLE);
    wchar_t buf[4096];
    DWORD read = 0;
    if (!ReadConsoleW(hStdin, buf, 4096, &read, NULL)) {
        return "";
    }
    while (read > 0 && (buf[read-1] == L'\n' || buf[read-1] == L'\r')) {
        read--;
    }
    buf[read] = L'\0';
    int len = WideCharToMultiByte(CP_UTF8, 0, buf, read, NULL, 0, NULL, NULL);
    if (len == 0) return "";
    string result(len, 0);
    WideCharToMultiByte(CP_UTF8, 0, buf, read, &result[0], len, NULL, NULL);
    return result;
}

string trim_all(const string& s) {
    size_t start = s.find_first_not_of(" \t\n\r");
    if (start == string::npos) return "";
    size_t end = s.find_last_not_of(" \t\n\r");
    return s.substr(start, end - start + 1);
}

// Оставляет только старый trim для простых случаев (без \n)
string trim_simple(string s) {
    size_t a = s.find_first_not_of(" \t\r");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r");
    return s.substr(a, b - a + 1);
}

bool raz(char c) {
    return (c == ' ' || c == ',' || c == '.' || c == '!' || c == '?' ||
            c == ';' || c == ':' || c == '\t' || c == '\n' || c == '\r' ||
            c == '(' || c == ')' || c == '"' || c == '-');
}

bool konspredl(char c) {
    return (c == '.' || c == '!' || c == '?');
}

struct dan {
    string text;
    string path;
    int words;
    int sents;
    int paras;
    int chars;
};

bool zagryzka(dan &d, string p) {
    d.path = p;
    ifstream f(p.c_str());
    if (!f.is_open()) {
        cout << "Не открывается: " << p << endl;
        return false;
    }
    string line;
    d.text = "";
    while (getline(f, line)) {
        d.text += line + "\n";
    }
    f.close();
    if (d.text.empty()) {
        cout << "Файл пустой" << endl;
        return false;
    }
    if (d.text.size() >= 3 &&
        (unsigned char)d.text[0] == 0xEF &&
        (unsigned char)d.text[1] == 0xBB &&
        (unsigned char)d.text[2] == 0xBF) {
        d.text.erase(0, 3);
    }
    GLOBAL_TEXT = d.text;
    return true;
}

string lower(string s) {
    for (size_t i = 0; i < s.length(); ) {
        if (i + 1 < s.length() && (unsigned char)s[i] == 0xD0) {
            unsigned char next = s[i+1];
            if (next >= 0x90 && next <= 0x9F) {
                s[i+1] = next + 0x20;
            }
            else if (next >= 0xA0 && next <= 0xAF) {
                s[i+1] = next - 0x20;
            }
            i += 2;
        }
        else {
            if (s[i] >= 'A' && s[i] <= 'Z') s[i] += 32;
            i++;
        }
    }
    return s;
}

bool slovo_v_stroke(const string& str, const string& slovo) {
    string slovo2 = lower(slovo);
    string tmp = "";
    for (size_t i = 0; i < str.length(); i++) {
        char ch = str[i];
        if (raz(ch) || ch == '\n' || ch == '\r') {
            if (!tmp.empty()) {
                if (lower(tmp) == slovo2) return true;
                tmp = "";
            }
        } else {
            tmp += ch;
        }
    }
    if (!tmp.empty() && lower(tmp) == slovo2) return true;
    return false;
}

void anlz(dan &d) {
    if (d.text.empty()) return;

    int ch = 0;
    for (size_t i = 0; i < d.text.size(); i++) {
        if (d.text[i] != '\r' && d.text[i] != '\n') ch++;
    }
    d.chars = ch;

    int p = 0;
    bool in_p = false;
    for (size_t i = 0; i < d.text.size(); i++) {
        if (d.text[i] == '\n') {
            if (in_p) {
                p++;
                in_p = false;
            }
        } else if (d.text[i] != '\r') {
            if (!in_p) in_p = true;
        }
    }
    if (in_p) p++;
    d.paras = p;

    d.words = 0;
    d.sents = 0;
    bool in_w = false;
    bool in_s = false;

    for (size_t i = 0; i < d.text.length(); i++) {
        char c = d.text[i];
        if (raz(c) || c == '\n' || c == '\r') {
            if (in_w) {
                d.words++;
                in_w = false;
            }
        } else {
            if (!in_w) in_w = true;
        }

        if (konspredl(c)) {
            if (in_s) {
                d.sents++;
                in_s = false;
            }
        } else if (!isspace((unsigned char)c) && c != '\n' && c != '\r') {
            if (!in_s) in_s = true;
        }
    }

    if (in_w) d.words++;
    if (in_s) d.sents++;
}

string* poisk(dan &d, string sl, int maxn, int &cnt) {
    string sl2 = lower(sl);
    string* res = nullptr;
    cnt = 0;
    int cap = 0;
    string cur;

    for (size_t i = 0; i < d.text.length(); i++) {
        char ch = d.text[i];
        cur += ch;

        if (konspredl(ch)) {
            string clean = trim_all(cur);  // Удаляем все пробельные символы по краям
            if (slovo_v_stroke(clean, sl)) {
                if (cnt >= cap) {
                    int newcap = (cap == 0) ? 10 : cap * 2;
                    string* tmp = new string[newcap];
                    for (int k = 0; k < cnt; k++) tmp[k] = res[k];
                    delete[] res;
                    res = tmp;
                    cap = newcap;
                }
                res[cnt] = clean;
                cnt++;
                if (maxn > 0 && cnt >= maxn) break;
            }
            cur = "";
        }
    }
    return res;
}

int kol(dan &d, string sl) {
    string sl2 = lower(sl);
    int cnt = 0;
    string tmp = "";

    for (size_t i = 0; i < d.text.length(); i++) {
        char ch = d.text[i];
        if (raz(ch) || ch == '\n' || ch == '\r') {
            if (!tmp.empty()) {
                if (lower(tmp) == sl2) cnt++;
                tmp = "";
            }
        } else {
            tmp += ch;
        }
    }

    if (!tmp.empty() && lower(tmp) == sl2) cnt++;
    return cnt;
}

string stol() {
    char* u = getenv("USERPROFILE");
    return string(u) + "\\Desktop\\";
}

int main() {
    rus();

    cout << "\nТекстовый анализатор" << endl;
    cout << "-------------------";

    dan d;
    d.text = "";
    d.path = "";
    d.words = d.sents = d.paras = d.chars = 0;
    string name;

    cout << "\nВведите имя файла (например, text.txt): ";
    name = vvod();

    string full = stol() + name;
    if (!zagryzka(d, full)) {
        cout << "\nФайл не найден на рабочем столе: " << full << endl;
        cout << "Введите полный путь: ";
        full = vvod();
        if (!zagryzka(d, full)) {
            cout << "Не открыть файл." << endl;
            cout << "Enter...";
            cin.get();
            return 1;
        }
    }

    anlz(d);

    cout << "\n--- Статистика ---" << endl;
    cout << "Файл: " << d.path << endl;
    cout << "Символов: " << d.chars << endl;
    cout << "Слов: " << d.words << endl;
    cout << "Предложений: " << d.sents << endl;
    cout << "Абзацев: " << d.paras << endl;
    cout << "-----------------" << endl;

    while (true) {
        string word, ch;
        int maxn;

        cout << "\n--- Поиск ---" << endl;
        cout << "Введите слово (или 'exit'): ";
        word = vvod();
        word = trim_simple(word);

        if (word == "exit") break;
        if (word.empty()) {
            cout << "Слово не пустое" << endl;
            continue;
        }

        while (true) {
            cout << "\nСколько показать предложений?" << endl;
            cout << " 0  - все" << endl;
            cout << " -1 - только цифры (статистика)" << endl;
            cout << " N  - кол-во предложений (напиши цифру >0)" << endl;
            cout << "Выбор: ";
            ch = vvod();

            bool bad = false;
            for (size_t i = 0; i < ch.length(); i++) {
                if (!isdigit(ch[i]) && ch[i] != '-') {
                    bad = true;
                    break;
                }
            }

            if (bad || ch.empty()) {
                cout << "Введите число." << endl;
                continue;
            }

            int val = stoi(ch);
            if (val < 0 && val != -1) {
                cout << "Можно 0, -1 или >0" << endl;
                continue;
            }

            maxn = val;
            break;
        }

        cout << "\nИщем \"" << word << "\"..." << endl;

        int total = kol(d, word);
        int found = 0;
        string* arr = poisk(d, word, (maxn == -1) ? 0 : maxn, found);

        cout << "\n--- Результат ---" << endl;
        cout << "Слово: " << word << endl;
        cout << "Всего: " << total << endl;
        cout << "Предложений: " << found << endl;

        if (maxn != -1 && found > 0) {
            cout << "\nПредложения:" << endl;
            for (int i = 0; i < found; i++) {
                cout << i+1 << ") " << arr[i] << endl;
            }
        } else if (found == 0) {
            cout << "\nНе найдено" << endl;
        }

        delete[] arr;

        cout << "\nEnter...";
        cin.ignore();
        cin.get();
        system("cls");

        cout << "\nТекстовый анализатор" << endl;
        cout << "-------------------" << endl;
        cout << "\n--- Статистика ---" << endl;
        cout << "Файл: " << d.path << endl;
        cout << "Символов: " << d.chars << endl;
        cout << "Слов: " << d.words << endl;
        cout << "Предложений: " << d.sents << endl;
        cout << "Абзацев: " << d.paras << endl;
        cout << "-----------------" << endl;
    }

    cout << "\nВыход. Enter..." << endl;
    cin.get();
    return 0;
}