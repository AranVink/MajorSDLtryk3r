/**
 * Strykore
 * Copyright (c) 2026 Aran Vink, Claude Code Opus and contributors
 *
 * This source code is licensed under the MIT license found in the LICENSE file
 * in the root directory of this source tree.
 */

/*
 * Decode an audio file with Windows' own Media Foundation, for recordings.c. In a file
 * of its own, because windows.h and platform_sdl.h do not go together.
 *
 * The DLLs are loaded here and not by the linker: the "N" editions of Windows lack
 * them, and the game must start there too.
 */
#ifdef _WIN32
#define COBJMACROS
#define INITGUID
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>

typedef HRESULT (WINAPI *StartupFunction)(ULONG, DWORD);
typedef HRESULT (WINAPI *ShutdownFunction)(void);
typedef HRESULT (WINAPI *CreateTypeFunction)(IMFMediaType **);
typedef HRESULT (WINAPI *CreateReaderFunction)(LPCWSTR, IMFAttributes *, IMFSourceReader **);

static int Read(IMFSourceReader *reader, CreateTypeFunction createType,
    int (*add)(void *user, const void *data, int size, int channels, int rate), void *user)
{
    const DWORD stream = (DWORD)MF_SOURCE_READER_FIRST_AUDIO_STREAM;
    IMFMediaType *type = NULL;
    UINT32 channels = 0, rate = 0;
    int isOpen;

    /* Any decoder, to 16-bit PCM */
    if (FAILED(createType(&type))) return 0;
    IMFMediaType_SetGUID(type, &MF_MT_MAJOR_TYPE, &MFMediaType_Audio);
    IMFMediaType_SetGUID(type, &MF_MT_SUBTYPE, &MFAudioFormat_PCM);
    IMFMediaType_SetUINT32(type, &MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
    IMFSourceReader_SetStreamSelection(reader, (DWORD)MF_SOURCE_READER_ALL_STREAMS, FALSE);
    isOpen = SUCCEEDED(IMFSourceReader_SetStreamSelection(reader, stream, TRUE)) &&
        SUCCEEDED(IMFSourceReader_SetCurrentMediaType(reader, stream, NULL, type));
    IMFMediaType_Release(type);
    if (!isOpen || FAILED(IMFSourceReader_GetCurrentMediaType(reader, stream, &type))) return 0;
    IMFMediaType_GetUINT32(type, &MF_MT_AUDIO_NUM_CHANNELS, &channels);
    IMFMediaType_GetUINT32(type, &MF_MT_AUDIO_SAMPLES_PER_SECOND, &rate);
    IMFMediaType_Release(type);
    if (channels == 0 || rate == 0) return 0;

    for (;;) {
        IMFSample *sample = NULL;
        IMFMediaBuffer *buffer = NULL;
        DWORD flags = 0;
        int goOn = 1;

        if (FAILED(IMFSourceReader_ReadSample(reader, stream, 0, NULL, &flags, NULL, &sample))) return 0;
        if (sample != NULL) {
            BYTE *data;
            DWORD size;

            if (SUCCEEDED(IMFSample_ConvertToContiguousBuffer(sample, &buffer))) {
                if (SUCCEEDED(IMFMediaBuffer_Lock(buffer, &data, NULL, &size))) {
                    goOn = add(user, data, (int)size, (int)channels, (int)rate);
                    IMFMediaBuffer_Unlock(buffer);
                }
                IMFMediaBuffer_Release(buffer);
            }
            IMFSample_Release(sample);
        }
        if (flags & MF_SOURCE_READERF_ENDOFSTREAM) {
            add(user, NULL, 0, (int)channels, (int)rate);
            return 1;
        }
        if (!goOn || (flags & (MF_SOURCE_READERF_ERROR | MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED))) return goOn == 0;
    }
}

/* `add` gets NULL after the last sample. Returns false if the file cannot be decoded. */
int MediaFoundationDecode(const char *path,
    int (*add)(void *user, const void *data, int size, int channels, int rate), void *user)
{
    HMODULE platform = LoadLibraryW(L"mfplat.dll"), readWrite = LoadLibraryW(L"mfreadwrite.dll");
    int result = 0;

    if (platform != NULL && readWrite != NULL) {
        StartupFunction startup = (StartupFunction)(void *)GetProcAddress(platform, "MFStartup");
        ShutdownFunction shutdown = (ShutdownFunction)(void *)GetProcAddress(platform, "MFShutdown");
        CreateTypeFunction createType = (CreateTypeFunction)(void *)GetProcAddress(platform, "MFCreateMediaType");
        CreateReaderFunction createReader =
            (CreateReaderFunction)(void *)GetProcAddress(readWrite, "MFCreateSourceReaderFromURL");
        HRESULT com = CoInitializeEx(NULL, COINIT_MULTITHREADED);
        WCHAR widePath[2048];

        if (startup && shutdown && createType && createReader &&
            MultiByteToWideChar(CP_UTF8, 0, path, -1, widePath, 2048) > 0 &&
            SUCCEEDED(startup(MF_VERSION, MFSTARTUP_LITE))) {
            IMFSourceReader *reader = NULL;
            WCHAR *p;

            for (p = widePath; *p; p++) if (*p == L'/') *p = L'\\';
            if (SUCCEEDED(createReader(widePath, NULL, &reader))) {
                result = Read(reader, createType, add, user);
                IMFSourceReader_Release(reader);
            }
            shutdown();
        }
        if (SUCCEEDED(com)) CoUninitialize();
    }
    if (readWrite != NULL) FreeLibrary(readWrite);
    if (platform != NULL) FreeLibrary(platform);
    return result;
}
#endif
