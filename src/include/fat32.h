#ifndef XV6_FAT32_H
#define XV6_FAT32_H

struct inode;
struct dirent;

#define FAT32_START 2048
#define FAT32_BLOCKS 65536

uint fat32_init(void);
void fat32_load(struct inode *);
uint fat32_lookup(struct inode *, const char *, uint *);
uint fat32_create(struct inode *, const char *, int);
int fat32_unlink(struct inode *, uint);
int fat32_read(struct inode *, int, uint64, uint, uint);
int fat32_write(struct inode *, int, uint64, uint, uint);
void fat32_truncate(struct inode *);

#endif
