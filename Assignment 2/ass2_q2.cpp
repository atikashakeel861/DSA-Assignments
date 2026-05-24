#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
using namespace std;

struct Paragraph {
    string content;
    Paragraph* prev;
    Paragraph* next;
    Paragraph(string s = "") : content(s), prev(nullptr), next(nullptr) {}
};

class Editor {
    Paragraph* top;
    Paragraph* cursor;
    int        col;
    int        row;
    string     fname;
    bool       unsaved;
    string     activeFont;
    int        activeSize;
    string     activeColor;
    bool       insertMode;
    vector<string> history;

    int countParagraphs() {
        int n = 0;
        Paragraph* p = top;
        while (p) { n++; p = p->next; }
        return n;
    }

    Paragraph* paragraphAt(int n) {
        Paragraph* p = top;
        int i = 1;
        while (p && i < n) { p = p->next; i++; }
        return p;
    }

    void clearAll() {
        Paragraph* p = top;
        while (p) {
            Paragraph* nx = p->next;
            delete p;
            p = nx;
        }
        top = new Paragraph("");
        cursor = top;
        col = 0;
        row = 1;
        unsaved = false;
    }

    void addToHistory(const string& f) {
        for (const string& s : history)
            if (s == f) return;
        history.push_back(f);
    }

    string trim(const string& s) {
        int a = 0, b = (int)s.size() - 1;
        while (a <= b && (s[a] == ' ' || s[a] == '\t')) a++;
        while (b >= a && (s[b] == ' ' || s[b] == '\t')) b--;
        return (a > b) ? "" : s.substr(a, b - a + 1);
    }

    void printSeparator() {
        cout << "+--------------------------------------------------+\n";
    }

    void showMenu() {
        printSeparator();
        cout << "|            TEXT EDITOR  v1.0                     |\n";
        printSeparator();
        cout << "| FILE:  new  open  save  saveas  close  recent    |\n";
        cout << "|        exit                                       |\n";
        printSeparator();
        cout << "| EDIT:  type   del   bs   insert                  |\n";
        cout << "|        find   replace   selall                   |\n";
        printSeparator();
        cout << "| NAV:   home  end  pgup  pgdn  goto               |\n";
        printSeparator();
        cout << "| FMT:   font  size  color  wrap                   |\n";
        printSeparator();
        cout << "|        show  menu                                 |\n";
        printSeparator();
        cout << "| USAGE:                                            |\n";
        cout << "|   type   -> then enter text (\\n = new paragraph) |\n";
        cout << "|   find   -> prompts for search word              |\n";
        cout << "|   replace-> prompts for find and replace word    |\n";
        cout << "|   goto N -> jump to paragraph N                  |\n";
        cout << "|   open   -> prompts for filename                 |\n";
        cout << "|   saveas -> prompts for new filename             |\n";
        printSeparator();
    }

    void showStatus() {
        cout << "[File: " << fname << (unsaved ? "*" : "")
             << "]  [Para: " << row << "/" << countParagraphs()
             << "]  [Col: " << col + 1
             << "]  [Font: " << activeFont
             << " " << activeSize << "pt"
             << "]  [Color: " << activeColor
             << "]  [Mode: " << (insertMode ? "INSERT" : "OVERWRITE") << "]\n";
    }

    void cmdNew() {
        if (unsaved)
            cout << "Warning: unsaved changes discarded.\n";
        clearAll();
        fname = "untitled.txt";
        cout << "New file created.\n";
    }

    void cmdOpen() {
        string f;
        cout << "Filename: ";
        cin >> f;
        f = trim(f);
        if (f.empty()) { cout << "Invalid filename.\n"; return; }
        if (unsaved)
            cout << "Warning: unsaved changes discarded.\n";
        clearAll();
        fname = f;
        cursor->content = "(Loaded: " + f + ")";
        col = cursor->content.size();
        unsaved = false;
        addToHistory(f);
        cout << "Opened: " << f << "\n";
    }

    void cmdSave() {
        cout << "Saved: " << fname << "\n";
        unsaved = false;
    }

    void cmdSaveAs() {
        string f;
        cout << "New filename: ";
        cin >> f;
        f = trim(f);
        if (f.empty()) { cout << "Invalid filename.\n"; return; }
        fname = f;
        addToHistory(f);
        cmdSave();
    }

    void cmdClose() {
        if (unsaved)
            cout << "Warning: unsaved changes discarded.\n";
        clearAll();
        fname = "untitled.txt";
        cout << "File closed.\n";
    }

    void cmdRecent() {
        if (history.empty()) { cout << "No recent files.\n"; return; }
        cout << "Recent files:\n";
        for (int i = 0; i < (int)history.size(); i++)
            cout << "  " << i + 1 << ". " << history[i] << "\n";
    }

    void cmdType() {
        cin.ignore();
        cout << "Enter text (\\n for new paragraph):\n> ";
        string raw;
        getline(cin, raw);

        for (int i = 0; i < (int)raw.size(); i++) {
            if (raw[i] == '\\' && i + 1 < (int)raw.size() && raw[i+1] == 'n') {
                string rest = cursor->content.substr(col);
                cursor->content = cursor->content.substr(0, col);
                Paragraph* np = new Paragraph(rest);
                np->prev = cursor;
                np->next = cursor->next;
                if (cursor->next) cursor->next->prev = np;
                cursor->next = np;
                cursor = np;
                col = 0;
                row++;
                i++;
            } else {
                if (insertMode) {
                    cursor->content.insert(col, 1, raw[i]);
                } else {
                    if (col < (int)cursor->content.size())
                        cursor->content[col] = raw[i];
                    else
                        cursor->content += raw[i];
                }
                col++;
            }
        }
        unsaved = true;
        cout << "Text entered.\n";
    }

    void cmdDelete() {
        if (col < (int)cursor->content.size()) {
            cursor->content.erase(col, 1);
            unsaved = true;
            cout << "Character deleted.\n";
        } else if (cursor->next) {
            cursor->content += cursor->next->content;
            Paragraph* dead = cursor->next;
            cursor->next = dead->next;
            if (dead->next) dead->next->prev = cursor;
            delete dead;
            unsaved = true;
            cout << "Paragraphs merged.\n";
        } else {
            cout << "Nothing to delete.\n";
        }
    }

    void cmdBackspace() {
        if (col > 0) {
            cursor->content.erase(col - 1, 1);
            col--;
            unsaved = true;
            cout << "Backspace done.\n";
        } else if (cursor->prev) {
            Paragraph* pr = cursor->prev;
            col = pr->content.size();
            pr->content += cursor->content;
            pr->next = cursor->next;
            if (cursor->next) cursor->next->prev = pr;
            delete cursor;
            cursor = pr;
            row--;
            unsaved = true;
            cout << "Merged with previous paragraph.\n";
        } else {
            cout << "Already at beginning.\n";
        }
    }

    void cmdInsertToggle() {
        insertMode = !insertMode;
        cout << "Mode switched to: " << (insertMode ? "INSERT" : "OVERWRITE") << "\n";
    }

    void cmdFind() {
        string word;
        cout << "Find: ";
        cin >> word;
        word = trim(word);
        if (word.empty()) { cout << "Empty search term.\n"; return; }
        int found = 0;
        Paragraph* p = top;
        int lineNum = 1;
        while (p) {
            size_t pos = p->content.find(word);
            while (pos != string::npos) {
                cout << "  Found at paragraph " << lineNum << ", col " << pos + 1 << "\n";
                found++;
                pos = p->content.find(word, pos + 1);
            }
            p = p->next;
            lineNum++;
        }
        if (!found) cout << "\"" << word << "\" not found.\n";
        else cout << "Total: " << found << " occurrence(s).\n";
    }

    void cmdReplace() {
        string from, to;
        cout << "Find: ";    cin >> from;
        cout << "Replace: "; cin >> to;
        from = trim(from);
        if (from.empty()) { cout << "Empty search term.\n"; return; }
        int count = 0;
        Paragraph* p = top;
        while (p) {
            size_t pos = 0;
            while ((pos = p->content.find(from, pos)) != string::npos) {
                p->content.replace(pos, from.size(), to);
                pos += to.size();
                count++;
            }
            p = p->next;
        }
        if (count) { unsaved = true; cout << "Replaced " << count << " occurrence(s).\n"; }
        else cout << "\"" << from << "\" not found.\n";
    }

    void cmdSelectAll() {
        cout << "\n=== All Content ===\n";
        Paragraph* p = top;
        int i = 1;
        while (p) {
            cout << "  [" << i++ << "] " << p->content << "\n";
            p = p->next;
        }
        cout << "===================\n";
        cout << "Total paragraphs: " << countParagraphs() << "\n";
    }

    void cmdHome() {
        col = 0;
        cout << "Cursor at start of paragraph " << row << ".\n";
    }

    void cmdEnd() {
        col = cursor->content.size();
        cout << "Cursor at end of paragraph " << row << " (col " << col + 1 << ").\n";
    }

    void cmdPageUp() {
        int moved = 0;
        for (int i = 0; i < 5 && cursor->prev; i++) {
            cursor = cursor->prev;
            row--;
            moved++;
        }
        col = min(col, (int)cursor->content.size());
        if (moved) cout << "Moved up " << moved << " paragraph(s). Now at paragraph " << row << ".\n";
        else cout << "Already at the top.\n";
    }

    void cmdPageDown() {
        int moved = 0;
        for (int i = 0; i < 5 && cursor->next; i++) {
            cursor = cursor->next;
            row++;
            moved++;
        }
        col = min(col, (int)cursor->content.size());
        if (moved) cout << "Moved down " << moved << " paragraph(s). Now at paragraph " << row << ".\n";
        else cout << "Already at the bottom.\n";
    }

    void cmdGoto(int n) {
        if (n < 1) {
            cout << "Invalid line number: " << n << "\n";
            return;
        }
        Paragraph* p = paragraphAt(n);
        if (!p) {
            cout << "Line " << n << " does not exist.\n";
            return;
        }
        cursor = p;
        row = n;
        col = min(col, (int)cursor->content.size());
        cout << "Jumped to paragraph " << row << ".\n";
    }

    void cmdFont() {
        const vector<string> fonts = {"Arial","Times","Courier","Verdana","Georgia"};
        cout << "Available fonts: Arial  Times  Courier  Verdana  Georgia\n";
        cout << "Choose: ";
        string f; cin >> f;
        f = trim(f);
        for (const string& x : fonts)
            if (x == f) { activeFont = f; cout << "Font set to: " << f << "\n"; return; }
        cout << "\"" << f << "\" is not in the list.\n";
    }

    void cmdSize() {
        const vector<int> sizes = {8, 10, 12, 14, 16, 18, 24, 36};
        cout << "Available sizes: 8  10  12  14  16  18  24  36\n";
        cout << "Choose: ";
        string s; cin >> s;
        s = trim(s);
        bool ok = !s.empty();
        for (char c : s) if (!isdigit(c)) { ok = false; break; }
        if (!ok) { cout << "Invalid size. Enter a number.\n"; return; }
        int val = stoi(s);
        for (int x : sizes)
            if (x == val) { activeSize = val; cout << "Size set to: " << val << "pt\n"; return; }
        cout << val << " is not in the available list.\n";
    }

    void cmdColor() {
        const vector<string> colors = {"Black","Red","Blue","Green","White","Yellow","Gray"};
        cout << "Available colors: Black  Red  Blue  Green  White  Yellow  Gray\n";
        cout << "Choose: ";
        string c; cin >> c;
        c = trim(c);
        for (const string& x : colors)
            if (x == c) { activeColor = c; cout << "Color set to: " << c << "\n"; return; }
        cout << "\"" << c << "\" is not in the list.\n";
    }

    void cmdWrap() {
        cout << "Wrap width (press Enter for default 80): ";
        cin.ignore();
        string s;
        getline(cin, s);
        s = trim(s);
        int width = 80;
        if (!s.empty()) {
            bool ok = true;
            for (char c : s) if (!isdigit(c)) { ok = false; break; }
            if (!ok || stoi(s) < 1) { cout << "Invalid width. Using default 80.\n"; }
            else width = stoi(s);
        }

        Paragraph* p = top;
        while (p) {
            while ((int)p->content.size() > width) {
                int cut = width;
                while (cut > 0 && p->content[cut] != ' ') cut--;
                if (cut == 0) cut = width;
                string rest = p->content.substr(cut + (p->content[cut] == ' ' ? 1 : 0));
                p->content = p->content.substr(0, cut);
                Paragraph* np = new Paragraph(rest);
                np->prev = p;
                np->next = p->next;
                if (p->next) p->next->prev = np;
                p->next = np;
                p = np;
            }
            p = p->next;
        }
        unsaved = true;
        cout << "Word wrap applied at width " << width << ".\n";
    }

    void cmdShow() {
        cout << "\n";
        showStatus();
        printSeparator();
        Paragraph* p = top;
        int i = 1;
        while (p) {
            cout << (p == cursor ? " > " : "   ");
            cout << i++ << " | " << p->content << "\n";
            p = p->next;
        }
        printSeparator();
    }

public:
    Editor() : top(nullptr), cursor(nullptr), col(0), row(1),
               fname("untitled.txt"), unsaved(false),
               activeFont("Arial"), activeSize(12),
               activeColor("Black"), insertMode(true) {
        top = new Paragraph("");
        cursor = top;
    }

    ~Editor() {
        Paragraph* p = top;
        while (p) { Paragraph* nx = p->next; delete p; p = nx; }
    }

    void run() {
        showMenu();
        string cmd;
        while (true) {
            cout << "\ncmd> ";
            if (!(cin >> cmd)) break;
            cmd = trim(cmd);

            if      (cmd == "new")     cmdNew();
            else if (cmd == "open")    cmdOpen();
            else if (cmd == "save")    cmdSave();
            else if (cmd == "saveas")  cmdSaveAs();
            else if (cmd == "close")   cmdClose();
            else if (cmd == "recent")  cmdRecent();
            else if (cmd == "exit") {
                if (unsaved) cout << "Warning: unsaved changes.\n";
                break;
            }
            else if (cmd == "type")    cmdType();
            else if (cmd == "del")     cmdDelete();
            else if (cmd == "bs")      cmdBackspace();
            else if (cmd == "insert")  cmdInsertToggle();
            else if (cmd == "find")    cmdFind();
            else if (cmd == "replace") cmdReplace();
            else if (cmd == "selall")  cmdSelectAll();
            else if (cmd == "home")    cmdHome();
            else if (cmd == "end")     cmdEnd();
            else if (cmd == "pgup")    cmdPageUp();
            else if (cmd == "pgdn")    cmdPageDown();
            else if (cmd == "goto") {
                string ns;
                cin >> ns;
                ns = trim(ns);
                bool ok = !ns.empty();
                for (char c : ns) if (!isdigit(c)) { ok = false; break; }
                if (!ok) { cout << "Invalid line number.\n"; }
                else cmdGoto(stoi(ns));
            }
            else if (cmd == "font")    cmdFont();
            else if (cmd == "size")    cmdSize();
            else if (cmd == "color")   cmdColor();
            else if (cmd == "wrap")    cmdWrap();
            else if (cmd == "show")    cmdShow();
            else if (cmd == "menu")    showMenu();
            else cout << "Unknown command. Type 'menu' for help.\n";
        }
        cout << "Editor closed.\n";
    }
};

int main() {
    Editor editor;
    editor.run();
    return 0;
}