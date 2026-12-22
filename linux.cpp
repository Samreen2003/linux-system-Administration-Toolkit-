#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <ctime>
#include <dirent.h>
#include <fcntl.h>
#include <signal.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <sys/types.h>
#include <sys/wait.h>

using namespace std;

const char *LOG_FILE = "toolkit.log";

void writeLog(const string &message) {
    ofstream log(LOG_FILE, ios::app);
    if (!log) {
        return;
    }
    time_t now = time(nullptr);
    char stamp[32];
    strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", localtime(&now));
    log << "[" << stamp << "] " << message << "\n";
}

void printHeader(const string &title) {
    cout << "\n-------- " << title << " --------\n";
}

string askLine(const string &prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) {
        cout << "\nInput closed. Exiting.\n";
        exit(0);
    }
    return line;
}

int askNumber(const string &prompt, int low, int high) {
    while (true) {
        string line = askLine(prompt);
        char *end = nullptr;
        errno = 0;
        long value = strtol(line.c_str(), &end, 10);
        if (line.empty() || *end != '\0' || errno == ERANGE || value < low || value > high) {
            cout << "Invalid input! Please enter a number between " << low << " and " << high << ".\n";
            continue;
        }
        return (int)value;
    }
}

bool pathIsSafe(const string &path) {
    if (path.empty()) {
        cout << "Error: name cannot be empty.\n";
        return false;
    }
    if (path[0] == '/') {
        cout << "Error: absolute paths are not allowed.\n";
        return false;
    }
    bool goesUp = path == ".." ||
                  path.compare(0, 3, "../") == 0 ||
                  path.find("/../") != string::npos ||
                  (path.size() >= 3 && path.compare(path.size() - 3, 3, "/..") == 0);
    if (goesUp) {
        cout << "Error: '..' is not allowed, work inside the project folder only.\n";
        return false;
    }
    return true;
}

bool fileExists(const string &path) {
    struct stat info;
    return stat(path.c_str(), &info) == 0;
}

int runAndPrint(const string &command) {
    FILE *pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
        cout << "Error: could not run command: " << strerror(errno) << "\n";
        return -1;
    }
    char buffer[512];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        cout << buffer;
    }
    return pclose(pipe);
}

string firstLineOf(const string &command) {
    FILE *pipe = popen(command.c_str(), "r");
    if (pipe == nullptr) {
        return "unknown";
    }
    char buffer[512];
    string result;
    if (fgets(buffer, sizeof(buffer), pipe)) {
        result = buffer;
    }
    pclose(pipe);
    while (!result.empty() && (result.back() == '\n' || result.back() == ' ')) {
        result.pop_back();
    }
    if (result.empty()) {
        return "unknown";
    }
    return result;
}

string shellQuote(const string &text) {
    string quoted = "'";
    for (char c : text) {
        if (c == '\'') {
            quoted += "'\\''";
        } else {
            quoted += c;
        }
    }
    quoted += "'";
    return quoted;
}

string describeStatus(int status) {
    if (WIFEXITED(status)) {
        return "exited normally with code " + to_string(WEXITSTATUS(status));
    }
    if (WIFSIGNALED(status)) {
        return "was killed by signal " + to_string(WTERMSIG(status));
    }
    return "ended with an unknown status";
}

bool copyFile(const string &from, const string &to) {
    if (!fileExists(from)) {
        cout << "Error: source file '" << from << "' does not exist.\n";
        return false;
    }
    if (fileExists(to)) {
        cout << "Error: '" << to << "' already exists.\n";
        return false;
    }
    ifstream in(from, ios::binary);
    ofstream out(to, ios::binary);
    if (!in || !out) {
        cout << "Error: could not open the files for copying.\n";
        return false;
    }
    out << in.rdbuf();
    return (bool)out;
}

string permissionText(mode_t mode) {
    char text[8];
    snprintf(text, sizeof(text), "%03o", (unsigned)(mode & 0777));
    return text;
}

void showSystemInfo() {
    printHeader("SYSTEM INFORMATION");
    cout << "Username: " << firstLineOf("whoami") << "\n";
    cout << "Operating System: " << firstLineOf("uname -sr") << "\n";
    cout << "Current Date/Time: " << firstLineOf("date '+%Y-%m-%d %H:%M:%S'") << "\n";
    cout << "CPU Information: "
         << firstLineOf("lscpu | grep -m1 'Model name' | sed 's/Model name:[ \\t]*//'") << "\n";
    cout << "Memory Usage: "
         << firstLineOf("free -h | awk '/^Mem:/ {print $3 \" used of \" $2}'") << "\n";
    cout << "Disk Usage: "
         << firstLineOf("df -h / | awk 'NR==2 {print $3 \" used of \" $2 \" (\" $5 \")\"}'") << "\n";
    cout << "System Uptime: " << firstLineOf("uptime -p") << "\n";
    cout << "System information displayed successfully!\n";
    writeLog("Displayed system information");
}

void killProcess() {
    string input = askLine("Enter PID to terminate: ");
    char *end = nullptr;
    errno = 0;
    long pid = strtol(input.c_str(), &end, 10);
    if (input.empty() || *end != '\0' || errno == ERANGE || pid <= 1) {
        cout << "Invalid PID.\n";
        return;
    }
    if (pid == (long)getpid() || pid == (long)getppid()) {
        cout << "Refused: that would close this toolkit or the shell running it.\n";
        return;
    }
    if (kill((pid_t)pid, 0) == -1 && errno == ESRCH) {
        cout << "Process " << pid << " does not exist.\n";
        return;
    }
    string answer = askLine("Terminate process " + to_string(pid) + "? (y/n): ");
    if (answer != "y" && answer != "Y") {
        cout << "Cancelled.\n";
        return;
    }
    if (kill((pid_t)pid, SIGTERM) == 0) {
        cout << "Process " << pid << " terminated (SIGTERM sent).\n";
        writeLog("Sent SIGTERM to PID " + to_string(pid));
    } else if (errno == EPERM) {
        cout << "Cannot terminate process " << pid << ": permission denied.\n";
    } else {
        cout << "Cannot terminate process " << pid << ": " << strerror(errno) << "\n";
    }
}

void processMenu() {
    printHeader("PROCESS MONITORING");
    cout << "1. Display Running Processes\n";
    cout << "2. Search for a Process\n";
    cout << "3. Terminate a Process\n";
    int choice = askNumber("Enter choice: ", 1, 3);

    if (choice == 1) {
        runAndPrint("ps -eo pid,ppid,user,stat,comm --sort=pid | head -40");
        cout << "(showing the first 40 processes)\n";
        writeLog("Displayed running processes");
    } else if (choice == 2) {
        string name = askLine("Enter process name: ");
        if (name.empty()) {
            cout << "Name cannot be empty.\n";
            return;
        }
        string output;
        FILE *pipe = popen(("pgrep -l -- " + shellQuote(name)).c_str(), "r");
        char buffer[256];
        if (pipe != nullptr) {
            while (fgets(buffer, sizeof(buffer), pipe)) {
                output += buffer;
            }
            pclose(pipe);
        }
        if (output.empty()) {
            cout << "Process '" << name << "' not found.\n";
        } else {
            cout << "Process Found!\n";
            istringstream lines(output);
            string pid, pname;
            while (lines >> pid >> pname) {
                cout << "Process ID: " << pid << "  (" << pname << ")\n";
            }
        }
        writeLog("Searched for process " + name);
    } else {
        killProcess();
    }
}

void listDirectory(const string &path) {
    DIR *dir = opendir(path.c_str());
    if (dir == nullptr) {
        cout << "Error: cannot open '" << path << "': " << strerror(errno) << "\n";
        return;
    }
    vector<string> names;
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        names.push_back(entry->d_name);
    }
    closedir(dir);

    cout << "Contents of '" << path << "':\n";
    for (const string &name : names) {
        struct stat info;
        string full = path + "/" + name;
        bool isDir = stat(full.c_str(), &info) == 0 && S_ISDIR(info.st_mode);
        cout << "  " << (isDir ? "[DIR]  " : "[FILE] ") << name << "\n";
    }
}

void showFileInfo(const string &name) {
    struct stat info;
    if (stat(name.c_str(), &info) != 0) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }
    cout << "File: " << name << "\n";
    cout << "Size: " << info.st_size << " bytes\n";
    cout << "Type: " << (S_ISDIR(info.st_mode) ? "directory" : "regular file") << "\n";
    cout << "Permissions: " << permissionText(info.st_mode) << "\n";
    cout << "Inode: " << info.st_ino << "\n";
    cout << "Links: " << info.st_nlink << "\n";
    cout << "Owner UID: " << info.st_uid << "\n";
    cout << "Last modified: " << ctime(&info.st_mtime);
}

void fileMenu() {
    printHeader("FILE MANAGEMENT");
    cout << "1. Create File\n";
    cout << "2. Create Directory\n";
    cout << "3. Copy File\n";
    cout << "4. Rename/Move File\n";
    cout << "5. Delete File\n";
    cout << "6. List Files\n";
    cout << "7. Display File Information\n";
    int choice = askNumber("Enter choice: ", 1, 7);

    string first, second;

    if (choice == 1) {
        first = askLine("Enter file name: ");
        if (!pathIsSafe(first)) return;
        if (fileExists(first)) {
            cout << "Error: '" << first << "' already exists.\n";
            return;
        }
        int fd = open(first.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
        if (fd < 0) {
            cout << "Error: " << strerror(errno) << "\n";
            return;
        }
        close(fd);
        cout << "File created successfully!\n";
        writeLog("Created file " + first);
    } else if (choice == 2) {
        first = askLine("Enter directory name: ");
        if (!pathIsSafe(first)) return;
        if (mkdir(first.c_str(), 0755) == 0) {
            cout << "Directory created successfully!\n";
            writeLog("Created directory " + first);
        } else {
            cout << "Error: " << strerror(errno) << "\n";
        }
    } else if (choice == 3) {
        first = askLine("Enter source file: ");
        if (!pathIsSafe(first)) return;
        second = askLine("Enter destination file: ");
        if (!pathIsSafe(second)) return;
        if (copyFile(first, second)) {
            cout << "File copied successfully!\n";
            writeLog("Copied " + first + " to " + second);
        }
    } else if (choice == 4) {
        first = askLine("Enter current name: ");
        if (!pathIsSafe(first)) return;
        second = askLine("Enter new name: ");
        if (!pathIsSafe(second)) return;
        if (!fileExists(first)) {
            cout << "Error: '" << first << "' does not exist.\n";
            return;
        }
        if (fileExists(second)) {
            cout << "Error: '" << second << "' already exists.\n";
            return;
        }
        if (rename(first.c_str(), second.c_str()) == 0) {
            cout << "File renamed successfully!\n";
            writeLog("Renamed " + first + " to " + second);
        } else {
            cout << "Error: " << strerror(errno) << "\n";
        }
    } else if (choice == 5) {
        first = askLine("Enter file name to delete: ");
        if (!pathIsSafe(first)) return;
        if (!fileExists(first)) {
            cout << "Error: '" << first << "' does not exist.\n";
            return;
        }
        if (unlink(first.c_str()) == 0) {
            cout << "File deleted successfully!\n";
            writeLog("Deleted " + first);
        } else {
            cout << "Error: " << strerror(errno) << "\n";
        }
    } else if (choice == 6) {
        first = askLine("Enter directory (leave blank for current): ");
        if (first.empty()) {
            first = ".";
        } else if (!pathIsSafe(first)) {
            return;
        }
        listDirectory(first);
        writeLog("Listed directory " + first);
    } else {
        first = askLine("Enter file name: ");
        if (!pathIsSafe(first)) return;
        showFileInfo(first);
        writeLog("Displayed info of " + first);
    }
}

void forkDemo() {
    printHeader("PROCESS CREATION");
    cout << "Creating child processes...\n";
    cout << "Parent PID: " << getpid() << "\n" << flush;

    pid_t children[2];
    for (int i = 0; i < 2; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            cout << "fork() failed: " << strerror(errno) << "\n";
            return;
        }
        if (pid == 0) {
            cout << "Child " << (i + 1) << " PID: " << getpid()
                 << " (parent " << getppid() << ")\n" << flush;
            if (i == 0) {
                long sum = 0;
                for (int n = 1; n <= 1000; n++) {
                    sum += n;
                }
                cout << "Child 1: sum of 1 to 1000 is " << sum << "\n";
            } else {
                int count = 0;
                DIR *dir = opendir(".");
                if (dir != nullptr) {
                    while (readdir(dir) != nullptr) {
                        count++;
                    }
                    closedir(dir);
                }
                cout << "Child 2: current directory has " << count << " entries\n";
            }
            cout << "Child " << (i + 1) << ": Task completed.\n" << flush;
            _exit(0);
        }
        children[i] = pid;
    }

    ifstream status("/proc/self/status");
    string line;
    while (getline(status, line)) {
        if (line.compare(0, 6, "VmRSS:") == 0) {
            cout << "Parent task: my memory use is " << line << "\n";
            break;
        }
    }

    for (int i = 0; i < 2; i++) {
        waitpid(children[i], nullptr, 0);
    }
    cout << "Parent: Both child processes completed.\n";
    writeLog("Created two child processes with fork()");
}

void execDemo() {
    printHeader("PROCESS EXECUTION");
    for (int round = 0; round < 2; round++) {
        const char *program = (round == 0) ? "echo" : "no_such_program_xyz";
        if (round == 0) {
            cout << "\n[Demo 1: exec that works]\n" << flush;
        } else {
            cout << "\n[Demo 2: exec that fails]\n" << flush;
        }

        pid_t pid = fork();
        if (pid < 0) {
            cout << "fork() failed: " << strerror(errno) << "\n";
            return;
        }
        if (pid == 0) {
            cout << "Before exec() call\n";
            cout << "Executing another program (" << program << ")...\n" << flush;
            execlp(program, program, "Hello from the executed program!", (char *)nullptr);
            cout << "exec() failed: " << strerror(errno) << "\n" << flush;
            _exit(127);
        }
        int status;
        waitpid(pid, &status, 0);
        cout << "Execution completed. Child " << describeStatus(status) << ".\n";
    }

    cout << "\nWhy nothing after a successful exec() runs:\n";
    cout << "  exec() does not make a new process. It replaces the code, data, heap\n";
    cout << "  and stack of the current one with the new program. The old lines that\n";
    cout << "  came after the exec() call are gone from memory, so they cannot run.\n";
    cout << "  exec() only returns (with -1) when it fails, which is why the error\n";
    cout << "  handling sits right after it.\n";
    writeLog("Demonstrated exec()");
}

void exitCodeDemo(int code) {
    cout << "Parent: Waiting for child...\n" << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "fork() failed\n";
        return;
    }
    if (pid == 0) {
        cout << "Child: Performing task...\n" << flush;
        sleep(1);
        cout << "Child: Task completed.\n";
        cout << "Child: Terminating.\n" << flush;
        exit(code);
    }
    int status;
    pid_t finished = wait(&status);
    cout << "Parent: Child process finished (PID " << finished << ").\n";
    if (WIFEXITED(status)) {
        cout << "Child Exit Status: " << WEXITSTATUS(status) << "\n";
    } else {
        cout << "Child " << describeStatus(status) << "\n";
    }
}

void waitpidDemo() {
    pid_t pid = fork();
    if (pid < 0) {
        cout << "fork() failed\n";
        return;
    }
    if (pid == 0) {
        sleep(2);
        exit(3);
    }
    int status = 0;
    int polls = 0;
    while (waitpid(pid, &status, WNOHANG) == 0) {
        cout << "Parent: child " << pid << " is still running, doing other work...\n" << flush;
        sleep(1);
        polls++;
    }
    cout << "Parent: waitpid(" << pid << ") collected the child after " << polls
         << " checks. Exit status: " << (WIFEXITED(status) ? WEXITSTATUS(status) : -1) << "\n";
}

void orphanDemo() {
    cout << "Creating an orphan: the middle process starts a grandchild and exits first.\n" << flush;
    pid_t middle = fork();
    if (middle < 0) {
        cout << "fork() failed\n";
        return;
    }
    if (middle == 0) {
        pid_t grandchild = fork();
        if (grandchild == 0) {
            cout << "  Grandchild: PID " << getpid() << ", parent for now is " << getppid() << "\n" << flush;
            sleep(2);
            cout << "  Grandchild: I am an ORPHAN now. My new parent PID is " << getppid()
                 << " (adopted by init/systemd)\n" << flush;
            _exit(0);
        }
        _exit(0);
    }
    waitpid(middle, nullptr, 0);
    sleep(3);
}

void zombieDemo() {
    pid_t pid = fork();
    if (pid < 0) {
        cout << "fork() failed\n";
        return;
    }
    if (pid == 0) {
        _exit(0);
    }
    sleep(1);
    cout << "Child " << pid << " has finished but the parent has not waited for it yet:\n";
    runAndPrint("ps -o pid,ppid,stat,comm -p " + to_string(pid));
    cout << "STAT 'Z' means ZOMBIE: the process is dead, only its table entry is left.\n";
    waitpid(pid, nullptr, 0);
    cout << "Parent called waitpid() and the zombie was removed. Checking again:\n";
    int found = runAndPrint("ps -o pid,stat,comm -p " + to_string(pid) + " | tail -n +2 | grep -q .");
    if (found != 0) {
        cout << "Process " << pid << " no longer exists.\n";
    }
}

void explainTermination() {
    cout << "\nNormal termination: the process calls exit() or returns from main. The\n";
    cout << "  kernel frees its resources and the parent reads the exit status with\n";
    cout << "  wait() or waitpid().\n";
    cout << "Orphan process: the PARENT ends first while the child is still RUNNING.\n";
    cout << "  The kernel hands the child to init/systemd (PID 1), which cleans up\n";
    cout << "  after it when it finishes.\n";
    cout << "Zombie process: the CHILD ends first but the parent never calls wait().\n";
    cout << "  The process is dead and uses no CPU or memory, but its entry stays in\n";
    cout << "  the process table with its exit status until the parent collects it.\n";
    cout << "  It shows up as 'Z' or <defunct> in ps.\n";
}

void terminationMenu() {
    printHeader("PROCESS SYNCHRONIZATION");
    cout << "1. exit(0) - success, parent uses wait()\n";
    cout << "2. exit(1) - failure, parent uses wait()\n";
    cout << "3. waitpid() with WNOHANG\n";
    cout << "4. Orphan process demo\n";
    cout << "5. Zombie process demo\n";
    cout << "6. Explain normal, orphan and zombie processes\n";
    int choice = askNumber("Enter choice: ", 1, 6);

    if (choice == 1) exitCodeDemo(0);
    else if (choice == 2) exitCodeDemo(1);
    else if (choice == 3) waitpidDemo();
    else if (choice == 4) orphanDemo();
    else if (choice == 5) zombieDemo();
    else explainTermination();

    writeLog("Process termination demo, option " + to_string(choice));
}

void explainPermissions() {
    cout << "\nPermissions (owner, group and others each get r, w and x):\n";
    cout << "  r (4) read    : file - view contents,  directory - list entries\n";
    cout << "  w (2) write   : file - change it,      directory - add or remove entries\n";
    cout << "  x (1) execute : file - run it,         directory - enter it with cd\n";
    cout << "  755 = rwxr-xr-x  owner can do everything, others can read and run\n";
    cout << "  644 = rw-r--r--  owner can read and write, others can only read\n";
    cout << "  700 = rwx------  only the owner has any access\n";
}

bool applyPermissions(const string &file, const string &octal) {
    bool badLength = octal.size() < 3 || octal.size() > 4;
    if (badLength || octal.find_first_not_of("01234567") != string::npos) {
        cout << "Invalid permission value. Use octal numbers like 755, 644 or 700.\n";
        return false;
    }
    mode_t mode = (mode_t)strtol(octal.c_str(), nullptr, 8);
    if (chmod(file.c_str(), mode) != 0) {
        cout << "Error: could not change permissions: " << strerror(errno) << "\n";
        return false;
    }
    return true;
}

void permissionMenu() {
    printHeader("FILE PERMISSIONS");
    string file = askLine("Enter file name: ");
    if (!pathIsSafe(file)) return;

    struct stat info;
    if (stat(file.c_str(), &info) != 0) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }
    cout << "Current Permissions: " << permissionText(info.st_mode) << "\n";

    string wanted = askLine("Enter new permissions (755, 644, 700... or blank for explanation only): ");
    if (wanted.empty()) {
        explainPermissions();
        return;
    }
    if (!applyPermissions(file, wanted)) return;

    stat(file.c_str(), &info);
    cout << "Permissions updated successfully!\n";
    cout << "New Permissions: " << permissionText(info.st_mode) << "\n";
    explainPermissions();
    writeLog("chmod " + wanted + " " + file);
}

double memoryPercent() {
    ifstream meminfo("/proc/meminfo");
    string key, unit;
    long value;
    long total = 0, available = 0;
    while (meminfo >> key >> value >> unit) {
        if (key == "MemTotal:") total = value;
        else if (key == "MemAvailable:") available = value;
    }
    if (total == 0) return 0.0;
    return 100.0 * (total - available) / total;
}

double diskPercent() {
    struct statvfs fs;
    if (statvfs("/", &fs) != 0 || fs.f_blocks == 0) return 0.0;
    double used = (double)(fs.f_blocks - fs.f_bfree);
    double usable = used + (double)fs.f_bavail;
    return 100.0 * used / usable;
}

void healthReport() {
    printHeader("SYSTEM HEALTH REPORT");
    cout << "Generated: " << firstLineOf("date '+%Y-%m-%d %H:%M:%S'") << "\n";
    cout << "CPU:    " << firstLineOf("lscpu | grep -m1 'Model name' | sed 's/Model name:[ \\t]*//'")
         << " (" << firstLineOf("nproc") << " cores)\n";
    cout << "Load:   " << firstLineOf("cut -d' ' -f1-3 /proc/loadavg") << "\n";
    cout << "Memory: " << firstLineOf("free -h | awk '/^Mem:/ {print $3 \" / \" $2}'") << "\n";
    cout << "Disk:   " << firstLineOf("df -h / | awk 'NR==2 {print $3 \" / \" $2 \" (\" $5 \")\"}'") << "\n";
    cout << "Uptime: " << firstLineOf("uptime -p") << "\n";
    writeLog("Generated system health report");
}

void backupFiles() {
    printHeader("AUTOMATIC BACKUP");
    string folder = "Backup";
    if (!fileExists(folder) && mkdir(folder.c_str(), 0755) != 0) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }
    string list = askLine("Enter file names to back up (separated by spaces): ");
    istringstream names(list);
    string name;
    int done = 0, total = 0;
    while (names >> name) {
        total++;
        if (!pathIsSafe(name)) continue;
        size_t slash = name.find_last_of('/');
        string baseName = (slash == string::npos) ? name : name.substr(slash + 1);
        if (copyFile(name, folder + "/" + baseName)) {
            cout << "Backed up " << name << "\n";
            writeLog("Backed up " + name);
            done++;
        }
    }
    cout << done << " of " << total << " file(s) backed up to ./" << folder << "\n";
}

void processStatusSearch() {
    printHeader("PROCESS STATUS SEARCH");
    string name = askLine("Enter process name: ");
    if (name.empty()) {
        cout << "Name cannot be empty.\n";
        return;
    }
    string quoted = shellQuote(name);
    string command = "pgrep -x -- " + quoted + " > /dev/null && ps -o pid,stat,comm -p $(pgrep -x -- " +
                     quoted + " | paste -sd,)";
    if (runAndPrint(command) != 0) {
        cout << "Process '" << name << "' not found.\n";
    } else {
        cout << "(STAT: R=running S=sleeping D=disk wait T=stopped Z=zombie)\n";
    }
    writeLog("Process status search for " + name);
}

void showLog() {
    printHeader("EXECUTION LOG");
    ifstream log(LOG_FILE);
    string line;
    int count = 0;
    while (getline(log, line)) {
        cout << line << "\n";
        count++;
    }
    if (count == 0) {
        cout << "(log is empty)\n";
    }
}

void permissionAnalyzer() {
    printHeader("PERMISSION ANALYZER");
    string file = askLine("Enter file name: ");
    if (!pathIsSafe(file)) return;

    struct stat info;
    if (stat(file.c_str(), &info) != 0) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }

    const char *who[3] = {"Owner ", "Group ", "Others"};
    mode_t readBit[3] = {S_IRUSR, S_IRGRP, S_IROTH};
    mode_t writeBit[3] = {S_IWUSR, S_IWGRP, S_IWOTH};
    mode_t execBit[3] = {S_IXUSR, S_IXGRP, S_IXOTH};

    cout << "Permissions of " << file << " (" << permissionText(info.st_mode) << ")\n";
    for (int i = 0; i < 3; i++) {
        cout << who[i]
             << ": read=" << ((info.st_mode & readBit[i]) ? "YES" : "no ")
             << " write=" << ((info.st_mode & writeBit[i]) ? "YES" : "no ")
             << " execute=" << ((info.st_mode & execBit[i]) ? "YES" : "no") << "\n";
    }
    writeLog("Analyzed permissions of " + file);
}

void resourceWarning() {
    printHeader("RESOURCE WARNING");
    int memLimit = askNumber("Memory threshold % (1-100): ", 1, 100);
    int diskLimit = askNumber("Disk threshold % (1-100): ", 1, 100);
    double mem = memoryPercent();
    double disk = diskPercent();
    printf("Memory usage: %.1f%%  | Disk usage: %.1f%%\n", mem, disk);

    if (mem >= memLimit) printf("WARNING: memory usage crossed %d%%!\n", memLimit);
    else cout << "Memory is fine.\n";

    if (disk >= diskLimit) printf("WARNING: disk usage crossed %d%%!\n", diskLimit);
    else cout << "Disk is fine.\n";

    writeLog("Resource warning check");
}

void multipleChildren() {
    printHeader("MULTIPLE CHILD MANAGEMENT");
    const int exitCodes[4] = {0, 1, 42, 7};
    pid_t children[4];

    for (int i = 0; i < 4; i++) {
        children[i] = fork();
        if (children[i] < 0) {
            cout << "fork() failed\n";
            return;
        }
        if (children[i] == 0) {
            sleep(1 + i % 2);
            _exit(exitCodes[i]);
        }
        cout << "Created child " << (i + 1) << " with PID " << children[i]
             << " (will exit with " << exitCodes[i] << ")\n";
    }

    for (int i = 0; i < 4; i++) {
        int status;
        waitpid(children[i], &status, 0);
        cout << "Child " << (i + 1) << " (PID " << children[i] << ") " << describeStatus(status) << "\n";
    }
    writeLog("Multiple child management demo");
}

void integrationChallenge() {
    printHeader("INTEGRATION CHALLENGE: STUDENT FILE PROCESSING");
    string folder = "StudentRecords";
    string file = folder + "/student.txt";

    cout << "Step 1: Creating directory " << folder << "\n";
    if (mkdir(folder.c_str(), 0755) != 0 && errno != EEXIST) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }
    cout << "  Directory is ready.\n";

    cout << "Step 2: Creating " << file << "\n";
    {
        ofstream student(file, ios::app);
        if (!student) {
            cout << "Error: could not create the file.\n";
            return;
        }
        student << "Student record\n";
    }
    cout << "  File created.\n";

    cout << "Step 3: Setting permission to 644\n";
    if (!applyPermissions(file, "644")) return;
    struct stat info;
    stat(file.c_str(), &info);
    cout << "  Permission is now " << permissionText(info.st_mode) << "\n";

    cout << "Step 4: Creating a child process with fork()\n" << flush;
    pid_t pid = fork();
    if (pid < 0) {
        cout << "fork() failed: " << strerror(errno) << "\n";
        return;
    }
    if (pid == 0) {
        cout << "Step 5 (child PID " << getpid() << "): exec() is running 'ls -l " << file << "'\n" << flush;
        execlp("ls", "ls", "-l", file.c_str(), (char *)nullptr);
        cout << "exec() failed: " << strerror(errno) << "\n" << flush;
        _exit(127);
    }

    cout << "Step 6: Parent is waiting for child " << pid << "...\n" << flush;
    int status;
    waitpid(pid, &status, 0);
    cout << "Step 7: Final process status: child " << describeStatus(status) << "\n";

    cout << "Step 8: Backing up the student file\n";
    string backupFolder = "Backup";
    if (!fileExists(backupFolder) && mkdir(backupFolder.c_str(), 0755) != 0) {
        cout << "Error: " << strerror(errno) << "\n";
        return;
    }
    string backupFile = backupFolder + "/student_backup.txt";
    if (fileExists(backupFile)) {
        unlink(backupFile.c_str());
    }
    if (copyFile(file, backupFile)) {
        cout << "  Backup created: " << backupFile << "\n";
    }
    cout << "Integration challenge completed!\n";
    writeLog("Integration challenge completed");
}

void advancedMenu() {
    printHeader("ADVANCED FEATURES");
    cout << "1. System Health Report\n";
    cout << "2. Automatic Backup\n";
    cout << "3. Process Status Search\n";
    cout << "4. View Execution Log\n";
    cout << "5. Permission Analyzer\n";
    cout << "6. Resource Warning\n";
    cout << "7. Multiple Child Management\n";
    cout << "8. Integration Challenge\n";
    cout << "9. Back\n";
    int choice = askNumber("Enter choice: ", 1, 9);

    switch (choice) {
        case 1: healthReport(); break;
        case 2: backupFiles(); break;
        case 3: processStatusSearch(); break;
        case 4: showLog(); break;
        case 5: permissionAnalyzer(); break;
        case 6: resourceWarning(); break;
        case 7: multipleChildren(); break;
        case 8: integrationChallenge(); break;
        default: break;
    }
}

int main() {
    writeLog("Toolkit started");
    while (true) {
        cout << "\n========================================\n";
        cout << " LINUX SYSTEM ADMINISTRATION TOOLKIT\n";
        cout << "========================================\n";
        cout << "1. System Information\n";
        cout << "2. Process Monitoring\n";
        cout << "3. File and Directory Management\n";
        cout << "4. Process Creation (fork)\n";
        cout << "5. Process Execution (exec)\n";
        cout << "6. Process Termination and Synchronization\n";
        cout << "7. File Permissions Management\n";
        cout << "8. Advanced Features\n";
        cout << "9. Exit\n";
        int choice = askNumber("Enter your choice: ", 1, 9);

        switch (choice) {
            case 1: showSystemInfo(); break;
            case 2: processMenu(); break;
            case 3: fileMenu(); break;
            case 4: forkDemo(); break;
            case 5: execDemo(); break;
            case 6: terminationMenu(); break;
            case 7: permissionMenu(); break;
            case 8: advancedMenu(); break;
            case 9:
                writeLog("Toolkit exited");
                cout << "Goodbye!\n";
                return 0;
        }
    }
}
