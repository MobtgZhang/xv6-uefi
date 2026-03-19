#ifndef _EFI_H_
#define _EFI_H_

#include <stdint.h>

/*
 * Common UEFI type definitions and protocol structures.
 * Architecture-specific ABI attributes are handled per-arch.
 */

#if defined(ARCH_X86_64)
#define EFIAPI __attribute__((ms_abi))
#else
#define EFIAPI
#endif

typedef uint8_t   BOOLEAN;
typedef int8_t    INT8;
typedef uint8_t   UINT8;
typedef int16_t   INT16;
typedef uint16_t  UINT16;
typedef int32_t   INT32;
typedef uint32_t  UINT32;
typedef int64_t   INT64;
typedef uint64_t  UINT64;
typedef uint64_t  UINTN;
typedef int64_t   INTN;
typedef uint16_t  CHAR16;
typedef void      VOID;

typedef UINTN     EFI_STATUS;
typedef VOID*     EFI_HANDLE;
typedef VOID*     EFI_EVENT;
typedef UINT64    EFI_PHYSICAL_ADDRESS;
typedef UINT64    EFI_VIRTUAL_ADDRESS;

#define IN
#define OUT
#define OPTIONAL

#define TRUE  1
#define FALSE 0

#define EFI_SUCCESS             0
#define EFI_ERROR               0x8000000000000000ULL
#define EFI_LOAD_ERROR          (EFI_ERROR | 1)
#define EFI_INVALID_PARAMETER   (EFI_ERROR | 2)
#define EFI_UNSUPPORTED         (EFI_ERROR | 3)
#define EFI_NOT_FOUND           (EFI_ERROR | 14)
#define EFI_ERR(s)              ((s) & EFI_ERROR)

typedef struct {
    UINT32 Data1;
    UINT16 Data2;
    UINT16 Data3;
    UINT8  Data4[8];
} EFI_GUID;

typedef struct {
    UINT64 Signature;
    UINT32 Revision;
    UINT32 HeaderSize;
    UINT32 CRC32;
    UINT32 Reserved;
} EFI_TABLE_HEADER;

/* ---- Simple Text Output Protocol ---- */

typedef struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

typedef EFI_STATUS (EFIAPI *EFI_TEXT_STRING)(
    IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    IN CHAR16 *String
);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_CLEAR_SCREEN)(
    IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This
);

typedef EFI_STATUS (EFIAPI *EFI_TEXT_SET_ATTRIBUTE)(
    IN EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL *This,
    IN UINTN Attribute
);

struct _EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL {
    VOID                    *Reset;
    EFI_TEXT_STRING         OutputString;
    VOID                    *TestString;
    VOID                    *QueryMode;
    VOID                    *SetMode;
    EFI_TEXT_SET_ATTRIBUTE  SetAttribute;
    EFI_TEXT_CLEAR_SCREEN   ClearScreen;
    VOID                    *SetCursorPosition;
    VOID                    *EnableCursor;
    VOID                    *Mode;
};

/* ---- Graphics Output Protocol (GOP) ---- */

typedef enum {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly,
    PixelFormatMax
} EFI_GRAPHICS_PIXEL_FORMAT;

typedef struct {
    UINT32                     Version;
    UINT32                     HorizontalResolution;
    UINT32                     VerticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT  PixelFormat;
    UINT32                     PixelRedMask;
    UINT32                     PixelGreenMask;
    UINT32                     PixelBlueMask;
    UINT32                     PixelReservedMask;
    UINT32                     PixelsPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    UINT32                                MaxMode;
    UINT32                                Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION  *Info;
    UINTN                                 SizeOfInfo;
    EFI_PHYSICAL_ADDRESS                  FrameBufferBase;
    UINTN                                 FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef struct _EFI_GRAPHICS_OUTPUT_PROTOCOL EFI_GRAPHICS_OUTPUT_PROTOCOL;

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE)(
    IN  EFI_GRAPHICS_OUTPUT_PROTOCOL          *This,
    IN  UINT32                                ModeNumber,
    OUT UINTN                                 *SizeOfInfo,
    OUT EFI_GRAPHICS_OUTPUT_MODE_INFORMATION  **Info
);

typedef EFI_STATUS (EFIAPI *EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE)(
    IN EFI_GRAPHICS_OUTPUT_PROTOCOL *This,
    IN UINT32                       ModeNumber
);

struct _EFI_GRAPHICS_OUTPUT_PROTOCOL {
    EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE  QueryMode;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE    SetMode;
    VOID                                     *Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE        *Mode;
};

#define EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID \
    {0x9042a9de,0x23dc,0x4a38,{0x96,0xfb,0x7a,0xde,0xd0,0x80,0x51,0x6a}}

/* ---- Memory Services ---- */

typedef enum {
    AllocateAnyPages,
    AllocateMaxAddress,
    AllocateAddress,
    MaxAllocateType
} EFI_ALLOCATE_TYPE;

typedef enum {
    EfiReservedMemoryType,
    EfiLoaderCode,
    EfiLoaderData,
    EfiBootServicesCode,
    EfiBootServicesData,
    EfiRuntimeServicesCode,
    EfiRuntimeServicesData,
    EfiConventionalMemory,
    EfiUnusableMemory,
    EfiACPIReclaimMemory,
    EfiACPIMemoryNVS,
    EfiMemoryMappedIO,
    EfiMemoryMappedIOPortSpace,
    EfiPalCode,
    EfiPersistentMemory,
    EfiMaxMemoryType
} EFI_MEMORY_TYPE;

typedef struct {
    UINT32                Type;
    EFI_PHYSICAL_ADDRESS  PhysicalStart;
    EFI_VIRTUAL_ADDRESS   VirtualStart;
    UINT64                NumberOfPages;
    UINT64                Attribute;
} EFI_MEMORY_DESCRIPTOR;

/* ---- File Protocol ---- */

typedef struct _EFI_FILE_PROTOCOL EFI_FILE_PROTOCOL;

#define EFI_FILE_MODE_READ   0x0000000000000001ULL
#define EFI_FILE_MODE_WRITE  0x0000000000000002ULL
#define EFI_FILE_MODE_CREATE 0x8000000000000000ULL

typedef EFI_STATUS (EFIAPI *EFI_FILE_OPEN)(
    IN  EFI_FILE_PROTOCOL *This,
    OUT EFI_FILE_PROTOCOL **NewHandle,
    IN  CHAR16            *FileName,
    IN  UINT64            OpenMode,
    IN  UINT64            Attributes
);

typedef EFI_STATUS (EFIAPI *EFI_FILE_CLOSE)(
    IN EFI_FILE_PROTOCOL *This
);

typedef EFI_STATUS (EFIAPI *EFI_FILE_READ)(
    IN     EFI_FILE_PROTOCOL *This,
    IN OUT UINTN             *BufferSize,
    OUT    VOID              *Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_FILE_GET_INFO)(
    IN     EFI_FILE_PROTOCOL *This,
    IN     EFI_GUID          *InformationType,
    IN OUT UINTN             *BufferSize,
    OUT    VOID              *Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_FILE_SET_POSITION)(
    IN EFI_FILE_PROTOCOL *This,
    IN UINT64            Position
);

struct _EFI_FILE_PROTOCOL {
    UINT64               Revision;
    EFI_FILE_OPEN        Open;
    EFI_FILE_CLOSE       Close;
    VOID                 *Delete;
    EFI_FILE_READ        Read;
    VOID                 *Write;
    VOID                 *GetPosition;
    EFI_FILE_SET_POSITION SetPosition;
    EFI_FILE_GET_INFO    GetInfo;
    VOID                 *SetInfo;
    VOID                 *Flush;
};

typedef struct {
    UINT64 Size;
    UINT64 FileSize;
    UINT64 PhysicalSize;
    UINT64 CreateTime[2];
    UINT64 LastAccessTime[2];
    UINT64 ModificationTime[2];
    UINT64 Attribute;
    CHAR16 FileName[1];
} EFI_FILE_INFO;

#define EFI_FILE_INFO_GUID \
    {0x09576e92,0x6d3f,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}

/* ---- Simple File System Protocol ---- */

typedef struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL EFI_SIMPLE_FILE_SYSTEM_PROTOCOL;

typedef EFI_STATUS (EFIAPI *EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_OPEN_VOLUME)(
    IN  EFI_SIMPLE_FILE_SYSTEM_PROTOCOL *This,
    OUT EFI_FILE_PROTOCOL               **Root
);

struct _EFI_SIMPLE_FILE_SYSTEM_PROTOCOL {
    UINT64                                        Revision;
    EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_OPEN_VOLUME   OpenVolume;
};

#define EFI_SIMPLE_FILE_SYSTEM_PROTOCOL_GUID \
    {0x0964e5b22,0x6459,0x11d2,{0x8e,0x39,0x00,0xa0,0xc9,0x69,0x72,0x3b}}

/* ---- Loaded Image Protocol ---- */

typedef struct {
    UINT32        Revision;
    EFI_HANDLE    ParentHandle;
    VOID          *SystemTable;
    EFI_HANDLE    DeviceHandle;
    VOID          *FilePath;
    VOID          *Reserved;
    UINT32        LoadOptionsSize;
    VOID          *LoadOptions;
    VOID          *ImageBase;
    UINT64        ImageSize;
    EFI_MEMORY_TYPE ImageCodeType;
    EFI_MEMORY_TYPE ImageDataType;
    VOID          *Unload;
} EFI_LOADED_IMAGE_PROTOCOL;

#define EFI_LOADED_IMAGE_PROTOCOL_GUID \
    {0x5B1B31A1,0x9562,0x11d2,{0x8E,0x3F,0x00,0xA0,0xC9,0x69,0x72,0x3B}}

/* ---- Boot Services Table ---- */

typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_PAGES)(
    IN     EFI_ALLOCATE_TYPE     Type,
    IN     EFI_MEMORY_TYPE       MemoryType,
    IN     UINTN                 Pages,
    IN OUT EFI_PHYSICAL_ADDRESS  *Memory
);

typedef EFI_STATUS (EFIAPI *EFI_FREE_PAGES)(
    IN EFI_PHYSICAL_ADDRESS Memory,
    IN UINTN               Pages
);

typedef EFI_STATUS (EFIAPI *EFI_GET_MEMORY_MAP)(
    IN OUT UINTN                *MemoryMapSize,
    OUT    EFI_MEMORY_DESCRIPTOR *MemoryMap,
    OUT    UINTN                *MapKey,
    OUT    UINTN                *DescriptorSize,
    OUT    UINT32               *DescriptorVersion
);

typedef EFI_STATUS (EFIAPI *EFI_ALLOCATE_POOL)(
    IN  EFI_MEMORY_TYPE PoolType,
    IN  UINTN           Size,
    OUT VOID            **Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_FREE_POOL)(
    IN VOID *Buffer
);

typedef EFI_STATUS (EFIAPI *EFI_HANDLE_PROTOCOL)(
    IN  EFI_HANDLE Handle,
    IN  EFI_GUID   *Protocol,
    OUT VOID       **Interface
);

typedef EFI_STATUS (EFIAPI *EFI_EXIT_BOOT_SERVICES)(
    IN EFI_HANDLE ImageHandle,
    IN UINTN      MapKey
);

typedef EFI_STATUS (EFIAPI *EFI_SET_WATCHDOG_TIMER)(
    IN UINTN   Timeout,
    IN UINT64  WatchdogCode,
    IN UINTN   DataSize,
    IN CHAR16  *WatchdogData OPTIONAL
);

typedef EFI_STATUS (EFIAPI *EFI_LOCATE_PROTOCOL)(
    IN  EFI_GUID *Protocol,
    IN  VOID     *Registration OPTIONAL,
    OUT VOID     **Interface
);

typedef struct {
    EFI_TABLE_HEADER  Hdr;

    VOID                  *RaiseTPL;
    VOID                  *RestoreTPL;

    EFI_ALLOCATE_PAGES    AllocatePages;
    EFI_FREE_PAGES        FreePages;
    EFI_GET_MEMORY_MAP    GetMemoryMap;
    EFI_ALLOCATE_POOL     AllocatePool;
    EFI_FREE_POOL         FreePool;

    VOID                  *CreateEvent;
    VOID                  *SetTimer;
    VOID                  *WaitForEvent;
    VOID                  *SignalEvent;
    VOID                  *CloseEvent;
    VOID                  *CheckEvent;

    VOID                  *InstallProtocolInterface;
    VOID                  *ReinstallProtocolInterface;
    VOID                  *UninstallProtocolInterface;
    EFI_HANDLE_PROTOCOL   HandleProtocol;
    VOID                  *Reserved;
    VOID                  *RegisterProtocolNotify;
    VOID                  *LocateHandle;
    VOID                  *LocateDevicePath;
    VOID                  *InstallConfigurationTable;

    VOID                  *LoadImage;
    VOID                  *StartImage;
    VOID                  *Exit;
    VOID                  *UnloadImage;
    EFI_EXIT_BOOT_SERVICES ExitBootServices;

    VOID                  *GetNextMonotonicCount;
    VOID                  *Stall;
    EFI_SET_WATCHDOG_TIMER SetWatchdogTimer;

    VOID                  *ConnectController;
    VOID                  *DisconnectController;

    VOID                  *OpenProtocol;
    VOID                  *CloseProtocol;
    VOID                  *OpenProtocolInformation;

    VOID                  *ProtocolsPerHandle;
    VOID                  *LocateHandleBuffer;
    EFI_LOCATE_PROTOCOL   LocateProtocol;
} EFI_BOOT_SERVICES;

/* ---- System Table ---- */

typedef struct {
    EFI_TABLE_HEADER                 Hdr;
    CHAR16                           *FirmwareVendor;
    UINT32                           FirmwareRevision;
    EFI_HANDLE                       ConsoleInHandle;
    VOID                             *ConIn;
    EFI_HANDLE                       ConsoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL   *ConOut;
    EFI_HANDLE                       StandardErrorHandle;
    VOID                             *StdErr;
    VOID                             *RuntimeServices;
    EFI_BOOT_SERVICES                *BootServices;
    UINTN                            NumberOfTableEntries;
    VOID                             *ConfigurationTable;
} EFI_SYSTEM_TABLE;

#endif
