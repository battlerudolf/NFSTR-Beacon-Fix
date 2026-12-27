// NFSTR 1.1 PC, D3D11. Only the two police flare pixel shaders are replaced.
#define WIN32_LEAN_AND_MEAN
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#include <windows.h>
#include <bcrypt.h>
#include <d3d11.h>
#include <stddef.h>
#include <string.h>

typedef struct {
    DWORD size;
    BYTE sha[32];
    const BYTE *code;
    DWORD length;
    const char *label;
} Flare;
#include "flares.h"

typedef HRESULT (STDMETHODCALLTYPE *CreatePS)(ID3D11Device *,const void *,SIZE_T,
                                             ID3D11ClassLinkage *,ID3D11PixelShader **);
_Static_assert(offsetof(ID3D11DeviceVtbl,CreatePixelShader)==0x3c,"Win32 only");
static CreatePS original;
static ID3D11Device *gameDevice;
static BCRYPT_ALG_HANDLE sha256;
static HANDLE logFile=INVALID_HANDLE_VALUE;

static void report(const char *text){
    if(logFile==INVALID_HANDLE_VALUE)return;
    DWORD written;
    WriteFile(logFile,text,(DWORD)strlen(text),&written,NULL);
    WriteFile(logFile,"\r\n",2,&written,NULL);
}

static HRESULT STDMETHODCALLTYPE createPS(ID3D11Device *device,const void *bytes,SIZE_T length,
                                          ID3D11ClassLinkage *link,ID3D11PixelShader **result){
    if(device==gameDevice && result && !link && bytes && (length==2096 || length==1732)){
        BYTE hash[32];
        if(BCryptHash(sha256,NULL,0,(PUCHAR)bytes,(ULONG)length,hash,sizeof(hash))==0){
            for(unsigned i=0;i<ARRAYSIZE(replacements);++i){
                const Flare *item=&replacements[i];
                if(length!=item->size || memcmp(item->sha,hash,sizeof(hash)))continue;
                HRESULT hr=original(device,item->code,item->length,link,result);
                if(SUCCEEDED(hr)){report(item->label);return hr;}
                report("fallback");
                break;
            }
        }
    }
    return original(device,bytes,length,link,result);
}

static BOOL validBuild(void){
    HMODULE exe=GetModuleHandleW(NULL);
    if(exe!=(HMODULE)0x400000 || exe!=GetModuleHandleW(L"Need For Speed The Run.exe"))return FALSE;
    const IMAGE_NT_HEADERS *nt=(void *)((BYTE *)exe+((IMAGE_DOS_HEADER *)exe)->e_lfanew);
    if(nt->OptionalHeader.SizeOfImage!=0x32fe000)return FALSE;
    return !memcmp((void *)0x7100e0,"\x8b\x0d\xc4\x00\x88\x02\x85\xc9\x74\x49\x53\x56\x57\xe8\xce\xf4",16)
        && !memcmp((void *)0x71f5c0,"\x8b\x81\xd4\x00\x00\x00\xc3",7)
        && !memcmp((void *)0x710115,"\x8b\x07\x8b\x40\x3c\x56\x6a\x00\x51\x52\x57\xff\xd0\x68\x40\x93",16);
}

static DWORD WINAPI start(void *unused){
    (void)unused;
    WCHAR path[MAX_PATH];
    DWORD len=GetEnvironmentVariableW(L"NFSTR_BEACON_TEST_LOG",path,ARRAYSIZE(path));
    if(len && len<ARRAYSIZE(path))
        logFile=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(!validBuild()){report("unsupported game");return 0;}
    // The renderer is constructed after the game's imports are loaded.
    for(int i=0;i<600;++i){
        Sleep(100);
        BYTE *renderer=*(BYTE *volatile *)0x28800c4;
        if(!renderer)continue;
        ID3D11Device *device=*(ID3D11Device *volatile *)(renderer+0xd4);
        if(!device || !device->lpVtbl)continue;
        CreatePS *slot=(CreatePS *)&device->lpVtbl->CreatePixelShader;
        HMODULE owner=NULL;
        original=*slot;
        if(!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)original,&owner) || owner!=GetModuleHandleW(L"d3d11.dll")){
            report("unsupported graphics device");return 0;
        }
        if(BCryptOpenAlgorithmProvider(&sha256,BCRYPT_SHA256_ALGORITHM,NULL,0)!=0)return 0;
        gameDevice=device;
        DWORD old,ignored;
        if(!VirtualProtect(slot,sizeof(*slot),PAGE_READWRITE,&old))return 0;
        void *prev=InterlockedCompareExchangePointer((PVOID volatile *)slot,(PVOID)createPS,(PVOID)original);
        VirtualProtect(slot,sizeof(*slot),old,&ignored);
        report(prev==(void *)original?"ready":"device changed");
        return 0;
    }
    report("no device");
    return 0;
}

__declspec(dllexport) void InitializeASI(void){
    static LONG started;
    if(InterlockedExchange(&started,1))return;
    HANDLE worker=CreateThread(NULL,0,start,NULL,0,NULL);
    if(worker)CloseHandle(worker);
}
