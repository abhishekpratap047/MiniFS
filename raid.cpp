#include "raid.h"
#include <iostream>
using namespace std;

RAID1::RAID1() {
    for (int i = 0; i < DISK_COUNT; i++)
        healthy[i] = true;
}

void RAID1::ensureDiskSize(fstream &disk) {
    disk.seekp(TOTAL_BLOCKS * BLOCK_SIZE - 1);
    char zero = 0;
    disk.write(&zero, 1);
    disk.flush();
}

void RAID1::init() {
    for (int i = 0; i < DISK_COUNT; i++) {
        string name = "disk" + to_string(i) + ".bin";
        disks[i].open(name, ios::in | ios::out | ios::binary);
        if (!disks[i]) {
            disks[i].open(name, ios::out | ios::binary);
            disks[i].close();
            disks[i].open(name, ios::in | ios::out | ios::binary);
        }
        ensureDiskSize(disks[i]);
    }
}

void RAID1::writeBlock(int blockNo, const char* data) {
    for (int i = 0; i < DISK_COUNT; i++) {
        if (!healthy[i]) continue;
        disks[i].seekp(blockNo * BLOCK_SIZE);
        disks[i].write(data, BLOCK_SIZE);
        disks[i].flush();
    }
}

bool RAID1::readBlock(int blockNo, char* buffer) {
    for (int i = 0; i < DISK_COUNT; i++) {
        if (!healthy[i]) continue;
        disks[i].seekg(blockNo * BLOCK_SIZE);
        disks[i].read(buffer, BLOCK_SIZE);
        return true;
    }
    return false;
}

void RAID1::failDisk(int id) {
    if (id >= 0 && id < DISK_COUNT) {
        healthy[id] = false;
        cout << "Disk " << id << " failed\n";
    }
}
