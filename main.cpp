#include "raid.h"
#include "fs.h"
#include <iostream>
#include <sstream>
using namespace std;

int main() {
    RAID1 raid;
    raid.init();

    FileSystem fs(raid);
    if (!fs.loadMetadata())
        cout << "No filesystem found. Run mkfs.\n";

    while (true) {
        cout << "mfs> ";
        string line;
        getline(cin, line);
        if (line.empty()) continue;

        stringstream ss(line);
        string cmd;
        ss >> cmd;

        if (cmd == "mkfs") fs.mkfs();
        else if (cmd == "ls") fs.ls();
        else if (cmd == "mkdir") { string n; ss >> n; fs.mkdir(n); }
        else if (cmd == "cd") { string n; ss >> n; fs.cd(n); }
        else if (cmd == "create") { string n; ss >> n; fs.create(n); }
        else if (cmd == "write") {
            string n; ss >> n;
            string d; getline(ss, d);
            if (!d.empty() && d[0] == ' ') d.erase(0,1);
            fs.write(n, d);
        }
        else if (cmd == "cat") { string n; ss >> n; fs.cat(n); }
        else if (cmd == "fail") { int id; ss >> id; raid.failDisk(id); }
        else if (cmd == "exit") break;
    }
}
