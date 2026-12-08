#include "types.h"
#include "param.h"
#include "fs.h"
#include "spinlock.h"
#include "sleeplock.h"
#include "file.h"
#include "buf.h"
#include "stat.h"
#include "defs.h"
#include "fat32.h"

#define SECTOR 512
#define ENTRY 32
#define ENTRIES (SECTOR / ENTRY)
#define VOLUME_SECTORS (FAT32_BLOCKS * (BSIZE / SECTOR))
#define END_CHAIN 0x0fffffffU
#define DIRECTORY 0x80000000U
#define ATTR_DIR 0x10
#define ATTR_VOLUME 0x08
#define ATTR_READONLY 0x01

static struct {
  struct sleeplock lock;
  uint firstfat, fats, fatsectors, firstdata, spc, limit, root, hint;
  uint fsinfo, backup;
  int dirty;
} fat;

static uint
le16(const uchar *data)
{
  return data[0] | (uint)data[1] << 8;
}

static uint
le32(const uchar *data)
{
  return le16(data) | le16(data + 2) << 16;
}

static void
put16(uchar *data, uint value)
{
  data[0] = value;
  data[1] = value >> 8;
}

static void
put32(uchar *data, uint value)
{
  put16(data, value);
  put16(data + 2, value >> 16);
}

static struct buf *
sector(uint number, uchar **data)
{
  struct buf *bp = bread(FATDEV, FAT32_START + number / (BSIZE / SECTOR));
  *data = bp->data + (number % (BSIZE / SECTOR)) * SECTOR;
  return bp;
}

static int
valid(uint cluster)
{
  return cluster >= 2 && cluster < fat.limit;
}

uint
fat32_init(void)
{
  uchar *data;
  struct buf *bp = sector(0, &data);
  uint total = le32(data + 32);
  fat.spc = data[13];
  fat.firstfat = le16(data + 14);
  fat.fats = data[16];
  fat.fatsectors = le32(data + 36);
  fat.root = le32(data + 44);
  fat.fsinfo = le16(data + 48);
  fat.backup = le16(data + 50);
  int supported = le16(data + 510) == 0xaa55 && le16(data + 11) == SECTOR &&
    fat.spc && fat.spc <= 64 && !(fat.spc & (fat.spc - 1)) && fat.firstfat &&
    fat.fats >= 1 && fat.fats <= 2 && fat.fatsectors && fat.fatsectors < total &&
    !le16(data + 17) && !le16(data + 22) && !le16(data + 42) &&
    !(le16(data + 40) & 0x80) && total <= VOLUME_SECTORS;
  brelse(bp);
  fat.firstdata = fat.firstfat + fat.fats * fat.fatsectors;
  if (!supported || fat.firstdata >= total)
    return 0;
  fat.limit = (total - fat.firstdata) / fat.spc + 2;
  if (fat.limit < 65527 || fat.limit > fat.fatsectors * (SECTOR / 4) || !valid(fat.root))
    return 0;
  fat.hint = 2;
  initsleeplock(&fat.lock, "fat32");
  return DIRECTORY | fat.root;
}

static uint
clustersector(uint cluster)
{
  return fat.firstdata + (cluster - 2) * fat.spc;
}

static uint
fatget(uint cluster)
{
  uchar *data;
  struct buf *bp = sector(fat.firstfat + cluster / (SECTOR / 4), &data);
  uint value = le32(data + (cluster % (SECTOR / 4)) * 4) & END_CHAIN;
  brelse(bp);
  return value;
}

static void
invalidate_info(uint number)
{
  if (!number || number >= fat.firstfat)
    return;
  uchar *data;
  struct buf *bp = sector(number, &data);
  if (le32(data) == 0x41615252 && le32(data + 484) == 0x61417272) {
    put32(data + 488, ~0U);
    put32(data + 492, ~0U);
    bwrite(bp);
  }
  brelse(bp);
}

static void
fatset(uint cluster, uint value)
{
  if (!fat.dirty) {
    invalidate_info(fat.fsinfo);
    if (fat.backup && fat.fsinfo < fat.firstfat)
      invalidate_info(fat.backup + fat.fsinfo);
    fat.dirty = 1;
  }
  for (uint copy = 0; copy < fat.fats; copy++) {
    uchar *data;
    struct buf *bp = sector(fat.firstfat + copy * fat.fatsectors +
                            cluster / (SECTOR / 4), &data);
    uchar *entry = data + (cluster % (SECTOR / 4)) * 4;
    put32(entry, (le32(entry) & ~END_CHAIN) | value);
    bwrite(bp);
    brelse(bp);
  }
}

static uint
alloccluster(void)
{
  for (uint count = 2; count < fat.limit; count++) {
    uint cluster = fat.hint++;
    if (fat.hint == fat.limit)
      fat.hint = 2;
    if (fatget(cluster) != 0)
      continue;
    fatset(cluster, END_CHAIN);
    for (uint offset = 0; offset < fat.spc; offset++) {
      uchar *data;
      struct buf *bp = sector(clustersector(cluster) + offset, &data);
      memset(data, 0, SECTOR);
      bwrite(bp);
      brelse(bp);
    }
    return cluster;
  }
  return 0;
}

static void
freechain(uint cluster)
{
  while (valid(cluster)) {
    uint next = fatget(cluster);
    if (!next)
      break;
    fatset(cluster, 0);
    cluster = next;
  }
}

static uint
entrycluster(const uchar *data)
{
  return ((le16(data + 20) << 16) | le16(data + 26)) & END_CHAIN;
}

static void
setcluster(uchar *data, uint cluster)
{
  put16(data + 20, cluster >> 16);
  put16(data + 26, cluster);
}

static void
getentry(uint key, uchar *entry)
{
  uchar *data;
  struct buf *bp = sector(key / ENTRIES, &data);
  memmove(entry, data + (key % ENTRIES) * ENTRY, ENTRY);
  brelse(bp);
}

static void
putentry(uint key, const uchar *entry)
{
  uchar *data;
  struct buf *bp = sector(key / ENTRIES, &data);
  memmove(data + (key % ENTRIES) * ENTRY, entry, ENTRY);
  bwrite(bp);
  brelse(bp);
}

static int
shortname(const char *name, uchar *shortname)
{
  const char *allowed = "!#$%&'()-@^_`{}~";
  memset(shortname, ' ', 11);
  uint length = 0, base = 0;
  for (uint index = 0; index < DIRSIZ && name[index]; index++) {
    uchar ch = name[index];
    if (ch == '.' && !base && length) {
      base = 8;
      length = 0;
      continue;
    }
    if (ch >= 'a' && ch <= 'z')
      ch -= 'a' - 'A';
    if (length == (base ? 3 : 8) ||
        !((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || strchr(allowed, ch)))
      return -1;
    shortname[base + length++] = ch;
  }
  return length ? 0 : -1;
}

static int
visible(const uchar *entry)
{
  return entry[0] && entry[0] != 0xe5 && !(entry[11] & ATTR_VOLUME);
}

static uint
directory_size(uint cluster)
{
  uint count = 0;
  for (; valid(cluster) && count < fat.limit - 2; count++)
    cluster = fatget(cluster);
  return count * fat.spc * ENTRIES * sizeof(struct dirent);
}

void
fat32_load(struct inode *ip)
{
  ip->nlink = 1;
  ip->major = ip->minor = 0;
  if (ip->inum & DIRECTORY) {
    ip->type = T_DIR;
    ip->addrs[0] = ip->inum & ~DIRECTORY;
    ip->size = directory_size(ip->addrs[0]);
  } else {
    uchar entry[ENTRY];
    getentry(ip->inum, entry);
    ip->type = T_FILE;
    ip->addrs[0] = entrycluster(entry);
    ip->minor = entry[11] & ATTR_READONLY;
    ip->size = le32(entry + 28);
  }
}

static uint
findentry(struct inode *dir, const uchar *name, uint *free, uint *last)
{
  uint cluster = dir->addrs[0];
  for (uint count = 0; valid(cluster) && count < fat.limit - 2; count++) {
    *last = cluster;
    uint first = clustersector(cluster);
    for (uint offset = 0; offset < fat.spc; offset++) {
      uchar *data;
      struct buf *bp = sector(first + offset, &data);
      for (uint slot = 0; slot < ENTRIES; slot++) {
        const uchar *entry = data + slot * ENTRY;
        uint key = (first + offset) * ENTRIES + slot;
        if ((!entry[0] || entry[0] == 0xe5) && !*free)
          *free = key;
        if (!entry[0] || (visible(entry) && !memcmp(entry, name, 11))) {
          uint match = entry[0] ? key : 0;
          brelse(bp);
          return match;
        }
      }
      brelse(bp);
    }
    cluster = fatget(cluster);
  }
  return 0;
}

uint
fat32_lookup(struct inode *dir, const char *name, uint *off)
{
  if (!strncmp(name, ".", DIRSIZ))
    return dir->inum;
  if (!strncmp(name, "..", DIRSIZ)) {
    if (dir->addrs[0] == fat.root)
      return ROOTINO;
    uchar entry[ENTRY];
    getentry(clustersector(dir->addrs[0]) * ENTRIES + 1, entry);
    uint parent = entrycluster(entry);
    return !parent ? DIRECTORY | fat.root : valid(parent) ? DIRECTORY | parent : 0;
  }
  uchar name83[11], entry[ENTRY];
  uint free = 0, last = 0;
  if (shortname(name, name83) < 0)
    return 0;
  uint key = findentry(dir, name83, &free, &last);
  if (!key)
    return 0;
  if (off)
    *off = key;
  getentry(key, entry);
  if (entry[11] & ATTR_DIR) {
    uint cluster = entrycluster(entry);
    return valid(cluster) ? DIRECTORY | cluster : 0;
  }
  return key;
}

static void
newentry(uchar *entry, const uchar *name, uint cluster, int attr)
{
  memset(entry, 0, ENTRY);
  memmove(entry, name, 11);
  entry[11] = attr;
  put16(entry + 16, 0x21);
  put16(entry + 18, 0x21);
  put16(entry + 24, 0x21);
  setcluster(entry, cluster);
}

uint
fat32_create(struct inode *dir, const char *name, int type)
{
  uchar name83[11], entry[ENTRY];
  uint free = 0, last = 0, cluster = 0, result = 0;
  if ((type != T_FILE && type != T_DIR) || shortname(name, name83) < 0 ||
      findentry(dir, name83, &free, &last))
    return 0;
  acquiresleep(&fat.lock);
  if (type == T_DIR && !(cluster = alloccluster()))
    goto done;
  if (!free) {
    uint extra = alloccluster();
    if (!extra) {
      freechain(cluster);
      goto done;
    }
    fatset(last, extra);
    free = clustersector(extra) * ENTRIES;
    dir->size += fat.spc * ENTRIES * sizeof(struct dirent);
  }
  if (type == T_DIR) {
    uint first = clustersector(cluster) * ENTRIES;
    newentry(entry, (const uchar *)".          ", cluster, ATTR_DIR);
    putentry(first, entry);
    uint parent = dir->addrs[0] == fat.root ? 0 : dir->addrs[0];
    newentry(entry, (const uchar *)"..         ", parent, ATTR_DIR);
    putentry(first + 1, entry);
  }
  newentry(entry, name83, cluster, type == T_DIR ? ATTR_DIR : 0x20);
  putentry(free, entry);
  result = type == T_DIR ? DIRECTORY | cluster : free;
done:
  releasesleep(&fat.lock);
  return result;
}

static uint
chain_at(uint cluster, uint index)
{
  if (index >= fat.limit - 2)
    return 0;
  while (index-- && valid(cluster))
    cluster = fatget(cluster);
  return valid(cluster) ? cluster : 0;
}

static void
readdir(struct inode *ip, uint index, struct dirent *out)
{
  uint slots = fat.spc * ENTRIES;
  uint cluster = chain_at(ip->addrs[0], index / slots);
  uchar entry[ENTRY];
  memset(out, 0, sizeof(*out));
  if (!cluster)
    return;
  getentry(clustersector(cluster) * ENTRIES + index % slots, entry);
  if (!visible(entry))
    return;
  uint len = 0;
  for (uint pos = 0; pos < 8 && entry[pos] != ' '; pos++)
    out->name[len++] = entry[pos];
  if (entry[8] != ' ') {
    out->name[len++] = '.';
    for (uint pos = 8; pos < 11 && entry[pos] != ' '; pos++)
      out->name[len++] = entry[pos];
  }
  out->inum = 1;
}

int
fat32_unlink(struct inode *ip, uint key)
{
  if (ip->addrs[0] == fat.root || ip->minor || inodebusy(ip))
    return -1;
  if (ip->type == T_DIR) {
    for (uint index = 2; index < ip->size / sizeof(struct dirent); index++) {
      struct dirent item;
      readdir(ip, index, &item);
      if (item.inum)
        return -1;
    }
  }
  uchar entry[ENTRY];
  getentry(key, entry);
  entry[0] = 0xe5;
  putentry(key, entry);
  acquiresleep(&fat.lock);
  ip->valid = 0;
  freechain(ip->addrs[0]);
  releasesleep(&fat.lock);
  return 0;
}

static void
updatefile(struct inode *ip)
{
  uchar entry[ENTRY];
  getentry(ip->inum, entry);
  setcluster(entry, ip->addrs[0]);
  put32(entry + 28, ip->size);
  putentry(ip->inum, entry);
}

void
fat32_truncate(struct inode *ip)
{
  acquiresleep(&fat.lock);
  uint old = ip->addrs[0];
  ip->addrs[0] = 0;
  ip->size = 0;
  updatefile(ip);
  freechain(old);
  releasesleep(&fat.lock);
}

int
fat32_read(struct inode *ip, int user, uint64 dst, uint off, uint count)
{
  if (off >= ip->size)
    return 0;
  if (count > ip->size - off)
    count = ip->size - off;
  uint done = 0;
  while (done < count) {
    uint size;
    int result;
    if (ip->type == T_DIR) {
      struct dirent entry;
      readdir(ip, off / sizeof(entry), &entry);
      uint part = off % sizeof(entry);
      size = sizeof(entry) - part;
      if (size > count - done)
        size = count - done;
      result = either_copyout(user, dst + done, (char *)&entry + part, size);
    } else {
      uint cluster = chain_at(ip->addrs[0], off / (fat.spc * SECTOR));
      if (!cluster)
        return done ? (int)done : -1;
      uint part = off % SECTOR;
      size = SECTOR - part;
      if (size > count - done)
        size = count - done;
      uchar *data;
      struct buf *bp = sector(clustersector(cluster) + (off / SECTOR) % fat.spc, &data);
      result = either_copyout(user, dst + done, (char *)data + part, size);
      brelse(bp);
    }
    if (result < 0)
      return -1;
    off += size;
    done += size;
  }
  return done;
}

int
fat32_write(struct inode *ip, int user, uint64 src, uint off, uint count)
{
  if (ip->type != T_FILE || ip->minor || off > ip->size || off + count < off)
    return -1;
  uint done = 0;
  uchar bytes[SECTOR];
  acquiresleep(&fat.lock);
  while (done < count) {
    uint index = off / (fat.spc * SECTOR);
    uint part = off % SECTOR, size = SECTOR - part;
    if (size > count - done)
      size = count - done;
    if (either_copyin(bytes, user, src + done, size) < 0)
      break;
    uint cluster = chain_at(ip->addrs[0], index);
    if (!cluster) {
      uint previous = index ? chain_at(ip->addrs[0], index - 1) : 0;
      if ((index && !previous) || !(cluster = alloccluster()))
        break;
      if (previous)
        fatset(previous, cluster);
      else
        ip->addrs[0] = cluster;
    }
    uchar *data;
    struct buf *bp = sector(clustersector(cluster) + (off / SECTOR) % fat.spc, &data);
    memmove(data + part, bytes, size);
    bwrite(bp);
    brelse(bp);
    off += size;
    done += size;
  }
  if (off > ip->size) {
    ip->size = off;
    updatefile(ip);
  }
  releasesleep(&fat.lock);
  return done || !count ? (int)done : -1;
}
