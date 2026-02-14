# Mini File System with RAID-1

A simple user-space file system written in C++ with a RAID-1 (mirroring) storage layer. Virtual disks are implemented using binary files.

## Features
- Inode-based file system
- Directory support (`mkdir`, `cd`, `ls`)
- File operations (`create`, `write`, `cat`)
- Persistent metadata (survives restart)
- RAID-1 mirroring for fault tolerance
- Disk failure simulation

## Build & Run (Windows)
Compile:
g++ -std=c++17 main.cpp fs.cpp raid.cpp -o mfs.exe

Run:
.\mfs.exe

## Usage
mkfs                 format file system  
mkdir <dir>          create directory  
cd <dir>             change directory  
ls                   list contents  
create <file>        create file  
write <file> <data>  write data to file  
cat <file>           read file  
fail <id>            simulate disk failure  
exit                 exit file system  

## Example
mfs> mkfs  
mfs> mkdir docs  
mfs> cd docs  
mfs> create notes  
mfs> write notes Hello World  
mfs> cat notes  

## Notes
- RAID-1 mirrors data to two disks (`disk0.bin` and `disk1.bin`)
- File system continues to work if one disk fails
- Maximum file size is one block (4 KB)

## Author
Abhishek Pratap
