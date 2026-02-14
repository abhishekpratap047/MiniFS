#pragma once
#include "raid.h"
#include <string>

#define MAX_INODES 64
#define DATA_START_BLOCK 20

struct Inode {
    bool used;
    bool isDir;
    int size;
    int direct[10];
};

struct DirEntry {
    char name[32];
    int inode;
};

class FileSystem {
public:
    FileSystem(RAID1& r);

    bool loadMetadata();
    void mkfs();

    void ls();
    void mkdir(const std::string& name);
    void cd(const std::string& name);
    void create(const std::string& name);
    void write(const std::string& name, const std::string& data);
    void cat(const std::string& name);

private:
    RAID1& raid;

    bool blockBitmap[TOTAL_BLOCKS];
    bool inodeBitmap[MAX_INODES];
    Inode inodeTable[MAX_INODES];
    int cwd;

    int allocBlock();
    int allocInode();

    void writeBlock(int blk, const void* data);
    void readBlock(int blk, void* data);

    void syncMetadata();
};
