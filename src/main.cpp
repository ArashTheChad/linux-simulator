#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <iomanip>
#include <stdexcept>

using namespace std;

class ShellError : public runtime_error {
public:
    ShellError(const string& message) : runtime_error(message) {}
};

// -------------------- Virtual filesystem --------------------
class Node {
public:
    virtual ~Node() {}
    virtual bool isDirectory() const = 0;
    virtual int getSize() const = 0;
};

class File : public Node {
private:
    string content;
public:
    File(const string& text = "") : content(text) {}
    bool isDirectory() const { return false; }
    int getSize() const { return (int)content.size(); }
    string getContent() const { return content; }
    void setContent(const string& text) { content = text; }
};

class Directory : public Node {
private:
    map<string, Node*> children;
    Directory* parent;
public:
    Directory(Directory* p = NULL) : parent(p) {}
    ~Directory() {
        map<string, Node*>::iterator it;
        for (it = children.begin(); it != children.end(); ++it) delete it->second;
    }
    bool isDirectory() const { return true; }
    int getSize() const { return 4096; }
    Directory* getParent() const { return parent; }
    void setParent(Directory* p) { parent = p; }
    map<string, Node*>& getChildren() { return children; }
    const map<string, Node*>& getChildren() const { return children; }
    Node* get(const string& name) const {
        map<string, Node*>::const_iterator it = children.find(name);
        if (it == children.end()) return NULL;
        return it->second;
    }
};

struct Resolved {
    Node* node;
    Directory* parent;
    string name;
    Resolved() : node(NULL), parent(NULL) {}
};

class FileSystem {
private:
    Directory* root;
    Directory* current;
    Directory* home;

    vector<string> split(const string& path) const {
        vector<string> parts;
        string part;
        stringstream stream(path);
        while (getline(stream, part, '/')) if (!part.empty()) parts.push_back(part);
        return parts;
    }
    string expandHome(const string& path) const {
        if (path == "~") return "/home/ali";
        if (path.size() >= 2 && path.substr(0, 2) == "~/") return "/home/ali/" + path.substr(2);
        return path;
    }
    string directoryName(Directory* dir) const {
        if (dir == root) return "";
        Directory* p = dir->getParent();
        if (p == NULL) return "";
        map<string, Node*>::const_iterator it;
        for (it = p->getChildren().begin(); it != p->getChildren().end(); ++it)
            if (it->second == dir) return it->first;
        return "";
    }
    Directory* makeDirectory(Directory* parent, const string& name) {
        Directory* d = new Directory(parent);
        parent->getChildren()[name] = d;
        return d;
    }
    void makeFile(Directory* parent, const string& name, const string& text) {
        parent->getChildren()[name] = new File(text);
    }
public:
    FileSystem() {
        root = new Directory();
        current = root;
        makeDirectory(root, "bin");
        Directory* etc = makeDirectory(root, "etc");
        makeFile(etc, "fstab", "/dev/sda1 / ext4 defaults 0 1\n");
        makeFile(etc, "hosts", "127.0.0.1 localhost\n");
        makeFile(etc, "passwd", "root:x:0:0\nali:x:1000:1000\n");
        Directory* homeRoot = makeDirectory(root, "home");
        home = makeDirectory(homeRoot, "ali");
        makeFile(home, ".bashrc", "# bashrc\n");
        makeDirectory(home, "Desktop");
        Directory* docs = makeDirectory(home, "Documents");
        makeFile(docs, "main.cpp", "int main() {\n    return 0;\n}\n");
        makeFile(docs, "notes.txt", "line 1\nline 2\nline 3\n");
        makeFile(docs, "students.csv", "Name,Age,City\nAli,20,Tehran\nSara,22,Shiraz\nAmir,19,Tabriz\n");
        makeDirectory(home, "Downloads");
        makeDirectory(home, "Pictures");
        Directory* lab = makeDirectory(home, "lab");
        makeFile(lab, ".hidden", ""); makeFile(lab, "Zed.txt", "");
        makeFile(lab, "a.txt", ""); makeFile(lab, "ad12.py", "");
        makeFile(lab, "b.txt", ""); makeFile(lab, "bg9x.py", "");
        makeFile(lab, "main.cpp", ""); makeFile(lab, "name01.txt", "");
        makeFile(lab, "name02.py", ""); makeFile(lab, "nameab.py", "");
        makeFile(lab, "notes.txt", "");
        Directory* src = makeDirectory(lab, "src"); makeFile(src, "x.py", "");
        Directory* milad = makeDirectory(homeRoot, "milad"); makeDirectory(milad, "Downloads");
        Directory* reza = makeDirectory(homeRoot, "reza"); makeDirectory(reza, "Downloads");
        Directory* r = makeDirectory(root, "root"); makeDirectory(r, "Downloads");
        makeDirectory(root, "tmp");
        Directory* usr = makeDirectory(root, "usr"); makeDirectory(usr, "bin");
        Directory* var = makeDirectory(root, "var"); makeDirectory(var, "log");
        current = home;
    }
    ~FileSystem() { delete root; }
    Directory* getCurrent() const { return current; }
    Directory* getHome() const { return home; }
    void setCurrent(Directory* d) { current = d; }
    Directory* getRoot() const { return root; }

    Resolved resolve(const string& rawPath) const {
        string path = expandHome(rawPath);
        Directory* dir = (!path.empty() && path[0] == '/') ? root : current;
        vector<string> parts = split(path);
        Resolved result;
        if (parts.empty()) { result.node = dir; return result; }
        for (size_t i = 0; i < parts.size(); ++i) {
            string part = parts[i];
            if (part == ".") continue;
            if (part == "..") { if (dir->getParent() != NULL) dir = dir->getParent(); continue; }
            map<string, Node*>::const_iterator it = dir->getChildren().find(part);
            if (it == dir->getChildren().end()) throw ShellError("No such file or directory");
            if (i == parts.size() - 1) {
                result.node = it->second; result.parent = dir; result.name = part; return result;
            }
            if (!it->second->isDirectory()) throw ShellError("Not a directory");
            dir = (Directory*)it->second;
        }
        result.node = dir;
        return result;
    }
    Resolved resolveParent(const string& rawPath) const {
        string path = expandHome(rawPath);
        size_t slash = path.find_last_of('/');
        string parentPath, name;
        if (slash == string::npos) { parentPath = "."; name = path; }
        else {
            parentPath = (slash == 0) ? "/" : path.substr(0, slash);
            name = path.substr(slash + 1);
        }
        if (name.empty() || name == "." || name == "..") throw ShellError("Invalid argument");
        Resolved p = resolve(parentPath);
        if (!p.node->isDirectory()) throw ShellError("Not a directory");
        Resolved r; r.parent = (Directory*)p.node; r.name = name; return r;
    }
    string pwd() const {
        if (current == root) return "/";
        vector<string> names;
        Directory* d = current;
        while (d != root) { names.push_back(directoryName(d)); d = d->getParent(); }
        string result;
        for (int i = (int)names.size() - 1; i >= 0; --i) result += "/" + names[i];
        return result;
    }
    string promptPath() const {
        string path = pwd();
        if (current == home) return "~";
        if (path.find("/home/ali/") == 0) return "~" + path.substr(9);
        return path;
    }
};

// -------------------- Wildcards --------------------
bool hasWildcard(const string& text) {
    return text.find('*') != string::npos || text.find('?') != string::npos || text.find('[') != string::npos;
}
bool wildcardMatch(const string& pattern, const string& value, size_t p, size_t v) {
    if (p == pattern.size()) return v == value.size();
    if (pattern[p] == '*') {
        if (wildcardMatch(pattern, value, p + 1, v)) return true;
        return v < value.size() && wildcardMatch(pattern, value, p, v + 1);
    }
    if (v == value.size()) return false;
    if (pattern[p] == '?') return wildcardMatch(pattern, value, p + 1, v + 1);
    if (pattern[p] == '[') {
        size_t end = pattern.find(']', p + 1);
        if (end != string::npos) {
            string chars = pattern.substr(p + 1, end - p - 1);
            bool negate = !chars.empty() && chars[0] == '!';
            if (negate) chars = chars.substr(1);
            bool found = chars.find(value[v]) != string::npos;
            if (found != negate) return wildcardMatch(pattern, value, end + 1, v + 1);
            return false;
        }
    }
    return pattern[p] == value[v] && wildcardMatch(pattern, value, p + 1, v + 1);
}
vector<string> expandWildcards(FileSystem& fs, const vector<string>& args) {
    vector<string> result;
    for (size_t i = 0; i < args.size(); ++i) {
        string arg = args[i];
        if (!hasWildcard(arg)) { result.push_back(arg); continue; }
        size_t slash = arg.find_last_of('/');
        string dirPath = slash == string::npos ? "." : (slash == 0 ? "/" : arg.substr(0, slash));
        string pattern = slash == string::npos ? arg : arg.substr(slash + 1);
        // A wildcard is supported only in the last path component.
        try {
            Resolved d = fs.resolve(dirPath);
            if (!d.node->isDirectory()) { result.push_back(arg); continue; }
            Directory* directory = (Directory*)d.node;
            vector<string> matches;
            map<string, Node*>::const_iterator it;
            for (it = directory->getChildren().begin(); it != directory->getChildren().end(); ++it) {
                if (!it->first.empty() && it->first[0] == '.' && (pattern.empty() || pattern[0] != '.')) continue;
                if (wildcardMatch(pattern, it->first, 0, 0)) matches.push_back(it->first);
            }
            if (matches.empty()) result.push_back(arg);
            else for (size_t j = 0; j < matches.size(); ++j) result.push_back(slash == string::npos ? matches[j] : dirPath + "/" + matches[j]);
        } catch (...) { result.push_back(arg); }
    }
    return result;
}

// -------------------- Commands --------------------
class Command {
public:
    virtual ~Command() {}
    virtual void execute(FileSystem&, const vector<string>&, istream&, ostream&) = 0;
    virtual string help() const = 0;
};

class PwdCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& a, istream&, ostream& out) {
        if (!a.empty()) throw ShellError("pwd: too many arguments");
        out << fs.pwd() << '\n';
    }
    string help() const { return "pwd - print working directory"; }
};
class CdCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& a, istream&, ostream&) {
        if (a.size() > 1) throw ShellError("cd: too many arguments");
        if (a.empty() || a[0] == "~") { fs.setCurrent(fs.getHome()); return; }
        try {
            Resolved r = fs.resolve(a[0]);
            if (!r.node->isDirectory()) throw ShellError("cd: " + a[0] + ": Not a directory");
            fs.setCurrent((Directory*)r.node);
        } catch (const ShellError& e) {
            string m = e.what();
            if (m.find("cd:") == 0) throw;
            if (m == "Not a directory") throw ShellError("cd: " + a[0] + ": Not a directory");
            throw ShellError("cd: " + a[0] + ": No such file or directory");
        }
    }
    string help() const { return "cd - change directory"; }
};
class LsCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& args, istream&, ostream& out) {
        bool longFormat = false, all = false;
        vector<string> paths;
        for (size_t i = 0; i < args.size(); ++i) {
            if (args[i].size() > 1 && args[i][0] == '-') {
                for (size_t j = 1; j < args[i].size(); ++j) {
                    if (args[i][j] == 'l') longFormat = true;
                    else if (args[i][j] == 'a') all = true;
                    else throw ShellError(string("ls: invalid option -- '") + args[i][j] + "'");
                }
            } else paths.push_back(args[i]);
        }
        if (paths.empty()) paths.push_back(".");
        vector<Resolved> files, dirs;
        vector<string> fileNames, dirNames;
        for (size_t i = 0; i < paths.size(); ++i) {
            try {
                Resolved r = fs.resolve(paths[i]);
                if (r.node->isDirectory()) { dirs.push_back(r); dirNames.push_back(paths[i]); }
                else { files.push_back(r); fileNames.push_back(paths[i]); }
            } catch (const ShellError& e) {
                string m = e.what();
                if (m == "Not a directory") throw ShellError("ls: cannot access '" + paths[i] + "': Not a directory");
                throw ShellError("ls: cannot access '" + paths[i] + "': No such file or directory");
            }
        }
        for (size_t i = 0; i < files.size(); ++i) {
            Node* n = files[i].node;
            if (longFormat) out << "- " << setw(6) << n->getSize() << " " << fileNames[i] << '\n';
            else out << fileNames[i] << '\n';
        }
        for (size_t i = 0; i < dirs.size(); ++i) {
            if (paths.size() > 1) { if (!files.empty() || i > 0) out << '\n'; out << dirNames[i] << ":\n"; }
            Directory* d = (Directory*)dirs[i].node;
            if (all) {
                if (longFormat) out << "d " << setw(6) << 4096 << " .\n" << "d " << setw(6) << 4096 << " ..\n";
                else out << ".\n..\n";
            }
            map<string, Node*>::const_iterator it;
            for (it = d->getChildren().begin(); it != d->getChildren().end(); ++it) {
                if (!all && !it->first.empty() && it->first[0] == '.') continue;
                if (longFormat) out << (it->second->isDirectory() ? 'd' : '-') << " " << setw(6) << it->second->getSize() << " " << it->first << '\n';
                else out << it->first << '\n';
            }
        }
    }
    string help() const { return "ls - list directory contents"; }
};
class FileCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& a, istream&, ostream& out) {
        if (a.empty()) throw ShellError("file: missing operand");
        vector<string> lines;
        for (size_t i = 0; i < a.size(); ++i) {
            try {
                Resolved r = fs.resolve(a[i]);
                string type;
                if (r.node->isDirectory()) type = "directory";
                else if (r.node->getSize() == 0) type = "empty";
                else if ((r.name.size() >= 4 && r.name.substr(r.name.size()-4) == ".cpp") || (r.name.size() >= 2 && r.name.substr(r.name.size()-2) == ".h")) type = "C++ source, ASCII text";
                else type = "ASCII text";
                lines.push_back(a[i] + ": " + type);
            } catch (const ShellError& e) {
                if (string(e.what()) == "Not a directory") throw ShellError("file: cannot open '" + a[i] + "' (Not a directory)");
                throw ShellError("file: cannot open '" + a[i] + "' (No such file or directory)");
            }
        }
        for (size_t i = 0; i < lines.size(); ++i) out << lines[i] << '\n';
    }
    string help() const { return "file - determine file type"; }
};
class NanoCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& a, istream& in, ostream& out) {
        if (a.empty()) throw ShellError("nano: missing file operand");
        if (a.size() > 1) throw ShellError("nano: too many arguments");
        Resolved r; bool exists = false; string content;
        try {
            r = fs.resolve(a[0]); exists = true;
            if (r.node->isDirectory()) throw ShellError("nano: " + a[0] + ": Is a directory");
            content = ((File*)r.node)->getContent();
        } catch (const ShellError& e) {
            string m = e.what();
            if (m.find("nano:") == 0) throw;
            if (m == "Not a directory") throw ShellError("nano: " + a[0] + ": Not a directory");
            try { r = fs.resolveParent(a[0]); }
            catch (const ShellError& pe) {
                if (string(pe.what()) == "Not a directory") throw ShellError("nano: " + a[0] + ": Not a directory");
                throw ShellError("nano: " + a[0] + ": No such file or directory");
            }
        }
        string line;
        bool save = false;
        while (getline(in, line)) {
            if (line == ":q") return;
            if (line == ":wq") { save = true; break; }
            content += line + "\n";
        }
        if (!save) return;
        if (exists) ((File*)r.node)->setContent(content);
        else r.parent->getChildren()[r.name] = new File(content);
        out << "[nano] saved '" << a[0] << "' (" << content.size() << " bytes)\n";
    }
    string help() const { return "nano - create or edit a text file"; }
};
class ExitCommand : public Command {
private: bool* running;
public:
    ExitCommand(bool* r) : running(r) {}
    void execute(FileSystem&, const vector<string>& a, istream&, ostream&) {
        if (!a.empty()) throw ShellError("exit: too many arguments");
        *running = false;
    }
    string help() const { return "exit - leave the simulator"; }
};
string quoteText(const string& s) { return "'" + s + "'"; }
class MvCommand : public Command {
public:
    void execute(FileSystem& fs, const vector<string>& args, istream& in, ostream& out) {
        bool interactive = false, noClobber = false, verbose = false;
        vector<string> paths;
        for (size_t i = 0; i < args.size(); ++i) {
            if (args[i].size() > 1 && args[i][0] == '-') {
                for (size_t j = 1; j < args[i].size(); ++j) {
                    char c = args[i][j];
                    if (c == 'i') { interactive = true; noClobber = false; }
                    else if (c == 'f') { interactive = false; noClobber = false; }
                    else if (c == 'n') { interactive = false; noClobber = true; }
                    else if (c == 'v') verbose = true;
                    else throw ShellError(string("mv: invalid option -- '") + c + "'");
                }
            } else paths.push_back(args[i]);
        }
        if (paths.empty()) throw ShellError("mv: missing file operand");
        if (paths.size() == 1) throw ShellError("mv: missing destination file operand after " + quoteText(paths[0]));
        string destination = paths[paths.size()-1];
        Resolved destResolved; bool destIsDirectory = false;
        try { destResolved = fs.resolve(destination); destIsDirectory = destResolved.node->isDirectory(); } catch (...) {}
        if (paths.size() > 2 && !destIsDirectory) throw ShellError("mv: target '" + destination + "' is not a directory");
        for (size_t i = 0; i + 1 < paths.size(); ++i) {
            string source = paths[i];
            Resolved src;
            try { src = fs.resolve(source); }
            catch (const ShellError& e) {
                string m = e.what();
                if (m == "Not a directory") throw ShellError("mv: cannot stat '" + source + "': Not a directory");
                throw ShellError("mv: cannot stat '" + source + "': No such file or directory");
            }
            if (src.parent == NULL || src.node == fs.getRoot() || src.name == "." || src.name == "..")
                throw ShellError("mv: cannot move '" + source + "' to '" + destination + "': Device or resource busy");
            Directory* targetParent = NULL; string targetName; string targetPath;
            if (destIsDirectory) {
                targetParent = (Directory*)destResolved.node; targetName = src.name;
                targetPath = destination;
                if (targetPath != "/" && targetPath[targetPath.size()-1] == '/') targetPath.erase(targetPath.size()-1);
                targetPath += (targetPath == "/" ? "" : "/") + targetName;
            } else {
                try { Resolved p = fs.resolveParent(destination); targetParent = p.parent; targetName = p.name; }
                catch (const ShellError& e) {
                    if (string(e.what()) == "Not a directory") throw ShellError("mv: cannot move '" + source + "' to '" + destination + "': Not a directory");
                    throw ShellError("mv: cannot move '" + source + "' to '" + destination + "': No such file or directory");
                }
                targetPath = destination;
            }
            if (src.node == targetParent->get(targetName)) throw ShellError("mv: '" + source + "' and '" + targetPath + "' are the same file");
            if (src.node->isDirectory()) {
                Directory* moving = (Directory*)src.node;
                Directory* p = targetParent;
                while (p != NULL) { if (p == moving) throw ShellError("mv: cannot move '" + source + "' to a subdirectory of itself, '" + targetPath + "'"); p = p->getParent(); }
            }
            Node* existing = targetParent->get(targetName);
            if (existing != NULL) {
                if (src.node->isDirectory() && !existing->isDirectory()) throw ShellError("mv: cannot overwrite non-directory '" + targetPath + "' with directory '" + source + "'");
                if (!src.node->isDirectory() && existing->isDirectory()) throw ShellError("mv: cannot overwrite directory '" + targetPath + "' with non-directory");
                if (src.node->isDirectory() && existing->isDirectory()) throw ShellError("mv: cannot move '" + source + "' to '" + targetPath + "': Directory not empty");
                if (noClobber) continue;
                if (interactive) { out << "mv: overwrite '" << targetPath << "'? "; string answer; if (!getline(in, answer) || answer.empty() || (answer[0] != 'y' && answer[0] != 'Y')) continue; }
                delete existing;
            }
            src.parent->getChildren().erase(src.name);
            targetParent->getChildren()[targetName] = src.node;
            if (src.node->isDirectory()) ((Directory*)src.node)->setParent(targetParent);
            if (verbose) out << "renamed '" << source << "' -> '" << targetPath << "'\n";
        }
    }
    string help() const { return "mv - move or rename files"; }
};
class HelpCommand : public Command {
private: map<string, Command*>* commands;
public:
    HelpCommand(map<string, Command*>* c) : commands(c) {}
    void execute(FileSystem&, const vector<string>& a, istream&, ostream& out) {
        if (!a.empty()) throw ShellError("help: too many arguments");
        map<string, Command*>::const_iterator it;
        for (it = commands->begin(); it != commands->end(); ++it) out << it->second->help() << '\n';
    }
    string help() const { return "help - show available commands"; }
};
class HistoryCommand : public Command {
private: vector<string>* history;
public:
    HistoryCommand(vector<string>* h) : history(h) {}
    void execute(FileSystem&, const vector<string>& a, istream&, ostream& out) {
        if (!a.empty()) throw ShellError("history: too many arguments");
        for (size_t i = 0; i < history->size(); ++i) out << setw(4) << i + 1 << "  " << (*history)[i] << '\n';
    }
    string help() const { return "history - show commands"; }
};

// -------------------- Shell --------------------
class Shell {
private:
    FileSystem fs;
    map<string, Command*> commands;
    vector<string> history;
    bool running;

    vector<string> tokenize(const string& line) {
        vector<string> words; string word; stringstream stream(line);
        while (stream >> word) words.push_back(word);
        return words;
    }
public:
    Shell() : running(true) {
        commands["pwd"] = new PwdCommand();
        commands["cd"] = new CdCommand();
        commands["ls"] = new LsCommand();
        commands["file"] = new FileCommand();
        commands["mv"] = new MvCommand();
        commands["nano"] = new NanoCommand();
        commands["exit"] = new ExitCommand(&running);
        commands["help"] = new HelpCommand(&commands);
        commands["history"] = new HistoryCommand(&history);
    }
    ~Shell() {
        map<string, Command*>::iterator it;
        for (it = commands.begin(); it != commands.end(); ++it) delete it->second;
    }
    void run(istream& in, ostream& out, ostream& err) {
        string line;
        while (running) {
            out << "ali@linux-sim:" << fs.promptPath() << "$ " << flush;
            if (!getline(in, line)) break;
            vector<string> words = tokenize(line);
            if (words.empty()) continue;
            history.push_back(line);
            string name = words[0]; words.erase(words.begin());
            map<string, Command*>::iterator it = commands.find(name);
            if (it == commands.end()) { err << "bash: " << name << ": command not found\n"; continue; }
            try {
                words = expandWildcards(fs, words);
                it->second->execute(fs, words, in, out);
            } catch (const ShellError& e) { err << e.what() << '\n'; }
            catch (const exception& e) { err << "internal error: " << e.what() << '\n'; }
        }
    }
};

int main() {
    Shell shell;
    shell.run(cin, cout, cerr);
    return 0;
}
