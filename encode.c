#include <stdio.h>
#include <string.h>

#include "encode.h"
#include "types.h"
#include "common.h"

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(int), 1, fptr_image);
    fread(&height, sizeof(int), 1, fptr_image);

    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);

    int size = ftell(fptr);

    rewind(fptr);

    return size;
}

Status read_and_validate_encode_args(char *argv[],
                                     EncodeInfo *encInfo)
{
    int len;

    len = strlen(argv[2]);

    if(strcmp(&argv[2][len - 4], ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    encInfo->secret_fname = argv[3];

    strcpy(encInfo->extn_secret_file,
           strrchr(argv[3], '.'));

    if(argv[4] == NULL)
    {
        encInfo->stego_image_fname = "stego.bmp";
    }
    else
    {
        len = strlen(argv[4]);

        if(strcmp(&argv[4][len - 4], ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image =
        fopen(encInfo->src_image_fname, "rb");

    if(encInfo->fptr_src_image == NULL)
    {
        printf("ERROR : Unable to open source image file\n");
        return e_failure;
    }

    encInfo->fptr_secret =
        fopen(encInfo->secret_fname, "rb");

    if(encInfo->fptr_secret == NULL)
    {
        printf("ERROR : Unable to open secret file\n");
        return e_failure;
    }

    encInfo->fptr_stego_image =
        fopen(encInfo->stego_image_fname, "wb");

    if(encInfo->fptr_stego_image == NULL)
    {
        printf("ERROR : Unable to create stego image file\n");
        return e_failure;
    }

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity =
        get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file =
        get_file_size(encInfo->fptr_secret);

    if(encInfo->image_capacity >
       (54 +
        strlen(MAGIC_STRING) * 8 +
        32 +
        strlen(encInfo->extn_secret_file) * 8 +
        32 +
        encInfo->size_secret_file * 8))
    {
        return e_success;
    }

    return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image,
                       FILE *fptr_dest_image)
{
    rewind(fptr_src_image);

    char buffer[54];

    fread(buffer, 54, 1, fptr_src_image);

    fwrite(buffer, 54, 1, fptr_dest_image);

    return e_success;
}

Status encode_byte_to_lsb(char data,
                          char *image_buffer)
{
    for(int i = 0; i < 8; i++)
    {
        image_buffer[i] =
            (image_buffer[i] & 0xFE) |
            ((data >> (7 - i)) & 1);
    }

    return e_success;
}

Status encode_size_to_lsb(int size,
                          char *imageBuffer)
{
    for(int i = 0; i < 32; i++)
    {
        imageBuffer[i] =
            (imageBuffer[i] & 0xFE) |
            ((size >> (31 - i)) & 1);
    }

    return e_success;
}

Status encode_magic_string(const char *magic_string,
                           EncodeInfo *encInfo)
{
    char buffer[8];

    for(int i = 0; magic_string[i] != '\0'; i++)
    {
        fread(buffer, 8, 1,
              encInfo->fptr_src_image);

        encode_byte_to_lsb(magic_string[i],
                           buffer);

        fwrite(buffer, 8, 1,
               encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_extn_size(int size,
                                    EncodeInfo *encInfo)
{
    char buffer[32];

    fread(buffer, 32, 1,
          encInfo->fptr_src_image);

    encode_size_to_lsb(size, buffer);

    fwrite(buffer, 32, 1,
           encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn,
                               EncodeInfo *encInfo)
{
    char buffer[8];

    for(int i = 0; file_extn[i] != '\0'; i++)
    {
        fread(buffer, 8, 1,
              encInfo->fptr_src_image);

        encode_byte_to_lsb(file_extn[i],
                           buffer);

        fwrite(buffer, 8, 1,
               encInfo->fptr_stego_image);
    }

    return e_success;
}

Status encode_secret_file_size(long file_size,
                               EncodeInfo *encInfo)
{
    char buffer[32];

    fread(buffer, 32, 1,
          encInfo->fptr_src_image);

    encode_size_to_lsb(file_size,
                       buffer);

    fwrite(buffer, 32, 1,
           encInfo->fptr_stego_image);

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;

    char buffer[8];

    rewind(encInfo->fptr_secret);

    while(fread(&ch, 1, 1,
                encInfo->fptr_secret) > 0)
    {
        fread(buffer, 8, 1,
              encInfo->fptr_src_image);

        encode_byte_to_lsb(ch,
                           buffer);

        fwrite(buffer, 8, 1,
               encInfo->fptr_stego_image);
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src,
                               FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1,
                fptr_src) > 0)
    {
        fwrite(&ch, 1, 1,
               fptr_dest);
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    printf("INFO : Opening required files\n");

    if(open_files(encInfo) == e_failure)
    {
        return e_failure;
    }

    printf("INFO : Files opened successfully\n");

    if(check_capacity(encInfo) == e_failure)
    {
        printf("ERROR : Insufficient Capacity\n");
        return e_failure;
    }

    printf("INFO : Capacity Checked\n");

    copy_bmp_header(encInfo->fptr_src_image,
                    encInfo->fptr_stego_image);

    printf("INFO : BMP Header Copied\n");

    encode_magic_string(MAGIC_STRING,
                        encInfo);

    printf("INFO : Magic String Encoded\n");

    encode_secret_file_extn_size(
        strlen(encInfo->extn_secret_file),
        encInfo);

    printf("INFO : Extension Size Encoded\n");

    encode_secret_file_extn(
        encInfo->extn_secret_file,
        encInfo);

    printf("INFO : Extension Encoded\n");

    encode_secret_file_size(
        encInfo->size_secret_file,
        encInfo);

    printf("INFO : Secret File Size Encoded\n");

    encode_secret_file_data(encInfo);

    printf("INFO : Secret File Data Encoded\n");

    copy_remaining_img_data(
        encInfo->fptr_src_image,
        encInfo->fptr_stego_image);

    printf("INFO : Remaining Image Data Copied\n");

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    return e_success;
}