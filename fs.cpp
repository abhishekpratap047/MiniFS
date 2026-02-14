#include "fs.h"
#include <iostream>
#include <cstring>
using namespace std;

FileSystem::FileSystem(RAID1& r) : raid(r) {
    memset(blockBitmap, 0, sizeof(blockBitmap));
    memset(inodeBitmap, 0, sizeof(inodeBitmap));
    memset(inodeTable, 0, sizeof(inodeTable));
    cwd = 0;
}

/* -------- Block helpers -------- */

void FileSystem::writeBlock(int blk, const void* data) {
    char buf[BLOCK_SIZE] = {0};
    memcpy(buf, data, BLOCK_SIZE);
    raid.writeBlock(blk, buf);
}

void FileSystem::readBlock(int blk, void* data) {
    char buf[BLOCK_SIZE] = {0};
    raid.readBlock(blk, buf);
    memcpy(data, buf, BLOCK_SIZE);
}

/* -------- Allocation -------- */

int FileSystem::allocBlock() {
    for (int i = DATA_START_BLOCK; i < TOTAL_BLOCKS; i++) {
        if (!blockBitmap[i]) {
            blockBitmap[i] = true;
            return i;
        }
    }
    return -1;
}

int FileSystem::allocInode() {
    for (int i = 0; i < MAX_INODES; i++) {
        if (!inodeBitmap[i]) {
            inodeBitmap[i] = true;
            return i;
        }
    }
    return -1;
}

/* -------- Metadata (FIXED) -------- */

void FileSystem::syncMetadata() {
    char buf[BLOCK_SIZE] = {0};

    memcpy(buf, inodeBitmap, sizeof(inodeBitmap));
    writeBlock(1, buf);

    memset(buf, 0, BLOCK_SIZE);
    memcpy(buf, blockBitmap, sizeof(blockBitmap));
    writeBlock(2, buf);

    memset(buf, 0, BLOCK_SIZE);
    memcpy(buf, inodeTable, sizeof(inodeTable));
    writeBlock(3, buf);
}

bool FileSystem::loadMetadata() {
    char buf[BLOCK_SIZE] = {0};

    readBlock(1, buf);
    memcpy(inodeBitmap, buf, sizeof(inodeBitmap));
    if (!inodeBitmap[0]) return false;

    readBlock(2, buf);
    memcpy(blockBitmap, buf, sizeof(blockBitmap));

    readBlock(3, buf);
    memcpy(inodeTable, buf, sizeof(inodeTable));

    cwd = 0;
    return true;
}

/* -------- mkfs -------- */

void FileSystem::mkfs() {
    memset(blockBitmap, 0, sizeof(blockBitmap));
    memset(inodeBitmap, 0, sizeof(inodeBitmap));
    memset(inodeTable, 0, sizeof(inodeTable));

    for (int i = 0; i < DATA_START_BLOCK; i++)
        blockBitmap[i] = true;

    inodeBitmap[0] = true;
    inodeTable[0].used = true;
    inodeTable[0].isDir = true;

    int blk = allocBlock();
    inodeTable[0].direct[0] = blk;

    DirEntry root[BLOCK_SIZE / sizeof(DirEntry)];
    for (auto &e : root) e.inode = -1;

    strcpy(root[0].name, ".");
    root[0].inode = 0;
    strcpy(root[1].name, "..");
    root[1].inode = 0;

    writeBlock(blk, root);
    cwd = 0;

    syncMetadata();
    cout << "File system formatted\n";
}

/* -------- Commands -------- */

void FileSystem::ls() {
    DirEntry entries[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], entries);

    bool empty = true;
    for (auto &e : entries) {
        if (e.inode != -1 &&
            strcmp(e.name, ".") &&
            strcmp(e.name, "..")) {
            cout << e.name << endl;
            empty = false;
        }
    }

    if (empty)
        cout << "(empty)\n";
}


void FileSystem::mkdir(const string& name) {
    DirEntry parent[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], parent);

    for (auto &e : parent) {
        if (e.inode != -1 && name == e.name) {
            cout << "mkdir: directory already exists\n";
            return;
        }
    }

    int ino = allocInode();
    int blk = allocBlock();
    if (ino == -1 || blk == -1) {
        cout << "mkdir: no space left\n";
        return;
    }

    inodeTable[ino].used = true;
    inodeTable[ino].isDir = true;
    inodeTable[ino].direct[0] = blk;

    DirEntry dir[BLOCK_SIZE / sizeof(DirEntry)];
    for (auto &e : dir) e.inode = -1;

    strcpy(dir[0].name, ".");
    dir[0].inode = ino;
    strcpy(dir[1].name, "..");
    dir[1].inode = cwd;

    writeBlock(blk, dir);

    for (auto &e : parent) {
        if (e.inode == -1) {
            strcpy(e.name, name.c_str());
            e.inode = ino;
            break;
        }
    }

    writeBlock(inodeTable[cwd].direct[0], parent);
    syncMetadata();
    cout << "Directory created\n";
}


void FileSystem::cd(const string& name) {
    DirEntry entries[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], entries);

    for (auto &e : entries) {
        if (e.inode != -1 && name == e.name) {
            if (!inodeTable[e.inode].isDir) {
                cout << "cd: not a directory\n";
                return;
            }
            cwd = e.inode;
            cout << "Changed directory to " << name << endl;
            return;
        }
    }

    cout << "cd: directory not found\n";
}



void FileSystem::create(const string& name) {
    DirEntry entries[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], entries);

    // check duplicate
    for (auto &e : entries) {
        if (e.inode != -1 && name == e.name) {
            cout << "create: file already exists\n";
            return;
        }
    }

    int ino = allocInode();
    if (ino == -1) {
        cout << "create: no free inodes\n";
        return;
    }

    inodeTable[ino].used = true;
    inodeTable[ino].isDir = false;

    for (auto &e : entries) {
        if (e.inode == -1) {
            strcpy(e.name, name.c_str());
            e.inode = ino;
            break;
        }
    }

    writeBlock(inodeTable[cwd].direct[0], entries);
    syncMetadata();
    cout << "File created\n";
}


void FileSystem::write(const string& name, const string& data) {
    DirEntry entries[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], entries);

    for (auto &e : entries) {
        if (e.inode != -1 && name == e.name) {

            if (inodeTable[e.inode].isDir) {
                cout << "write: " << name << " is a directory\n";
                return;
            }

            int blk = allocBlock();
            if (blk == -1) {
                cout << "write: no space left\n";
                return;
            }

            inodeTable[e.inode].direct[0] = blk;
            inodeTable[e.inode].size = data.size();

            char buf[BLOCK_SIZE] = {0};
            memcpy(buf, data.c_str(), data.size());
            writeBlock(blk, buf);

            syncMetadata();
            cout << "File written\n";
            return;
        }
    }

    cout << "write: file not found\n";
}


void FileSystem::cat(const string& name) {
    DirEntry entries[BLOCK_SIZE / sizeof(DirEntry)];
    readBlock(inodeTable[cwd].direct[0], entries);

    for (auto &e : entries) {
        if (e.inode != -1 && name == e.name) {

            if (inodeTable[e.inode].isDir) {
                cout << "cat: " << name << " is a directory\n";
                return;
            }

            char buf[BLOCK_SIZE] = {0};
            readBlock(inodeTable[e.inode].direct[0], buf);
            cout << buf << endl;
            return;
        }
    }

    //  IMPORTANT: explicit error message
    cout << "cat: file not found\n";
}

