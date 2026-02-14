#pragma once
#include <fstream>

#define BLOCK_SIZE 4096
#define TOTAL_BLOCKS 1024
#define DISK_COUNT 2

class RAID1 {
public:
    RAID1();
    void init();
    void writeBlock(int blockNo, const char* data);
    bool readBlock(int blockNo, char* buffer);
    void failDisk(int id);

private:
    std::fstream disks[DISK_COUNT];
    bool healthy[DISK_COUNT];
    void ensureDiskSize(std::fstream& disk);
};
