#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cecompr_nt.h"

#define CHUNKSIZE 0x10000

bool decompress_file(const char* in_file, const char* out_file)
{
    bool r = true;

    // open the files
    FILE* fp = fopen(in_file, "rb");
    if (fp == NULL) {
        printf("Failed to open input file.\n");
        return false;
    }
    FILE* of = fopen(out_file, "wb");
    if (of == NULL) {
        printf("Failed to open output file.\n");
        fclose(fp);
        return false;
    }

    // read the header of the input file
    uint32_t in_magic = 0;
    uint32_t in_origLength = 0;
    fread(&in_magic, sizeof(uint32_t), 1, fp);
    fread(&in_origLength, sizeof(uint32_t), 1, fp);
    // 'XPRS' magic (LE)
    if (in_magic != 0x53525058 || in_origLength == 0)
    {
        printf("Input file is in invalid format.\n");
        fclose(fp);
        fclose(of);
        return false;
    }
    printf("Original file length: %i\n", in_origLength);

    // get the number of chunks
    int numChunks = in_origLength / CHUNKSIZE;
    if ((in_origLength % CHUNKSIZE) >= 0) numChunks++;
    printf("Number of chunks: %i\n", numChunks);

    // create a decompression context
    uint32_t compHandle = XPR_DecompressOpen(CHUNKSIZE);
    uint8_t* inBuffer = (uint8_t*)malloc(CHUNKSIZE);
    uint8_t* outBuffer = (uint8_t *)malloc(CHUNKSIZE);
    if (inBuffer == NULL || outBuffer == NULL)
    {
        printf("Failed to allocate buffers.");
        fclose(fp);
        fclose(of);
        return false;
    }

    // iterate through each compressed chunk in the file and then decompress it
    for (int i = 0; i < numChunks; i++)
    {
        // read the length of the compressed chunk
        uint32_t compLen = 0;
        uint32_t uncompLen = CHUNKSIZE;
        if (fread(&compLen, sizeof(uint32_t), 1, fp) != 1)
        {
            printf("Failed to read compression chunk length.\n");
            r = false;
            break;
        }
        // check if the 31st bit is set
        // this means the size of the uncompressed data isn't the usual
        if ((compLen & 0x40000000) == 0x40000000)
        {
            compLen &= 0x3FFFFFFF;
            if (fread(&uncompLen, sizeof(uint32_t), 1, fp) != 1)
            {
                printf("Failed to read compression chunk decompressed length.\n");
                r = false;
                break;
            }
        }
        printf("Compressed length: 0x%x (uncompressed: 0x%x)\n", compLen, uncompLen);
        // read the length of the chunk
        if (fread(inBuffer, 1, compLen, fp) != compLen)
        {
            printf("Failed to read compression chunk.\n");
            r = false;
            break;
        }
        // decompress the chunk
        uint32_t actualDecomp = XPR_DecompressDecode(compHandle, outBuffer, uncompLen, inBuffer, compLen);
        if ((int)actualDecomp >= 0) 
        {
            if (fwrite(outBuffer, 1, actualDecomp, of) != actualDecomp)
            {
                printf("Failed to write decompressed chunk.\n");
                r = false;
                break;
            }
        }
        else
        {
            printf("Decompression failed. %08x\n", actualDecomp);
            r = false;
            break;
        }
    }
    if (r == true)
    {
        printf("Decompression successful!\n");
    }
    // clean up
    free(inBuffer);
    free(outBuffer);
    fclose(fp);
    fclose(of);
    XPR_DecompressClose(compHandle);
    return r;
}

bool compress_file(const char* in_file, const char* out_file)
{
    bool r = true;

    // open the files
    FILE* fp = fopen(in_file, "rb");
    if (fp == NULL) {
        printf("Failed to open input file.\n");
        return false;
    }
    FILE* of = fopen(out_file, "wb");
    if (of == NULL) {
        printf("Failed to open output file.\n");
        fclose(fp);
        return false;
    }

    // get the original file length
    fseek(fp, 0, SEEK_END);
    uint32_t origLength = (uint32_t)ftell(fp);
    fseek(fp, 0, SEEK_SET);
    printf("Original file length: %i\n", origLength);

    // write the file header
    uint32_t magic = 0x53525058;
    if (fwrite(&magic, sizeof(uint32_t), 1, of) != 1) {
        printf("Failed to write file magic.\n");
        fclose(fp);
        fclose(of);
        return false;
    }
    if (fwrite(&origLength, sizeof(uint32_t), 1, of) != 1) {
        printf("Failed to write file length.\n");
        fclose(fp);
        fclose(of);
        return false;
    }

    // get the number of chunks we're going to be writing to the file
    int numChunks = origLength / CHUNKSIZE;
    if ((origLength % CHUNKSIZE) >= 0) numChunks++;
    printf("Number of chunks: %i\n", numChunks);

    // create a compression context
    uint32_t compHandle = XPR_CompressOpen(CHUNKSIZE);
    uint8_t* inBuffer = (uint8_t*)malloc(CHUNKSIZE);
    uint8_t* outBuffer = (uint8_t*)malloc(CHUNKSIZE);
    if (inBuffer == NULL || outBuffer == NULL)
    {
        printf("Failed to allocate buffers.");
        fclose(fp);
        fclose(of);
        return false;
    }

    // iterate through the chunks we're supposed to be compressing
    for (int i = 0; i < numChunks; i++)
    {
        uint32_t offset = i * CHUNKSIZE;
        uint32_t chunkSize = CHUNKSIZE;
        if ((origLength - offset) < CHUNKSIZE)
            chunkSize = (origLength - offset);
        // read the chunk from the original file
        if (fread(inBuffer, 1, chunkSize, fp) != chunkSize)
        {
            printf("Failed to read chunk from file.\n");
            r = false;
            break;
        }
        uint32_t actualComp = XPR_CompressEncode(compHandle, outBuffer, CHUNKSIZE, inBuffer, chunkSize);
        if ((int)actualComp >= 0)
        {
            printf("Compressed length: 0x%x (uncompressed: 0x%x)\n", actualComp, chunkSize);
            // the size to write to the buffer is the length of compressed data
            // with the 31st bit set if the uncompressed data length is less than CHUNKSIZE
            uint32_t sizetoWrite = actualComp | ((chunkSize < CHUNKSIZE) ? 0x40000000 : 0);
            if (fwrite(&sizetoWrite, sizeof(uint32_t), 1, of) != 1)
            {
                printf("Failed to write chunk length to file.\n");
                r = false;
                break;
            }
            // if the 31st bit is set, we have to write the uncompressed data chunk size
            if (chunkSize < CHUNKSIZE)
            {
                if (fwrite(&chunkSize, sizeof(uint32_t), 1, of) != 1)
                {
                    printf("Failed to write chunk length to file.\n");
                    r = false;
                    break;
                }
            }
            // write the actual compressed data to the file
            if (fwrite(outBuffer, 1, actualComp, of) != actualComp)
            {
                printf("Failed to write compressed chunk.\n");
                r = false;
                break;
            }
        }
        else
        {
            printf("Compression failed. %08x\n", actualComp);
            r = false;
            break;
        }
    }
    if (r == true)
    {
        printf("Compression successful!\n");
    }
    // clean up
    free(inBuffer);
    free(outBuffer);
    fclose(fp);
    fclose(of);
    XPR_CompressClose(compHandle);
    return r;
}

int PrintUsage(const char **argv)
{
    printf("Usage: %s [decompress/compress] [input file] [output file]\n", argv[0]);
    return 0;
}

int main(int argc, const char **argv)
{
    if (!InitCecompr())
    {
        printf("Couldn't load the cecompr_nt.dll library!\n");
        return -1;
    }

    // get the arguments
    if (argc != 4)
        return PrintUsage(argv);
    const char* verb = argv[1];
    const char* infile = argv[2];
    const char* outfile = argv[3];

    if (_stricmp(verb, "compress") == 0)
    {
        if (!compress_file(infile, outfile))
        {
            printf("Failed to compress file!\n");
            return -2;
        }
    }
    else if (_stricmp(verb, "decompress") == 0)
    {
        if (!decompress_file(infile, outfile))
        {
            printf("Failed to decompress file!\n");
            return -2;
        }
    }
    else
    {
        printf("Invalid verb '%s'!\n", verb);
        PrintUsage(argv);
        return -3;
    }
    
    return 0;
}
