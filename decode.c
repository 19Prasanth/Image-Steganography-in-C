#include <stdio.h>
#include <string.h>

#include "decode.h"
#include "types.h"
#include "common.h"

Status read_and_validate_decode_args(char *argv[],
                                     DecodeInfo *decInfo)
{
    int len;

    len = strlen(argv[2]);

    if(strcmp(&argv[2][len - 4], ".bmp") == 0)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    strcpy(decInfo->output_fname, "decoded");

    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if(decInfo->fptr_stego_image == NULL)
    {
        printf("ERROR : Unable to open stego image\n");
        return e_failure;
    }

    return e_success;
}

Status skip_bmp_header(FILE *fptr_stego_image)
{
    fseek(fptr_stego_image, 54, SEEK_SET);

    return e_success;
}

Status decode_byte_from_lsb(char *data,
                            char *image_buffer)
{
    *data = 0;

    for(int i = 0; i < 8; i++)
    {
        *data = (*data << 1) |
                (image_buffer[i] & 1);
    }

    return e_success;
}

Status decode_size_from_lsb(int *size,
                            char *image_buffer)
{
    *size = 0;

    for(int i = 0; i < 32; i++)
    {
        *size = (*size << 1) |
                (image_buffer[i] & 1);
    }

    return e_success;
}

Status decode_magic_string(char *magic_string,
                           DecodeInfo *decInfo)
{
    char buffer[8];

    for(int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        fread(buffer, 8, 1,
              decInfo->fptr_stego_image);

        decode_byte_from_lsb(&magic_string[i],
                             buffer);
    }

    magic_string[strlen(MAGIC_STRING)] = '\0';

    if(strcmp(magic_string,
              MAGIC_STRING) == 0)
    {
        return e_success;
    }

    return e_failure;
}

Status decode_secret_file_extn_size(int *size,
                                    DecodeInfo *decInfo)
{
    char buffer[32];

    fread(buffer, 32, 1,
          decInfo->fptr_stego_image);

    decode_size_from_lsb(size,
                         buffer);

    return e_success;
}

Status decode_secret_file_extn(char *file_extn,
                               DecodeInfo *decInfo)
{
    char buffer[8];

    for(int i = 0; i < decInfo->extn_size; i++)
    {
        fread(buffer, 8, 1,
              decInfo->fptr_stego_image);

        decode_byte_from_lsb(&file_extn[i],
                             buffer);
    }

    file_extn[decInfo->extn_size] = '\0';

    return e_success;
}

Status decode_secret_file_size(long *size,
                               DecodeInfo *decInfo)
{
    char buffer[32];

    int temp_size;

    fread(buffer, 32, 1,
          decInfo->fptr_stego_image);

    decode_size_from_lsb(&temp_size,
                         buffer);

    *size = temp_size;

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];

    char ch;

    for(long i = 0;
        i < decInfo->size_secret_file;
        i++)
    {
        fread(buffer, 8, 1,
              decInfo->fptr_stego_image);

        decode_byte_from_lsb(&ch,
                             buffer);

        fwrite(&ch, 1, 1,
               decInfo->fptr_output_file);
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    printf("INFO : Opening required files\n");

    if(open_decode_files(decInfo) == e_failure)
    {
        return e_failure;
    }

    printf("INFO : Files opened successfully\n");

    skip_bmp_header(decInfo->fptr_stego_image);

    printf("INFO : BMP Header Skipped\n");

    char magic_string[10];

    if(decode_magic_string(magic_string,
                           decInfo) == e_failure)
    {
        printf("ERROR : Magic String Not Matched\n");

        return e_failure;
    }

    printf("INFO : Magic String Decoded\n");

    decode_secret_file_extn_size(
        &decInfo->extn_size,
        decInfo);

    printf("INFO : Extension Size Decoded\n");

    decode_secret_file_extn(
        decInfo->extn_secret_file,
        decInfo);

    printf("INFO : Extension Decoded\n");

    strcat(decInfo->output_fname,
           decInfo->extn_secret_file);

    decInfo->fptr_output_file =
        fopen(decInfo->output_fname, "wb");

    if(decInfo->fptr_output_file == NULL)
    {
        printf("ERROR : Unable to create output file\n");
        return e_failure;
    }

    decode_secret_file_size(
        &decInfo->size_secret_file,
        decInfo);

    printf("INFO : Secret File Size Decoded\n");

    decode_secret_file_data(decInfo);

    printf("INFO : Secret File Data Decoded\n");

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output_file);

    return e_success;
}